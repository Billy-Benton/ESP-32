# ARC WIRE-R CTRL-01 · Guía de inicio

Sistema de mando a distancia **Maestro + 3 Esclavos** con **ESP-NOW** (ESP32 WROOM-32, Arduino IDE, core 3.x).

## 1. ¿Qué hace cada placa?

| Placa | Carpeta | Responsabilidad |
|---|---|---|
| **MAESTRO** (el mando) | `MAESTRO/` | Lee joysticks, potenciómetro y pulsadores. Envía órdenes. No mueve nada directamente. |
| **ESCLAVO 1** | `ESCLAVO1_TRANSPORTE/` | Base móvil: 2 motorreductores con PWM. |
| **ESCLAVO 2** | `ESCLAVO2_ROBOT/` | Brazo robótico: 4 servos + contactos del acople. |
| **ESCLAVO 3** | `ESCLAVO3_HIDRAULICO/` | Elevador hidráulico: 2 solenoides, 2 sensores inductivos, paro de emergencia externo. |

**Regla de oro:** el maestro solo envía *intenciones* ("el usuario mantiene presionado L1"). Cada esclavo decide cómo ejecutarlas y se protege solo.

> **VERSIÓN FINAL (protocolo v2):** ver `05_cambios_version_final.md` para la lista de los 6 cambios, su justificación y dónde está cada uno en el código. **Hay que recargar las 4 placas** (el protocolo cambió de versión y las placas viejas ignoran a las nuevas).

## 2. Qué necesitas instalar

1. **Arduino IDE 2.x**.
2. En *Gestor de tarjetas*: **"esp32" de Espressif Systems, versión 3.0.0 o superior** (core 3.x).
3. Placa: **ESP32 Dev Module**.
4. **No se necesita ninguna librería externa** (los servos se manejan con el PWM propio del ESP32).

> Si compilas con core 2.x verás un error claro que te avisa que necesitas 3.x.

## 3. Mapa de carpetas

```
ARC_WIRE_R/
├── 00_DOCUMENTACION/        ← estos documentos (léelos primero)
├── COMUN/                   ← archivos compartidos (copia maestra)
│   ├── protocolo.h          (el "idioma" común entre placas)
│   └── direcciones_mac.h    (a quién se envían los mensajes)
├── MAESTRO/                 ← abrir MAESTRO.ino
├── ESCLAVO1_TRANSPORTE/     ← abrir ESCLAVO1_TRANSPORTE.ino
├── ESCLAVO2_ROBOT/          ← abrir ESCLAVO2_ROBOT.ino  (servos, guiador)
├── ESCLAVO3_HIDRAULICO/     ← abrir ESCLAVO3_HIDRAULICO.ino
├── sincronizar_comun.sh     (Linux/Mac)
└── sincronizar_comun.bat    (Windows)
```

**Importante:** Arduino IDE solo ve los archivos dentro de la carpeta del sketch. Por eso `protocolo.h` y `direcciones_mac.h` están **copiados dentro de cada sketch**. Si modificas uno en `COMUN/`, ejecuta `sincronizar_comun` para actualizar las 4 copias.

## 4. Cómo cargar cada placa

1. Abre el `.ino` de la carpeta (la carpeta y el `.ino` se llaman igual; es requisito de Arduino).
2. Selecciona **ESP32 Dev Module** y el puerto COM.
3. Sube el programa. Abre el Monitor Serie a **115200 baudios**.
4. Repite con las 4 placas. No necesitas configurar direcciones MAC (usa *broadcast*, ver `02_protocolo_espnow.md`).

## 5. Decisiones ya tomadas (según tus respuestas)

| Tema | Decisión |
|---|---|
| Secuencia del guiador de cable | **A, B, C, D, E, F** (6 puntos), igual al guardar y al recorrer |
| Microcontrolador | **ESP32 WROOM-32** por ahora |
| Pulsadores de los motores | Renombrados **L2 y R2** (los del hidráulico siguen siendo **L1 y R1**) |
| Parada de emergencia | **Botón externo** (conectado al esclavo hidráulico; además debe cortar la energía por hardware) |
| Pantalla / HMI | **Pendiente**. Por ahora el HMI sale por el Monitor Serie. Queda listo el punto de enganche para un celular |
| Core | **3.x** |

