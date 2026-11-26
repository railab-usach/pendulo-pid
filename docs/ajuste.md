# Ajuste y resultados (26 nov 2026)

Todos los ensayos se hicieron con el brazo real, comandado desde un PC por USB (D0 desconectado) con los scripts de `herramientas/`. Los registros están en `datos/ensayos-2026-11-26/`.

## Método
1. **Ensayo de relé** (`autotune.py`): Kp muy alto hace que el motor conmute y el brazo oscile; de la amplitud y el período salen la ganancia y el período últimos (Tu ≈ 1,0 s) y las ganancias de partida (Tyreus-Luyben).
2. **Búsqueda local**: escalones desde colgando; costo = error integrado + castigo a oscilación, sobrepaso y error final. Cada candidato se repite 2 veces porque el ruido entre ensayos es del tamaño de las mejoras.
3. **Compensación de gravedad** (`measure_ff.py`): acelerador de equilibrio medido en 10°, 20° y 30° → `u ≈ 22 %·sin θ`. Se usa `18·sin(SP)`.
4. **Barrido de estructura** (`sweep.py`): filtro, compensación y rampa con ganancias fijas.
5. **Prueba de uso real** (`seq_test.py`): SP 15→30→20→35→10→24 sin apagar el motor.

## Resultados
| Etapa | Mejor resultado |
|---|---|
| Solo PID, tope 10 % | Kp 0.026, Ki 0.4, Kd 0.018; sobrepaso ~5°; no llega a 35° |
| + compensación 20·sin(SP), tope 15 % | Kp 0.029, Ki 0.1, Kd 0.049; sobrepaso ~3°; llega a 35° |
| + filtro τ 0,4 s, compensación 18 | Sobrepaso ≤1° en 15°, 24° y 35°; error final ≤0,5° |
| Uso real (cambios en marcha) | Asienta en 5–8 s; error final <1,1°; deriva ~−0,6° en 20 s |

## Lecciones
- Sin compensación, **Ki hace todo el trabajo** de sostener el brazo contra la gravedad; con compensación, Ki baja de 0,4 a 0,1 y el sobrepaso cae.
- La compensación debe calcularse con el **SP**, no con el ángulo medido: con el ángulo realimenta positivo y el brazo oscila ±20°.
- Mover los cables del brazo cambia la planta: un ensayo con los cables cambiados no vale.
- Si el control calibra con el brazo moviéndose, el cero queda corrido (un ensayo arrancó en −66°). Por eso la calibración ahora exige brazo quieto.
- El temblor de 0,5–1° que queda es vibración y la IMU sujeta con un solo perno. La métrica de temblor la mide el mismo filtro, así que **no se verificó con una medición independiente**.

## Pendiente
- Pieza v2 de la IMU con dos pernos y repetir la prueba de uso real.
- Ensayo de corriente con hélice para decidir si conviene subir el tope sobre 15 %.
