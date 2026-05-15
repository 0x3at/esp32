# Per-milestone wiring diagrams (Wokwi format)

Each file here is a Wokwi `diagram.json` snapshot of the wiring used for
that milestone. Viewable interactively at <https://wokwi.com>:

1. Open <https://wokwi.com/projects/new/esp32-s3>
2. Click the **diagram.json** tab in the editor
3. Replace its contents with the file below
4. The breadboard view updates live with the wired-up layout

| File | Milestone | Components on the breadboard |
|------|-----------|------------------------------|
| —    | M1 — Blink on-board NeoPixel | None (uses the chip's WS2812 on GPIO48) |
| `m2.json` | M2 — Button toggles external LED | external LED + 330Ω resistor on GPIO2, pushbutton on GPIO15 |
| `m3.json` | M3 — KY-036 (substituted) toggles LED | LED branch from M2, plus a pushbutton (subbing for KY-036 D0) on GPIO7 and a potentiometer (subbing for KY-036 A0) on GPIO1 |
| —    | M4 — Hello USB (custom CDC) | None (USB-only milestone — no breadboard wiring) |
| `m5.json` | M5 — INMP441 I2S microphone | INMP441 module — VDD→3V3, GND→GND, L/R→GND, SCK→GPIO4, WS→GPIO5, SD→GPIO6 |
| —    | M6 — UAC microphone (scaffold) | Same wiring as M5 (the I2S source doesn't change for UAC) |

## Notes on the M3 substitution

There's no native KY-036 part in Wokwi. The pushbutton and potentiometer in
`m3.json` stand in for the KY-036's digital `D0` and analog `A0` outputs.
The firmware reading those pins is identical whether wired to the sub-ins
in Wokwi or the real KY-036 module on hardware.
