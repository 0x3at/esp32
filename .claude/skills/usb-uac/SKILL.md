---
name: usb-uac
description: Use whenever working on the USB microphone goal — making the ESP32-S3 enumerate as a USB Audio Class device that macOS sees as a real microphone. Covers TinyUSB config, the USB-CDC vs USB-device tradeoff, why serial logs move to the UART port for this project, and the Arduino vs ESP-IDF tradeoff for UAC implementation.
---

# USB Audio Class (UAC) on ESP32-S3

## Goal

Make the ESP32-S3 show up as a USB microphone when plugged into macOS. The Mac sees it in System Settings → Sound → Input. Zoom, QuickTime, OBS, Discord — any audio-input-aware app — sees it like any other USB mic.

The technical name is **USB UAC (Audio Class)**, specifically UAC1.0 for broadest compatibility (UAC2.0 is supported but adds complexity). macOS, Windows, Linux all ship the UAC driver natively — no driver install on the user side.

## Why this is harder than the I2S milestone

The S3's USB peripheral is a single piece of hardware. By default the Arduino-ESP32 core grabs it for **USB-CDC** (serial-over-USB) so you can `Serial.print` and flash via the same cable. To make the S3 be a microphone instead, we have to:

1. Tell the build NOT to claim USB for CDC.
2. Reconfigure TinyUSB to expose a UAC interface instead.
3. Move serial logs to the physical `UART` port (the second USB-C connector).

This is the single biggest source of confusion in this project. The two USB ports + two USB modes interact in non-obvious ways.

## platformio.ini flags

For UAC mode:

```ini
build_flags =
    -DBOARD_HAS_PSRAM
    -DARDUINO_USB_MODE=0           ; 0 = TinyUSB (custom device), 1 = CDC-only (default)
    -DARDUINO_USB_CDC_ON_BOOT=0    ; do NOT auto-claim USB for serial
    -DCFG_TUD_AUDIO=1              ; enable TinyUSB audio class
```

After flipping these flags:
- `Serial.print` goes to the `UART` port (the USB-serial chip), not the `USB` port.
- The `USB` port is now free for the UAC device to claim.
- During development, keep BOTH USB-C cables plugged in: `USB` for the device interface + flashing, `UART` for serial logs.

## Two paths to UAC

### Path A: Arduino framework + library (start here)

Easier setup, less code, more fragile. Libraries to try (in order of likely-to-work):

1. **`esp32-usb-soundcard`** — explicit UAC implementation for Arduino-ESP32. Less polished but goal-aligned.
2. **`Adafruit_TinyUSB_Arduino`** — has audio class examples; designed for SAMD but works on ESP32-S3 with caveats.

Expect to read source code and forum posts. This isn't well-trodden in Arduino-land.

### Path B: ESP-IDF + native TinyUSB

More setup (drop Arduino, learn `idf.py`), more code, but Espressif's official USB UAC example lives here:
`esp-idf/examples/peripherals/usb/device/tusb_audio` (or similar — verify against the current ESP-IDF docs).

Switch to Path B if Path A is fighting you after a weekend. Path B is what production projects use.

## I2S → UAC data flow

```
INMP441  ─I2S─►  ESP32-S3 ─DMA──► I2S RX ring buffer ──► UAC TX endpoint ──USB──►  macOS
```

Two clock domains that have to agree on sample rate. If they don't, audio glitches/drops. The simplest design:

- Pick one sample rate (16kHz or 48kHz). Use it everywhere.
- I2S captures at that rate continuously into a ring buffer.
- USB IN endpoint pulls from the ring buffer when the host requests data (every 1ms for UAC1).

If the ring buffer underruns (USB asks for data before I2S has supplied any) → host hears silence/clicks. If it overruns (I2S supplies faster than USB drains) → samples get dropped.

Use PSRAM for the ring buffer if it's large (`heap_caps_malloc(size, MALLOC_CAP_SPIRAM)`).

## USB descriptors — what macOS sees

UAC1 minimum descriptor set:
- Device descriptor (VID/PID — use a development VID/PID, not a real one)
- Configuration descriptor
- Standard AC (Audio Control) interface
- AC interface descriptors: Input Terminal (mic source), Output Terminal (USB streaming), Feature Unit (volume/mute — optional but recommended)
- AS (Audio Streaming) interface, alt setting 0 (zero bandwidth) + alt setting 1 (active)
- AS interface descriptors: General + Format Type I + Endpoint + CS Endpoint
- Isochronous IN endpoint, 16-bit PCM, mono, target sample rate

Use a known-good descriptor from a TinyUSB example as a starting point; don't author from scratch.

**Product/Manufacturer strings:** Set these so the device shows up with a friendly name in macOS. Don't use "Espressif" — Mac may dedupe with other ESP32 devices. Use something like "ESP32 Mic" / your name.

## Verification milestones

After flashing, check progressively:

1. **macOS sees the device at all:**
   ```bash
   system_profiler SPUSBDataType | grep -A 10 -i "esp32\|mic"
   ```
   Should show your device with its VID/PID and product string.

2. **macOS sees it as an audio device:**
   System Settings → Sound → Input. Your device should appear in the list. If it's there but greyed out → descriptor issue, USB is enumerating but UAC interface is broken.

3. **Sample data flows:**
   Open QuickTime → File → New Audio Recording → click the dropdown next to the record button, pick your device → record for 5 seconds → play back. If you hear ambient room sound and your voice when you talk → working.

4. **Clean audio (no clicks/dropouts):**
   Record 30 seconds of speech. Listen for steady clicks (= sample rate mismatch) or gaps (= ring buffer underrun).

## Common failure modes

| Symptom | Probable cause |
|---|---|
| macOS doesn't see device at all | USB cable is charge-only, or flash didn't actually write, or wrong USB port (must use `USB` not `UART`) |
| Device enumerates as "Unknown USB Device" | Descriptor malformed; check tusb_audio_descriptors.c |
| Device shows up but greyed out in Sound prefs | AC interface OK but AS interface broken; or sample rate macOS asks for isn't supported |
| Recording is pure silence | I2S not capturing; verify Hello-I2S milestone still passes |
| Recording is white noise | DC offset / endianness / bit-depth mismatch between I2S and USB descriptors |
| Steady clicking at regular interval | Sample rate mismatch — I2S running at 16000 but descriptor says 44100 (or vice versa) |
| Audio drops every few seconds | Ring buffer underrun — increase buffer size, or USB priority too low |
| Reboots when Mac requests audio | Stack overflow in USB task; increase task stack size |

## Important: don't start UAC before earlier milestones pass

Do **not** attempt UAC implementation until:
- ✅ Milestone 4 (Hello USB) — board enumerates as a generic USB device
- ✅ Milestone 5 (Hello I2S) — INMP441 is capturing real samples with sane min/max ranges

Combining I2S + USB before each works in isolation makes debugging nearly impossible.
