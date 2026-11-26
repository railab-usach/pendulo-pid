# Hardware y conexiones

## Componentes
| Pieza | Modelo | Nota |
|---|---|---|
| IMU | GY-521 (MPU-6050), I2C 0x68 | Trae regulador: se alimenta con 3,3 o 5 V |
| LCD | 1602 con módulo I2C PCF8574, 0x27 | Jumper «LED» = luz de fondo; potenciómetro azul = contraste |
| OLED | 0,91" SSD1306 128×32, 0x3C | |
| ESC | 30 A con BEC 5 V | Pulso de 1000–2000 µs a 50 Hz |
| Motor | RS2205 2300KV | La tuerca debe apretarse con el sentido de giro |
| Hélice | 5030 bipala | Debe soplar hacia el lado contrario al ángulo positivo |
| Fuente | 12 V, OCP 4,8 A | |
| Placas | 2 Arduino UNO | Todo trabaja a 5 V: sin conversores de nivel |

## UNO de control
| Componente | Pin del componente | Pin del UNO |
|---|---|---|
| IMU | VCC / GND | 3.3V (o 5V) / GND |
| | SDA / SCL | A4 / A5 |
| ESC | señal (blanco o amarillo) | D9 |
| | negro o café | GND común |
| Enlace | TX | D1 → D2 de la pantalla |
| | RX | D0 ← D3 de la pantalla |

## UNO de pantalla
| Componente | Pin del componente | Pin del UNO |
|---|---|---|
| LCD y OLED | VCC / GND | 5V / GND |
| | SDA / SCL | A4 / A5 (o los pines SDA/SCL junto a AREF: son los mismos) |
| Botones | MODE / PLAY / + / − | D4 / D5 / D6 / D7; la otra pata a GND (patas en diagonal) |
| Enlace | RX / TX (SoftwareSerial) | D2 / D3 |

## Reglas
- **Tierra común** entre los dos UNO, el ESC y la fuente.
- El rojo de 5 V del BEC **no** va al pin 5V de un UNO alimentado por USB.
- La pantalla usa SoftwareSerial (D2/D3) para dejar libre el USB; el control usa el serial por hardware porque SoftwareSerial pausa las interrupciones y desordena el lazo y los pulsos del ESC.
- Convención de ángulo: 0° = colgando; positivo = hacia donde empuja la hélice.
