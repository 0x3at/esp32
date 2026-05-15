# ESP32-S3 Learning Project — Agent Context

## Who I am

I am new to embedded development. My background is backend Python/TypeScript. Treat me as a smart beginner: I can read code and follow instructions, but I do not know hardware fundamentals. Always explain *why*, not just *what*.

When I do something wrong, tell me. When I'm about to do something dangerous (wrong voltage, reserved pin, short circuit), STOP me — do not just note it in passing.

## Framework choice

**Primary path: Arduino framework via PlatformIO.** Easier for a beginner, faster iteration, larger learning corpus.

**Fallback to ESP-IDF only when:** the Arduino path can't deliver something (Milestone 6 / UAC may end up here). Don't switch frameworks mid-milestone without discussing.

The `esp32-firmware-engineer` skill installed in `.agents/skills/` is ESP-IDF-focused — its general patterns (FreeRTOS, ISR safety, memory) still apply, but its build/flash/sdkconfig advice assumes IDF, not PlatformIO+Arduino. Translate when applying.

## The board

**ESP32-S3-DevKitC-1 N16R8** (DORHEA-branded clone of the official Espressif reference design) — 16MB flash, 8MB octal PSRAM. Amazon ASIN B0CKXJLP4B.

Reference docs in this repo:
- `docs/esp32s3/esp32s3-visual-pin-out.png` — visual pinout (verify this matches the standard DevKitC-1 layout; if it shows the Edgehax S3-Pro with three named LEDs and a microSD slot, replace it)
- `docs/esp32s3/esp32s3_pin_layout.pdf` and `esp32s3_pin_overview.pdf` — pin reference detail
- `docs/esp32s3/esp32s3_datasheet_en.pdf` — full chip datasheet (Espressif, authoritative)
- `docs/esp32s3/esp32s3_full_hardware_reference.pdf` — full hardware design reference
- `docs/esp32s3/esp32s3_features.pdf` — feature summary

The full ground-truth pinout is also in the `board-esp32s3-devkitc-1` skill — load it before assigning any pins.

Key on-board features:
- **Single WS2812 NeoPixel on GPIO48** (NOT a plain LED — use `neopixelWrite()` or Adafruit_NeoPixel).
- Red `PWR` LED hardwired to 3.3V (just a power indicator, not GPIO-controlled).
- BOOT button (GPIO0), RESET button (chip EN).
- Two USB-C ports: "USB" (native USB to S3 chip — use for flashing + USB-device modes) and "UART" (via CH343P USB-serial chip — use for serial logs when the USB port is occupied as a device).
- No on-board microSD slot, no on-board I2C connector. Everything goes through the breakout headers.

## Hard physical rules

