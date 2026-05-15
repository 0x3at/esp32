#include <Arduino.h>

// Milestone 2 — button toggles external LED.
// LED:    GPIO2 -> 330R -> LED anode; cathode -> GND
// Button: GPIO15 -> tactile switch -> GND, with INPUT_PULLUP (idle HIGH, pressed LOW)
static constexpr uint8_t  LED_PIN     = 2;
static constexpr uint8_t  BTN_PIN     = 15;
static constexpr uint32_t DEBOUNCE_MS = 30;

bool      led_state      = false;
int       stable_btn     = HIGH;   // last *debounced* button state
int       last_reading   = HIGH;   // last raw read of the pin
uint32_t  last_change_ms = 0;

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  digitalWrite(LED_PIN, LOW);

  Serial.println("M2: press button to toggle LED (GPIO2 = LED, GPIO15 = button)");
}

void loop() {
  int reading = digitalRead(BTN_PIN);

  if (reading != last_reading) {
    last_change_ms = millis();
    last_reading   = reading;
  }

  // Reading has been stable for DEBOUNCE_MS and represents a new debounced state.
  if ((millis() - last_change_ms) >= DEBOUNCE_MS && reading != stable_btn) {
    stable_btn = reading;
    if (stable_btn == LOW) {   // falling edge = press
      led_state = !led_state;
      digitalWrite(LED_PIN, led_state ? HIGH : LOW);
      Serial.printf("Press -> LED %s\n", led_state ? "ON" : "OFF");
    }
  }
}
