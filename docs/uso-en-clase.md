# Uso en clase

## Encender
1. Brazo colgando y **quieto**.
2. Conecta los dos UNO (USB) y luego enciende la fuente de 12 V. El ESC pita al armarse; el motor no gira.
3. La LCD muestra `Ang 0.0 STOP`. Si muestra `F-CAL`, el brazo se movió al calibrar: aprieta RESET del UNO de control con el brazo quieto.

## Menú
| Botón | Hace |
|---|---|
| MODE | Cambia de ítem: SP, Kp, Ki, Kd, «Restablecer» |
| + / − | Ajusta el valor; mantener presionado repite |
| + en «Restablecer» | Vuelve a los valores óptimos (SP 24°, Kp 0.029, Ki 0.1, Kd 0.049) |
| PLAY | Arranca o detiene el motor |

La OLED grafica el **error = SP − ángulo** (escala ±30°). La LCD muestra el ángulo, el estado y `u`, el acelerador en %.

## Experimentos sugeridos
Parte siempre de los mejores valores (SP 24°, Kp 0.029, Ki 0.1, Kd 0.049) y cambia **uno a la vez**:
1. **Ki = 0**: el brazo se queda corto del SP; la parte proporcional sola no basta para sostenerlo.
2. **Ki = 0.30** (el máximo): llega más rápido pero se pasa más.
3. **Kd = 0.020** (el mínimo): más oscilación al cambiar el SP.
4. **Kp = 0.060** (el doble): reacciona más fuerte; mira el gráfico del error.
5. **Cambia el SP en marcha** (15° → 30° → 20°) y mide cuánto tarda en asentarse.

Al terminar, «Restablecer» + **+** devuelve los valores óptimos, aunque el motor esté andando.

## Rangos que permite el menú
Pensados para ferias: cualquiera puede mover los valores sin que el péndulo se descontrole. El UNO de control los impone aunque la orden venga del PC ([ADR-0005](decisiones/0005-rangos-seguros-del-menu.md)).

| Parámetro | Mínimo | Máximo | Paso de + / − | Valor de referencia |
|---|---|---|---|---|
| SP | 0° | 35° | 1° | 24° |
| Kp | 0 | 0.060 | 0.002 | 0.029 |
| Ki | 0 | 0.30 | 0.01 | 0.10 |
| Kd | 0.020 | 0.100 | 0.005 | 0.049 |

## Límites
- SP hasta 35°: con el tope de 15 % el motor sostiene ~40°; se deja margen.
- Kd nunca baja de 0.020: siempre queda algo de freno contra la oscilación.
- La hélice solo empuja hacia un lado: no se puede sostener un SP negativo.
