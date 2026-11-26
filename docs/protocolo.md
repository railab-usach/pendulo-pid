# Protocolo entre las placas

Líneas de texto ASCII terminadas en `\n`, a 38400 baudios.

## Pantalla → control
| Mensaje | Significado |
|---|---|
| `$C,sp,kp,ki,kd,run` | Parámetros y marcha (run 0/1). Se envía cada 100 ms: sirve de latido |
| `$H` | Latido mientras la pantalla todavía no recibe datos del control |
| `$S` | Guardar los parámetros actuales como «mejores» en la EEPROM |
| `$L` | Cargar los «mejores» desde la EEPROM |
| `$X,ffb,tau,dlpf,rampa` | Ajustes de estructura (solo desde el PC, para ensayos) |

## Control → pantalla (20 Hz)
`$T,angulo,error,u,sp,kp,ki,kd,estado,causa`

- `estado`: 0 detenido, 1 en marcha, 2 falla.
- `causa`: 1 IMU no responde, 2 ángulo bajo −135°, 3 ángulo sobre 135°, 4 IMU no inició, 5 calibración con el brazo en movimiento (exige reiniciar el control), 6 golpe, 7 la hélice no empuja, 8 vibración anormal (ADR-0004).

## Reglas de seguridad
- Sin mensajes de la pantalla por 0,5 s → motor apagado.
- Al arrancar, la pantalla adopta los parámetros que le manda el control (los guardados en la EEPROM).
- PLAY con falla activa la limpia (salvo la 5) y deja el sistema detenido.
