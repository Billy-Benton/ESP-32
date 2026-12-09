// =====================================================================
// ARCHIVO : MAESTRO/hmi.cpp
// PLACA   : MAESTRO
//
// ¿QUÉ HACE?  Muestra el estado del sistema:
//   - LED integrado: parpadea cuando el mando envía bien.
//   - Panel de texto en el Monitor Serie con modos y estado de cada módulo.
//   - Punto de enganche para el celular (pendiente).
// =====================================================================

#include "hmi.h"                               // Las declaraciones de este módulo
#include "config.h"                            // Pines y tiempos
#include "comunicacion.h"                      // Para consultar el estado de los esclavos

namespace {                                    // Privado de este archivo

uint32_t tUltimoPanel = 0;                     // Instante del último refresco del panel
uint32_t tUltimoLed   = 0;                     // Instante del último cambio del LED
bool     ledEncendido = false;                 // Estado actual del LED

// Convierte el número de modo del brazo en texto legible.
const char *nombreModoRobot(uint8_t m) {
  switch (m) {                                 // Elegir según el valor
    case MODO_ROBOT_DIRECTO:     return "1 DIRECTO";            // Joysticks -> servos
    case MODO_ROBOT_APRENDIZAJE: return "2 APRENDIZAJE A-B";    // Graba A y B, suelda
    case MODO_ROBOT_GUIADOR:     return "3 GUIADOR A-F";        // Graba 6 puntos
    case MODO_ROBOT_LIBRE:       return "4 LIBRE";              // Reservado
    default:                     return "0 SIN MODO";           // Al encender
  }
}

// Convierte el número de modo hidráulico en texto.
const char *nombreModoHid(uint8_t m) {
  switch (m) {                                 // Elegir según el valor
    case MODO_HID_TOTAL:    return "1 DESPLAZAMIENTO TOTAL";    // Automático hasta el sensor
    case MODO_HID_ABSOLUTO: return "2 CONTROL ABSOLUTO";        // Solo mientras se mantiene
    default:                return "0 SIN MODO";                // Al encender
  }
}

// Texto del estado del transporte.
const char *textoTransporte(uint8_t s) {
  switch (s) {
    case TRANS_AVANZA:     return "AVANZA";
    case TRANS_GIRA_IZQ:   return "GIRA IZQ";
    case TRANS_GIRA_DER:   return "GIRA DER";
    case TRANS_SIN_ENLACE: return "SIN ENLACE";
    default:               return "DETENIDO";
  }
}

// Texto del estado del robot.
const char *textoRobot(uint8_t s) {
  switch (s) {
    case ROB_DIRECTO:         return "DIRECTO";
    case ROB_APR_ESPERANDO_A: return "APR: guardar A";
    case ROB_APR_ESPERANDO_B: return "APR: guardar B";
    case ROB_APR_LISTO:       return "APR: listo (SWITCH 2)";
    case ROB_APR_SOLDANDO:    return "SOLDANDO";
    case ROB_GUI_GRABANDO:    return "GUIADOR: grabando";
    case ROB_GUI_ESPERA_PASO: return "GUIADOR: esperando paso";
    case ROB_GUI_MOVIENDO:    return "GUIADOR: moviendo";
    case ROB_LIBRE:           return "LIBRE";
    case ROB_PARADO:          return "PARADO";
    case ROB_REINICIANDO:     return "REINICIANDO";
    case ROB_SIN_ENLACE:      return "SIN ENLACE";
    default:                  return "SIN MODO";
  }
}

// Texto del estado hidráulico.
const char *textoHidraulico(uint8_t s) {
  switch (s) {
    case HID_REPOSO:          return "REPOSO";
    case HID_SUBIENDO:        return "SUBIENDO";
    case HID_BAJANDO:         return "BAJANDO";
    case HID_EMERGENCIA:      return "** EMERGENCIA **";
    case HID_PARANDO_ESPERA:  return "STOP: espera 3 s";
    case HID_BAJADA_LENTA:    return "STOP: bajada lenta";
    case HID_APAGANDO_ESPERA: return "STOP: apagando";
    case HID_FALLA_TIEMPO:    return "FALLA: tiempo excedido";
    case HID_SIN_ENLACE:      return "SIN ENLACE";
    default:                  return "APAGADO";
  }
}

// -------------------------------------------------------------------
// PUNTO DE ENGANCHE PARA EL CELULAR (PENDIENTE)
// Aquí se enviará el estado por Bluetooth LE o por una página web.
// Por ahora no hace nada; está vacío a propósito.
// -------------------------------------------------------------------
void hmiEnviarAlCelular(const PaqueteMando &p) {
  (void)p;                                     // Evita la advertencia de "variable sin usar"
}

// Imprime la línea de un módulo: su estado o "SIN SEÑAL".
void imprimirModulo(const __FlashStringHelper *titulo, uint8_t origen) {
  PaqueteEstado est;                           // Aquí se copiará el último estado
  uint32_t edad = 0;                           // Cuánto hace que llegó
  Serial.print(titulo);                        // Nombre del módulo
  if (!obtenerEstadoModulo(origen, est, edad) || edad > TIEMPO_MODULO_CONECTADO_MS) {
    Serial.println(F("SIN SENAL"));            // Nunca llegó nada, o llegó hace demasiado
    return;                                    // Nada más que mostrar
  }
  switch (origen) {                            // Mostrar el texto según el módulo
    case ORIGEN_TRANSPORTE: Serial.println(textoTransporte(est.estado)); break;
    case ORIGEN_ROBOT:      Serial.print(textoRobot(est.estado));
                            Serial.print(F(" | puntos: "));  Serial.print(est.datoA);
                            Serial.print(F(" | acople: "));  Serial.print(est.datoB ? F("SI") : F("NO"));
                            Serial.print(F(" | rele: "));    Serial.println(est.datoC ? F("ON") : F("OFF"));
                            break;
    case ORIGEN_HIDRAULICO: Serial.print(textoHidraulico(est.estado));
                            Serial.print(F(" | sup: "));     Serial.print(est.datoA ? F("SI") : F("NO"));
                            Serial.print(F(" | inf: "));     Serial.println(est.datoB ? F("SI") : F("NO"));
                            break;
  }
}

}  // fin del namespace privado

