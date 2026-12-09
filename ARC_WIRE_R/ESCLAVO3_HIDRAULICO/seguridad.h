// =====================================================================
// ARCHIVO : ESCLAVO3_HIDRAULICO/seguridad.h
// PLACA   : ESCLAVO 3 - Hidráulico
//
// ¿QUÉ HACE?  Declara la lectura (con antirrebote) de los 2 sensores
//             inductivos y del botón de emergencia externo.
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino

void seguridadIniciar();                                  // Configura los 3 pines de entrada
void seguridadActualizar();                                // Lee y filtra (llamar 1 vez por vuelta del loop)
bool sensorSuperiorActivo();                               // true = el pistón llegó totalmente arriba
bool sensorInferiorActivo();                               // true = el pistón llegó totalmente abajo
bool emergenciaActiva();                                   // true = se presionó el boton de EMERGENCIA
