---
title: "ADR-0001: dos Arduino UNO, uno para el control y otro para la pantalla"
date: 2026-11-26
estado: propuesta
tags: [adr, arquitectura]
---
# ADR-0001: dos Arduino UNO, uno para el control y otro para la pantalla

- **Estado:** propuesta
- **Propone:** Camilo Soto
- **Validado por:** —
- **Evidencia:** versión de agosto con una ESP32 (v2.3) que entraba en falla por temporización; versión v3 con 2 UNO probada en el banco el 26 nov 2026 (`datos/ensayos-2026-11-26/`).

## Contexto
El lazo de control tiene que correr a frecuencia fija. La interfaz (pantallas I2C, botones, menú) es lenta y no puede atrasar el lazo. La LCD con módulo PCF8574 trabaja a 5 V, y sus resistencias de pull-up suben las líneas I2C a 5 V.

## Opciones
| Opción | A favor | En contra |
|---|---|---|
| A. Una ESP32 con dos núcleos (control y UI en tareas separadas) | Una sola placa, rápida | Ya falló: retrasos del lazo y FAULT de temporización difíciles de depurar; 3,3 V obliga a conversores para la LCD |
| B. Dos ESP32 por UART | Rápidas; separa control e interfaz | Igual necesitan conversores de nivel para la LCD de 5 V |
| C. ESP32 de control + UNO de pantalla | Control rápido; LCD directo en el UNO | Divisor de voltaje en el enlace; dos plataformas |
| D. Dos UNO | Todo a 5 V sin conversores; un solo `loop()` con tiempo fijo, fácil de explicar a estudiantes; el MPU-6050 se lee en ~0,5 ms | Menos memoria y velocidad; el serial por hardware se comparte con el USB |

## Decisión
D: dos Arduino UNO, enlace serial a 38400 baudios.

## Cómo se valida
El lazo de 200 Hz no pierde ciclos con la interfaz andando, y el péndulo sostiene SP de 10–35° (comprobado el 26 nov 2026).

## Consecuencias
- Para cargar el control hay que soltar el cable de D0.
- La pantalla usa SoftwareSerial (D2/D3) para dejar libre su USB.

Relacionado: [índice de decisiones](README.md)
