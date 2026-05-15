---
name: peripheral-inmp441
description: Use whenever the INMP441 MEMS I2S microphone is involved — wiring, I2S clock config, sample reading, channel selection, gain, or "why is my mic returning silence / saturated / noise". Covers Arduino-ESP32 v3 I2S API specifically (the API changed significantly from v2). The vendor wiring sheet that ships with the mic is for classic ESP32 and is WRONG for the S3 — use this skill instead.
---

# INMP441 — Omnidirectional MEMS Microphone (I2S)

Authoritative reference in this repo: `docs/inmp441/INMP441_Microphone_Module.pdf`. Read it before answering INMP441 questions if you're unsure of any electrical detail.

## What it is

A digital MEMS microphone with an I2S (NOT I2C — common confusion) interface. Outputs 24-bit signed audio samples in 32-bit slots. No analog circuitry, no preamp needed — sample values come straight from the chip over I2S.

## Pinout & electrical

| Pin | Function | This project's wiring |
|---|---|---|
| `VDD` | Power | **3.3V only** (1.8V–3.3V range; do NOT connect to 5V) |
| `GND` | Ground | GND |
| `L/R` | Channel select. LOW = left channel, HIGH = right channel | GND (use left channel) |
| `WS` | Word select / LRCLK — switches between L and R timeslots | GPIO5 |
| `SCK` | Bit clock / BCLK | GPIO4 |
| `SD` | Serial data out (mic → ESP) | GPIO6 |

## CRITICAL — the vendor wiring sheet is wrong for the S3

The Eyeleten product sheet that ships with the mic says:
- SCK → GPIO14
- SD → GPIO32
- WS → GPIO15

**Ignore that sheet.** It was written for the classic ESP32. On the ESP32-S3:
- GPIO32 does not exist (the pin numbering skips 22–25 and 32; classic ESP32 had a different pin map).
- GPIO33–37 on this board are reserved for octal PSRAM and will crash the chip if used as I/O.

**Use GPIO4/5/6 instead.** These are safe general-purpose pins on the Edgehax S3-Pro.

## Wiring diagram (logical)

```
INMP441            ESP32-S3 (Edgehax S3-Pro)
-------            -------------------------
  VDD   ─────────  3.3V
  GND   ─────────  GND
  L/R   ─────────  GND       (left channel)
  WS    ─────────  GPIO5
  SCK   ─────────  GPIO4
  SD    ─────────  GPIO6
```

Before wiring, sketch this in Wokwi using the simulator MCP. Confirm with the user before connecting real pins.

## Arduino-ESP32 v3 I2S API (the one to use)

Arduino-ESP32 v3.x (which is what `platform = espressif32` ships now) uses `ESP_I2S.h`. This is a **complete API rewrite** from v2.x. Most ESP32 I2S tutorials online use the old v2 API — that code will not compile on v3.

Headers:
```cpp
#include <ESP_I2S.h>
```

Basic setup — capture 16kHz mono audio:

```cpp
#include <ESP_I2S.h>

#define I2S_BCLK 4   // SCK
#define I2S_WS   5   // LRCLK
#define I2S_DIN  6   // SD

I2SClass i2s;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("INMP441 startup");

  // Configure pins BEFORE begin()
  i2s.setPins(I2S_BCLK, I2S_WS, -1 /*DOUT not used*/, I2S_DIN);

  // Standard I2S, 16kHz, 16-bit (driver upscales/downscales from mic's 24-bit), mono
  if (!i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("I2S begin FAILED");
    while (1) delay(1000);
  }
  Serial.println("I2S ready");
}

void loop() {
  // Read one sample
  int16_t sample = i2s.read();

  // Print min/max over 1000 samples so we can see if the mic is alive
  static int16_t mn = 32767, mx = -32768;
  static int count = 0;
  if (sample < mn) mn = sample;
  if (sample > mx) mx = sample;
  if (++count >= 1000) {
    Serial.printf("min=%d max=%d range=%d\n", mn, mx, mx - mn);
    mn = 32767; mx = -32768; count = 0;
  }
}
```

Tap the mic with a finger. The `range` value should jump from a small idle number (a few hundred) to thousands or tens of thousands. If it stays constant, see troubleshooting below.

## Important behavioral details

- The INMP441 outputs **24-bit samples in 32-bit slots**. When you read as 16-bit, the driver takes the top 16 bits — that's fine for almost all purposes.
- First few samples after `begin()` are usually garbage (DC offset / startup transient). Discard the first ~1000 samples in real applications.
- The mic has a fixed gain of ~26 dB. No software gain control on the mic itself — for louder output, apply digital gain to samples (multiply, watch for overflow).
- Idle floor (silent room) is typically around ±50 on a 16-bit scale. Speaking a foot away peaks around ±5000. Sharp tap right on the mic can hit ±20000.

## Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| All samples = 0 | Not powered, or L/R floating | Verify 3.3V on VDD; ensure L/R tied to GND (not left floating) |
| All samples = -1 or saturated max | SD pin not connected, or wrong polarity | Recheck SD wiring; verify it's an input on the ESP side |
| Samples DC-offset (centered around a non-zero value) | Normal for first ~1000 samples; persistent offset = bad clock | If it persists, check BCLK frequency — should be `sample_rate * bits_per_slot * 2` = 16000 * 32 * 2 = 1.024 MHz for stereo, half that for mono |
| Garbled / wrong-frequency audio | BCLK / WS swapped | Verify GPIO4=BCLK, GPIO5=WS (NOT the other way around) |
| Loud constant hum | Ground loop, or long unshielded wires | Keep mic leads short; common ground with the ESP |
| Chip reboots when mic connected | Power draw transient on a flaky USB cable | Add a 100nF ceramic + 10µF electrolytic across VDD/GND at the mic |
| Compile error: `I2SClass not declared` | Using Arduino-ESP32 v2 syntax with v3 core | Use the v3 API as shown above; do NOT `#include <driver/i2s.h>` |
| Compile error: `i2s_config_t not declared` | Mixing v2 and v3 APIs | Pick one (v3 is the modern path); remove all `driver/i2s.h` references |

## Pre-flight checklist before wiring this mic

1. Board powered off (USB unplugged).
2. Confirm with user which pins they want — default is BCLK=4, WS=5, SD=6.
3. Verify VDD goes to **3.3V** rail, not 5V.
4. Verify L/R is tied to GND (or 3.3V if right channel is wanted) — not left floating.
5. Sketch in Wokwi, get user confirmation.
6. THEN wire.
