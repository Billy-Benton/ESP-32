// =====================================================================
// ARCHIVO : ESCLAVO1_TRANSPORTE/motores.cpp
// PLACA   : ESCLAVO 1 - Transporte
//
// ¿QUÉ HACE?  Controla 2 motorreductores con un puente H (tipo L298N).
//
// CONCEPTOS QUE ENSEÑA:
//   1. PWM (Modulación por Ancho de Pulso): así se controla la velocidad.
//   2. API NUEVA del core 3.x: ledcAttach(pin, frecuencia, resolución)
//      en vez de la antigua ledcSetup + ledcAttachPin con "canales".
//   3. Rampa de arranque: cambiar la velocidad poco a poco evita tirones
//      y picos de corriente.
//   4. Tabla de verdad L2/R2 -> IN1/IN2 de cada motor.
// =====================================================================

#include "motores.h"                           // Las declaraciones de este módulo
#include "config.h"                             // Pines y ajustes
#include "protocolo.h"                          // Códigos de EstadoTransporte

namespace {                                    // Privado de este archivo

float pwmActualIzq = 0;                        // PWM que de verdad está aplicado (para la rampa)
float pwmActualDer = 0;                        // Idem para el motor derecho
uint32_t tUltimaActualizacion = 0;             // Para calcular el paso de tiempo (dt) de la rampa
uint8_t estadoActual = TRANS_DETENIDO;         // Último estado calculado (para informar al maestro)

// Enciende/apaga el sentido de giro de un motor mediante sus 2 pines IN1/IN2.
//   avanzar = true  -> IN1=1, IN2=0 (adelante)
//   avanzar = false -> IN1=0, IN2=0 (motor libre, sin PWM no se mueve igual)
void aplicarSentido(uint8_t pinIn1, uint8_t pinIn2, bool avanzar) {
  digitalWrite(pinIn1, avanzar ? HIGH : LOW);  // IN1 según el sentido pedido
  digitalWrite(pinIn2, LOW);                   // IN2 siempre en LOW (solo usamos "adelante" por ahora)
}

// Avanza "actual" hacia "objetivo" sin pasarse de "maxCambio" (limita la rapidez del cambio).
float acercarA(float actual, float objetivo, float maxCambio) {
  float diferencia = objetivo - actual;                 // Cuánto falta para llegar
  if (diferencia >  maxCambio) diferencia =  maxCambio; // No subir más rápido que maxCambio
  if (diferencia < -maxCambio) diferencia = -maxCambio; // No bajar más rápido que maxCambio
  return actual + diferencia;                           // Nuevo valor, un paso más cerca del objetivo
}

}  // fin del namespace privado

void motoresIniciar() {
  pinMode(PIN_MOTOR_IZQ_IN1, OUTPUT);          // Pines de sentido como salida
  pinMode(PIN_MOTOR_IZQ_IN2, OUTPUT);
  pinMode(PIN_MOTOR_DER_IN1, OUTPUT);
  pinMode(PIN_MOTOR_DER_IN2, OUTPUT);

  // ledcAttach: en el core 3.x NO se eligen canales a mano; el propio pin
  // "recuerda" su configuración de PWM. Se le indica pin, frecuencia y resolución.
  ledcAttach(PIN_MOTOR_IZQ_PWM, PWM_FRECUENCIA_HZ, PWM_RESOLUCION_BITS);
  ledcAttach(PIN_MOTOR_DER_PWM, PWM_FRECUENCIA_HZ, PWM_RESOLUCION_BITS);

  ledcWrite(PIN_MOTOR_IZQ_PWM, 0);             // Empezar con los motores detenidos
  ledcWrite(PIN_MOTOR_DER_PWM, 0);

  tUltimaActualizacion = millis();             // Marca de tiempo inicial para la rampa
}

void motoresActualizar(bool l2, bool r2, uint8_t velocidadPct, bool enlaceOk) {
  uint32_t ahora = millis();                              // Hora actual
  float dtSeg = (ahora - tUltimaActualizacion) / 1000.0f;  // Tiempo transcurrido, en segundos
  tUltimaActualizacion = ahora;                            // Actualizar la marca para la próxima vuelta
  float maxCambio = RAMPA_PWM_POR_SEGUNDO * dtSeg;         // Cuánto puede variar el PWM en este instante

  if (!enlaceOk) { l2 = false; r2 = false; }               // SEGURIDAD: sin señal del mando, no se mueve

  // ---- Tabla de verdad: L2/R2 -> giro de cada motor ----
  bool girarIzq = l2;                          // L2 mantenido -> motor IZQUIERDO gira
  bool girarDer = r2;                          // R2 mantenido -> motor DERECHO gira

  // ---- Convertir el % del potenciómetro al rango de PWM (con mínimo de arranque) ----
  uint8_t maximoPwm = 255;                     // Resolución de 8 bits: 0..255
  float objetivoPwm = 0;                       // Valor hacia el que viajará la rampa
  if (girarIzq || girarDer) {                  // Si al menos un motor debe girar...
    objetivoPwm = PWM_MINIMO_ARRANQUE +
      (velocidadPct / 100.0f) * (maximoPwm - PWM_MINIMO_ARRANQUE); // Escalar 0..100% a MIN..255
  }

  pwmActualIzq = acercarA(pwmActualIzq, girarIzq ? objetivoPwm : 0, maxCambio); // Rampa del motor izq.
  pwmActualDer = acercarA(pwmActualDer, girarDer ? objetivoPwm : 0, maxCambio); // Rampa del motor der.

  aplicarSentido(PIN_MOTOR_IZQ_IN1, PIN_MOTOR_IZQ_IN2, pwmActualIzq > 0.5f); // Sentido del motor izq.
  aplicarSentido(PIN_MOTOR_DER_IN1, PIN_MOTOR_DER_IN2, pwmActualDer > 0.5f); // Sentido del motor der.
  ledcWrite(PIN_MOTOR_IZQ_PWM, (uint32_t)pwmActualIzq);    // Aplicar el PWM calculado
  ledcWrite(PIN_MOTOR_DER_PWM, (uint32_t)pwmActualDer);

  // ---- Calcular el estado para informar al maestro ----
  if (!enlaceOk)                 estadoActual = TRANS_SIN_ENLACE; // Prioridad: avisar que no hay señal
  else if (girarIzq && girarDer)  estadoActual = TRANS_AVANZA;     // Ambos motores -> avanza recto
  else if (girarIzq)              estadoActual = TRANS_GIRA_DER;   // Solo el izquierdo -> gira a la derecha
  else if (girarDer)              estadoActual = TRANS_GIRA_IZQ;   // Solo el derecho -> gira a la izquierda
  else                             estadoActual = TRANS_DETENIDO;  // Ninguno -> detenido
}

uint8_t motoresEstadoActual() {
  return estadoActual;                         // Último estado calculado en motoresActualizar()
}
