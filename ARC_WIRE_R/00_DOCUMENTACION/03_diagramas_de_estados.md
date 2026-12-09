# Diagramas de estados

Una **máquina de estado** es un programa que siempre está en *un* estado y solo cambia cuando ocurre un evento. Se programa con un `enum` y `millis()`; **nunca con `delay()`**, porque `delay()` congela todo y la parada de emergencia dejaría de responder.

Notación: `[ESTADO]` y `--evento-->`.

## 1. Maestro: modos de los pulsadores

```
Pulsador 1 (modo del brazo)
  [0 sin modo] -P1-> [1 directo] -P1-> [2 aprendizaje A-B] -P1-> [3 guiador A-F] -P1-> [4 libre] -P1-> [1 directo]

Pulsador 3 (modo hidráulico)
  [0 sin modo] -P3-> [1 desplazamiento total] -P3-> [2 control absoluto] -P3-> [1 ...]

Pulsador 2 (brazo)       P2 impar = STOP      P2 par = RESET
Pulsador 4 (hidráulico)  cada pulso = secuencia Stop/Reset hidráulica
```
Al encender, ambos modos arrancan en **0 (sin modo)**: nada se mueve hasta elegir uno.

## 2. Esclavo 2 · Aprendizaje A-B y soldadura (modo 2)

```
[APR_ESPERANDO_A] --SWITCH1--> guarda A --> [APR_ESPERANDO_B]
[APR_ESPERANDO_B] --SWITCH1--> guarda B --> [APR_LISTO]
[APR_LISTO]       --SWITCH2--> [APR_SOLDANDO]

Dentro de APR_SOLDANDO (subpasos):
  IR_A -> (llegó) -> IR_PUNTO(i) -> (llegó) -> RELE_ON (t_on) -> RELE_OFF (t_off)
        -> i+1 ... hasta i = N -> FIN

[FIN] --> relé OFF, se borran A y B --> [APR_ESPERANDO_A]
```
- Entre A y B se generan `SOLDADURA_NUM_PUNTOS` puntos intermedios.
- "Punzante" = prende, espera, prende, espera.

## 3. Esclavo 2 · Guiador de cable A-F (modo 3)

```
[GUI_GRABANDO] --SWITCH1 (x6: A,B,C,D,E,F)--> [GUI_ESPERANDO_PASO]
[GUI_ESPERANDO_PASO] --SWITCH2--> va al punto siguiente --> [GUI_MOVIENDO]
[GUI_MOVIENDO] --llegó--> [GUI_ESPERANDO_PASO]
                          (si ya llegó a F) --> reinicia y borra --> [GUI_GRABANDO]
```
Secuencia de SWITCH2: 1.º → A, 2.º → B, 3.º → C, 4.º → D, 5.º → E, 6.º → F.

## 4. Esclavo 2 · STOP / RESET del brazo

```
cualquier estado --STOP--> [ROB_PARADO]  (congela posición, relé OFF)
[ROB_PARADO] --RESET--> [ROB_REINICIANDO] (relé OFF, borra datos, va a posición inicial)
[ROB_REINICIANDO] --llegó--> estado inicial del modo vigente
```

## 5. Esclavo 3 · Pistón hidráulico

```
Modo 1 (total):
  [REPOSO] --L1--> [SUBIENDO] --sensor superior--> [REPOSO]
  [REPOSO] --R1--> [BAJANDO]  --sensor inferior--> [REPOSO]
  [SUBIENDO/BAJANDO] --botón contrario--> [REPOSO]   (seguridad)

Modo 2 (absoluto):
  L1 mantenido y sensor superior libre --> sube
  R1 mantenido y sensor inferior libre --> baja
  soltar o L1+R1 a la vez              --> detenido
```
En ambos modos, si un recorrido automático supera `TIEMPO_MAX_RECORRIDO_MS` → `[HID_FALLA_TIEMPO]` (puede haber fallado un sensor).

## 6. Esclavo 3 · Seguridad y Stop/Reset (Pulsador 4)

```
[APAGADO] --cambio del modo hidráulico en el mando--> [REPOSO]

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
