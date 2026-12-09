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

void servosObtenerAngulos(float angulos[4]);                   // Copia el ángulo actual de cada servo
void servosIrInmediato(const float angulos[4]);                // Fuerza el ángulo actual sin rampa (para RESET)
