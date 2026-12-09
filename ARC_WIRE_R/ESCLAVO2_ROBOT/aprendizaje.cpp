// =====================================================================
// ARCHIVO : ESCLAVO2_ROBOT/aprendizaje.cpp
// PLACA   : ESCLAVO 2 - Brazo robótico
//
// ¿QUÉ HACE?  Implementa el MODO 2 (ver diagrama en 03_diagramas_de_estados.md):
//
//   [APR_ESPERANDO_A] --SWITCH1--> guarda A --> [APR_ESPERANDO_B]
//   [APR_ESPERANDO_B] --SWITCH1--> guarda B --> [APR_LISTO]
//   [APR_LISTO]       --SWITCH2--> [APR_SOLDANDO]
//     dentro de SOLDANDO: ir al punto 0 -> ON -> OFF -> punto 1 -> ... -> FIN
//
// CONCEPTO CLAVE: INTERPOLACIÓN ENTRE DOS POSICIONES ARTICULARES
//   Un punto intermedio "i" (de 0 a N-1) se calcula como:
//     intermedio = A + (B - A) * (i / N)
//   Esto reparte N puntos entre A (incluido) y B (sin incluir B), en
//   el ESPACIO DE LAS ARTICULACIONES (ángulos), no en línea recta real
//   (ver limitación en 04_pendientes_y_decisiones.md).
// =====================================================================

#include "aprendizaje.h"                       // Las declaraciones de este módulo
#include "config.h"                            // Límites y tiempos
#include "protocolo.h"                         // Códigos de EstadoRobot
#include "servos.h"                            // Mover los servos

namespace {                                   // Privado de este archivo

// Subestados internos de "soldando" (no se exponen fuera de este archivo).
enum SubEstadoSoldadura : uint8_t { SOLD_IR_AL_PUNTO, SOLD_RELE_ON, SOLD_RELE_OFF, SOLD_IR_A_B };

uint8_t estadoActual = ROB_APR_ESPERANDO_A;    // Estado visible hacia afuera (EstadoRobot)
SubEstadoSoldadura subEstado = SOLD_IR_AL_PUNTO; // Subestado interno mientras se suelda

float puntoA[4];                               // Ángulos guardados para el punto A
float puntoB[4];                               // Ángulos guardados para el punto B
bool  hayPuntoA = false;                       // true si ya se guardó A
bool  hayPuntoB = false;                       // true si ya se guardó B

uint8_t indicePunto = 0;                       // Qué punto intermedio estamos soldando (0..N-1)
uint32_t tEntradaSubEstado = 0;                // Para medir SOLDADURA_TIEMPO_ON_MS / OFF_MS
bool releEncendido = false;                    // Estado actual del relé

// Calcula el ángulo del punto intermedio "i" entre A y B, para la articulación "eje".
float calcularPuntoIntermedio(uint8_t i, uint8_t eje) {
  float fraccion = (float)i / (float)SOLDADURA_NUM_PUNTOS;       // 0/N, 1/N, 2/N... (nunca llega a 1 = B)
  return puntoA[eje] + (puntoB[eje] - puntoA[eje]) * fraccion;   // Interpolación lineal A -> B
}

void encenderRele()  { releEncendido = true;  digitalWrite(PIN_RELE_SOLDADURA, HIGH); } // Encender el relé
void apagarRele()    { releEncendido = false; digitalWrite(PIN_RELE_SOLDADURA, LOW);  } // Apagar el relé

}  // fin del namespace privado

void aprendizajeIniciar() {
  pinMode(PIN_RELE_SOLDADURA, OUTPUT);         // El relé es una salida digital
  apagarRele();                                // Empezar con el relé apagado (seguridad)
  hayPuntoA = false;                           // Borrar cualquier punto A guardado antes
  hayPuntoB = false;                           // Borrar cualquier punto B guardado antes
  estadoActual = ROB_APR_ESPERANDO_A;          // Empezar esperando que se guarde A
}

