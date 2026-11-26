---
title: "ADR-0005: rangos y resolución seguros del menú"
date: 2026-11-26
estado: propuesta
tags: [adr, seguridad, menu]
---
# ADR-0005: rangos y resolución seguros del menú

- **Estado:** propuesta
- **Propone:** Camilo Soto
- **Validado por:** —
- **Evidencia:** prueba de uso real (`seq_test.py`, 6 cambios de SP de 10° a 35°, motor real, tope 15 %) en las esquinas de los rangos, 26 nov (`datos/ensayos-2026-11-26/rangos_esquinas.txt`). Ninguna falla ni aborto; sobrepaso máximo 6,1°.

## Contexto
En ferias cualquiera mueve los botones. El menú anterior subía Kp de a 0,1 (el valor bueno es 0,029) hasta 20, y mandaba las ganancias con 2 decimales: 0,029 llegaba al control como 0,03. Un par de toques bastaba para sacar el péndulo de lo probado.

## Decisión
| Parámetro | Mín. | Máx. | Paso | Por qué |
|---|---|---|---|---|
| SP | 0° | 35° | 1° | El tope de 15 % sostiene ~40°; 35° deja margen y evita `F-EMP` |
| Kp | 0 | 0.060 | 0.002 | Hasta el doble del valor ajustado; 30 pasos |
| Ki | 0 | 0.30 | 0.01 | Hasta el triple; con Ki 0 se ve el error que queda |
| Kd | 0.020 | 0.100 | 0.005 | Nunca sin freno; hasta el doble |

- El **UNO de control impone los mismos límites** a toda orden (`$C` desde la pantalla o el PC) y a lo que lee de la EEPROM: la pantalla no es la única barrera.
- Ganancias con 3 decimales en el enlace y en la LCD.
- El tope del ESC (15 %) sigue siendo la protección de fondo: limita cuánto puede subir el brazo, sean cuales sean las ganancias.

## Resultado en las esquinas
| Kp / Ki / Kd | Peor sobrepaso | Peor error final | Lo que se ve |
|---|---|---|---|
| 0.060 / 0.30 / 0.020 (más agresivo) | 3,8° | 0,6° | Rápido, algo más de sobrepaso |
| 0.060 / 0 / 0.100 (sin integral) | 4,8° | 5,2° | No llega al SP: buen experimento de Ki |
| 0 / 0.30 / 0.020 (solo integral) | 6,1° | 0,3° | Lento y se pasa; temblor 3° al bajar |
| 0.029 / 0.1 / 0.049 (referencia) | 2,3° | 1,4° | Referencia |

## Consecuencias
- `autotune.py` y `sweep.py` quedan limitados a estos rangos; para explorar fuera hay que cambiar las constantes `*_MIN/*_MAX` en ambos firmware y justificarlo en un ADR.
- No se probó la combinación Kp 0 + Ki 0 (solo compensación): el brazo queda donde lo deja `18·sin(SP)`, sin riesgo esperado (**no verificado**).

Relacionado: [índice de decisiones](README.md) · [uso en clase](../uso-en-clase.md)
