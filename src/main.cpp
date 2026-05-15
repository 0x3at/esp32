#include <Arduino.h>

// Milestone 1 — blink the on-board WS2812 NeoPixel green.
// Board: ESP32-S3-DevKitC-1 N16R8 (DORHEA clone of Espressif reference).
// Single addressable RGB LED on GPIO48. WS2812 timing — must use neopixelWrite,
// not digitalWrite.
static constexpr uint8_t RGB_PIN = 48;

void setup() {
  Serial.begin(115200);
  delay(200);

  Serial.println("Milestone 1: blink on-board NeoPixel (GPIO48) green");
  Serial.printf("Free heap:   %u bytes\n", ESP.getFreeHeap());
  Serial.printf("PSRAM size:  %u bytes (expected ~8 MB = 8388608)\n", ESP.getPsramSize());
  Serial.printf("Free PSRAM:  %u bytes\n", ESP.getFreePsram());
}

void loop() {
  neopixelWrite(RGB_PIN, 0, 64, 0);   // green, ~25% brightness
  delay(500);
  neopixelWrite(RGB_PIN, 0, 0, 0);    // off
  delay(500);
}
