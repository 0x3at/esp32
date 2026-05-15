#include <Arduino.h>

// Milestone 3 — KY-036 toggles external LED + reports A0 "intensity".
//
// External LED (from M2):  GPIO2 -> 330R -> LED anode; cathode -> GND
// KY-036 D0 (digital):     GPIO7  (rising edge = touch detected)
// KY-036 A0 (analog):      GPIO1  (ADC1_CH0, 0..4095 over 0..3.3V)
//
// In Wokwi: a pushbutton stands in for D0, a potentiometer for A0.
// The firmware is identical for real KY-036 hardware.
static constexpr uint8_t  LED_PIN     = 2;
static constexpr uint8_t  KY036_D0    = 7;
static constexpr uint8_t  KY036_A0    = 1;
static constexpr uint32_t DEBOUNCE_MS = 50;
static constexpr uint32_t REPORT_MS   = 250;   // analog reporting cadence

bool      led_state      = false;
int       last_reading   = LOW;
uint32_t  last_edge_ms   = 0;
uint32_t  last_report_ms = 0;

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(KY036_D0, INPUT_PULLDOWN);   // ensure unambiguous LOW idle in sim; harmless on real KY-036 (it drives the line actively)
  digitalWrite(LED_PIN, LOW);

  analogReadResolution(12);   // explicit: 0..4095 over 0..3.3V

  Serial.println("M3: KY-036 D0 toggles LED; A0 reports intensity");
}

void loop() {
  // --- digital: debounced rising-edge toggle ---
  int reading = digitalRead(KY036_D0);
  if (reading != last_reading && (millis() - last_edge_ms) > DEBOUNCE_MS) {
    last_edge_ms = millis();
    if (reading == HIGH) {                   // rising edge = "touch"
      led_state = !led_state;
      digitalWrite(LED_PIN, led_state ? HIGH : LOW);
      Serial.printf("D0 rising -> LED %s\n", led_state ? "ON" : "OFF");
    }
    last_reading = reading;
  }

  // --- analog: periodic A0 readout ---
  if (millis() - last_report_ms >= REPORT_MS) {
    last_report_ms = millis();
    int raw = analogRead(KY036_A0);
    Serial.printf("A0 raw=%4d  (~%.2f V)\n", raw, (raw / 4095.0f) * 3.3f);
  }
}
