---
title: Hoja de ruta, de maqueta a prototipo
date: 2026-11-26
tags: [hoja-de-ruta, hardware]
---
# Hoja de ruta: de maqueta a prototipo

**Meta:** que otro equipo pueda armar, usar y reparar el péndulo sin preguntarle a nadie. Hoy es una maqueta: funciona, pero con piezas provisorias.

```mermaid
flowchart LR
  M[Maqueta<br/>hoy] --> S[1. Seguridad<br/>firmware + esquina] --> E[2. Eléctrico<br/>ESC, cables, fuente] --> C[3. Caja 3D<br/>2 UNO] --> P[Prototipo<br/>replicable]
```

| # | Mejora | Hoy (maqueta) | Prototipo | Estado |
|---|---|---|---|---|
| 1 | Detección de choque | Solo ángulo ±135° | Golpe, falta de empuje y vibración ([ADR-0004](decisiones/0004-deteccion-de-choque.md)) | Probado en banco con fallas inyectadas; falta golpe real |
| 2 | Esquina del marco | Reforzada con scotch | Pieza impresa con más paredes o esquinero metálico | Pendiente |
| 3 | Fijación de la IMU | Un perno: puede girar | Pieza IMU v2 de Vicente, 2 ranuras | Impresa por Vicente; falta montar |
| 4 | ESC | En el brazo: pesa y tira de los cables | Fijo en el marco; 3 cables de fase por el brazo | Pendiente |
| 5 | Cables | Provisorios, con tensión | Silicona AWG 18, con alivio de tensión en el pivote | Pendiente (falta comprar) |
| 6 | Fuente | 12 V con OCP 4,8 A | Fuente de 12 V ≥ 10 A con conector XT60 | Pendiente |
| 7 | Caja para los 2 UNO | Placas sueltas en la mesa | Caja 3D con botones, pantallas y bornera | Pendiente; **STL en un PC del RAI Lab sin red** |
| 9 | Prototipo blindado | Hay que soltar D0 para cargar código | Cargar y conectarse sin tocar cables ([issue #1](https://github.com/railab-usach/pendulo-pid/issues/1)) | Por evaluar |
| 8 | ESC bidireccional | Solo empuja hacia un lado | Empuje en ambos sentidos (frenar con la hélice) | Para evaluar |

## 1. Cable del motor: cálculo teórico
Al mover el ESC al marco, los 3 cables de fase recorren el brazo (~0,5 m) y la alimentación de 12 V queda corta.

- **Corriente medida:** menos de 1 A en el banco, con el tope del ESC en 15 %.
- **Peor caso del montaje:** la fuente corta a 4,8 A. Con una fuente nueva, el motor RS2205 con hélice 5030 a 12 V puede pasar de 15 A a acelerador completo (**no verificado**: dato típico de catálogo para este motor, no medido aquí).
- **Caída de tensión** con 1 m de ida y vuelta: AWG 20 (0,033 Ω/m) a 4,8 A → 0,16 V (1,3 %); AWG 18 (0,021 Ω/m) a 15 A → 0,31 V (2,6 %).
- **Decisión propuesta:** cable de silicona **AWG 18** para fases y 12 V. Aguanta el peor caso con caída < 3 % y es flexible para el pivote. AWG 20 bastaría con el tope en 15 %, pero no deja margen.
- Trenzar los 3 cables de fase reduce el ruido sobre la IMU, que va en el mismo brazo.

## 2. Fuente
Con el tope en 15 % alcanza la actual. Para subir el tope (SP > 40°) hace falta una fuente de 12 V y ≥ 10 A, o una batería 3S con su protección. Subir el tope exige antes el ensayo de corriente con hélice.

## 3. Caja 3D
Una caja que lleve los 2 UNO, la LCD, la OLED y los 4 botones, con una bornera para la tierra común y el cable de D0 accesible (hay que soltarlo para cargar el control). Los STL de la maqueta y de la pieza IMU v2 están en un PC del RAI Lab **sin red**: hay que copiarlos a `hardware/stl/` de este repo la próxima vez que alguien esté en el lab.

## 4. ESC bidireccional (para evaluar)
Un ESC con modo 3D permite invertir el giro: el controlador podría frenar el brazo en lugar de esperar que la gravedad lo baje. Ventaja: menos sobrepaso al bajar el SP. En contra: la hélice 5030 empuja peor en reversa y cambia la convención de ángulo. Si se prueba, va en un ADR nuevo.

## Pendientes que no dependen del código
- Copiar los STL desde el PC del lab a `hardware/stl/`.
- Montar la pieza IMU v2 y volver a calibrar (`measure_ff.py`).
- Comprar cable de silicona AWG 18 y conector XT60.

Relacionado: [hardware](hardware.md) · [decisiones](decisiones/README.md)
