#include <Arduino.h>
#include <droneDisplayUI.h>

String rxBuffer = "";

void setup() {
  Serial.begin(115200);
  EspSerial.begin(115200); // Arduino header D2 (PA10 = RX), D8 (PA9 = TX)

  initDroneUI();
  Serial.println("STM32 Controller Ready");
}

void loop() {
  while (EspSerial.available()) {
    char c = (char)EspSerial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      if (rxBuffer.length() > 0) {
        handleEspLine(rxBuffer);
        rxBuffer = "";
      }
    } else {
      rxBuffer += c;
      if (rxBuffer.length() > 160) {
        rxBuffer = "";
      }
    }
  }
}