## 5.1 Resumen de controles

| Control | Función |
|---|---|
| Joystick 1 (X / Y) | Servo 1 base / Servo 2 hombro (control incremental: soltar = quedarse quieto) |
| Joystick 2 (X / Y) | Servo 4 muñeca / Servo 3 codo |
| SWITCH 1 (clic joystick 1) | Guardar posición |
| SWITCH 2 (clic joystick 2) | Avanzar al siguiente punto del guiador |
| Potenciómetro 1 | Velocidad (motores y servos) |
| Pulsador 1 | Modo del brazo: 1 control total, 2 guiador A-F, 3 libre |
| Pulsador 2 | Brazo: 1 pulso STOP, 2º pulso RESET |
| Pulsador 3 | Activa / desactiva el control absoluto del hidráulico |
| Pulsador 4 | Stop/Reset del hidráulico (secuencia con esperas de 3 s) |
| L1 / R1 | Pistón sube / baja |
| L2 / R2 | Motor izquierdo / motor derecho (ambos = avanzar) |

## 6. Orden de estudio recomendado

**Antes de leer el proyecto final, haz la carpeta `PRACTICAS/`** (ver `PRACTICAS/00_LEEME_PRACTICAS.md`): son 9 ejercicios cortos e independientes, uno por concepto, que te llevan paso a paso hasta tener todo lo necesario para entender este proyecto completo. Si prefieres leer directamente el código final, este es el orden:

1. `COMUN/protocolo.h` (el idioma común).
2. `MAESTRO/entradas.cpp` (cómo se lee un botón y un joystick).
3. `MAESTRO/comunicacion.cpp` y `ESCLAVO1_TRANSPORTE/comunicacion.cpp` (ESP-NOW).
4. `ESCLAVO1_TRANSPORTE/motores.cpp` (PWM).
5. `ESCLAVO3_HIDRAULICO/` (sensores y seguridad).
6. `ESCLAVO2_ROBOT/servos.cpp` (incluye el control incremental), luego `guiador.cpp` (máquina de estados).
7. `MAESTRO/modos.cpp` y `MAESTRO/hmi.cpp`.

## 7. "Quiero cambiar X, ¿dónde lo hago?"

| Quiero cambiar... | Archivo | Constante |
|---|---|---|
| Un pin de cualquier placa | `config.h` de esa placa | `PIN_...` |
| Zona muerta de los joysticks | `MAESTRO/config.h` | `ZONA_MUERTA_PORC` |
| Frecuencia de envío del mando | `MAESTRO/config.h` | `INTERVALO_ENVIO_MS` |
| Velocidad de los servos | `ESCLAVO2_ROBOT/config.h` | `VEL_MIN_GRADOS_S`, `VEL_MAX_GRADOS_S` |
| Límites de cada servo | `ESCLAVO2_ROBOT/config.h` | `SERVO_ANGULO_MIN[]`, `SERVO_ANGULO_MAX[]` |
| Posición inicial del brazo | `ESCLAVO2_ROBOT/config.h` | `POSICION_INICIAL[]` |
| Sensibilidad del control incremental | `ESCLAVO2_ROBOT/config.h` | `VEL_MIN_GRADOS_S`, `VEL_MAX_GRADOS_S` (tope de velocidad del joystick a fondo) |
| El 30 % del solenoide | `ESCLAVO3_HIDRAULICO/config.h` | `PORCENTAJE_SOLENOIDE` |
| Bloqueo por fin de carrera | `ESCLAVO3_HIDRAULICO/pistones.cpp` | función `controlAbsoluto()` |
| Las esperas de 3 s | `ESCLAVO3_HIDRAULICO/config.h` | `ESPERA_STOP_MS` |
| Tiempo de seguridad si falla la señal | `config.h` de cada esclavo | `TIEMPO_PERDIDA_ENLACE_MS` |
