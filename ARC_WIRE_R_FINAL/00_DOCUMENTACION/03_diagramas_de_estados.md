# Diagramas de estados

Una **máquina de estado** es un programa que siempre está en *un* estado y solo cambia cuando ocurre un evento. Se programa con un `enum` y `millis()`; **nunca con `delay()`**, porque `delay()` congela todo y la parada de emergencia dejaría de responder.

Notación: `[ESTADO]` y `--evento-->`.

## 1. Maestro: modos de los pulsadores

```
Pulsador 1 (modo del brazo)
  [0 sin modo] -P1-> [1 control total] -P1-> [2 guiador A-F] -P1-> [3 libre] -P1-> [1 control total]

Pulsador 3 (hidráulico)
  [0 sin modo] -P3-> [1 control absoluto] -P3-> [0 sin modo]

Pulsador 2 (brazo)       P2 impar = STOP      P2 par = RESET
Pulsador 4 (hidráulico)  cada pulso = secuencia Stop/Reset hidráulica
```
Al encender, ambos modos arrancan en **0 (sin modo)**: nada se mueve hasta elegir uno.

## 2. Esclavo 2 · Control total con joysticks (modo 1) — control incremental

```
cada vuelta:  objetivo[servo] += (joystick/100) * velocidadMax * dt        (limitado a min..max)
              el servo real se acerca al objetivo
joystick en el centro  ->  joystick = 0  ->  objetivo no cambia  ->  el servo SE QUEDA donde está
```
Antes el joystick fijaba el ángulo; al soltarlo (centro) el servo volvía a 90°. Ahora fija la **velocidad**.

## 3. Esclavo 2 · Guiador de cable A-F (modo 2)

```
[GUI_GRABANDO]  (joysticks mueven el brazo en modo incremental; SWITCH 1 guarda cada punto)
[GUI_GRABANDO] --SWITCH1 (x6: A,B,C,D,E,F)--> [GUI_ESPERANDO_PASO]
[GUI_ESPERANDO_PASO] --SWITCH2--> va al punto siguiente --> [GUI_MOVIENDO]
[GUI_MOVIENDO] --llegó--> [GUI_ESPERANDO_PASO]
                          (si ya llegó a F) --> reinicia y borra --> [GUI_GRABANDO]
```
Secuencia de SWITCH2: 1.º → A, 2.º → B, 3.º → C, 4.º → D, 5.º → E, 6.º → F.

## 4. Esclavo 2 · STOP / RESET del brazo

```
cualquier estado --STOP--> [ROB_PARADO]  (congela posición, relé OFF)
[ROB_PARADO] --RESET--> [ROB_REINICIANDO] (borra datos, va a posición inicial; ignora joysticks hasta llegar)
[ROB_REINICIANDO] --llegó--> estado inicial del modo vigente
```

## 5. Esclavo 3 · Pistón hidráulico

```
Control absoluto (único modo), con bloqueo por fin de carrera:
  L1 mantenido y subida libre   --> [SUBIENDO]
  R1 mantenido y bajada libre   --> [BAJANDO]
  soltar o L1+R1 a la vez       --> [REPOSO] (queda donde está)
  [SUBIENDO] --sensor superior--> [LIMITE_SUPERIOR]   subida BLOQUEADA, solo R1 la desbloquea
  [BAJANDO]  --sensor inferior--> [LIMITE_INFERIOR]   bajada BLOQUEADA, solo L1 la desbloquea
La bajada lenta del Stop/Reset, si supera `TIEMPO_MAX_RECORRIDO_MS` → `[HID_FALLA_TIEMPO]` (puede haber fallado un sensor).

## 6. Esclavo 3 · Seguridad y Stop/Reset (Pulsador 4)

```
[APAGADO] --Pulsador 3 (activar modo)--> [REPOSO]
          (tras emergencia, falla o Stop/Reset exige apagar y volver a activar el modo)

cualquier estado --EMERGENCIA externa--> [EMERGENCIA]   (solenoides OFF inmediato)
[EMERGENCIA] --botón liberado--> [APAGADO]              (no rearranca solo)

cualquier estado --Pulsador 4--> [PARANDO_ESPERA] (todo detenido, espera 3 s)
[PARANDO_ESPERA] --3 s--> [BAJADA_LENTA] (baja lento hasta sensor inferior)
[BAJADA_LENTA]   --sensor inferior--> [APAGANDO_ESPERA] (espera 3 s)
[APAGANDO_ESPERA] --3 s--> [APAGADO]
```
La emergencia tiene **prioridad absoluta** sobre todo lo demás.

## 7. Esclavo 1 · Transporte (sin memoria)

| L2 | R2 | Resultado |
|---|---|---|
| 0 | 0 | Detenido |
| 1 | 1 | Avanza recto |
| 1 | 0 | Solo motor izquierdo: la base **gira a la derecha** |
| 0 | 1 | Solo motor derecho: la base **gira a la izquierda** |

La velocidad la fija el potenciómetro 1, con arranque suave (rampa).
