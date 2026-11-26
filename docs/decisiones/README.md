---
title: Decisiones del péndulo (ADR)
date: 2026-11-26
tags: [indice, adr]
---
# Decisiones del péndulo (ADR)

Cada decisión de arquitectura queda en un archivo numerado. La regla: **nada se mantiene porque ya estaba hecho**. Un ADR pasa de «propuesta» a «aceptada» en una reunión, anotando quiénes estuvieron y la fecha. Formato en la [plantilla](0000-plantilla.md).

| ADR | Qué se propone | Revisa lo hecho | Estado |
|---|---|---|---|
| [0001](0001-dos-arduino-uno.md) | Dos Arduino UNO: control y pantalla separados | Una ESP32 con dos núcleos (v2.3) | propuesta |
| [0002](0002-filtro-y-calibracion.md) | Complementario τ 0,4 s; calibrar solo con el brazo quieto | τ 0,12 s; calibración sin chequeo | propuesta |
| [0003](0003-compensacion-de-gravedad.md) | Compensación 18·sin(SP); tope del ESC 15 % | Solo PID; tope 30 % | propuesta |
| [0004](0004-deteccion-de-choque.md) | Detección de choque, falta de empuje y vibración con la IMU | Solo límite de ángulo ±135° | propuesta |
| [0005](0005-rangos-seguros-del-menu.md) | Rangos y pasos seguros del menú, impuestos también por el control | Kp/Ki/Kd hasta 20 con paso 0,1; 2 decimales | propuesta |
