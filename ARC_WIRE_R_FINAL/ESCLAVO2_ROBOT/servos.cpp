// =====================================================================
// ARCHIVO : ESCLAVO2_ROBOT/servos.cpp
// PLACA   : ESCLAVO 2 - Brazo robótico
//
// ¿QUÉ HACE?  Mueve los 4 servos de forma SUAVE hacia un ángulo objetivo.
//
// CONCEPTOS QUE ENSEÑA:
//   1. Un servo se controla con un pulso PWM de 50 Hz, cuyo ANCHO
//      (no la frecuencia) indica el ángulo: ~500 µs = 0°, ~2500 µs = 180°.
//   2. API nueva del core 3.x: ledcAttach(pin, frecuencia, resolución)
//      y ledcWrite(pin, valorDeDuty) — no hay "canales" que elegir a mano.
//   3. Interpolación: en vez de "saltar" al ángulo pedido, nos acercamos
//      poco a poco (grados por segundo), para un movimiento realista.
//   4. map() con floats: aquí se hace manualmente porque la función
//      estándar map() solo trabaja con enteros.
// =====================================================================

#include "servos.h"                            // Las declaraciones de este módulo
#include "config.h"                            // Pines y límites

namespace {                                   // Privado de este archivo

float anguloActual[4];                        // Ángulo real que está aplicado a cada servo ahora mismo
float anguloObjetivo[4];                      // Ángulo al que cada servo debe llegar
float velocidadActual = VEL_MIN_GRADOS_S;     // Velocidad (grados/segundo) para el movimiento en curso
uint32_t tUltimoPaso = 0;                     // Para calcular el paso de tiempo (dt) de la interpolación
uint32_t tUltimoJog  = 0;                     // Para calcular el dt del control incremental (jog)

// Resolución del PWM: usamos 16 bits para tener precisión fina en el ancho del pulso.
const uint8_t  PWM_RESOLUCION_BITS = 16;
const uint32_t PWM_FRECUENCIA_HZ   = 50;      // Los servos esperan 50 pulsos por segundo

// Convierte un ángulo (0..180°) en el valor de "duty" que pide ledcWrite().
uint32_t anguloADuty(float angulo) {
  angulo = constrain(angulo, 0.0f, 180.0f);                       // Asegurar que esté en rango válido
  // Interpolación lineal manual entre SERVO_US_MIN y SERVO_US_MAX (map() de Arduino solo admite enteros)
  float microsegundos = SERVO_US_MIN + (angulo / 180.0f) * (SERVO_US_MAX - SERVO_US_MIN);
  float periodoMicros = 1000000.0f / PWM_FRECUENCIA_HZ;           // Periodo total de la señal (20000 µs a 50 Hz)
  uint32_t maxDuty = (1UL << PWM_RESOLUCION_BITS) - 1;             // Valor máximo de duty con 16 bits (65535)
  return (uint32_t)((microsegundos / periodoMicros) * maxDuty);   // Proporción del periodo que debe estar en HIGH
}

// Lleva "actual" hacia "objetivo" sin pasarse de "maxCambio" grados en este paso.
float acercarA(float actual, float objetivo, float maxCambio) {
  float diferencia = objetivo - actual;                 // Cuánto falta para llegar
  if (diferencia >  maxCambio) diferencia =  maxCambio; // No ir más rápido que maxCambio
  if (diferencia < -maxCambio) diferencia = -maxCambio;
  return actual + diferencia;                           // Un paso más cerca del objetivo
}

}  // fin del namespace privado

void servosIniciar() {
  for (uint8_t i = 0; i < 4; i++) {                              // Para cada uno de los 4 servos...
    ledcAttach(PIN_SERVO[i], PWM_FRECUENCIA_HZ, PWM_RESOLUCION_BITS); // ...configurar su PWM (API core 3.x)
    anguloActual[i]   = POSICION_INICIAL[i];                     // ...arrancar en su posición inicial
    anguloObjetivo[i] = POSICION_INICIAL[i];                     // ...sin pedir movimiento todavía
    ledcWrite(PIN_SERVO[i], anguloADuty(anguloActual[i]));       // ...aplicar el pulso correspondiente
  }
  tUltimoPaso = millis();                                        // Marca de tiempo inicial
}

