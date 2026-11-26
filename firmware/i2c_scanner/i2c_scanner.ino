// Escaner I2C para UNO: lista las direcciones que responden en A4/A5.
// Esperado: UNO control -> 0x68 (IMU). UNO pantalla -> 0x3C (OLED) y 0x27 o 0x3F (LCD).
#include <Wire.h>
void setup() {
  Serial.begin(115200);
  Wire.begin();
  delay(500);
}
void loop() {
  byte n = 0;
  Serial.println("Escaneando...");
  for (byte a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.print("  encontrado 0x");
      if (a < 16) Serial.print('0');
      Serial.println(a, HEX);
      n++;
    }
  }
  if (n == 0) Serial.println("  nada: revisa SDA/SCL, VCC y GND");
  delay(3000);
}
