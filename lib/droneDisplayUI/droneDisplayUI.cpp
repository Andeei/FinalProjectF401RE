#include "droneDisplayUI.h"

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Uart EspSerial(D2, D8); // STM32F401RE link on Serial1 (D2 = RX, D8 = TX)

// Tracked RF detection state
int currentSweep = 0;
int lastHits = 0;
unsigned int peakFreqMhz = 0;
int peakRssi = -120;
String lastTag = "NONE";

// Per-sweep flags accumulated from EVT lines before SUM arrives
bool sweepSawUnk  = false;
bool sweepSawHi   = false;
bool sweepSawFhss = false;

void initDroneUI() {
  pinMode(YELLOW_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(YELLOW_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.setSDA(PB9);
  Wire.setSCL(PB8);
  Wire.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 allocation failed");
    while (true) {}
  }

  // Brief startup self-test for LEDs and buzzer
  digitalWrite(YELLOW_LED_PIN, HIGH);
  digitalWrite(RED_LED_PIN, HIGH);
  if (PASSIVE_BUZZER) tone(BUZZER_PIN, 2000, 150);
  delay(200);
  digitalWrite(YELLOW_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 4);
  display.println("RF Controller Ready");
  display.setCursor(0, 20);
  display.println("Waiting for sweep...");
  display.display();
}

void updateAlerts(bool rfActive, bool fhssActive) {
  // Yellow LED lights for any UNK_RF or RC_HI signal
  digitalWrite(YELLOW_LED_PIN, rfActive ? HIGH : LOW);
  // Red LED lights when FHSS classifier triggers
  digitalWrite(RED_LED_PIN, fhssActive ? HIGH : LOW);

  if (fhssActive) {
    if (PASSIVE_BUZZER) {
      tone(BUZZER_PIN, 2600, 350); // Red LED + Buzzer on FHSS detection
    } else {
      digitalWrite(BUZZER_PIN, HIGH);
    }
  } else {
    if (PASSIVE_BUZZER) {
      noTone(BUZZER_PIN);
    } else {
      digitalWrite(BUZZER_PIN, LOW);
    }
  }
}

void renderOled() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // --- YELLOW HEADER BAND (y = 0..15) ---
  display.setTextSize(1);
  display.setCursor(0, 4);
  if (sweepSawFhss) {
    display.println("!! FHSS HOP ALERT !!");
  } else if (sweepSawUnk || sweepSawHi || lastHits > 0) {
    display.println("!! RF SIGNAL HIT !!");
  } else {
    display.println("2.4G SCAN: CLEAR");
  }

  // --- BLUE TELEMETRY REGION (y = 18..63) ---
  display.setCursor(0, 18);
  display.printf("Sweep: #%d", currentSweep);

  display.setCursor(0, 29);
  display.printf("Hits : %d (%s)", lastHits, lastTag.c_str());

  display.setCursor(0, 40);
  if (lastHits > 0 && peakFreqMhz > 0) {
    display.printf("Peak : %u MHz", peakFreqMhz);
    display.setCursor(0, 51);
    display.printf("RSSI : %d dBm", peakRssi);
  } else {
    display.println("Peak : -- MHz");
    display.setCursor(0, 51);
    display.println("Wi-Fi/BLE Filtered");
  }

  display.display();
}

// Parse lines from ESP32 on Serial1 (D2 = RX, D8 = TX):
// EVT,<sweep>,<chHex>,<freqMhz>,<rssi>,<delta>,<tag>
// SUM,<sweep>,<unknownHits>,<peakChHex>,<peakFreqMhz>,<peakRssi>
void handleEspLine(const String &line) {
  Serial.print("[ESP32] ");
  Serial.println(line);

  if (line.startsWith("EVT,")) {
    int lastComma = line.lastIndexOf(',');
    if (lastComma > 0) {
      lastTag = line.substring(lastComma + 1);
      lastTag.trim();
      if (lastTag == "FHSS") {
        sweepSawFhss = true;
      } else if (lastTag == "RC_HI") {
        sweepSawHi = true;
      } else if (lastTag == "UNK_RF") {
        sweepSawUnk = true;
      }
    }
  } else if (line.startsWith("SUM,")) {
    int c1 = line.indexOf(',');
    int c2 = line.indexOf(',', c1 + 1);
    int c3 = line.indexOf(',', c2 + 1);
    int c4 = line.indexOf(',', c3 + 1);
    int c5 = line.indexOf(',', c4 + 1);

    if (c1 > 0 && c2 > c1 && c3 > c2 && c4 > c3 && c5 > c4) {
      currentSweep = line.substring(c1 + 1, c2).toInt();
      lastHits     = line.substring(c2 + 1, c3).toInt();
      peakFreqMhz  = (unsigned int)line.substring(c4 + 1, c5).toInt();
      peakRssi     = line.substring(c5 + 1).toInt();

      if (lastHits == 0) {
        lastTag      = "NONE";
        sweepSawUnk  = false;
        sweepSawHi   = false;
        sweepSawFhss = false;
      }

      updateAlerts(sweepSawUnk || sweepSawHi, sweepSawFhss);
      renderOled();

      // Reset per-sweep event accumulators for the next sweep
      sweepSawUnk  = false;
      sweepSawHi   = false;
      sweepSawFhss = false;
    }
  } else if (line.startsWith("ERR,")) {
    updateAlerts(false, false);
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 4);
    display.println("ESP32 / LORA ERROR:");
    display.setCursor(0, 20);
    display.println(line.substring(4));
    display.display();
  }
}