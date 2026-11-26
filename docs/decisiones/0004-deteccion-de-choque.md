---
title: "ADR-0004: detección de choque y rotura con la IMU actual"
date: 2026-11-26
estado: propuesta
tags: [adr, seguridad, firmware]
---
# ADR-0004: detección de choque y rotura con la IMU actual

- **Estado:** propuesta
- **Propone:** Camilo Soto
- **Validado por:** —
- **Evidencia:** prueba en el PC con escenarios simulados (`firmware/pruebas/prueba_choque.sh`): normal → sin falla; golpe → 6; hélice sin empuje → 7 a los 3 s; vibración de 80 °/s → 8 a los 0,6 s. **Falta la prueba en el banco** (sin hélice y luego con hélice).

## Contexto
Las protecciones previas solo miraban el ángulo (±135°), la IMU y el enlace. Si el brazo choca, se suelta la hélice o se rompe la esquina (hoy con scotch), el PID sigue empujando hasta el tope. No hay sensor de corriente ni de RPM: solo la IMU.

## Opciones
| Opción | A favor | En contra |
|---|---|---|
| A. Nada nuevo | Simple | El motor sigue al máximo con el brazo roto |
| B. Sensor de corriente o RPM | Mide la causa directa | Hardware nuevo; no está en la maqueta |
| C. Vigilar la IMU y la salida del PID | Sin hardware nuevo | Umbrales por calibrar; puede dar falsas alarmas |

## Decisión
C, con tres causas nuevas que apagan el motor solo mientras corre:

| Código | Pantalla | Regla | Umbral inicial |
|---|---|---|---|
| 6 | `F-GOL` | Salto del gyro entre muestras, gyro saturado o \|a\| fuera de 0,3–1,8 g, 3 muestras seguidas | 150 °/s en 5 ms; 240 °/s |
| 7 | `F-EMP` | u ≥ 90 % del tope y brazo > 6° bajo el SP | por 3 s |
| 8 | `F-VIB` | RMS del gyro filtrado pasa-altos (0,8 Hz) | > 40 °/s por 0,5 s |

Golpe y vibración se ignoran el primer segundo tras PLAY (arranque del motor). STOP limpia la falla, como las demás.

## Cómo se valida
1. Sin hélice, motor andando: 5 min sin falsas alarmas; un golpe con la mano en el brazo debe dar `F-GOL`.
2. Con hélice, prueba de uso real (`seq_test.py`): ninguna falla en los 6 cambios de SP.
3. Con hélice, sujetar el brazo abajo con un palo: debe dar `F-EMP` en ~3 s.
4. Registrar el RMS de vibración normal y dejar el umbral en ~3 veces ese valor.

## Consecuencias
- Con el tope en 15 %, SP cerca de 40° puede acercarse a la regla 7; si da falsas alarmas, subir `NORESP_ERR`.
- Un ESC bidireccional o un sensor de RPM (hoja de ruta) permitirían reemplazar la regla 7 por una medición directa.

Relacionado: [índice de decisiones](README.md) · [hoja de ruta](../hoja-de-ruta.md)
