// =====================================================================
// ARCHIVO : ESCLAVO1_TRANSPORTE/comunicacion.h
// PLACA   : ESCLAVO 1 - Transporte
//
// ¿QUÉ HACE?  Declara la recepción de órdenes del maestro y el envío
//             del informe de estado.
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino
#include "protocolo.h"                         // PaqueteMando, PaqueteEstado

bool comunicacionIniciar();                                  // Inicia Wi-Fi + ESP-NOW
bool hayMandoNuevo(PaqueteMando &copia);                      // true si llegó un paquete nuevo desde el último llamado
uint32_t milisegundosDesdeUltimoMando();                      // Hace cuánto llegó el último paquete válido
void enviarEstado(uint8_t estado, uint8_t datoA, uint8_t datoB, uint8_t datoC); // Informa al maestro
