# Péndulo PID con hélice · RAI Lab USACH

<p align="center"><img src="docs/media/pendulo-en-banco.gif" width="260" alt="El brazo del péndulo sostenido en ángulo por la hélice"></p>

**Un brazo que cuelga de un eje y una hélice en la punta que lo levanta.** Eliges un ángulo con los botones, y el Arduino acelera o frena el motor para mantener el brazo justo ahí. Sirve para **ver con los propios ojos qué hace un controlador PID**: cambias tres números (Kp, Ki, Kd) y miras en la pantalla cómo reacciona el brazo.

Proyecto abierto del **RAI Lab** (Usach Robotics and AI Laboratory, DIMEC, USACH). [Video completo](docs/media/pendulo-en-banco.mp4).

> [!NOTE]
> Estado (26 nov 2026): **maqueta que funciona en el banco.** Sostiene el brazo entre 10° y 35° con error final menor a 1,1°. Para pasar a prototipo que otro equipo pueda tomar, mira la [hoja de ruta](docs/hoja-de-ruta.md).

## Cómo funciona, en un dibujo
```mermaid
flowchart LR
  A[Eliges el ángulo<br/>con los botones] --> B[El Arduino compara<br/>ángulo deseado vs medido]
  B --> C[PID calcula<br/>cuánto acelerar]
  C --> D[ESC acelera<br/>el motor]
  D --> E[La hélice empuja<br/>el brazo]
  E --> F[La IMU mide<br/>el ángulo nuevo]
  F --> B
```

![Conexiones](docs/graficos/conexiones.svg)

## Úsalo en 5 pasos
1. **Saca la hélice** la primera vez y revisa que nadie esté en el plano de giro.
2. Enchufa la fuente de 12 V y los dos Arduino. Deja el brazo **colgando quieto**: durante 5 s se calibra y arma el motor.
3. Con **MODE** eliges qué cambiar (ángulo, Kp, Ki, Kd); con **+ / −** cambias el valor.
4. Pon la hélice y aprieta **PLAY**. El brazo sube al ángulo elegido.
5. **PLAY otra vez** apaga el motor al instante. Si la pantalla dice `F-…`, hubo una falla (tabla abajo): revisa y vuelve a dar PLAY.

Más experimentos para clase en [uso en clase](docs/uso-en-clase.md).

## Qué se midió
| | |
|---|---|
| ![Compensación de gravedad](docs/graficos/compensacion-gravedad.svg) | ![Cambios de setpoint](docs/graficos/cambios-de-setpoint.svg) |
| Mientras más alto el brazo, más acelerador necesita para quedarse quieto. Esa curva se le da al controlador de antemano. | Cambiando el ángulo en marcha, el brazo se pasa 2° como máximo y queda a menos de 1,1° del objetivo. |

![Ajuste automático](docs/graficos/ajuste-automatico.svg)

Las ganancias no se adivinaron: un programa en el PC probó 24 combinaciones y se quedó con la de menor costo. Detalle en [ajuste y resultados](docs/ajuste.md). Los gráficos se regeneran con `python3 herramientas/graficos.py`.

## Qué hace si algo sale mal
El motor se apaga solo y la pantalla muestra la causa:

| Pantalla | Qué pasó |
|---|---|
| `SIN` | Se cortó el cable entre los dos Arduino |
| `F-IMU` | El sensor de ángulo dejó de responder |
| `F-MIN` / `F-MAX` | El brazo se fue a más de 135° |
| `F-CAL` | El brazo se movía al calibrar (reinicia con el brazo quieto) |
| `F-GOL` | Golpe: el brazo chocó o se soltó algo (salto brusco del sensor) |
| `F-EMP` | La hélice no empuja: motor al máximo y el brazo no sube por 3 s |
| `F-VIB` | Vibración anormal (hélice rota o desbalanceada, tornillo suelto) |

Las tres últimas son nuevas: se probaron en el banco inyectando fallas por software, todavía sin golpes reales ([ADR-0004](docs/decisiones/0004-deteccion-de-choque.md)).

