// =====================================================================
// ARCHIVO : ESCLAVO2_ROBOT/aprendizaje.h
// PLACA   : ESCLAVO 2 - Brazo robótico
//
// ¿QUÉ HACE?  Declara el MODO 2: Aprendizaje A-B + soldadura por puntos.
//   1. El usuario mueve el brazo a mano (joysticks) y presiona SWITCH 1
//      para guardar el punto A, luego lo mueve y guarda el punto B.
//   2. Presiona SWITCH 2: el brazo va de A a B, deteniéndose en varios
//      puntos intermedios para "soldar" (encender el relé un instante).
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino

void aprendizajeIniciar();                                       // Reinicia a "esperando A" y borra A/B

// Procesa un ciclo de este modo.
//   clicSwitch1, clicSwitch2 : true solo en el instante del clic
//   velocidadPct             : 0..100 (potenciómetro 1)
void aprendizajeActualizar(bool clicSwitch1, bool clicSwitch2, uint8_t velocidadPct);

uint8_t aprendizajeEstadoActual();                               // Para informar al maestro (EstadoRobot)
uint8_t aprendizajePuntosGuardados();                             // 0, 1 (solo A) o 2 (A y B guardados)
bool    aprendizajeReleActivo();                                  // true si el relé de soldadura está encendido