void servosFijarObjetivo(const float objetivo[4], float velocidadGradosSeg) {
  for (uint8_t i = 0; i < 4; i++) {                                              // Para cada servo...
    anguloObjetivo[i] = constrain(objetivo[i], SERVO_ANGULO_MIN[i], SERVO_ANGULO_MAX[i]); // ...limitar al rango seguro
  }
  velocidadActual = velocidadGradosSeg;                                         // Guardar la velocidad pedida
}

bool servosMoverUnPaso() {
  uint32_t ahora = millis();                                      // Hora actual
  float dtSeg = (ahora - tUltimoPaso) / 1000.0f;                 // Tiempo transcurrido, en segundos
  tUltimoPaso = ahora;                                            // Actualizar la marca de tiempo
  float maxCambio = velocidadActual * dtSeg;                     // Cuánto puede avanzar cada servo ahora

  bool todosLlegaron = true;                                     // Suponemos que sí, y lo desmentimos si hace falta
  for (uint8_t i = 0; i < 4; i++) {                               // Para cada servo...
    anguloActual[i] = acercarA(anguloActual[i], anguloObjetivo[i], maxCambio); // ...un paso hacia el objetivo
    ledcWrite(PIN_SERVO[i], anguloADuty(anguloActual[i]));       // ...aplicar el nuevo ángulo
    if (fabs(anguloActual[i] - anguloObjetivo[i]) > 0.5f) {      // ¿Todavía le falta llegar?
      todosLlegaron = false;                                      // Entonces aún no terminamos
    }
  }
  return todosLlegaron;                                          // true solo si los 4 servos ya llegaron
}

void servosSincronizarObjetivo() {
  for (uint8_t i = 0; i < 4; i++) anguloObjetivo[i] = anguloActual[i]; // Objetivo = donde está ahora cada servo
  tUltimoJog = millis();                                               // Reiniciar el reloj del jog (evita un dt enorme)
}

void servosJog(const int8_t ejes[4], uint8_t velocidadPct) {
  uint32_t ahora = millis();                                     // Hora actual
  float dtSeg = (ahora - tUltimoJog) / 1000.0f;                  // Tiempo desde el último jog, en segundos
  tUltimoJog = ahora;                                            // Actualizar la marca de tiempo
  if (dtSeg > JOG_DT_MAX_S) dtSeg = JOG_DT_MAX_S;                // Limitar: un retraso no debe producir un salto brusco

  // Velocidad máxima (grados/seg) con el joystick a fondo; la fija el potenciómetro 1
  float velMax = VEL_MIN_GRADOS_S + (velocidadPct / 100.0f) * (VEL_MAX_GRADOS_S - VEL_MIN_GRADOS_S);

  for (uint8_t i = 0; i < 4; i++) {                              // Para cada servo...
    float delta = (ejes[i] / 100.0f) * velMax * dtSeg;           // ...cuántos grados mover en este instante (0 si joystick suelto)
    anguloObjetivo[i] = constrain(anguloObjetivo[i] + delta,     // ...sumar al objetivo (INTEGRACIÓN) y respetar límites
                                  (float)SERVO_ANGULO_MIN[i], (float)SERVO_ANGULO_MAX[i]);
  }
  velocidadActual = VEL_MAX_GRADOS_S;                            // El servo sigue al objetivo con velocidad suficiente
  servosMoverUnPaso();                                           // Acercar los servos reales al objetivo
}

void servosObtenerObjetivos(float objetivos[4]) {
  for (uint8_t i = 0; i < 4; i++) objetivos[i] = anguloObjetivo[i]; // Copiar el objetivo de cada servo
}

void servosObtenerAngulos(float angulos[4]) {
  for (uint8_t i = 0; i < 4; i++) angulos[i] = anguloActual[i];  // Copiar el ángulo real de cada servo
}

void servosIrInmediato(const float angulos[4]) {
  for (uint8_t i = 0; i < 4; i++) {                                              // Para cada servo...
    anguloActual[i]   = constrain(angulos[i], SERVO_ANGULO_MIN[i], SERVO_ANGULO_MAX[i]); // ...fijar sin rampa
    anguloObjetivo[i] = anguloActual[i];                                        // ...el objetivo es el mismo punto
    ledcWrite(PIN_SERVO[i], anguloADuty(anguloActual[i]));                      // ...aplicar de inmediato
  }
}
