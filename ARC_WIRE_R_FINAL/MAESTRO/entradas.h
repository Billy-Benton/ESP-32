// =====================================================================
// ARCHIVO : MAESTRO/entradas.h
// PLACA   : MAESTRO
//
// ¿QUÉ HACE?  Declara cómo se leen los controles físicos del mando:
//             joysticks, potenciómetro y pulsadores.
// "Declarar" = anunciar que las funciones existen. El código está en entradas.cpp.
// =====================================================================

#pragma once                          // Evita inclusiones duplicadas
#include <Arduino.h>                  // Tipos básicos de Arduino

// Una "foto" de todos los controles en un instante.
struct EntradasMando {
  int8_t  joy1X;                      // Joystick 1 horizontal: -100 (izq.) .. 0 (centro) .. +100 (der.)
  int8_t  joy1Y;                      // Joystick 1 vertical
  int8_t  joy2X;                      // Joystick 2 horizontal
  int8_t  joy2Y;                      // Joystick 2 vertical
  uint8_t velocidad;                  // Potenciómetro 1: 0..100 (%)

  bool l1, r1, l2, r2;                // true MIENTRAS el botón se mantiene presionado

  // Los "clic" son true SOLO durante UNA vuelta del loop, justo cuando se presiona.
  bool clicSwitch1;                   // Clic del joystick 1
  bool clicSwitch2;                   // Clic del joystick 2
  bool clicP1;                        // Pulsador 1
  bool clicP2;                        // Pulsador 2
  bool clicP3;                        // Pulsador 3
  bool clicP4;                        // Pulsador 4
};

void entradasIniciar();               // Configura pines y calibra el centro de los joysticks
void entradasLeer(EntradasMando &e);  // Lee todo y lo guarda en "e" (se pasa por referencia con &)
