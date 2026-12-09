// =====================================================================
// ARCHIVO : MAESTRO/hmi.h
// PLACA   : MAESTRO
//
// ¿QUÉ ES EL HMI?  "Human-Machine Interface": la forma en que el mando
// le muestra información al usuario (modo actual, pilotos, alarmas).
//
// ESTADO ACTUAL: PENDIENTE (aún no hay pantalla). Por ahora el panel
// se imprime en el Monitor Serie. Más adelante se puede conectar a un
// celular (Bluetooth LE o servidor web) sin tocar el resto del código:
// solo hay que completar hmiEnviarAlCelular() en hmi.cpp.
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino
#include "entradas.h"                          // EntradasMando
#include "protocolo.h"                         // PaqueteMando

void hmiIniciar();                                                // Prepara el LED de estado
void hmiActualizar(const EntradasMando &e, const PaqueteMando &p, bool envioOk); // Refresca LED y panel serie
