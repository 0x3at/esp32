#include <Arduino.h>
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("SERIAL-CHECK-ALIVE");
}
void loop() {
  static int n = 0;
  Serial.printf("tick %d\n", n++);
  delay(500);
}
