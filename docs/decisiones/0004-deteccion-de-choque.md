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
- **Evidencia:** prueba en el PC con escenarios simulados (`firmware/pruebas/prueba_choque.sh`): normal → sin falla; golpe → 6; hélice sin empuje → 7 a los 3 s; vibración de 60 °/s → 8 en menos de 1 s. Banco (26 nov, `herramientas/prueba_fallas.py`, fallas inyectadas por software con `$Z`, sin golpes reales): en seco detecta salto de gyro → 6, vibración ±60 °/s → 8, brazo bloqueado (ángulo −20°, SP 10) → 7 a los ~6 s del bloqueo; ignora salto de 100 °/s, vibración de 20 °/s y el primer segundo; STOP limpia. Con motor real a SP 10° (u ≤ 5 %): 20 s sin falsa alarma y un salto inyectado corta el motor (u = 0). 4 de 5 corridas completas sin error; 1 corrida dio 9/10 con una falla no identificada en las pruebas en seco (registro en `datos/ensayos-2026-11-26/prueba_fallas.txt`). **Falta:** golpe físico real, SP altos, vibración real de hélice dañada.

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
| 6 | `F-GOL` | Salto del gyro entre muestras, gyro saturado o \|a\| fuera de 0,3–1,8 g, 2 veces en 100 ms | 150 °/s en 5 ms; 240 °/s |
| 7 | `F-EMP` | u ≥ 90 % del tope y brazo > 6° bajo el SP | por 3 s |
| 8 | `F-VIB` | RMS del gyro filtrado pasa-altos (0,8 Hz) | > 40 °/s por 0,5 s |

Un escalón solo tiene salto en sus bordes, por eso se cuentan eventos en una ventana (con «3 seguidas» el salto inyectado no disparaba). Golpe y vibración se ignoran el primer segundo tras PLAY (arranque del motor). STOP limpia la falla, como las demás.

## Comando de prueba
`$Z,tipo,valor` desde el PC: 0 borra, 1 salto de gyro, 2 desplaza el ángulo medido, 3 vibración, 9 modo seco (ESC en mínimo). Se borra al reiniciar el control.

## Cómo se valida
1. Sin hélice, motor andando: 5 min sin falsas alarmas; un golpe con la mano en el brazo debe dar `F-GOL`.
2. Con hélice, prueba de uso real (`seq_test.py`): ninguna falla en los 6 cambios de SP.
3. Con hélice, sujetar el brazo abajo con un palo: debe dar `F-EMP` en ~3 s.
4. Registrar el RMS de vibración normal y dejar el umbral en ~3 veces ese valor.

## Consecuencias
- Con el tope en 15 %, SP cerca de 40° puede acercarse a la regla 7; si da falsas alarmas, subir `NORESP_ERR`.
- Un ESC bidireccional o un sensor de RPM (hoja de ruta) permitirían reemplazar la regla 7 por una medición directa.

Relacionado: [índice de decisiones](README.md) · [hoja de ruta](../hoja-de-ruta.md)

## Cambio del 2026-12-11
En el banco, al subir el SP de 20 a 28° o mantener 35° (u cerca del tope), la vibración del motor da |a| de 1,9 a 2,7 g sin golpe, mientras el salto de gyro no pasa de 10 °/s. Eso disparaba F-GOL falsas. Se quitó el criterio |a| > CRASH_ACC_HI; el golpe se detecta por salto de gyro, gyro saturado o caída libre. `prueba_fallas.py` sigue 8/8 y dos secuencias 10→20→28→35→15→35° quedaron sin falsas alarmas. La pantalla ahora deja la falla fija en la LCD hasta confirmarla con PLAY.
Segunda prueba del mismo día, con tope temporal de 30 %: la vibración también hace bajar |a| hasta 0,1–0,2 g, lo que disparaba el criterio de caída libre. El golpe queda solo por gyro (salto > 150 °/s en 5 ms o |gyro| > 240 °/s); en las corridas el salto no pasó de 23 °/s. `prueba_fallas.py` 8/8.
