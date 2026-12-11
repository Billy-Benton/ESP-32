# Mapa de pines (ESP32 WROOM-32 DevKit)

## Reglas de oro del ESP32 que se aplicaron

1. **ADC2 no funciona con ESP-NOW activo.** Las entradas analógicas del mando usan solo pines **ADC1**: 32, 33, 34, 35, 36, 39.
2. **GPIO 34, 35, 36, 39 son solo entrada** y no tienen resistencia pull-up interna.
3. **Se evitó GPIO 0, 2 (solo LED), 5, 12, 15** para botones: son pines de arranque (*strapping*).
4. **Se evitó GPIO 6-11**: están conectados a la memoria flash.
5. **Se evitó GPIO 16 y 17** en el maestro: el WROVER-IE los usa para su PSRAM. Así, si luego cambias a WROVER-IE, no tendrás que recablear.
6. Todos los pulsadores van entre el pin y **GND** (lógica activa en BAJO, con `INPUT_PULLUP`).

## MAESTRO

| Elemento | GPIO | Tipo |
|---|---|---|
| Joystick 1 X (base) | 34 | Analógico (ADC1) |
| Joystick 1 Y (hombro) | 35 | Analógico (ADC1) |
| Joystick 2 X (muñeca) | 32 | Analógico (ADC1) |
| Joystick 2 Y (codo) | 33 | Analógico (ADC1) |
| Potenciómetro 1 | 36 (VP) | Analógico (ADC1) |
| SWITCH 1 (clic joystick 1) | 13 | Entrada pull-up |
| SWITCH 2 (clic joystick 2) | 14 | Entrada pull-up |
| Pulsador 1 (modo brazo) | 18 | Entrada pull-up |
| Pulsador 2 (stop/reset brazo) | 19 | Entrada pull-up |
| Pulsador 3 (modo hidráulico) | 21 | Entrada pull-up |
| Pulsador 4 (stop/reset hidráulico) | 22 | Entrada pull-up |
| L1 (pistón sube) | 23 | Entrada pull-up |
| R1 (pistón baja) | 25 | Entrada pull-up |
| L2 (motor izquierdo) | 26 | Entrada pull-up |
| R2 (motor derecho) | 27 | Entrada pull-up |
| LED de estado | 2 | Salida (LED de la placa) |

Hardware sin GPIO: interruptor deslizante con luminaria (corta la alimentación), carga USB-C de la batería interna, antena.

## ESCLAVO 1 · Transporte

| Elemento | GPIO | Tipo |
|---|---|---|
| Motor izquierdo: PWM (velocidad) | 25 | Salida PWM |
| Motor izquierdo: IN1 / IN2 | 26 / 27 | Salida digital |
| Motor derecho: PWM (velocidad) | 32 | Salida PWM |
| Motor derecho: IN1 / IN2 | 33 / 18 | Salida digital |
| LED de estado | 2 | Salida |

Se asume un puente H tipo L298N / BTS7960. Con IN1=1 e IN2=0 el motor avanza.

## ESCLAVO 2 · Brazo robótico

| Elemento | GPIO | Tipo |
|---|---|---|
| Servo 1 (base) | 13 | Salida PWM 50 Hz |
| Servo 2 (hombro) | 14 | Salida PWM 50 Hz |
| Servo 3 (codo) | 18 | Salida PWM 50 Hz |
| Servo 4 (muñeca) | 19 | Salida PWM 50 Hz |
| ~~Relé de soldadura~~ | ~~23~~ | **ELIMINADO en la versión final** (GPIO 23 queda libre; no hay que tocar el cableado) |
| Contactos del acople | 21 | Entrada pull-up (LOW = acoplado) |
| LED de estado | 2 | Salida |

**Alimenta los servos con una fuente de 5-6 V independiente** (no desde el ESP32) y une su GND con el GND del ESP32.

## ESCLAVO 3 · Hidráulico

| Elemento | GPIO | Tipo |
|---|---|---|
| Solenoide Y+ (sube) | 25 | Salida PWM (hacia MOSFET) |
| Solenoide Y- (baja) | 26 | Salida PWM (hacia MOSFET) |
| Sensor inductivo superior | 34 | Entrada (solo lectura) |
| Sensor inductivo inferior | 35 | Entrada (solo lectura) |
| Parada de emergencia (externa) | 27 | Entrada pull-up, contacto **NC** a GND |
| LED de estado | 2 | Salida |

**Advertencias eléctricas**
- Los sensores inductivos industriales trabajan a 12-24 V: **nunca** conectes su salida directo al ESP32. Usa un optoacoplador o divisor de tensión a 3.3 V.
- Cada solenoide necesita MOSFET + **diodo de rueda libre** en paralelo.
- La parada de emergencia debe **cortar físicamente la alimentación de los solenoides**; la lectura por software es solo una segunda capa.
- El contacto es normalmente cerrado (NC): si se corta el cable, el sistema lo interpreta como emergencia (falla segura).
