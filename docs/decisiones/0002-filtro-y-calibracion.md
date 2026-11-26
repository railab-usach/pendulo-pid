---
title: "ADR-0002: filtro complementario con τ = 0,4 s y calibración con el brazo quieto"
date: 2026-11-26
estado: propuesta
tags: [adr, sensor]
---
# ADR-0002: filtro complementario con τ = 0,4 s y calibración con el brazo quieto

- **Estado:** propuesta
- **Propone:** Camilo Soto
- **Validado por:** —
- **Evidencia:** barrido de τ 0,06–0,9 s (`sweep_log*.txt`); un ensayo inválido que arrancó en −66° por calibrar con el brazo en movimiento (`autotune_log8.txt`).

## Contexto
El ángulo sale del MPU-6050: el acelerómetro da el ángulo absoluto pero vibra con el motor; el giroscopio es suave pero deriva. Al arrancar se mide el sesgo del giroscopio y el cero del acelerómetro.

## Opciones
| Opción | A favor | En contra |
|---|---|---|
| A. Complementario τ 0,12 s | Corrige rápido la deriva | Temblor ~0,8° |
| B. Complementario τ 0,4 s | Temblor ~0,3–0,5°; sobrepaso ≤1° | Algo más de deriva lenta |
| C. Complementario τ 0,9 s | Mejor número de temblor | La métrica la mide el mismo filtro; arriesga deriva; peor a 35° |
| D. Filtro de Kalman | Óptimo con buen modelo de ruido | Más código y parámetros para un UNO y para explicar en clase |

## Decisión
B, y la calibración se repite hasta que el giroscopio tenga dispersión < 1,5 °/s y el acelerómetro varíe < 4°; si no lo logra en 10 intentos, falla `F-CAL`.

## Cómo se valida
Con la pieza v2 de dos pernos, medir el ángulo con una referencia independiente (transportador o cámara) y comparar con la IMU. **No verificado** todavía.

## Consecuencias
Hay que encender con el brazo quieto.

Relacionado: [índice de decisiones](README.md)
