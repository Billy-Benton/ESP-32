// =====================================================================
// ARCHIVO : MAESTRO/config.h
// PLACA   : MAESTRO (el mando)
//
// ¿QUÉ HACE ESTE ARCHIVO?
//   Reúne TODOS los pines y TODOS los valores ajustables del mando.
//   Si quieres cambiar un pin o afinar el comportamiento, este es el
//   único lugar donde debes mirar.
//
// NOTA: "const" significa que el valor no cambia mientras el programa corre.
// =====================================================================

#pragma once                                  // Evita inclusiones duplicadas
#include <Arduino.h>                          // Tipos básicos de Arduino

// ---------------------------------------------------------------------
// COMUNICACIÓN SERIAL (cable USB al computador)
// ---------------------------------------------------------------------
const uint32_t BAUDIOS_SERIAL = 115200;       // Velocidad del Monitor Serie (debe coincidir allí)

// ---------------------------------------------------------------------
// PINES ANALÓGICOS  (solo ADC1: el ADC2 no funciona con ESP-NOW activo)
// ---------------------------------------------------------------------
const uint8_t PIN_JOY1_X = 34;                // Joystick 1 horizontal -> servo 1 (base)
const uint8_t PIN_JOY1_Y = 35;                // Joystick 1 vertical   -> servo 2 (hombro)
const uint8_t PIN_JOY2_X = 32;                // Joystick 2 horizontal -> servo 4 (muñeca)
const uint8_t PIN_JOY2_Y = 33;                // Joystick 2 vertical   -> servo 3 (codo)
const uint8_t PIN_POT1   = 36;                // Potenciómetro 1 (velocidad), pin "VP"

// ---------------------------------------------------------------------
// PINES DE PULSADORES (cada uno va entre el pin y GND; se lee con pull-up)
// ---------------------------------------------------------------------
const uint8_t PIN_SWITCH1 = 13;               // Clic del joystick 1: guardar posiciones
const uint8_t PIN_SWITCH2 = 14;               // Clic del joystick 2: iniciar / avanzar
const uint8_t PIN_P1      = 18;               // Pulsador 1: modo del brazo
const uint8_t PIN_P2      = 19;               // Pulsador 2: STOP / RESET del brazo
const uint8_t PIN_P3      = 21;               // Pulsador 3: modo del hidráulico
const uint8_t PIN_P4      = 22;               // Pulsador 4: STOP / RESET del hidráulico
const uint8_t PIN_L1      = 23;               // L1: pistón sube (Y+)
const uint8_t PIN_R1      = 25;               // R1: pistón baja (Y-)
const uint8_t PIN_L2      = 26;               // L2: motor izquierdo (antes llamado "L")
const uint8_t PIN_R2      = 27;               // R2: motor derecho   (antes llamado "R")

// ---------------------------------------------------------------------
// PIN DE SALIDA
// ---------------------------------------------------------------------
const uint8_t PIN_LED_ESTADO = 2;             // LED integrado de la placa: parpadea al funcionar

// ---------------------------------------------------------------------
// AJUSTES DE LOS JOYSTICKS
// ---------------------------------------------------------------------
const int  ZONA_MUERTA_PORC = 8;              // % de recorrido cerca del centro que se ignora (evita temblores)
const bool INVERTIR_JOY1_X  = false;          // Pon true si el eje se mueve al revés
const bool INVERTIR_JOY1_Y  = false;          // Pon true si el eje se mueve al revés
const bool INVERTIR_JOY2_X  = false;          // Pon true si el eje se mueve al revés
const bool INVERTIR_JOY2_Y  = false;          // Pon true si el eje se mueve al revés
const uint8_t MUESTRAS_CALIBRACION = 32;      // Lecturas que se promedian al encender para hallar el centro

// ---------------------------------------------------------------------
// TIEMPOS
// ---------------------------------------------------------------------
const uint32_t TIEMPO_ANTIREBOTE_MS = 30;     // Un pulsador debe estar estable este tiempo para aceptar el cambio
const uint32_t INTERVALO_ENVIO_MS   = 20;     // Cada cuánto se envía el paquete (20 ms = 50 veces por segundo)
const uint32_t INTERVALO_HMI_MS     = 500;    // Cada cuánto se refresca el panel del Monitor Serie
const uint32_t TIEMPO_MODULO_CONECTADO_MS = 1500; // Si un esclavo no informa en este tiempo, se muestra "SIN SEÑAL"
