#include <Arduino.h>
#include <USB.h>

// Milestone 4 — Hello USB.
//
// Goal: show that the native USB port enumerates with a CUSTOM descriptor.
// Build env: [env:hello-usb] with ARDUINO_USB_MODE=0 (TinyUSB) +
// ARDUINO_USB_CDC_ON_BOOT=1 (Serial routed through TinyUSB CDC).
//
// After flashing:
//   1) `ls /dev/cu.*` on macOS — board appears as /dev/cu.usbmodem*
//   2) System Information → USB tree — look for "ESP32 Hello USB"
//   3) Open the serial port at 115200 — you'll see heartbeat lines
//
// To re-flash, hold BOOT then tap RESET to force download mode
// (TinyUSB doesn't auto-enter download like the HWCDC variant does).

void setup() {
  USB.productName("ESP32 Hello USB");
  USB.manufacturerName("ESP32-S3 Learning Project");
  USB.serialNumber("M4-HELLO-USB-0001");
  USB.usbVersion(0x0200);
  USB.usbPower(500);
  USB.begin();

  Serial.begin(115200);
  // Wait for host to enumerate + open the CDC port (up to 3s).
  for (int i = 0; i < 30 && !Serial; ++i) delay(100);

  Serial.println("M4: Hello USB! This string travels over TinyUSB CDC.");
  Serial.println("Check `ls /dev/cu.*` — board enumerates as a USB-CDC port.");
  Serial.println("Check System Information -> USB — product = \"ESP32 Hello USB\".");
}

void loop() {
  static uint32_t n = 0;
  Serial.printf("heartbeat %lu\n", n++);
  delay(1000);
}
