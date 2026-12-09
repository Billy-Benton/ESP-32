// =====================================================================
// ARCHIVO : MAESTRO/comunicacion.h
// PLACA   : MAESTRO
//
// ¿QUÉ HACE?  Declara las funciones ESP-NOW del mando:
//             enviar órdenes a los esclavos y recibir sus informes de estado.
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino
#include "protocolo.h"                         // Formato de los paquetes (PaqueteMando, PaqueteEstado)

// Enciende el Wi-Fi en modo STA, inicia ESP-NOW y registra el "broadcast".
// Devuelve true si todo salió bien.
bool comunicacionIniciar();

// Completa la cabecera del paquete (firma, versión, tipo, secuencia) y lo envía a todos.
// Devuelve true si ESP-NOW aceptó el envío.
bool enviarMando(PaqueteMando &paquete);

// Consulta el último estado recibido de un módulo (origen: ORIGEN_TRANSPORTE / ROBOT / HIDRAULICO).
//   copia  : aquí se guarda una copia del último PaqueteEstado
//   edadMs : cuántos milisegundos pasaron desde que llegó
// Devuelve false si todavía no ha llegado nada de ese módulo.
bool obtenerEstadoModulo(uint8_t origen, PaqueteEstado &copia, uint32_t &edadMs);
