# Pendientes, interpretaciones y mejoras futuras

## A. Interpretaciones que hice del PDF (confírmalas)

| # | Texto del PDF | Mi interpretación |
|---|---|---|
| 1 | "Pulsador 1 ... 3 pulso guiador de cable (trabaja con pulsador 3)" | El guiador se selecciona con el **3.er pulso del Pulsador 1** y se maneja con los **SWITCH 1 y 2 de los joysticks**. El "pulsador 3" parece un error de copia, porque el Pulsador 3 es del hidráulico. |
| 2 | Hidráulico: L1/R1 del panel superior y del lateral | Son **los mismos botones físicos**. El Pulsador 3 elige cómo se comportan (total o absoluto). |
| 3 | "30 %" del solenoide | Se aplica en **ambos modos** (constante `PORCENTAJE_SOLENOIDE`). Si el modo total debe ir más rápido, se separa fácilmente. |
| 4 | "Para girar a la izquierda presiona R y suelta L" | Dirección tipo oruga: **L2 = motor izquierdo, R2 = motor derecho**. |
| 5 | Pulsador 2: "1 pulso STOP, 2 pulso RESET" | Pulso impar = STOP, pulso par = RESET (vuelve a posición inicial y borra lo grabado). |
| 6 | Pulsador 4: "regresa a posición inicial, espera 3 s para bajar lentamente, espera 3 s para apagar" | Detiene todo → espera 3 s → baja lento hasta el sensor inferior → espera 3 s → apaga. |
| 7 | Pulsador 1: 1.er pulso = "control directo" | Al encender no hay modo activo (0). Cada pulso avanza al siguiente modo y tras el 4 vuelve al 1. |
| 8 | Potenciómetro 1 "modula tensión de motores" | En motores = ciclo PWM. En servos = factor de velocidad de movimiento. |

## B. Limitaciones conocidas

1. **"Recta" entre A y B:** el brazo interpola entre ángulos de las articulaciones. Eso **no genera una línea recta real** en el espacio. Para una recta exacta hay que añadir *cinemática inversa* (requiere longitudes de los eslabones). Para distancias cortas la diferencia es pequeña.
2. **Servos:** los límites mecánicos reales deben medirse y escribirse en `SERVO_ANGULO_MIN/MAX`. Los valores por defecto (10°-170°) son conservadores.
3. **Sin lazo cerrado:** los servos no informan su posición real; se asume que llegan.
4. **Broadcast:** cualquier dispositivo ESP-NOW cercano podría enviar paquetes (se filtran por firma y versión, pero no hay cifrado).

## C. Pendientes (como acordamos)

- [ ] **HMI:** sin pantalla por ahora. El Monitor Serie del maestro muestra el panel. Opciones para el celular:
  - **Bluetooth LE** (recomendado: app genérica como nRF Connect o una propia).
  - **Servidor web** (el maestro crea un punto de acceso Wi-Fi). *Cuidado:* usar Wi-Fi AP junto a ESP-NOW exige que todas las placas estén en el mismo canal.
  - El punto de enganche ya existe: `hmiEnviarAlCelular()` en `MAESTRO/hmi.cpp`.
- [ ] **Antena ANT-R1 / WROVER-IE:** al migrar, solo cambia el módulo; los pines del maestro ya evitan GPIO 16/17.
- [ ] **Parada de emergencia:** instalar el botón con contacto NC y **corte físico** de la energía de solenoides.
- [ ] **Cinemática inversa** para la recta real.
- [ ] **Unicast con MAC:** para mayor robustez.
- [ ] **Piloto 5 (contactos del acople):** ya se lee y se reporta; falta decidir qué debe bloquear si no hay acople.
- [ ] **Reversa de motores:** el PDF solo describe avance.

## D. Lista de verificación antes de energizar con carga real

1. Probar primero **sin servos, sin motores y sin hidráulica** conectados, solo con LEDs y el Monitor Serie.
2. Probar los servos sin el brazo montado.
3. Verificar con la mano los sensores inductivos y el sentido de cada solenoide.
4. Probar la parada de emergencia y el apagado del mando (pérdida de enlace) **antes** de usar presión hidráulica.
