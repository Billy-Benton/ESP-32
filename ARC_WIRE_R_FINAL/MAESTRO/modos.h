// =====================================================================
// ARCHIVO : MAESTRO/modos.h
// PLACA   : MAESTRO
//
// ¿QUÉ HACE?  Declara la lógica que convierte lo que hace el usuario
//             (clics, botones) en el contenido del paquete de mando.
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino
#include "entradas.h"                          // EntradasMando
#include "protocolo.h"                         // PaqueteMando

void modosIniciar();                                              // Deja todo en el estado inicial (sin modo)
void modosActualizar(const EntradasMando &e, PaqueteMando &p);    // Procesa las entradas y rellena el paquete
