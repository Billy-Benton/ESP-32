// =====================================================================
// PROYECTO : ARC WIRE-R CTRL-01
// ARCHIVO  : ESCLAVO3_HIDRAULICO/ESCLAVO3_HIDRAULICO.ino
// PLACA    : ESCLAVO 3 - Hidráulico - ESP32 WROOM-32
// CORE     : esp32 de Espressif 3.x   |   Placa: "ESP32 Dev Module"
//
// ¿QUÉ HACE ESTE PROGRAMA?
//   Controla el pistón hidráulico (2 solenoides) con 2 modos, respeta
//   los sensores inductivos, y da MÁXIMA prioridad a la emergencia
//   externa y a la pérdida de señal del mando. Toda la lógica vive en
//   pistones.cpp; aquí solo se arma el ciclo principal.
// =====================================================================

#include "config.h"                  // Pines y ajustes
#include "protocolo.h"               // Formato de los paquetes
#include "comunicacion.h"            // ESP-NOW
#include "pistones.h"                // Máquina de estados del pistón
#include "seguridad.h"               // Lectura de sensores y emergencia (para armar el informe de estado)

PaqueteMando mandoActual;            // Último paquete de mando recibido
uint32_t tUltimoParpadeo = 0;        // Para el parpadeo del LED
bool ledEncendido = false;           // Estado actual del LED
uint32_t tUltimoEstado = 0;          // Para enviar el estado cada cierto tiempo
const uint32_t INTERVALO_ESTADO_MS = 100; // Enviar el informe de estado 10 veces por segundo

void setup() {
  Serial.begin(BAUDIOS_SERIAL);      // Abrir el Monitor Serie
  delay(300);                        // Pausa para estabilizar el puerto USB
  Serial.println(F("\n[ESCLAVO3-HIDRAULICO] Iniciando..."));

  memset(&mandoActual, 0, sizeof(mandoActual)); // Empezar con el paquete en ceros
  pinMode(PIN_LED_ESTADO, OUTPUT);              // LED de estado como salida
  pistonesIniciar();                            // Configurar pines, sensores y estado inicial
  if (!comunicacionIniciar()) {                 // Iniciar ESP-NOW
    Serial.println(F("[ESCLAVO3-HIDRAULICO] Fallo ESP-NOW. Reinicia la placa."));
  }
  Serial.println(F("[ESCLAVO3-HIDRAULICO] Listo."));
}

void loop() {
  // 1) Si llegó un paquete de mando nuevo, lo guardamos como "el actual"
  PaqueteMando recibido;                                 // Variable temporal para la lectura
  if (hayMandoNuevo(recibido)) {                         // ¿Había un paquete sin leer?
    mandoActual = recibido;                              // Sí: reemplazar el paquete actual
  }

  // 2) Revisar si la señal del mando sigue viva
  bool enlaceOk = (milisegundosDesdeUltimoMando() < TIEMPO_PERDIDA_ENLACE_MS);

  // 3) Actualizar la máquina de estados del pistón
  //    Recordatorio: L1 = sube (btnL1), R1 = baja (btnR1). Ver config.h.
  pistonesActualizar(mandoActual.modoHidraulico,
                     mandoActual.btnL1 == 1,
                     mandoActual.btnR1 == 1,
                     mandoActual.evStopHidraulico,
                     enlaceOk);

  // 4) Informar el estado al maestro
  uint32_t ahora = millis();                             // Hora actual
  if (ahora - tUltimoEstado >= INTERVALO_ESTADO_MS) {    // ¿Ya toca informar?
    tUltimoEstado = ahora;                               // Anotar el instante
    uint8_t estado = pistonesEstadoActual();             // Estado actual de la máquina
    enviarEstado(estado, sensorSuperiorActivo(), sensorInferiorActivo(), emergenciaActiva()); // Enviar informe
  }

  // 5) LED: parpadeo lento si hay enlace, rápido si se perdió la señal
  uint32_t periodo = enlaceOk ? 500 : 100;               // Elegir velocidad del parpadeo
  if (ahora - tUltimoParpadeo >= periodo) {              // ¿Ya toca cambiar el LED?
    tUltimoParpadeo = ahora;                             // Anotar el instante
    ledEncendido = !ledEncendido;                        // Invertir el LED
    digitalWrite(PIN_LED_ESTADO, ledEncendido ? HIGH : LOW); // Aplicarlo
  }
}
