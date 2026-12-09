# Protocolo ESP-NOW

## 1. Idea general

- El maestro envía **un solo paquete de mando** (`PaqueteMando`, 20 bytes) a **todos** los esclavos por *broadcast*, **50 veces por segundo**.
- Cada esclavo toma solo los campos que le interesan.
- Cada esclavo responde con un **paquete de estado** (`PaqueteEstado`, 9 bytes) que el maestro muestra en el HMI.
- ESP-NOW permite hasta 250 bytes por mensaje; usamos muy poco.

### ¿Por qué broadcast?
Es lo más fácil para empezar: no hay que leer ni escribir direcciones MAC. Todo el proyecto funciona al cargar los 4 programas. Inconveniente: cualquier otro dispositivo ESP-NOW cercano podría enviar paquetes. Por eso cada paquete lleva una **firma** (`0xA5`) y una **versión**, y los esclavos descartan lo que no coincida. Pasar a *unicast* (MAC por placa) queda como mejora (ver `04_pendientes_y_decisiones.md`).

## 2. Paquete de mando (maestro → esclavos)

| Byte | Campo | Rango | Lo usa |
|---|---|---|---|
| 0 | `firma` | 0xA5 | todos (validación) |
| 1 | `version` | 1 | todos (validación) |
| 2 | `tipo` | `MSG_MANDO` | todos |
| 3 | `secuencia` | 0-255 | todos (detecta paquetes perdidos) |
| 4 | `btnL2` | 0/1 | Esclavo 1 |
| 5 | `btnR2` | 0/1 | Esclavo 1 |
| 6 | `velocidad` | 0-100 | Esclavos 1 y 2 (potenciómetro) |
| 7 | `modoRobot` | 0-4 | Esclavo 2 |
| 8-11 | `joy1X, joy1Y, joy2X, joy2Y` | -100..100 | Esclavo 2 |
| 12 | `evSwitch1` | contador | Esclavo 2 |
| 13 | `evSwitch2` | contador | Esclavo 2 |
| 14 | `evStopRobot` | contador | Esclavo 2 |
| 15 | `evResetRobot` | contador | Esclavo 2 |
| 16 | `modoHidraulico` | 0-2 | Esclavo 3 |
| 17 | `btnL1` | 0/1 | Esclavo 3 |
| 18 | `btnR1` | 0/1 | Esclavo 3 |
| 19 | `evStopHidraulico` | contador | Esclavo 3 |

## 3. Truco clave: contadores de eventos

Un clic es un **evento** (dura milisegundos). Si el paquete justo en ese instante se pierde, la orden se perdería. Solución:

- El maestro **suma 1** al contador `evSwitch1` en cada clic y lo sigue enviando.
- El esclavo recuerda el último valor visto. Si el valor **cambió**, hubo un clic.

Así, aunque se pierdan 10 paquetes seguidos, el evento llega con el siguiente. Además, al recibir el **primer paquete**, el esclavo solo memoriza los contadores (sin ejecutar nada) para no repetir clics antiguos si se reinicia.

## 4. Paquete de estado (esclavo → maestro)

| Campo | Significado |
|---|---|
| `firma`, `version`, `tipo` (`MSG_ESTADO`) | Validación |
| `secuencia` | Contador de envíos de ese esclavo |
| `origen` | 1 = transporte, 2 = robot, 3 = hidráulico |
| `estado` | Código del estado interno del módulo |
| `datoA`, `datoB`, `datoC` | Datos extra (cambian según el módulo) |

| Módulo | `estado` | `datoA` | `datoB` | `datoC` |
|---|---|---|---|---|
| Transporte | 0 detenido, 1 avanza, 2 gira izq., 3 gira der. | motor izq. (0/1) | motor der. (0/1) | velocidad % |
| Robot | ver `EstadoRobot` en `protocolo.h` | puntos guardados | acople (0/1) | relé (0/1) |
| Hidráulico | ver `EstadoHidraulico` en `protocolo.h` | sensor sup. | sensor inf. | emergencia |

## 5. Seguridad por pérdida de enlace (*failsafe*)

Si un esclavo no recibe un paquete válido en `TIEMPO_PERDIDA_ENLACE_MS` (500 ms por defecto), **detiene sus salidas** (motores a 0, relé apagado, solenoides apagados, servos congelados en su posición). Es la razón por la que el maestro envía continuamente aunque no se toque nada: el envío periódico funciona como "latido".

## 6. Canal y red

Todas las placas usan **modo Wi-Fi STA** (sin conectarse a ningún router) y el **canal 1**, definido en `COMUN/direcciones_mac.h`. Deben coincidir en las 4 placas.

## 7. Cambios de la API en el core 3.x que ya están aplicados

- Callback de recepción: `void f(const esp_now_recv_info_t *info, const uint8_t *datos, int largo)` (antes recibía la MAC directamente).
- PWM: `ledcAttach(pin, frecuencia, resolución)` y `ledcWrite(pin, valor)` (antes `ledcSetup` + canales).
- No se usa *callback de envío*: su firma cambió entre versiones 3.x; en su lugar se revisa el valor devuelto por `esp_now_send()`, que es estable.
