# Project Milestones — Human Reference

This document is for the human (Dunder). The agent reads `CLAUDE.md` and the skills in `.claude/skills/`; this file is a friendlier overview.

## End goal
Build a USB microphone using the ESP32-S3 + INMP441. Plug it into a Mac, have macOS see it as a real USB mic, record audio in QuickTime.

## Why split into six milestones?
Each milestone validates ONE new thing in isolation. If something breaks, you know which addition broke it. Beginners who try to do everything at once spend hours on bugs that turn out to be three problems compounding.

---

## Milestone 1 — Blink the on-board NeoPixel ⏱ ~30 min

**What we're validating:** toolchain works, USB cable carries data, board boots, flashing works.

**What you'll wire:** Nothing. The NeoPixel is already on the board.

**What you'll see:** The on-board RGB NeoPixel (GPIO48) pulses green on/off once per second.

**You'll know it works when:** the on-board RGB LED is visibly pulsing green.

**Note:** Don't try `digitalWrite(48, HIGH)` — the WS2812 NeoPixel uses a specific timing protocol, not plain digital. Use `neopixelWrite(48, R, G, B)` from Arduino-ESP32 v3, or the `Adafruit_NeoPixel` library.

---

## Milestone 2 — External LED + button ⏱ ~1 hr

**What we're validating:** breadboard wiring, current-limiting resistors, reading digital inputs, internal pull-up resistors, simple software debouncing.

**What you'll wire:**
- One external LED (any color, with a 330Ω current-limiting resistor) to a GPIO + GND.
- One tactile pushbutton between a GPIO and GND (we'll use the S3's `INPUT_PULLUP`).

**What you'll see:** Press the button → LED toggles on/off.

**You'll know it works when:** the LED reliably toggles on every press, with no double-toggles.

---

## Milestone 3 — Add KY-036 touch sensor ⏱ ~1 hr

**What we're validating:** reading a sensor module with both digital and analog outputs, calibrating sensitivity.

**What you'll wire:** KY-036 4-pin module (VCC, GND, D0 digital, A0 analog) to the existing breadboard.

**What you'll see:** Touching the metal pad on the KY-036 toggles the LED, same as the button did. The serial monitor shows the raw analog value rising when touched.

**You'll know it works when:** touch reliably toggles the LED, idle/touched analog readings are clearly distinguishable in the serial monitor, and you've adjusted the on-board sensitivity pot.

---

## Milestone 4 — "Hello USB" ⏱ ~30 min

**What we're validating:** native USB port works as a USB device interface (not just for serial), `platformio.ini` USB flags are correct, the USB-C cable carries data.

**What you'll wire:** Nothing. Just need a second USB-C cable to plug into the `UART` port for serial logs.

**What you'll see:** When you plug the `USB` port into your Mac, a new `/dev/cu.usbmodem*` entry appears (run `ls /dev/cu.*` before/after).

**You'll know it works when:** the new device appears in `ls /dev/cu.*` AND in `system_profiler SPUSBDataType`.

---

## Milestone 5 — "Hello I2S" ⏱ ~2-3 hr

**What we're validating:** INMP441 wiring is correct, I2S clock config matches the mic, samples are flowing.

**What you'll wire:** INMP441 module (VDD, GND, L/R, WS, SCK, SD) per the `peripheral-inmp441` skill (BCLK=4, WS=5, DIN=6).

**What you'll see:** Serial monitor prints sample min/max/range every second. Idle range: small (a few hundred). When you tap or speak: large (thousands).

**You'll know it works when:** the range value clearly responds to sound — silent room is one number, finger tap is a much bigger number.

---

## Milestone 6 — "Hello UAC" (USB Mic) ⏱ half a day to full day

**What we're validating:** the whole pipeline — I2S samples flow through a USB Audio Class endpoint, macOS sees the board as a real USB mic.

**What you'll wire:** Same as Milestone 5. No new wiring.

**What you'll change:** `platformio.ini` USB flags, USB descriptors, add UAC code. (Serial logs now come over the `UART` cable since the `USB` port is busy being a microphone.)

**What you'll see:** Plug into Mac → System Settings → Sound → Input → your device appears. Open QuickTime → New Audio Recording → record yourself → play back.

**You'll know it works when:** QuickTime recording of you talking, played back, sounds like you talking (not silence, not white noise, not clicks).

---

## Hardware checklist for the whole project

- [x] ESP32-S3-DevKitC-1 N16R8 board (DORHEA)
- [x] INMP441 microphone module
- [x] KY-036 touch sensor module
- [ ] 830-point breadboard
- [ ] Jumper wire assortment (M-M and M-F)
- [ ] Resistor assortment (need at least: 220Ω, 330Ω, 1kΩ, 10kΩ)
- [ ] At least one external LED (any color, 3mm or 5mm)
- [ ] Tactile pushbutton(s)
- [ ] Two USB-C cables (one for the `USB` port, one for the `UART` port — and they must be data cables, not charge-only)
- [ ] A cheap multimeter (don't skip this — it pays for itself the first time you can't figure out why a circuit isn't working)
- [ ] Optional: 100nF ceramic + 10µF electrolytic capacitor for mic power filtering

## Workflow shorthand

```bash
pio run                  # build
pio run -t upload        # flash via the USB port
```

For the serial monitor, use the `serial` MCP — never `pio device monitor` (it blocks).
