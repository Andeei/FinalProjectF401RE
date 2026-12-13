#ifndef DRONE_DISPLAY_UI_H
#define DRONE_DISPLAY_UI_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---- Display Constants ---------------------------------------------------
constexpr int SCREEN_WIDTH  = 128;
constexpr int SCREEN_HEIGHT = 64;
constexpr int OLED_RESET    = -1;
constexpr uint8_t OLED_ADDR = 0x3C;

// ---- Indicator Output Pins on Nucleo-F401RE Arduino Header ---------------
constexpr uint8_t YELLOW_LED_PIN = D3; // PB3 -> UNK_RF / RC_HI indicator
constexpr uint8_t RED_LED_PIN    = D4; // PB5 -> FHSS alert indicator
constexpr uint8_t BUZZER_PIN     = D6; // PB10 (TIM2_CH3 PWM) -> Piezo buzzer

// Set true for a passive piezo buzzer (uses tone()), false for an active buzzer
constexpr bool PASSIVE_BUZZER = true;

// ---- Shared Hardware Objects & Telemetry State ---------------------------
extern Adafruit_SSD1306 display;
extern Uart EspSerial;

extern int currentSweep;
extern int lastHits;
extern unsigned int peakFreqMhz;
extern int peakRssi;
extern String lastTag;

extern bool sweepSawUnk;
extern bool sweepSawHi;
extern bool sweepSawFhss;

// ---- Hardware & UI Helper Functions --------------------------------------
void initDroneUI();
void updateAlerts(bool rfActive, bool fhssActive);
void renderOled();
void handleEspLine(const String &line);

#endif // DRONE_DISPLAY_UI_H