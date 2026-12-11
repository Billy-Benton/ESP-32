// =====================================================================
// PROYECTO : ARC WIRE-R CTRL-01
// ARCHIVO  : ESCLAVO1_TRANSPORTE/ESCLAVO1_TRANSPORTE.ino
// PLACA    : ESCLAVO 1 - Transporte - ESP32 WROOM-32
// CORE     : esp32 de Espressif 3.x   |   Placa: "ESP32 Dev Module"
//
// ¿QUÉ HACE ESTE PROGRAMA?
//   Recibe el paquete de mando (ESP-NOW) y mueve 2 motorreductores
//   (izquierdo y derecho) según los botones L2 y R2 y la velocidad
//   indicada por el potenciómetro 1 del mando. Si deja de recibir
//   señal, detiene los motores por seguridad.
// =====================================================================

#include "config.h"                  // Pines y ajustes
#include "protocolo.h"               // Formato de los paquetes
#include "comunicacion.h"            // ESP-NOW
#include "motores.h"                 // Control de los 2 motores

PaqueteMando mandoActual;            // Último paquete de mando recibido (se actualiza cuando llega uno nuevo)
uint32_t tUltimoParpadeo = 0;        // Para el parpadeo del LED
bool ledEncendido = false;           // Estado actual del LED
uint32_t tUltimoEstado = 0;          // Para enviar el estado cada cierto tiempo
const uint32_t INTERVALO_ESTADO_MS = 100; // Enviar el informe de estado 10 veces por segundo

void setup() {
  Serial.begin(BAUDIOS_SERIAL);      // Abrir el Monitor Serie
  delay(300);                        // Pausa para estabilizar el puerto USB
  Serial.println(F("\n[ESCLAVO1-TRANSPORTE] Iniciando..."));

  memset(&mandoActual, 0, sizeof(mandoActual)); // Empezar con el paquete en ceros (todo apagado)
  pinMode(PIN_LED_ESTADO, OUTPUT);              // LED de estado como salida
  motoresIniciar();                             // Configurar pines de motores y PWM
  if (!comunicacionIniciar()) {                 // Iniciar ESP-NOW
    Serial.println(F("[ESCLAVO1-TRANSPORTE] Fallo ESP-NOW. Reinicia la placa."));
  }
  Serial.println(F("[ESCLAVO1-TRANSPORTE] Listo."));
}

void loop() {
  // 1) Si llegó un paquete de mando nuevo, lo guardamos como "el actual"
  PaqueteMando recibido;                                 // Variable temporal para la lectura
  if (hayMandoNuevo(recibido)) {                         // ¿Había un paquete sin leer?
    mandoActual = recibido;                              // Sí: reemplazar el paquete actual
  }

  // 2) Revisar si la señal del mando sigue viva
  bool enlaceOk = (milisegundosDesdeUltimoMando() < TIEMPO_PERDIDA_ENLACE_MS);

  // 3) Mover los motores según L2, R2 y la velocidad
  motoresActualizar(mandoActual.btnL2 == 1, mandoActual.btnR2 == 1, mandoActual.velocidad, enlaceOk);

  // 4) Informar el estado al maestro, sin saturar la red (cada 100 ms)
  uint32_t ahora = millis();                             // Hora actual
  if (ahora - tUltimoEstado >= INTERVALO_ESTADO_MS) {    // ¿Ya toca informar?
    tUltimoEstado = ahora;                               // Anotar el instante
    uint8_t estado = motoresEstadoActual();              // Calcular el estado actual
    enviarEstado(estado, mandoActual.btnL2, mandoActual.btnR2, mandoActual.velocidad); // Enviar informe
  }

  // 5) LED: parpadeo lento si hay enlace, rápido si se perdió la señal
  uint32_t periodo = enlaceOk ? 500 : 100;               // Elegir velocidad del parpadeo
  if (ahora - tUltimoParpadeo >= periodo) {              // ¿Ya toca cambiar el LED?
    tUltimoParpadeo = ahora;                             // Anotar el instante
    ledEncendido = !ledEncendido;                        // Invertir el LED
    digitalWrite(PIN_LED_ESTADO, ledEncendido ? HIGH : LOW); // Aplicarlo
  }
}
