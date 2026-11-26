# Uso en clase

## Encender
1. Brazo colgando y **quieto**.
2. Conecta los dos UNO (USB) y luego enciende la fuente de 12 V. El ESC pita al armarse; el motor no gira.
3. La LCD muestra `Ang 0.0 STOP`. Si muestra `F-CAL`, el brazo se movió al calibrar: aprieta RESET del UNO de control con el brazo quieto.

## Menú
| Botón | Hace |
|---|---|
| MODE | Cambia de ítem: SP, Kp, Ki, Kd, «Cargar mejores», «Guardar mejores» |
| + / − | Ajusta el valor; mantener presionado repite |
| + en «Cargar/Guardar mejores» | Ejecuta la acción |
| PLAY | Arranca o detiene el motor |

La OLED grafica el **error = SP − ángulo** (escala ±30°). La LCD muestra el ángulo, el estado y `u`, el acelerador en %.

## Experimentos sugeridos
Parte siempre de los mejores valores (SP 24°, Kp 0.029, Ki 0.1, Kd 0.049) y cambia **uno a la vez**:
1. **Ki = 0**: el brazo se queda corto del SP; la parte proporcional sola no basta para sostenerlo.
2. **Ki = 0.4**: llega más rápido pero se pasa y oscila.
3. **Kd = 0**: más oscilación al cambiar el SP.
4. **Kp × 3**: reacciona más fuerte; mira el gráfico del error.
5. **Cambia el SP en marcha** (15° → 30° → 20°) y mide cuánto tarda en asentarse.

Al terminar, «Cargar mejores» devuelve los valores de referencia.

## Límites
- SP entre 0° y 40°: con el tope de 15 % el motor no sostiene más arriba.
- La hélice solo empuja hacia un lado: no se puede sostener un SP negativo.