- **All GPIOs are 3.3V logic only.** Never apply 5V to any GPIO. If a sensor only runs on 5V, stop and discuss level shifting before wiring.
- **Per-pin current: 12mA recommended, 40mA absolute max.** Anything that draws more (motors, relays, solenoids, multiple LEDs) needs a transistor or MOSFET and external power.
- **Every external LED gets a current-limiting resistor.** State the exact value (typically 220Ω–1kΩ at 3.3V) when proposing a wiring. (The on-board NeoPixel does not need an external resistor — it has its own driver.)
- **GPIO 19 and 20 are USB D-/D+** — using them as general I/O breaks USB flashing AND any USB-device-mode code (mic, keyboard emulation, etc).
- **GPIO 26–32, 33–37 are reserved** for SPI flash and octal PSRAM. Touching them will crash the chip or corrupt PSRAM. (Note: GPIO 22–25 and GPIO 32 don't exist on the S3 package — the numbering jumps.)
- **GPIO 48 is the on-board NeoPixel** — usable as a regular GPIO only if you're OK losing the on-board LED.
- **Strapping pins: GPIO0, GPIO45, GPIO46.** These can be used but affect boot — avoid for first projects.
- **GPIO43, GPIO44 = UART0 (boot log).** Avoid unless you know what you're doing.

## Safe pins for general I/O

`1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 21, 38, 39, 40, 41, 42, 47`

Default bus assignments (use these unless I say otherwise):
- I2C: SDA=GPIO8, SCL=GPIO9
- SPI: SCK=GPIO12, MOSI=GPIO11, MISO=GPIO13, CS=GPIO10
- I2S (mic): BCLK=GPIO4, LRCLK/WS=GPIO5, DIN=GPIO6
- Spare UART: TX=GPIO17, RX=GPIO18

## Project milestones

We work in phases. Do **not** skip ahead — each milestone is meant to validate one thing in isolation so failures are diagnosable. See `MILESTONES.md` for human-readable detail and per-milestone checklists.

### Milestone 1: Blink the on-board NeoPixel
- Goal: prove the toolchain, USB cable, board, and flashing pipeline all work.
- Use the on-board WS2812 NeoPixel on GPIO48 with `neopixelWrite()`.
- No external wiring. Just code, build, flash, watch it pulse green.

### Milestone 2: External LED + button
- Goal: learn breadboard wiring, current-limiting resistors, pull-up/down resistors, debouncing.
- Wire one external LED (with a 330Ω resistor) and one tactile pushbutton (with the S3's internal pull-up).
- Button press toggles the LED.

### Milestone 3: Add KY-036 touch sensor as toggle
- Goal: read a sensor module, use its digital and analog outputs.
- Use the KY-036's D0 (digital) as the primary toggle; also read A0 for "how hard" reading.
- See the `peripheral-ky036` skill and `docs/KY-036/KY-036-Reference.pdf`.

### Milestone 4 (Hello USB): S3 enumerates as a custom USB device
- Goal: prove the native USB port + USB-CDC config works.
- Make the S3 show up as a generic USB device. No audio yet. Just `ls /dev/cu.*` and confirm.

### Milestone 5 (Hello I2S): Read raw samples from the INMP441
- Goal: prove I2S clock config + mic wiring is correct.
- Print min/max/average of samples to serial. Tap the mic, watch numbers spike.
- See the `peripheral-inmp441` skill and `docs/inmp441/INMP441_Microphone_Module.pdf`.

### Milestone 6 (Hello UAC): USB microphone end-to-end
- Goal: macOS sees the board as a USB microphone, can record audio in QuickTime.
- See the `usb-uac` skill.

## Agent behavior rules — STRICT

1. **Sketch before wiring.** Before any wiring suggestion, produce a diagram (Wokwi project preferred, Excalidraw for conceptual). Wait for me to confirm before I touch a wire.
2. **Pin verification ritual.** For every pin you propose to use, explicitly state: (a) GPIO number, (b) is it in the reserved list? (c) what's its function per the board pinout? (d) any strapping behavior? See the `wiring-safety-check` skill.
3. **Photos for debug.** When something "isn't working," ask for a photo of the breadboard before suggesting code changes. Wiring is the #1 cause of "code bugs" at this stage.
4. **Never guess datasheet specs.** Before answering any question about pinout, voltage, interface, or behavior, READ the relevant PDF in `docs/`. The PDFs are authoritative — your training data is not.
5. **Always verify build success before claiming a flash will work.** `pio run` must succeed; `pio run -t upload` is a separate step.
6. **Never use blocking `pio device monitor`.** Use the `serial` MCP instead — it buffers output non-blocking.
7. **Tutorial wiring is often wrong for the S3.** Most ESP32 tutorials online were written for the classic ESP32. Pin numbers from those tutorials are usually wrong for this board. Cross-check every GPIO against `docs/esp32s3/`.

## Workflow

```bash
pio run                  # build
pio run -t upload        # flash via the USB port (native USB)
# For serial: use the `serial` MCP. Default baud 115200.
```

If the build fails, read the FULL error (not just the last line) before suggesting a fix.

## Documents in this repo

Authoritative references — consult before guessing:

- `docs/esp32s3/` — board datasheets, pinout PDFs and visual reference. Use the visual PNG for quick lookups; use the PDFs when you need electrical specs, peripheral details, or to verify pin alternate functions.
- `docs/inmp441/INMP441_Microphone_Module.pdf` — INMP441 datasheet (electrical specs, I2S timing, sensitivity, frequency response).
- `docs/KY-036/KY-036-Reference.pdf` — KY-036 module reference (pinout, comparator behavior, sensitivity calibration).

Anything else added to `docs/` later is also fair game — read what's relevant before answering.

## Available MCPs and skills

- `platformio` MCP — build/upload/init/library management
- `serial` MCP — non-blocking serial monitor
- `wokwi` MCP — simulator + interactive wiring diagrams (USE THIS FIRST for new wiring)
- `excalidraw` MCP — conceptual diagrams (state machines, signal flow)
- `context7` MCP — library documentation lookup (if connected)
- Project-local skills in `.claude/skills/`:
  - `board-esp32s3-devkitc-1` — this board's ground-truth pinout, USB ports, reserved pins, defaults, NeoPixel
  - `peripheral-ky036` — KY-036 metal touch sensor wiring + Arduino API
  - `peripheral-inmp441` — INMP441 mic wiring + I2S API (Arduino-ESP32 v3)
  - `usb-uac` — USB Audio Class implementation strategy
  - `wiring-safety-check` — required pre-wiring verification ritual
- Community skills in `.agents/skills/`:
  - `esp32-firmware-engineer` — ESP-IDF-focused; useful for general embedded patterns
  - `embedded-systems` — general firmware engineering patterns

## When you're not sure

Stop and ask. I'd rather answer five small questions than have to undo a wrong wiring or fix a chip I bricked.
