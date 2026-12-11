// =====================================================================
// ARCHIVO : MAESTRO/entradas.cpp
// PLACA   : MAESTRO
//
// ¿QUÉ HACE?  Lee los joysticks, el potenciómetro y los pulsadores.
//
// CONCEPTOS QUE ENSEÑA:
//   1. Lectura analógica (analogRead) y cómo convertirla a porcentaje.
//   2. Calibración del centro del joystick.
//   3. Zona muerta (ignorar pequeños temblores cerca del centro).
//   4. Antirrebote de pulsadores (los contactos mecánicos "rebotan").
//   5. Detección de flanco: distinguir "está presionado" de "acaba de presionarse".
//   6. Filtro de suavizado para el potenciómetro.
// =====================================================================

#include "entradas.h"                 // Las declaraciones de este módulo
#include "config.h"                   // Pines y ajustes

// "namespace {" = lo de adentro es PRIVADO de este archivo; nadie más puede usarlo.
namespace {

// ---------------------------------------------------------------------
// Estructura que guarda lo que necesitamos recordar de cada pulsador
// ---------------------------------------------------------------------
struct Boton {
  uint8_t  pin;                       // Pin donde está conectado
  bool     estable;                   // Último nivel ESTABLE (HIGH = suelto, LOW = presionado)
  bool     ultima;                    // Última lectura cruda (puede estar rebotando)
  uint32_t tCambio;                   // Instante (ms) del último cambio de la lectura cruda
};

// Un Boton por cada pulsador. Empiezan "sueltos" (HIGH) por el pull-up.
Boton bSwitch1 = { PIN_SWITCH1, HIGH, HIGH, 0 };   // Clic joystick 1
Boton bSwitch2 = { PIN_SWITCH2, HIGH, HIGH, 0 };   // Clic joystick 2
Boton bP1      = { PIN_P1,      HIGH, HIGH, 0 };   // Pulsador 1
Boton bP2      = { PIN_P2,      HIGH, HIGH, 0 };   // Pulsador 2
Boton bP3      = { PIN_P3,      HIGH, HIGH, 0 };   // Pulsador 3
Boton bP4      = { PIN_P4,      HIGH, HIGH, 0 };   // Pulsador 4
Boton bL1      = { PIN_L1,      HIGH, HIGH, 0 };   // L1
Boton bR1      = { PIN_R1,      HIGH, HIGH, 0 };   // R1
Boton bL2      = { PIN_L2,      HIGH, HIGH, 0 };   // L2
Boton bR2      = { PIN_R2,      HIGH, HIGH, 0 };   // R2

// Valor crudo (0..4095) que da cada joystick en reposo. Se mide al encender.
int centroJoy1X = 2048;               // Valor inicial por defecto (mitad de 0..4095)
int centroJoy1Y = 2048;               // Idem
int centroJoy2X = 2048;               // Idem
int centroJoy2Y = 2048;               // Idem

float potFiltrado = 0.0f;             // Valor suavizado del potenciómetro (memoria del filtro)

// ---------------------------------------------------------------------
// Configura un pin como entrada con resistencia pull-up interna.
// Pull-up: mantiene el pin en HIGH; al presionar el botón (a GND) baja a LOW.
// ---------------------------------------------------------------------
void prepararBoton(const Boton &b) {
  pinMode(b.pin, INPUT_PULLUP);       // Entrada con pull-up
}

// ---------------------------------------------------------------------
// Actualiza un botón con antirrebote.
// Devuelve true SOLO en el instante en que se confirma que fue presionado.
// ---------------------------------------------------------------------
bool actualizarBoton(Boton &b) {
  bool lectura = digitalRead(b.pin);                  // 1) Leer el pin ahora mismo
  if (lectura != b.ultima) {                          // 2) ¿Cambió respecto a la lectura anterior?
    b.ultima  = lectura;                              //    Sí: recordar la nueva lectura
    b.tCambio = millis();                             //    ...y anotar cuándo ocurrió
  }
  bool flanco = false;                                // 3) Por defecto: no hubo clic
  // 4) Si la lectura lleva estable el tiempo mínimo Y es distinta del nivel estable guardado...
  if ((millis() - b.tCambio) >= TIEMPO_ANTIREBOTE_MS && lectura != b.estable) {
    b.estable = lectura;                              //    ...aceptar el nuevo nivel
    if (b.estable == LOW) flanco = true;              //    Si pasó a LOW, se acaba de presionar
  }
  return flanco;                                      // 5) Informar si hubo clic
}

// ---------------------------------------------------------------------
// Promedia varias lecturas analógicas para reducir el ruido del ADC.
// ---------------------------------------------------------------------
int leerPromedio(uint8_t pin, uint8_t muestras) {
  long suma = 0;                                      // Acumulador (long para no desbordar)
  for (uint8_t i = 0; i < muestras; i++) {            // Repetir "muestras" veces
    suma += analogRead(pin);                          // Sumar una lectura (0..4095)
  }
  return (int)(suma / muestras);                      // Devolver el promedio
}

// ---------------------------------------------------------------------
// Convierte la lectura de un eje del joystick a -100..+100 con zona muerta.
//   pin      : pin analógico del eje
//   centro   : valor crudo medido en reposo
//   invertir : true para invertir el sentido
// ---------------------------------------------------------------------
int8_t ejeAPorcentaje(uint8_t pin, int centro, bool invertir) {
  int  crudo = leerPromedio(pin, 4);                  // Lectura cruda promediada
  long delta = (long)crudo - centro;                  // Cuánto se alejó del centro (+/-)
  long tramo = (delta >= 0) ? (4095L - centro)        // Recorrido disponible hacia arriba...
                            : (long)centro;           // ...o hacia abajo
  if (tramo < 1) tramo = 1;                           // Evitar dividir entre cero
  long pct = delta * 100L / tramo;                    // Convertir a porcentaje del recorrido
  pct = constrain(pct, -100L, 100L);                  // Limitar a -100..+100
  long absPct = (pct < 0) ? -pct : pct;               // Valor absoluto (sin signo)
  if (absPct < ZONA_MUERTA_PORC) return 0;            // Dentro de la zona muerta: tratar como cero
  // Reescalar para que, al salir de la zona muerta, el valor arranque suave desde 0 (sin saltos)
  long reescalado = (absPct - ZONA_MUERTA_PORC) * 100L / (100L - ZONA_MUERTA_PORC);
  if (pct < 0) reescalado = -reescalado;              // Devolver el signo original
  if (invertir) reescalado = -reescalado;             // Invertir si se pidió en config.h
  return (int8_t)reescalado;                          // Resultado final -100..+100
}

}  // fin del namespace privado

