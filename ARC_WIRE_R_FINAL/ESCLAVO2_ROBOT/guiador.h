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
//   ejes[4]                  : joysticks por servo (-100..100) en el orden base, hombro, codo, muñeca.
//                              Se usan SOLO mientras se graban los puntos (control incremental).
void guiadorActualizar(bool clicSwitch1, bool clicSwitch2, uint8_t velocidadPct, const int8_t ejes[4]);

uint8_t guiadorEstadoActual();                                     // Para informar al maestro (EstadoRobot)
uint8_t guiadorPuntosGuardados();                                  // Cuántos de los 6 puntos ya se guardaron
