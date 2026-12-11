// =====================================================================
// ARCHIVO : ESCLAVO2_ROBOT/servos.h
// PLACA   : ESCLAVO 2 - Brazo robótico
//
// ¿QUÉ HACE?  Declara el control "de bajo nivel" de los 4 servos:
//             moverlos suavemente hacia un ángulo objetivo, a una
//             velocidad dada, respetando los límites mecánicos.
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino

void servosIniciar();                                          // Configura el PWM de los 4 servos

// Define hacia dónde debe ir cada servo y a qué velocidad (grados/segundo).
void servosFijarObjetivo(const float objetivo[4], float velocidadGradosSeg);

// Avanza un paso hacia el objetivo (llamar en cada vuelta del loop). Devuelve true si YA llegó a destino.
bool servosMoverUnPaso();

// CONTROL INCREMENTAL (JOG): la inclinación del joystick cambia el ángulo OBJETIVO poco a poco.
//   ejes[4]      : -100..100 por servo (0 = joystick suelto = el servo se queda quieto)
//   velocidadPct : 0..100 (potenciómetro 1): escala la velocidad máxima de giro
void servosJog(const int8_t ejes[4], uint8_t velocidadPct);

// Iguala el objetivo al ángulo actual: "congela" el brazo donde está (evita saltos al cambiar de modo).
void servosSincronizarObjetivo();

void servosObtenerAngulos(float angulos[4]);                   // Copia el ángulo actual de cada servo
void servosObtenerObjetivos(float objetivos[4]);               // Copia el ángulo objetivo (lo que el usuario "pidió")
void servosIrInmediato(const float angulos[4]);                // Fuerza el ángulo actual sin rampa (para RESET)
