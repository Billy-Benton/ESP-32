// =====================================================================
// ARCHIVO : ESCLAVO2_ROBOT/guiador.h
// PLACA   : ESCLAVO 2 - Brazo robótico
//
// ¿QUÉ HACE?  Declara el MODO 3: Guiador de cable.
//   Se graban 6 puntos EN ESTE ORDEN: A, B, C, D, E, F (el mismo orden
//   se usa para guardar y para recorrer, corregido según lo acordado).
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino

void guiadorIniciar();                                            // Reinicia a "grabando" y borra los puntos

// Procesa un ciclo de este modo.
//   clicSwitch1, clicSwitch2 : true solo en el instante del clic
//   velocidadPct             : 0..100 (potenciómetro 1)
void guiadorActualizar(bool clicSwitch1, bool clicSwitch2, uint8_t velocidadPct);

uint8_t guiadorEstadoActual();                                     // Para informar al maestro (EstadoRobot)
uint8_t guiadorPuntosGuardados();                                  // Cuántos de los 6 puntos ya se guardaron