// =====================================================================
// FUNCIONES PÚBLICAS
// =====================================================================

void entradasIniciar() {
  analogReadResolution(12);                           // ADC de 12 bits: valores 0..4095

  prepararBoton(bSwitch1);                            // Configurar cada pulsador...
  prepararBoton(bSwitch2);
  prepararBoton(bP1);
  prepararBoton(bP2);
  prepararBoton(bP3);
  prepararBoton(bP4);
  prepararBoton(bL1);
  prepararBoton(bR1);
  prepararBoton(bL2);
  prepararBoton(bR2);

  // CALIBRACIÓN: se asume que al encender los joysticks están en reposo (sueltos).
  centroJoy1X = leerPromedio(PIN_JOY1_X, MUESTRAS_CALIBRACION);   // Centro del eje X del joystick 1
  centroJoy1Y = leerPromedio(PIN_JOY1_Y, MUESTRAS_CALIBRACION);   // Centro del eje Y del joystick 1
  centroJoy2X = leerPromedio(PIN_JOY2_X, MUESTRAS_CALIBRACION);   // Centro del eje X del joystick 2
  centroJoy2Y = leerPromedio(PIN_JOY2_Y, MUESTRAS_CALIBRACION);   // Centro del eje Y del joystick 2

  potFiltrado = (float)analogRead(PIN_POT1);          // Iniciar el filtro con la lectura actual
}

void entradasLeer(EntradasMando &e) {
  // ---- Joysticks ----
  e.joy1X = ejeAPorcentaje(PIN_JOY1_X, centroJoy1X, INVERTIR_JOY1_X);   // Base
  e.joy1Y = ejeAPorcentaje(PIN_JOY1_Y, centroJoy1Y, INVERTIR_JOY1_Y);   // Hombro
  e.joy2X = ejeAPorcentaje(PIN_JOY2_X, centroJoy2X, INVERTIR_JOY2_X);   // Muñeca
  e.joy2Y = ejeAPorcentaje(PIN_JOY2_Y, centroJoy2Y, INVERTIR_JOY2_Y);   // Codo

  // ---- Potenciómetro con filtro exponencial ----
  // Nuevo = Anterior + 0.2 * (Lectura - Anterior). Suaviza sin retrasar demasiado.
  potFiltrado += 0.2f * ((float)analogRead(PIN_POT1) - potFiltrado);
  int pct = (int)(potFiltrado * 100.0f / 4095.0f + 0.5f);   // Convertir a % (con redondeo)
  e.velocidad = (uint8_t)constrain(pct, 0, 100);            // Limitar a 0..100

  // ---- Pulsadores: "clic" (solo un instante) ----
  e.clicSwitch1 = actualizarBoton(bSwitch1);          // Clic joystick 1
  e.clicSwitch2 = actualizarBoton(bSwitch2);          // Clic joystick 2
  e.clicP1      = actualizarBoton(bP1);               // Pulsador 1
  e.clicP2      = actualizarBoton(bP2);               // Pulsador 2
  e.clicP3      = actualizarBoton(bP3);               // Pulsador 3
  e.clicP4      = actualizarBoton(bP4);               // Pulsador 4

  // ---- Botones de mantener: L1, R1, L2, R2 ----
  actualizarBoton(bL1);                               // Actualizar antirrebote (ignoramos el flanco)
  actualizarBoton(bR1);
  actualizarBoton(bL2);
  actualizarBoton(bR2);
  e.l1 = (bL1.estable == LOW);                        // true = presionado
  e.r1 = (bR1.estable == LOW);
  e.l2 = (bL2.estable == LOW);
  e.r2 = (bR2.estable == LOW);
}