void aprendizajeActualizar(bool clicSwitch1, bool clicSwitch2, uint8_t velocidadPct) {
  // La velocidad de movimiento depende del potenciómetro 1 (igual que en modo directo)
  float velocidad = VEL_MIN_GRADOS_S + (velocidadPct / 100.0f) * (VEL_MAX_GRADOS_S - VEL_MIN_GRADOS_S);

  switch (estadoActual) {

    // ---- Esperando que el usuario guarde el punto A ----
    case ROB_APR_ESPERANDO_A:
      if (clicSwitch1) {                                 // ¿Se presionó SWITCH 1?
        servosObtenerAngulos(puntoA);                    // Guardar la posición ACTUAL del brazo como A
        hayPuntoA = true;                                // Marcar que A ya quedó guardado
        estadoActual = ROB_APR_ESPERANDO_B;               // Pasar a esperar el punto B
      }
      break;

    // ---- Esperando que el usuario guarde el punto B ----
    case ROB_APR_ESPERANDO_B:
      if (clicSwitch1) {                                 // ¿Se presionó SWITCH 1 de nuevo?
        servosObtenerAngulos(puntoB);                    // Guardar la posición ACTUAL del brazo como B
        hayPuntoB = true;                                // Marcar que B ya quedó guardado
        estadoActual = ROB_APR_LISTO;                     // A y B listos: esperar la orden de soldar
      }
      break;

    // ---- A y B guardados: esperando SWITCH 2 para iniciar la soldadura ----
    case ROB_APR_LISTO:
      if (clicSwitch2) {                                  // ¿Se presionó SWITCH 2?
        indicePunto = 0;                                  // Empezar por el primer punto intermedio
        subEstado = SOLD_IR_AL_PUNTO;                     // Primer paso: moverse hasta ese punto
        estadoActual = ROB_APR_SOLDANDO;                  // Entrar a la secuencia de soldadura
      }
      break;

    // ---- Recorriendo de A a B, soldando en cada punto intermedio ----
    case ROB_APR_SOLDANDO: {
      switch (subEstado) {

        case SOLD_IR_AL_PUNTO: {                                  // Moviéndose hacia el punto "indicePunto"
          float objetivo[4];                                       // Ángulos del punto a alcanzar
          for (uint8_t eje = 0; eje < 4; eje++) {
            objetivo[eje] = calcularPuntoIntermedio(indicePunto, eje); // Calcular el ángulo de cada articulación
          }
          servosFijarObjetivo(objetivo, velocidad);                 // Pedir el movimiento
          if (servosMoverUnPaso()) {                                // ¿Ya llegó? (true = sí)
            tEntradaSubEstado = millis();                            // Anotar el instante de llegada
            encenderRele();                                          // Empezar a "soldar" en este punto
            subEstado = SOLD_RELE_ON;                                // Pasar al subestado "relé encendido"
          }
          break;
        }

        case SOLD_RELE_ON:                                          // El relé lleva encendido un rato
          if (millis() - tEntradaSubEstado >= SOLDADURA_TIEMPO_ON_MS) { // ¿Ya pasó el tiempo de soldadura?
            apagarRele();                                            // Apagar el relé
            tEntradaSubEstado = millis();                            // Anotar el instante
            subEstado = SOLD_RELE_OFF;                                // Pasar a la pausa entre puntos
          }
          break;

        case SOLD_RELE_OFF:                                          // Pausa entre un punto y el siguiente
          if (millis() - tEntradaSubEstado >= SOLDADURA_TIEMPO_OFF_MS) { // ¿Ya pasó la pausa?
            indicePunto++;                                           // Avanzar al siguiente punto
            if (indicePunto >= SOLDADURA_NUM_PUNTOS) {               // ¿Ya se soldaron todos los puntos?
              subEstado = SOLD_IR_A_B;                                // Sí: falta solo ir hasta B
            } else {
              subEstado = SOLD_IR_AL_PUNTO;                           // No: ir al siguiente punto intermedio
            }
          }
          break;

        case SOLD_IR_A_B:                                            // Último tramo: moverse hasta B
          servosFijarObjetivo(puntoB, velocidad);                    // Pedir el movimiento final hasta B
          if (servosMoverUnPaso()) {                                 // ¿Ya llegó a B?
            apagarRele();                                             // Asegurar que el relé quede apagado
            hayPuntoA = false;                                        // Borrar A (según el diagrama: "se borran A y B")
            hayPuntoB = false;                                        // Borrar B
            estadoActual = ROB_APR_ESPERANDO_A;                       // Volver a empezar, esperando un nuevo A
          }
          break;
      }
      break;
    }

    default:
      break;                                                        // Otros estados no los maneja este módulo
  }
}

uint8_t aprendizajeEstadoActual() { return estadoActual; }           // Estado actual (para el maestro)
uint8_t aprendizajePuntosGuardados() {
  if (hayPuntoA && hayPuntoB) return 2;                              // Los dos puntos guardados
  if (hayPuntoA)               return 1;                              // Solo A guardado
  return 0;                                                           // Ninguno guardado
}
bool aprendizajeReleActivo() { return releEncendido; }                // Estado actual del relé
