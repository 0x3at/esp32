---
name: wiring-safety-check
description: ALWAYS use before suggesting any GPIO wiring assignment on this project. Enforces the pin verification ritual that catches the #1 source of beginner embedded bugs — using a reserved or strapping pin without realizing it. Also use when reviewing a wiring suggestion from another agent / online tutorial before the user wires it physically.
---

# Wiring Safety Check — Required Pre-Wiring Ritual

The user is new to embedded development. Using a wrong pin is the most common, most painful, and most preventable mistake. This skill is the agent-side checklist that MUST be completed before suggesting wiring.

## The checklist

For EVERY GPIO you propose to use, state explicitly in the response:

```
GPIO X:
  - Reserved? [yes/no — if yes, STOP, do not use]
  - Strapping pin? [yes/no — if yes, only with justification]
  - Primary function on this board: [e.g. "general I/O", "USB D+", "PSRAM clock"]
  - Voltage level: [always 3.3V on ESP32-S3]
  - ADC channel (if relevant): [ADC1 or ADC2, or N/A]
  - Conflicts with anything else in current wiring: [list or none]
```

Then list the complete proposed wiring as a table before the user picks up a wire.

## Reference: which GPIOs to AVOID on the Edgehax ESP32-S3-WROOM N16R8 S3-Pro

Pull from the `board-esp32s3-edgehax-s3pro` skill — it's the source of truth. Brief summary:

**Reserved (NEVER use):**
- 19, 20 — Native USB D-/D+
- 26–32 — SPI flash
- 33–37 — Octal PSRAM
- 43, 44 — UART0 (boot log)

**Strapping (use with caution, avoid in beginner projects):**
- 0, 45, 46

**Don't exist on this board:**
- 22, 23, 24, 25, 32

If a tutorial or wiring sheet you encounter says "use GPIO32" — it's for the classic ESP32, NOT the S3. Flag this to the user and substitute a safe pin.

## Required pre-wiring outputs

Before the user wires anything, produce ALL of:

1. **A simulator project (Wokwi MCP)** — visual wiring the user can inspect.
2. **A pin assignment table** with the checklist above completed for every pin.
3. **An explicit "OK to wire?" prompt** — wait for user confirmation before they pick up a wire.

If the user pushes back ("just tell me the pins"), acknowledge but still produce the table — it takes 30 seconds and has saved every beginner from at least one fried component.

## Wiring sanity rules to verify

Before approving any wiring, mentally check:

- [ ] Every VCC line lists the voltage (3.3V or 5V) and matches the component's tolerance.
- [ ] Every GND is wired (modules often need GND even when they get power elsewhere).
- [ ] No two outputs are tied directly together.
- [ ] LEDs have a current-limiting resistor stated explicitly with value.
- [ ] Pull-up/pull-down resistors are stated (using internal pullups via `INPUT_PULLUP` counts; declare it).
- [ ] No GPIO is being asked to drive >12 mA. If so, transistor/MOSFET required.
- [ ] No 5V signal lands on any GPIO. If a 5V sensor is involved, level shifting is required.
- [ ] Components that draw real current (motors, servos, many LEDs, displays >100mA) have external power, not USB rail.

## When user reports "it's not working"

The order of investigation:

1. **Ask for a photo of the breadboard.** Most "code bugs" at this stage are wiring bugs. Don't suggest code fixes until you've seen the wiring.
2. **Verify the build flashed.** `pio run -t upload` — did it actually complete? "It's flashing" is not the same as "it flashed and the device rebooted into the new firmware."
3. **Check power.** Use a multimeter or print `Serial.println("alive")` in setup — does the chip boot? Onboard LED behavior, serial output presence.
4. **Check the specific peripheral pin.** Toggle the pin manually with `digitalWrite` and probe with a multimeter or logic analyzer if available.
5. **Then look at code logic.**

Skipping straight to "let me rewrite your code" is almost always wrong at the beginner stage.

## Tutorials online — the cross-check rule

Most online ESP32 tutorials were written for the classic ESP32 (2016–2020 era). The S3 was released later and has a different pin map. When the user finds a tutorial that says "wire to GPIO X":

- Don't copy the GPIO numbers blindly.
- Map functionally: "the tutorial uses GPIO X as I2C SDA → on this board we use GPIO8 as SDA per our defaults."
- Flag to the user that the tutorial is for a different chip variant and you've adapted the pins.
