// =====================================================================
// ARCHIVO : ESCLAVO3_HIDRAULICO/comunicacion.h
// PLACA   : ESCLAVO 3 - Hidráulico
//
// ¿QUÉ HACE?  Igual idea que en el Esclavo 1: recibir el PaqueteMando y
//             enviar un PaqueteEstado.
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino
#include "protocolo.h"                         // PaqueteMando, PaqueteEstado

bool comunicacionIniciar();                                  // Inicia Wi-Fi + ESP-NOW
bool hayMandoNuevo(PaqueteMando &copia);                      // true si llegó un paquete nuevo
uint32_t milisegundosDesdeUltimoMando();                      // Hace cuánto llegó el último paquete válido
void enviarEstado(uint8_t estado, uint8_t datoA, uint8_t datoB, uint8_t datoC); // Informa al maestro
