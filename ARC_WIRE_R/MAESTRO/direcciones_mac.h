// =====================================================================
// ARCHIVO : direcciones_mac.h
// UBICACIÓN: COMUN/  (copia maestra; se copia idéntico a las 4 placas)
//
// ¿QUÉ HACE ESTE ARCHIVO?
//   Define A QUIÉN se envían los mensajes ESP-NOW y en qué canal Wi-Fi.
//
// ¿QUÉ ES UNA DIRECCIÓN MAC?
//   Es el "número de serie de red" de cada ESP32: 6 bytes únicos, por ejemplo
//   24:6F:28:AA:BB:CC. ESP-NOW usa la MAC para saber a quién enviar.
//
// ¿POR QUÉ USAMOS BROADCAST?
//   La dirección FF:FF:FF:FF:FF:FF significa "para todos los que escuchen".
//   Así NO necesitas averiguar la MAC de cada placa y el proyecto funciona
//   apenas cargas los 4 programas. (Ver mejoras futuras en 04_pendientes_y_decisiones.md)
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Para el tipo uint8_t

// Canal Wi-Fi que usarán las 4 placas. DEBE ser el mismo en todas (valores válidos: 1 a 13).
#define CANAL_ESPNOW 1

// Dirección de broadcast: 6 bytes con todos los bits en 1 = "enviar a todos".
static const uint8_t DIRECCION_BROADCAST[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