void hmiIniciar() {
  pinMode(PIN_LED_ESTADO, OUTPUT);             // El LED integrado es una salida
  digitalWrite(PIN_LED_ESTADO, LOW);           // Empieza apagado
}

void hmiActualizar(const EntradasMando &e, const PaqueteMando &p, bool envioOk) {
  uint32_t ahora = millis();                   // Hora actual en ms

  // ---- LED: parpadeo lento (500 ms) si todo va bien, rápido (100 ms) si falla el envío ----
  uint32_t periodo = envioOk ? 500 : 100;      // Elegir velocidad del parpadeo
  if (ahora - tUltimoLed >= periodo) {         // ¿Ya pasó el periodo?
    tUltimoLed = ahora;                        // Anotar este instante
    ledEncendido = !ledEncendido;              // Invertir el LED
    digitalWrite(PIN_LED_ESTADO, ledEncendido ? HIGH : LOW); // Aplicarlo
  }

  // ---- Panel en el Monitor Serie (cada INTERVALO_HMI_MS) ----
  if (ahora - tUltimoPanel < INTERVALO_HMI_MS) return;   // Todavía no toca refrescar
  tUltimoPanel = ahora;                        // Anotar el instante

  Serial.println(F("\n===== ARC WIRE-R CTRL-01 ====="));
  Serial.print(F("Modo brazo      : ")); Serial.println(nombreModoRobot(p.modoRobot));
  Serial.print(F("Modo hidraulico : ")); Serial.println(nombreModoHid(p.modoHidraulico));
  Serial.print(F("Velocidad (pot) : ")); Serial.print(e.velocidad); Serial.println(F(" %"));
  Serial.print(F("Joy1 X/Y        : ")); Serial.print(e.joy1X); Serial.print(F(" / ")); Serial.println(e.joy1Y);
  Serial.print(F("Joy2 X/Y        : ")); Serial.print(e.joy2X); Serial.print(F(" / ")); Serial.println(e.joy2Y);
  Serial.print(F("Envio ESP-NOW   : ")); Serial.println(envioOk ? F("OK") : F("ERROR"));
  imprimirModulo(F("Transporte      : "), ORIGEN_TRANSPORTE);
  imprimirModulo(F("Brazo robot     : "), ORIGEN_ROBOT);
  imprimirModulo(F("Hidraulico      : "), ORIGEN_HIDRAULICO);

  hmiEnviarAlCelular(p);                       // Enganche futuro para el celular
}
