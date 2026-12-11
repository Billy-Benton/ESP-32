// =====================================================================
// ARCHIVO : ESCLAVO2_ROBOT/config.h
// PLACA   : ESCLAVO 2 - Brazo robótico (4 servos + acople)
// VERSIÓN FINAL: se eliminó el sistema de soldadura (relé y aprendizaje A-B).
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino

// ---------------------------------------------------------------------
// COMUNICACIÓN SERIAL
// ---------------------------------------------------------------------
const uint32_t BAUDIOS_SERIAL = 115200;        // Velocidad del Monitor Serie

// ---------------------------------------------------------------------
// PINES DE LOS 4 SERVOS (señal PWM de 50 Hz)
// ---------------------------------------------------------------------
// Índices: 0 = base, 1 = hombro, 2 = codo, 3 = muñeca.
const uint8_t PIN_SERVO[4] = { 13, 14, 18, 19 };

// ---------------------------------------------------------------------
// OTRAS SALIDAS Y ENTRADAS
// ---------------------------------------------------------------------
const uint8_t PIN_CONTACTOS_ACOPLE = 21;       // Entrada: LOW = acoplado, HIGH = sin acoplar (pull-up)
const uint8_t PIN_LED_ESTADO = 2;              // LED integrado de la placa

// ---------------------------------------------------------------------
// LÍMITES MECÁNICOS DE CADA SERVO (¡medir en el brazo real y ajustar!)
// ---------------------------------------------------------------------
const uint16_t SERVO_ANGULO_MIN[4] = {  10,  10,  10,  10 };  // Grados mínimos seguros de cada servo
const uint16_t SERVO_ANGULO_MAX[4] = { 170, 170, 170, 170 };  // Grados máximos seguros de cada servo
const uint16_t POSICION_INICIAL[4] = {  90,  90,  90,  90 };  // Posición "home" al encender y tras RESET

// Microsegundos de pulso que corresponden a 0° y a 180° (según el datasheet del servo; valores típicos SG90/MG996R).
const uint16_t SERVO_US_MIN = 500;             // Pulso para 0°
const uint16_t SERVO_US_MAX = 2500;            // Pulso para 180°

// ---------------------------------------------------------------------
// VELOCIDAD DE MOVIMIENTO (en modo directo y en los recorridos automáticos)
// ---------------------------------------------------------------------
const float VEL_MIN_GRADOS_S = 15.0f;          // Velocidad con el joystick al mínimo o potenciómetro en 0 %
const float VEL_MAX_GRADOS_S = 90.0f;          // Velocidad con el joystick al máximo o potenciómetro en 100 %

// ---------------------------------------------------------------------
// CONTROL INCREMENTAL (JOG) CON JOYSTICK  -- solución al "regreso al centro"
// ---------------------------------------------------------------------
// Antes: la posición del joystick era directamente el ÁNGULO del servo, así que
//        al soltarlo (centro) el servo volvía a 90°.
// Ahora: la inclinación del joystick es la VELOCIDAD con la que cambia el ángulo.
//        Joystick en el centro = velocidad cero = el servo se queda donde está.
// Velocidad máxima de cada articulación (joystick a fondo) = valor del potenciómetro
// entre VEL_MIN_GRADOS_S y VEL_MAX_GRADOS_S (las dos constantes de arriba).
const float JOG_DT_MAX_S = 0.1f;               // Tope del paso de tiempo (s): evita saltos si el loop se retrasa

// ---------------------------------------------------------------------
// GUIADOR DE CABLE (6 puntos: A, B, C, D, E, F; mismo orden al guardar y al recorrer)
// Los puntos se graban moviendo el brazo con los joysticks (control incremental).
// ---------------------------------------------------------------------
const uint8_t GUIADOR_NUM_PUNTOS = 6;          // A, B, C, D, E, F

// ---------------------------------------------------------------------
// TIEMPOS GENERALES
// ---------------------------------------------------------------------
const uint32_t TIEMPO_ANTIREBOTE_MS = 30;             // Para el contacto del acople
const uint32_t TIEMPO_PERDIDA_ENLACE_MS = 500;        // Si no llega paquete válido en este tiempo: congelar brazo
const uint32_t INTERVALO_MOVIMIENTO_MS = 20;          // Cada cuánto se recalcula la posición de los servos (50 Hz)
