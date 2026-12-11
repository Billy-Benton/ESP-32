# Prácticas progresivas (1 a 9)

Estas 9 prácticas son el **camino para llegar al proyecto final** (`MAESTRO/`, `ESCLAVO1_TRANSPORTE/`, etc.) sin tener que entenderlo todo de golpe. Cada práctica:

- Es **independiente**: no depende de las demás ni de la carpeta `COMUN/`.
- Vive en **un solo archivo `.ino`** (sin dividir en `.h`/`.cpp`), para no mezclar "aprender el concepto" con "aprender a organizar código". Esa organización en varios archivos es justo lo que ya viste en el proyecto final.
- Tiene **comentario en cada línea**.
- Es más simple que su equivalente del proyecto final a propósito: se omiten casos raros para que el concepto principal se vea claro. Cada carpeta dice, al final de su `.ino`, qué se simplificó y por qué.

## Orden y qué enseña cada una

| # | Carpeta | Concepto nuevo | Necesita |
|---|---|---|---|
| 1 | `practica_01_hola_esp32` | `setup/loop`, pines, LED, Monitor Serie | 1 placa |
| 2 | `practica_02_entradas` | `analogRead`, `digitalRead`, pull-up, zona muerta | 1 placa |
| 3 | `practica_03_espnow_basico` | ESP-NOW mínimo: enviar/recibir un número | 2 placas |
| 4 | `practica_04_protocolo` | Enviar una `struct` completa (varios datos en un paquete) | 2 placas |
| 5 | `practica_05_motores_pwm` | PWM (`ledcAttach`/`ledcWrite`), puente H, rampa de arranque | 2 placas |
| 6 | `practica_06_hidraulico_seguridad` | Sensores inductivos, emergencia NC, máquina de estados, *fail-safe* | 2 placas |
| 7 | `practica_07_servos_directo` | Mover 4 servos con 2 joysticks, interpolación suave | 2 placas |
| 8 | `practica_08_aprendizaje_AB` | Grabar posiciones y repetirlas (aprendizaje A-B + relé) | 2 placas |
| 9 | `practica_09_guiador_cable` | Grabar y recorrer **6 puntos en el mismo orden** (A-F) | 2 placas |

Las prácticas 3 a 9 usan **2 placas**: una hace de "MANDO" (o "EMISOR") y otra de "ESCLAVO" (o "RECEPTOR"). Carga cada `.ino` en una placa distinta y abre un Monitor Serie para cada una (o usa 2 computadores/2 puertos).

## Cómo usarlas

1. Hazlas **en orden**: la 5 ya asume que entendiste ESP-NOW (practica 3-4) y PWM se reutiliza en la 6.
2. En las prácticas con 2 placas, cada una usa **broadcast** (igual que el proyecto final): no necesitas configurar direcciones MAC.
3. Todas corren con **core ESP32 3.x** y placa **ESP32 Dev Module**.
4. Al terminar la práctica 9, ya programaste (en versión simple) cada pieza del proyecto final. Pasar de aquí al proyecto final es sobre todo **reorganizar** ese mismo conocimiento en varios archivos y sumar los casos de seguridad que aquí se dejaron fuera (ver la nota de "qué se simplificó" en cada práctica).

## Mapa de pines usado en las prácticas

Para no obligarte a recablear entre práctica y práctica, se reutilizan los mismos pines del proyecto final (ver `00_DOCUMENTACION/01_mapa_de_pines.md`), pero cada práctica **solo usa el subconjunto que necesita**. Si usas una protoboard distinta, cambia las constantes `PIN_...` al inicio de cada `.ino`.
