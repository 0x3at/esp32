---
name: peripheral-ky036
description: Use whenever the KY-036 metal touch sensor module is involved — wiring, reading, sensitivity calibration, or debugging "why is it always HIGH / always LOW". Covers both the digital output (D0) and analog output (A0). NOT the same as the ESP32's native capacitive touch (touchRead).
---

# KY-036 — Metal Touch Sensor Module

Authoritative reference in this repo: `docs/KY-036/KY-036-Reference.pdf`. Read it before answering KY-036 questions if you're unsure of any electrical detail.

## What it actually is

The KY-036 is a transistor-amplified contact sensor with a comparator chip (LM393). When a person touches the small wire/pad on top, the human body's electrical signal couples into a transistor base, which gets amplified, and the comparator fires HIGH on D0 when the amplified signal crosses an adjustable threshold.

It is **NOT**:
- A capacitive touch sensor (the ESP32-S3 has native capacitive touch via `touchRead()` on GPIO 1–14 — totally different thing).
- A force / pressure sensor — it doesn't measure how hard you press.
- Reliable in noisy electrical environments — it's a hobby-grade module.

## Pinout

| Pin | Function | Connect to (this project) |
|---|---|---|
| `A0` | Analog output (0–3.3V, raw amplifier value) | ESP32 ADC1 pin (e.g. GPIO1) |
| `G` | Ground | GND |
| `+` | VCC | 3.3V (works fine; also accepts 5V) |
| `D0` | Digital output (HIGH when touched, LOW idle — or inverted depending on threshold pot) | Any safe GPIO (e.g. GPIO7) |

The on-board potentiometer adjusts the comparator threshold for D0. Rotating it changes how sensitive the digital trigger is. A0 is unaffected by the pot.

## Recommended wiring (for this project)

```
KY-036          ESP32-S3-DevKitC-1
------          ------------------
  +    ───────  3.3V
  G    ───────  GND
  D0   ───────  GPIO7  (digital read)
  A0   ───────  GPIO1  (analog read, ADC1 channel)
```

GPIO1 is chosen for A0 because it's ADC1 (ADC1 doesn't conflict with WiFi; ADC2 does).
GPIO7 is just a safe general-purpose pin with no special function.

**No pull-up/pull-down resistor needed on D0** — the LM393 comparator has an open-collector output and the KY-036 module has its own pull-up resistor on board.

## Arduino code pattern

```cpp
const int KY036_D0 = 7;
const int KY036_A0 = 1;

void setup() {
  Serial.begin(115200);
  pinMode(KY036_D0, INPUT);
  // A0 doesn't need pinMode — analogRead handles it.
}

void loop() {
  int digital = digitalRead(KY036_D0);   // 0 or 1
  int analog  = analogRead(KY036_A0);    // 0..4095 on ESP32-S3 (12-bit by default)

  Serial.printf("D0=%d  A0=%d\n", digital, analog);
  delay(100);
}
```

## Debouncing — toggling an external LED from KY-036 touch

This assumes you have an external LED wired from Milestone 2 (on some safe GPIO of your choice — adjust `LED_PIN` to match). The comparator can chatter at the threshold, so debounce in software:

```cpp
const int KY036_D0 = 7;
const int LED_PIN  = 21;   // external LED from Milestone 2 — adjust to whatever GPIO you wired
bool ledState = false;
unsigned long lastEdge = 0;
const unsigned long DEBOUNCE_MS = 50;
int lastReading = LOW;

void setup() {
  Serial.begin(115200);
  pinMode(KY036_D0, INPUT);
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  int reading = digitalRead(KY036_D0);
  if (reading != lastReading && (millis() - lastEdge) > DEBOUNCE_MS) {
    lastEdge = millis();
    if (reading == HIGH) {        // toggle only on rising edge
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState);
    }
    lastReading = reading;
  }
}
```

**Alternative — toggle the on-board NeoPixel instead:**

```cpp
const int KY036_D0 = 7;
const int NEOPIXEL_PIN = 48;
bool ledState = false;
// ... debounce vars same as above ...

void loop() {
  int reading = digitalRead(KY036_D0);
  if (reading != lastReading && (millis() - lastEdge) > DEBOUNCE_MS) {
    lastEdge = millis();
    if (reading == HIGH) {
      ledState = !ledState;
      neopixelWrite(NEOPIXEL_PIN, 0, ledState ? 64 : 0, 0);  // green when on, off when off
    }
    lastReading = reading;
  }
}
```

## Calibration & troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| D0 always HIGH | Threshold pot too sensitive | Rotate the on-board pot clockwise to reduce sensitivity |
| D0 always LOW | Threshold pot too insensitive, or no power | Rotate pot counter-clockwise; verify 3.3V on `+` |
| D0 toggles randomly | Electrical noise, or pot at edge of threshold | Move the pot off the threshold; add 50–100ms software debounce |
| A0 reads ~2048 idle, jumps to ~3000 on touch | Normal | This is expected behavior |
| A0 stuck at 0 or 4095 | Wrong pin (ADC2 conflict with WiFi), or wiring | Move A0 to an ADC1 pin (GPIO 1–10) |
| Touching doesn't register | Need skin contact on the metal pad/wire, not the plastic housing | Aim for the bare metal contact |

## Sensitivity tuning procedure

1. Wire it up, run the code above, open the serial monitor.
2. Watch A0 values while NOT touching — note the idle range (e.g. 1900–2100).
3. Touch the metal pad — A0 should jump to a higher value (e.g. 2800–3200).
4. Adjust the on-board pot so D0 fires reliably on touch but not on idle. Use the A0 idle vs touch values as a guide for where to set the threshold.
