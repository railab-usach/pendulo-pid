# Péndulo PID con hélice · RAI Lab USACH

Un brazo que gira en un pivote, con un motor BLDC y una hélice en la punta. El empuje de la hélice sostiene el brazo en el ángulo que se elige (el *setpoint*), y un controlador PID decide cuánto acelerar. Sirve para que los estudiantes **cambien Kp, Ki y Kd con botones y vean en la pantalla qué pasa**. Es un proyecto abierto del **RAI Lab** (Usach Robotics and AI Laboratory, DIMEC, USACH).

> [!NOTE]
> Estado (26 nov 2026): **funciona en el banco**. Sostiene el brazo entre 10° y 35° con error final menor a 1° y sobrepaso de 1–2°. Las decisiones están como «propuesta» hasta validarlas en reunión. Falta la pieza v2 que fija la IMU con dos pernos.

## Empieza aquí
- [Uso en clase](docs/uso-en-clase.md): encender, menú y experimentos para estudiantes.
- [Hardware y conexiones](docs/hardware.md): qué va en cada pin.
- [Ajuste y resultados](docs/ajuste.md): cómo se encontraron las ganancias y qué se midió.
- [Decisiones (ADR)](docs/decisiones/README.md): por qué está armado así.

## Cómo está armado
| Pieza | Equipo | Hace |
|---|---|---|
| Control | Arduino UNO | Lee la IMU (MPU-6050), filtra el ángulo, corre el PID a 200 Hz y manda el pulso al ESC |
| Pantalla | Arduino UNO | Menú en LCD 16×2, gráfico del error en OLED 128×32, 4 botones |
| Potencia | Fuente 12 V (OCP 4,8 A), ESC 30 A con BEC 5 V, motor RS2205 2300KV, hélice 5030 | Empuje |
| Enlace | Serial 38400 baudios entre los UNO | Parámetros hacia el control y telemetría de vuelta |

## Valores actuales
SP 24°, **Kp 0.029, Ki 0.1, Kd 0.049** (en % de acelerador por grado), compensación de gravedad `18·sin(SP)`, filtro complementario τ = 0,4 s y tope del ESC en 15 %. El control los guarda en su EEPROM.

## Estructura
```
firmware/pendulo_control/    UNO de control (IMU, filtro, PID, ESC, EEPROM)
firmware/pendulo_pantalla/   UNO de pantalla (menú, gráfico, botones)
firmware/i2c_scanner/        prueba de conexiones I2C
herramientas/                ajuste automático y ensayos desde un PC (Python + pyserial)
datos/                       registros de los ensayos
docs/                        vault de Obsidian (este índice)
```

## Compilar y cargar
Con [arduino-cli](https://arduino.github.io/arduino-cli/) y las librerías `Servo`, `LiquidCrystal I2C`, `Adafruit SSD1306` y `Adafruit GFX`:
```bash
arduino-cli compile -b arduino:avr:uno firmware/pendulo_control
arduino-cli upload  -b arduino:avr:uno -p <puerto> firmware/pendulo_control
```
> [!WARNING]
> El UNO de control usa los pines 0/1 para hablar con la pantalla. **Desconecta el cable de D0 antes de cargarle un programa** y vuelve a conectarlo después.

## Seguridad
- La hélice gira a miles de RPM: protección física alrededor y nadie en su plano de giro.
- Primera prueba siempre **sin hélice**.
- El control apaga el motor si pierde la pantalla por 0,5 s, si el ángulo sale de ±135° o si la IMU deja de responder. PLAY detiene el motor al instante.

## Licencias
- Código: [MIT](LICENSE).
- Documentación: CC BY-SA 4.0.
