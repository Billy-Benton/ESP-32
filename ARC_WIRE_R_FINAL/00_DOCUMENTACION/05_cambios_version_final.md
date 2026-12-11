# Cambios de la versión final (protocolo v2)

Resumen de los 6 cambios pedidos para el proyecto final, su justificación técnica y dónde está cada uno. Los pines y el cableado **no cambian** (solo queda libre el GPIO 23 del brazo).

| # | Cambio | Dónde está |
|---|---|---|
| 1 | Se anula el sistema de soldadura (relé, aprendizaje A-B, puntos intermedios) | Se borraron `aprendizaje.cpp/.h`; `PIN_RELE_SOLDADURA` y `SOLDADURA_*` fuera de `ESCLAVO2_ROBOT/config.h`; estados `ROB_APR_*` fuera de `COMUN/protocolo.h` |
| 2 | Se conserva el guiador de cable (A-F) | `ESCLAVO2_ROBOT/guiador.cpp` |
| 3 | Se conserva el control total del brazo con joysticks | `ESCLAVO2_ROBOT.ino` → `ejecutarModoDirecto()` |
| 4 | Motores sin cambios | `ESCLAVO1_TRANSPORTE/` (intacto) |
| 5 | Hidráulico: solo control absoluto + bloqueo por fin de carrera | `ESCLAVO3_HIDRAULICO/pistones.cpp` → `controlAbsoluto()` |
| 6 | Los servos ya no vuelven al estado inicial al soltar el joystick | `ESCLAVO2_ROBOT/servos.cpp` → `servosJog()` |

## Cambio 6: la solución elegida, y por qué

**Causa del error.** El modo directo era un *control de posición absoluta*: `ángulo = map(joystick, -100..100, mín..máx)`. El centro del joystick (0) equivale al ángulo medio (90°), así que al soltarlo el servo viajaba a 90°.

**Alternativas evaluadas**

| Opción | Cómo funciona | Problema |
|---|---|---|
| Mantener posición absoluta + "congelar" al detectar el centro | Si el joystick está en 0, no actualizar el objetivo | Al volver a mover, el objetivo **salta** al ángulo que marca el joystick (movimiento brusco) |
| **Control incremental por velocidad (jog)** — elegida | La inclinación es la *velocidad* de cambio del ángulo; el objetivo se **integra**: `objetivo += (joy/100)·vMax·dt` | Ninguno relevante; requiere límites por software (ya existen) |
| Botones de paso (+1°/-1°) | Cada pulsación suma un paso fijo | Lento e impreciso con joysticks analógicos |

**Por qué el jog resuelve el problema.** Con el joystick en el centro la velocidad es cero, el objetivo no cambia y el servo se queda donde está. Al moverlo de nuevo, el objetivo continúa **desde la posición actual**, sin saltos. La inclinación da, además, control fino (poco inclinado = lento) y el potenciómetro 1 escala la velocidad máxima.

**Detalles de robustez**
- `dt` se limita (`JOG_DT_MAX_S`) para que un retraso del loop no cause un salto.
- Los límites mecánicos (`SERVO_ANGULO_MIN/MAX`) se aplican al objetivo: no se acumula "exceso" al empujar contra un tope.
- Al cambiar de modo, tras un STOP o al terminar un RESET se llama a `servosSincronizarObjetivo()`: el objetivo se iguala a la posición real, así que nunca hay saltos.
- Si se pierde la señal del mando, no llegan nuevos incrementos y el brazo queda congelado.

**Efecto en el guiador.** El modo de grabación ahora mueve el brazo con el mismo jog; al soltar el joystick el brazo se queda y `SWITCH 1` guarda **el ángulo objetivo exacto** (`servosObtenerObjetivos()`). Antes, en grabación, los joysticks ni siquiera movían el brazo.

## Cambio 5: lógica del bloqueo por fin de carrera

- Al tocar el sensor superior se **memoriza** `bloqueoSuperior` (estado `HID_LIMITE_SUPERIOR`): L1 queda ignorado. Solo **R1** (movimiento contrario) lo libera. Igual con el sensor inferior y L1.
- Doble seguridad: además del bloqueo memorizado se lee el sensor en vivo; si el sensor falla y se queda activo, ese sentido sigue bloqueado.
- L1 y R1 a la vez = orden contradictoria → el pistón se detiene.
- Consecuencias coherentes: el Pulsador 3 ahora **alterna** modo apagado / control absoluto; el Pulsador 4 (Stop/Reset) deja el modo en apagado; tras emergencia, falla de tiempo o Stop/Reset hay que volver a activar el modo con el Pulsador 3 (no rearranca solo).

## Decisiones de numeración (confírmalas)

- Pulsador 1: **1 control total · 2 guiador · 3 libre** (el hueco de soldadura se cerró; el modo "libre" se conserva reservado).
- Pulsador 3: un pulso activa el control absoluto; otro pulso lo desactiva.
- `VERSION_PROTOCOLO` = 2: las placas con código antiguo ignoran los paquetes nuevos, así que **hay que recargar las 4 placas**.

## Lo que no se tocó

`PRACTICAS/` queda tal como estaba (es material de estudio; las prácticas 06 y 08 muestran el modo total y la soldadura que ya no están en el proyecto final).
