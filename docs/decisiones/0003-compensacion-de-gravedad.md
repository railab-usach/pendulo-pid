---
title: "ADR-0003: compensación de gravedad 18·sin(SP) y tope del ESC en 15 %"
date: 2026-11-26
estado: propuesta
tags: [adr, control]
---
# ADR-0003: compensación de gravedad 18·sin(SP) y tope del ESC en 15 %

- **Estado:** propuesta
- **Propone:** Camilo Soto
- **Validado por:** —
- **Evidencia:** acelerador de equilibrio medido (`ff_log.txt`): 4,1 % a 10°, 6,7 % a 20°, 11,2 % a 30° → `u ≈ 22·sin θ`; comparaciones en `autotune_log6-7.txt` y `seq_sweep.txt`.

## Contexto
La hélice solo empuja hacia un lado y la gravedad es la fuerza de vuelta. Sin compensación, la parte integral sostiene el brazo sola (Ki 0,4) y se pasa ~5°. El motor está sobredimensionado: al 30 % el brazo sale disparado.

## Opciones
| Opción | A favor | En contra |
|---|---|---|
| A. Solo PID | Lo más simple de explicar | Ki alto, sobrepaso, lento |
| B. Compensación con el ángulo medido | — | Realimentación positiva: oscila ±20° (probado) |
| C. Compensación con el SP, 22 (lo medido) | Exacta en régimen | Más sobrepaso en la práctica |
| D. Compensación con el SP, 18 | Mejor puntaje en uso real; sobrepaso ≤1–2° | Ki debe cubrir el ~18 % restante |

## Decisión
D, con el tope del ESC en 15 % (1150 µs) y SP limitado a 0–40°.

## Cómo se valida
Prueba de uso real (`seq_test.py`): asentamiento < 8 s y error final < 1,1° en cada cambio de SP.

## Consecuencias
- Si cambian la hélice, el brazo o el voltaje, hay que volver a medir `u_eq` con `measure_ff.py`.
- Sobre 40° no alcanza; subir el tope exige el ensayo de corriente con hélice.

Relacionado: [índice de decisiones](README.md)