## Glosario
- **PID**: regla que calcula cuánto acelerar según el error ahora (**P**), el error acumulado (**I**) y lo rápido que cambia (**D**).
- **Setpoint (SP)**: el ángulo que quieres.
- **IMU**: sensor que mide giro y aceleración; de ahí sale el ángulo.
- **ESC**: el "variador" que convierte la orden del Arduino en potencia para el motor.
- **Sobrepaso**: cuánto se pasa el brazo del ángulo antes de volver.
- **Compensación de gravedad (ff)**: acelerador que se da de antemano para cancelar el peso del brazo.
- **ADR**: nota corta que explica por qué se decidió algo y qué alternativas había.

## Empieza a leer por aquí
- [Uso en clase](docs/uso-en-clase.md): experimentos para estudiantes.
- [Hardware y conexiones](docs/hardware.md): qué va en cada pin.
- [Hoja de ruta](docs/hoja-de-ruta.md): de maqueta a prototipo.
- [Ajuste y resultados](docs/ajuste.md): cómo se encontraron las ganancias.
- [Decisiones (ADR)](docs/decisiones/README.md): por qué está armado así.

---

## Detalle técnico

### Piezas
| Pieza | Equipo | Hace |
|---|---|---|
| Control | Arduino UNO | Lee la IMU (MPU-6050), filtra el ángulo, corre el PID a 200 Hz, vigila choques y manda el pulso al ESC |
| Pantalla | Arduino UNO | Menú en LCD 16×2, gráfico del error en OLED 128×32, 4 botones |
| Potencia | Fuente 12 V (OCP 4,8 A), ESC 30 A con BEC 5 V, motor RS2205 2300KV, hélice 5030 | Empuje |
| Enlace | Serial 38400 baudios entre los UNO | Parámetros hacia el control y telemetría de vuelta |

### Valores actuales
SP 24°, **Kp 0.029, Ki 0.1, Kd 0.049** (en % de acelerador por grado), compensación de gravedad `18·sin(SP)`, filtro complementario τ = 0,4 s y tope del ESC en 15 %. El control los guarda en su EEPROM.

### Estructura
```
firmware/pendulo_control/    UNO de control (IMU, filtro, PID, detección de choque, ESC, EEPROM)
firmware/pendulo_pantalla/   UNO de pantalla (menú, gráfico, botones)
firmware/i2c_scanner/        prueba de conexiones I2C
firmware/pruebas/            prueba en el PC de la detección de choque
herramientas/                ajuste automático, ensayos y gráficos (Python + pyserial + matplotlib)
datos/                       registros de los ensayos
docs/                        vault de Obsidian (este índice)
```

### Compilar y cargar
Con [arduino-cli](https://arduino.github.io/arduino-cli/) y las librerías `Servo`, `LiquidCrystal I2C`, `Adafruit SSD1306` y `Adafruit GFX`:
```bash
arduino-cli compile -b arduino:avr:uno firmware/pendulo_control
arduino-cli upload  -b arduino:avr:uno -p <puerto> firmware/pendulo_control
sh firmware/pruebas/prueba_choque.sh   # prueba la detección de choque en el PC
python3 herramientas/prueba_fallas.py <puerto> [--motor]   # prueba en el banco inyectando fallas (D0 suelto)
```
> [!WARNING]
> El UNO de control usa los pines 0/1 para hablar con la pantalla. **Desconecta el cable de D0 antes de cargarle un programa** y vuelve a conectarlo después.

### Seguridad
- La hélice gira a miles de RPM: protección física alrededor y nadie en su plano de giro.
- Primera prueba siempre **sin hélice**.
- El control apaga el motor si pierde la pantalla por 0,5 s, si el ángulo sale de ±135°, si la IMU deja de responder o si detecta golpe, falta de empuje o vibración. PLAY detiene el motor al instante.

### Licencias
- Código: [MIT](LICENSE).
- Documentación y medios: CC BY-SA 4.0.
