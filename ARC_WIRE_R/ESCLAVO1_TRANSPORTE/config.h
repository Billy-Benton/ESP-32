// =====================================================================
// ARCHIVO : ESCLAVO1_TRANSPORTE/config.h
// PLACA   : ESCLAVO 1 - Transporte (base móvil con 2 motorreductores)
//
// ¿QUÉ HACE? Reúne todos los pines y valores ajustables de este módulo.
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino

// ---------------------------------------------------------------------
// COMUNICACIÓN SERIAL
// ---------------------------------------------------------------------
const uint32_t BAUDIOS_SERIAL = 115200;        // Velocidad del Monitor Serie

// ---------------------------------------------------------------------
// MOTOR IZQUIERDO (puente H: PWM de velocidad + 2 pines de sentido)
// ---------------------------------------------------------------------
const uint8_t PIN_MOTOR_IZQ_PWM = 25;          // Velocidad (PWM)
const uint8_t PIN_MOTOR_IZQ_IN1 = 26;          // Sentido: adelante
const uint8_t PIN_MOTOR_IZQ_IN2 = 27;          // Sentido: atrás

// ---------------------------------------------------------------------
// MOTOR DERECHO
// ---------------------------------------------------------------------
const uint8_t PIN_MOTOR_DER_PWM = 32;          // Velocidad (PWM)
const uint8_t PIN_MOTOR_DER_IN1 = 33;          // Sentido: adelante
const uint8_t PIN_MOTOR_DER_IN2 = 18;          // Sentido: atrás

// ---------------------------------------------------------------------
// SALIDA DE ESTADO
// ---------------------------------------------------------------------
const uint8_t PIN_LED_ESTADO = 2;              // LED integrado de la placa

// ---------------------------------------------------------------------
// PWM (API nueva del core 3.x: ledcAttach en vez de ledcSetup+canales)
// ---------------------------------------------------------------------
const uint32_t PWM_FRECUENCIA_HZ = 20000;      // 20 kHz: por encima del oído humano (sin zumbido)
const uint8_t  PWM_RESOLUCION_BITS = 8;        // 8 bits = valores de PWM entre 0 y 255

// ---------------------------------------------------------------------
// COMPORTAMIENTO
// ---------------------------------------------------------------------
const uint8_t  PWM_MINIMO_ARRANQUE = 60;       // Por debajo de esto el motor no vence la fricción (ajustar en pruebas)
const uint16_t RAMPA_PWM_POR_SEGUNDO = 400;    // Cuánto puede cambiar el PWM por segundo (arranque suave)
const uint32_t TIEMPO_PERDIDA_ENLACE_MS = 500; // Si no llega un paquete valido en este tiempo: detener motores
