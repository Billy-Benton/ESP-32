// =====================================================================
// ARCHIVO : ESCLAVO3_HIDRAULICO/pistones.h
// PLACA   : ESCLAVO 3 - Hidráulico
//
// ¿QUÉ HACE?  Declara la máquina de estados del pistón: control absoluto con
//             bloqueo por fin de carrera, emergencia y la secuencia Stop/Reset.
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino

void pistonesIniciar();                                                   // Prepara pines y estado inicial

// Procesa un ciclo de la máquina de estados.
//   modo          : ModoHidraulico actual (0 sin modo, 1 control absoluto)
//   btnL1, btnR1  : true mientras se mantienen presionados (sube / baja)
//   evStop        : CONTADOR de pulsos del Pulsador 4 (stop/reset)
//   enlaceOk      : false si se perdió la señal del mando (apaga todo)
void pistonesActualizar(uint8_t modo, bool btnL1, bool btnR1, uint8_t evStop, bool enlaceOk);

uint8_t pistonesEstadoActual();                                          // Para informar al maestro (EstadoHidraulico)
