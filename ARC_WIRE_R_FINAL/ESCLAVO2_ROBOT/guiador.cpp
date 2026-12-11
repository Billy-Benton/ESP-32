// =====================================================================
// ARCHIVO : ESCLAVO2_ROBOT/guiador.cpp
// PLACA   : ESCLAVO 2 - Brazo robótico
//
// ¿QUÉ HACE?  Implementa el MODO 3 (ver 03_diagramas_de_estados.md):
//
//   [GUI_GRABANDO]  los joysticks MUEVEN el brazo (control incremental: al soltar,
//                   el servo se queda donde está) y SWITCH 1 guarda cada punto.
//   [GUI_GRABANDO] --SWITCH1 (x6: A,B,C,D,E,F)--> [GUI_ESPERANDO_PASO]
//   [GUI_ESPERANDO_PASO] --SWITCH2--> va al punto siguiente --> [GUI_MOVIENDO]
//   [GUI_MOVIENDO] --llegó--> [GUI_ESPERANDO_PASO]
//                              (si ya llegó a F) --> reinicia y borra --> [GUI_GRABANDO]
//
// CORRECCIÓN APLICADA (según lo acordado):
//   La secuencia es A, B, C, D, E, F tanto al GUARDAR como al RECORRER.
//   GUIADOR_NUM_PUNTOS = 6 (definido en config.h), y se usa EL MISMO
//   arreglo "puntos[]" y el mismo índice para ambas operaciones, por lo
//   que guardado y recorrido SIEMPRE coinciden: no hay forma de que el
//   orden se desalinee entre una fase y la otra.
// =====================================================================

#include "guiador.h"                           // Las declaraciones de este módulo
#include "config.h"                            // Límites, tiempos y GUIADOR_NUM_PUNTOS
#include "protocolo.h"                         // Códigos de EstadoRobot
#include "servos.h"                            // Mover los servos

namespace {                                   // Privado de este archivo

uint8_t estadoActual = ROB_GUI_GRABANDO;      // Estado visible hacia afuera (EstadoRobot)

// Hasta 6 puntos (GUIADOR_NUM_PUNTOS), cada uno con 4 ángulos (uno por servo).
float puntosGuardados[GUIADOR_NUM_PUNTOS][4];
uint8_t cantidadGuardada = 0;                 // Cuántos puntos ya se grabaron (0..6)
uint8_t indiceRecorrido  = 0;                 // Qué punto se está recorriendo ahora (0 = A, 1 = B, ... 5 = F)

}  // fin del namespace privado

void guiadorIniciar() {
  cantidadGuardada = 0;                       // Borrar cualquier punto grabado antes
  indiceRecorrido  = 0;                       // Reiniciar el índice de recorrido
  estadoActual = ROB_GUI_GRABANDO;            // Empezar en modo "grabando"
}

void guiadorActualizar(bool clicSwitch1, bool clicSwitch2, uint8_t velocidadPct, const int8_t ejes[4]) {
  // La velocidad de movimiento depende del potenciómetro 1 (igual que en modo directo)
  float velocidad = VEL_MIN_GRADOS_S + (velocidadPct / 100.0f) * (VEL_MAX_GRADOS_S - VEL_MIN_GRADOS_S);

  switch (estadoActual) {

    // ---- Grabando los 6 puntos: A, B, C, D, E, F (en ese orden, con SWITCH 1) ----
    case ROB_GUI_GRABANDO:
      // CORRECCIÓN DEL ERROR DE RETORNO: mientras se graba, los joysticks mueven el brazo de forma
      // INCREMENTAL. Al soltarlos el objetivo no cambia, así que el brazo NO vuelve al punto inicial
      // y la posición que se guarda es exactamente la que el usuario dejó.
      servosJog(ejes, velocidadPct);                                 // Mover el brazo con los joysticks
      if (clicSwitch1 && cantidadGuardada < GUIADOR_NUM_PUNTOS) {    // ¿Hay clic y todavía faltan puntos?
        servosObtenerObjetivos(puntosGuardados[cantidadGuardada]);   // Guardar la posición que el usuario dejó (objetivo)
        cantidadGuardada++;                                          // Avanzar al siguiente punto (A->B->...->F)
        if (cantidadGuardada >= GUIADOR_NUM_PUNTOS) {                // ¿Ya se grabaron los 6 (hasta F)?
          indiceRecorrido = 0;                                       // Preparar el recorrido desde el principio (A)
          estadoActual = ROB_GUI_ESPERA_PASO;                        // Pasar a esperar la orden de avanzar
        }
      }
      break;

    // ---- Esperando SWITCH 2 para ir al siguiente punto del recorrido ----
    case ROB_GUI_ESPERA_PASO:
      servosMoverUnPaso();                                           // Mantener el brazo firme en el último punto alcanzado
      if (clicSwitch2) {                                             // ¿Se presionó SWITCH 2?
        // El mismo índice usado al grabar se usa ahora para recorrer, así que
        // el primer SWITCH 2 lleva a A, el segundo a B, ..., el sexto a F.
        float objetivo[4];                                            // Ángulos del punto a alcanzar
        for (uint8_t eje = 0; eje < 4; eje++) {
          objetivo[eje] = puntosGuardados[indiceRecorrido][eje];      // Tomar el ángulo guardado de ese punto
        }
        servosFijarObjetivo(objetivo, velocidad);                    // Pedir el movimiento hacia ese punto
        estadoActual = ROB_GUI_MOVIENDO;                              // Pasar a "moviéndose"
      }
      break;

    // ---- Moviéndose hacia el punto elegido ----
    case ROB_GUI_MOVIENDO:
      if (servosMoverUnPaso()) {                                     // ¿Ya llegó al punto?
        if (indiceRecorrido >= GUIADOR_NUM_PUNTOS - 1) {              // ¿Ese punto era el último (F)?
          cantidadGuardada = 0;                                       // Sí: borrar los puntos grabados
          indiceRecorrido  = 0;                                       // Reiniciar el índice
          servosSincronizarObjetivo();                                // El brazo queda en F: de ahí continúa el jog
          estadoActual = ROB_GUI_GRABANDO;                            // Volver a empezar, grabando desde A
        } else {
          indiceRecorrido++;                                          // No: avanzar al siguiente punto (B, C, ...)
          estadoActual = ROB_GUI_ESPERA_PASO;                          // Esperar el próximo SWITCH 2
        }
      }
      break;

    default:
      break;                                                         // Otros estados no los maneja este módulo
  }
}

uint8_t guiadorEstadoActual()     { return estadoActual; }           // Estado actual (para el maestro)
uint8_t guiadorPuntosGuardados()  { return cantidadGuardada; }        // Cuántos puntos ya se grabaron (0..6)
