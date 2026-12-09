// =====================================================================
// ARCHIVO : ESCLAVO3_HIDRAULICO/seguridad.cpp
// PLACA   : ESCLAVO 3 - Hidráulico
//
// ¿QUÉ HACE?  Lee con antirrebote los 2 sensores inductivos y el botón
//             de EMERGENCIA EXTERNO.
//
// CONCEPTO CLAVE: FALLA SEGURA (fail-safe)
//   El contacto de emergencia es NORMALMENTE CERRADO (NC) a GND:
//     - Mientras NO hay emergencia: el circuito está cerrado -> pin en LOW.
//     - Al presionar el botón (o si se corta el cable): el circuito se
//       abre -> pull-up sube el pin a HIGH -> el programa interpreta
//       "hay emergencia". Así, un cable cortado también detiene todo.
// =====================================================================

#include "seguridad.h"                        // Las declaraciones de este módulo
#include "config.h"                           // Pines y ajustes

namespace {                                   // Privado de este archivo

// Misma idea de antirrebote que en MAESTRO/entradas.cpp, reutilizada aquí.
struct EntradaFiltrada {
  uint8_t  pin;                                // Pin donde está conectada
  bool     estable;                            // Último nivel estable aceptado
  bool     ultima;                             // Última lectura cruda
  uint32_t tCambio;                            // Instante del último cambio de la lectura cruda
};

EntradaFiltrada fSensorSup   = { PIN_SENSOR_SUPERIOR, LOW,  LOW,  0 }; // Sensor arriba (normalmente LOW)
EntradaFiltrada fSensorInf   = { PIN_SENSOR_INFERIOR, LOW,  LOW,  0 }; // Sensor abajo (normalmente LOW)
EntradaFiltrada fEmergencia  = { PIN_EMERGENCIA,       LOW,  LOW,  0 }; // NC: LOW = normal, HIGH = emergencia

// Actualiza una entrada con antirrebote (misma lógica que en el mando).
void actualizarEntrada(EntradaFiltrada &f) {
  bool lectura = digitalRead(f.pin);                        // Leer el pin
  if (lectura != f.ultima) {                                // ¿Cambió respecto a la lectura anterior?
    f.ultima  = lectura;                                     // Recordarla
    f.tCambio = millis();                                    // Anotar cuándo cambió
  }
  if ((millis() - f.tCambio) >= TIEMPO_ANTIREBOTE_MS) {      // ¿Ya está estable el tiempo mínimo?
    f.estable = f.ultima;                                     // Aceptar el nuevo nivel
  }
}

}  // fin del namespace privado

void seguridadIniciar() {
  pinMode(PIN_SENSOR_SUPERIOR, INPUT);         // Entrada simple (la señal ya llega en 3.3V, ver config.h)
  pinMode(PIN_SENSOR_INFERIOR, INPUT);         // Idem
  pinMode(PIN_EMERGENCIA, INPUT_PULLUP);       // Pull-up: en reposo el contacto NC mantiene el pin en LOW
}

void seguridadActualizar() {
  actualizarEntrada(fSensorSup);               // Filtrar el sensor superior
  actualizarEntrada(fSensorInf);               // Filtrar el sensor inferior
  actualizarEntrada(fEmergencia);               // Filtrar la señal de emergencia
}

bool sensorSuperiorActivo() { return fSensorSup.estable == HIGH; }  // HIGH = detectó el pistón arriba
bool sensorInferiorActivo() { return fSensorInf.estable == HIGH; }  // HIGH = detectó el pistón abajo
bool emergenciaActiva()     { return fEmergencia.estable == HIGH; } // HIGH = contacto NC abierto = emergencia
