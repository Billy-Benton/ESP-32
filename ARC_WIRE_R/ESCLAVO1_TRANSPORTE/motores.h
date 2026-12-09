// =====================================================================
// ARCHIVO : ESCLAVO1_TRANSPORTE/motores.h
// PLACA   : ESCLAVO 1 - Transporte
//
// ¿QUÉ HACE?  Declara el control de los 2 motorreductores.
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino

void motoresIniciar();                                       // Configura pines y PWM
// Aplica la orden según L2/R2 y la velocidad (0..100 %). Si enlaceOk es false, detiene por seguridad.
void motoresActualizar(bool l2, bool r2, uint8_t velocidadPct, bool enlaceOk);
uint8_t motoresEstadoActual();                                // Devuelve un EstadoTransporte para informar al maestro
