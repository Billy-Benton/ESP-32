// =====================================================================
// ARCHIVO : ESCLAVO2_ROBOT/comunicacion.h
// PLACA   : ESCLAVO 2 - Brazo robótico
//
// ¿QUÉ HACE?  Misma idea que en los otros esclavos: recibir el
//             PaqueteMando y enviar un PaqueteEstado con origen ROBOT.
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino
#include "protocolo.h"                         // PaqueteMando, PaqueteEstado

bool comunicacionIniciar();                                  // Inicia Wi-Fi + ESP-NOW
bool hayMandoNuevo(PaqueteMando &copia);                      // true si llegó un paquete nuevo
uint32_t milisegundosDesdeUltimoMando();                      // Hace cuánto llegó el último paquete válido
void enviarEstado(uint8_t estado, uint8_t datoA, uint8_t datoB, uint8_t datoC); // Informa al maestro
