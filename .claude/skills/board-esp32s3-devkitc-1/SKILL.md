---
name: board-esp32s3-devkitc-1
description: Use whenever assigning GPIO pins, deciding which USB port to use, configuring platformio.ini for this board, or answering any "can I use pin X" question for the user's ESP32-S3-DevKitC-1 N16R8 board (DORHEA-branded clone of the official Espressif design). Load BEFORE writing any code that touches GPIOs, USB, I2C, SPI, I2S, or the onboard WS2812 NeoPixel.
---

# ESP32-S3-DevKitC-1 N16R8 (DORHEA clone of Espressif reference design) — Ground Truth

This is the user's specific board: a generic ESP32-S3-DevKitC-1 N16R8 clone (DORHEA Amazon B0CKXJLP4B). It follows the **official Espressif ESP32-S3-DevKitC-1 reference design** — same pin layout, same on-board peripherals, just produced by a third party. Treat any reference for the official Espressif DevKitC-1 as authoritative.

Reference image in this repo: `docs/esp32s3/esp32s3-visual-pin-out.png` (verify it matches the standard DevKitC-1 — if it shows three named LEDs and a microSD slot, it's the wrong image, replace with the standard pinout).

Authoritative datasheet: `docs/esp32s3/esp32s3_datasheet_en.pdf`.

## Specs

- Chip: ESP32-S3-WROOM-1 (N16R8 variant)
- CPU: Dual-core 32-bit Xtensa LX7 @ 240 MHz
- Wireless: WiFi 2.4 GHz 802.11 b/g/n + BLE 5.0. **NO Classic Bluetooth / A2DP.**
- Flash: 16 MB
- PSRAM: 8 MB Octal
- SRAM: 512 KB (16 KB in RTC domain)
- USB: 2 ports (see below)
- On-board peripherals (minimal): 1 WS2812 NeoPixel, 1 red power LED, BOOT button, RESET button

## Two USB-C ports — this matters constantly

| Port silkscreen | Connects to | Use for |
|---|---|---|
| `USB` | ESP32-S3 native USB (GPIO19=D-, GPIO20=D+) | Flashing (auto-download), serial via USB-CDC, AND any USB-device-mode code (UAC mic, HID keyboard, MSC, etc.) |
| `UART` | CH343P USB-serial chip → UART0 (GPIO43=TX, GPIO44=RX) | Serial logs when the `USB` port is being used as a USB device |

**Rule:** Use the `USB` port for everything until you start a USB-device project (Milestone 4+). At that point, flash via `USB`, then move the cable to `UART` for serial logs while your code claims the `USB` port for the device interface.

**macOS driver note:** The CH343P is a WCH chip. Recent macOS (Ventura+) often handles it natively, but if the `UART` port doesn't enumerate, install the driver from <https://www.wch-ic.com/downloads/CH343SER_MAC_ZIP.html>. The native `USB` port never needs a driver.

## On-board LED — single WS2812 NeoPixel on GPIO48

This is the **only** GPIO-controllable LED on the board. It's an RGB addressable NeoPixel (WS2812), NOT a plain LED. `digitalWrite(48, HIGH)` will **not** light it correctly — you must use a NeoPixel-aware driver.

The red `PWR` LED is hardwired to the 3.3V rail and indicates power only — not controllable from code.

### Easiest way to blink it (Arduino-ESP32 v3+)

Arduino-ESP32 v3 includes built-in helpers — no library required:

```cpp
#define LED_PIN 48   // RGB_BUILTIN works on most board configs too

void setup() { /* nothing required */ }

void loop() {
  neopixelWrite(LED_PIN, 0, 64, 0);   // green, ~25% brightness
  delay(500);
  neopixelWrite(LED_PIN, 0, 0, 0);    // off
  delay(500);
}
```

Keep brightness low (0–64 per channel is plenty for indication). Full 255 is eye-searing and draws more current.

### Library alternative (Adafruit_NeoPixel)

If the user adds other NeoPixels later, switch to `Adafruit NeoPixel` (`pio pkg install -l "adafruit/Adafruit NeoPixel"`):

```cpp
#include <Adafruit_NeoPixel.h>
Adafruit_NeoPixel pixel(1, 48, NEO_GRB + NEO_KHZ800);

void setup() { pixel.begin(); }
void loop() {
  pixel.setPixelColor(0, pixel.Color(0, 64, 0)); pixel.show(); delay(500);
  pixel.setPixelColor(0, 0); pixel.show(); delay(500);
}
```

## Reserved GPIOs — DO NOT USE

| GPIO | Why |
|---|---|
| 19, 20 | Native USB D-/D+ — using them breaks the `USB` port |
| 26–32 | SPI flash (internal) — would corrupt firmware storage |
| 33–37 | Octal PSRAM — would crash or corrupt 8MB PSRAM |
| 43, 44 | UART0 — bootloader log output |
| 48 | On-board WS2812 NeoPixel — usable if you don't need the on-board LED |

Note: GPIO 22, 23, 24, 25 don't exist on the S3 package. GPIO 32 also does not exist on this board (numbering jumps). If a tutorial says "use GPIO32" — that tutorial is for the classic ESP32, NOT the S3.

## Strapping pins — use with caution

| GPIO | Effect at boot |
|---|---|
| 0 | LOW = download mode, HIGH = normal boot. Connected to BOOT button. OK as input after boot. |
| 45 | VDD_SPI voltage select. Leave floating or LOW. |
| 46 | ROM boot mode. Avoid in beginner projects. |

For first projects: **avoid 0, 45, 46.**

## Safe general-I/O pins

Use these freely: **1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 21, 38, 39, 40, 41, 42, 47**

(GPIO 40, 41, 42 are safe on this board — unlike the Edgehax variant, they're not used by on-board LEDs.)

## Default bus assignments (project convention)

| Bus | Signal | GPIO |
|---|---|---|
| I2C #1 (default) | SDA | 8 |
| I2C #1 (default) | SCL | 9 |
| SPI #1 (default) | SCK | 12 |
| SPI #1 (default) | MOSI | 11 |
| SPI #1 (default) | MISO | 13 |
| SPI #1 (default) | CS | 10 |
| I2S (mic) | BCLK | 4 |
| I2S (mic) | LRCLK/WS | 5 |
| I2S (mic) | DIN | 6 |
| Spare UART | TX | 17 |
| Spare UART | RX | 18 |

## ADC channels (analog input)

ADC1 covers GPIO 1–10. Use these for analog sensors (KY-036's A0, potentiometers, etc.). ADC2 exists but conflicts with WiFi — avoid ADC2 (GPIO 11–20) for analog reads if WiFi is in use.

## Touch sensor channels (native ESP32-S3 capacitive touch)

GPIO 1–14 support native capacitive touch (`touchRead()`). The KY-036 is a *different* kind of touch sensor (metal-contact comparator), not native capacitive — don't confuse the two.

## platformio.ini essentials for this board

```ini
[env:devkitc-1]
platform = espressif32
board = esp32-s3-devkitc-1
framework = arduino

board_build.flash_size = 16MB
board_build.flash_mode = qio
board_build.arduino.memory_type = qio_opi   ; CRITICAL: enables 8MB octal PSRAM
board_build.partitions = default_16MB.csv   ; use full 16MB flash

build_flags =
    -DBOARD_HAS_PSRAM
    -DARDUINO_USB_MODE=1                    ; 1 = USB-CDC on boot (default flash workflow)
    -DARDUINO_USB_CDC_ON_BOOT=1

monitor_speed = 115200
upload_speed = 921600
```

**For USB-device projects (Milestone 4+):** flip the USB flags:
```ini
    -DARDUINO_USB_MODE=0                    ; 0 = TinyUSB mode (lets us be a custom USB device)
    -DARDUINO_USB_CDC_ON_BOOT=0
```
And move serial logs to the `UART` port.

## Verifying PSRAM at runtime

Always include this in `setup()` for early projects — confirms the PSRAM enable worked:

```cpp
Serial.printf("Free heap: %u bytes\n", ESP.getFreeHeap());
Serial.printf("PSRAM size: %u bytes (expected ~8MB)\n", ESP.getPsramSize());
Serial.printf("Free PSRAM: %u bytes\n", ESP.getFreePsram());
```

If `getPsramSize()` returns 0, the `qio_opi` memory_type isn't applied — fix `platformio.ini` before continuing.

## Common silicon errata / first-time gotchas

- **Brown-out resets** under heavy load: the on-board USB power can sag if many peripherals draw current. Symptom: random reboots, garbled serial output. Fix: power the board via a powered USB hub or use an external 5V supply to the 5V pin.
- **Flashing fails on first boot:** hold BOOT, tap RESET, release BOOT — manually enters download mode. Native USB port usually doesn't need this, UART port sometimes does.
- **macOS doesn't see the UART port:** install the WCH CH343 driver (see USB ports section above). For the native USB port, no driver is ever needed.
- **macOS doesn't see either port:** the cable is charge-only. Try a different USB-C cable that's known to carry data.
- **NeoPixel doesn't light when using `digitalWrite(48, ...)`:** that's expected — WS2812 needs a specific timing protocol. Use `neopixelWrite()` or `Adafruit_NeoPixel`.
