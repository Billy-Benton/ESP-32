// =====================================================================
// PROYECTO : ARC WIRE-R CTRL-01
// ARCHIVO  : MAESTRO/MAESTRO.ino
// PLACA    : MAESTRO (el mando a distancia) - ESP32 WROOM-32
// CORE     : esp32 de Espressif 3.x   |   Placa: "ESP32 Dev Module"
//
// ¿QUÉ HACE ESTE PROGRAMA?
//   Lee los joysticks, potenciómetro y pulsadores, y envía 50 veces por
//   segundo un paquete ESP-NOW a los 3 esclavos. Este archivo solo
//   "cuenta la historia"; el detalle vive en los demás archivos:
//
//     entradas.cpp      -> lee los controles físicos
//     modos.cpp         -> decide modos, STOP/RESET y contadores
//     comunicacion.cpp  -> ESP-NOW (enviar / recibir)
//     hmi.cpp           -> LED y panel en el Monitor Serie
//     config.h          -> pines y ajustes
// =====================================================================

#include "config.h"                  // Pines y ajustes
#include "protocolo.h"               // Formato de los paquetes
#include "entradas.h"                // Lectura de controles
#include "modos.h"                   // Lógica de modos
#include "comunicacion.h"            // ESP-NOW
#include "hmi.h"                     // Panel de estado

EntradasMando entradas;              // Aquí se guarda la "foto" de los controles en cada vuelta
PaqueteMando  paquete;               // Paquete que se enviará a los esclavos
uint32_t      tUltimoEnvio = 0;      // Instante del último envío (ms)
bool          ultimoEnvioOk = false; // Resultado del último envío

// setup() se ejecuta UNA sola vez al encender o resetear la placa.
void setup() {
  Serial.begin(BAUDIOS_SERIAL);      // Abrir el Monitor Serie
  delay(300);                        // Pequeña pausa para que el puerto USB se estabilice
  Serial.println(F("\n[MAESTRO] Iniciando ARC WIRE-R CTRL-01...")); // Mensaje de bienvenida

  memset(&paquete, 0, sizeof(paquete)); // Dejar todo el paquete en cero (valores seguros)
  hmiIniciar();                      // Preparar el LED
  entradasIniciar();                 // Configurar pines y calibrar joysticks (¡no los muevas!)
  modosIniciar();                    // Empezar sin modo
  if (!comunicacionIniciar()) {      // Iniciar ESP-NOW
    Serial.println(F("[MAESTRO] Fallo ESP-NOW. Reinicia la placa.")); // Avisar si falló
  }
  Serial.println(F("[MAESTRO] Listo."));
}

// loop() se repite sin parar mientras la placa tenga energía.
void loop() {
  entradasLeer(entradas);                    // 1. ¿Qué tocó el usuario?
  modosActualizar(entradas, paquete);        // 2. Decidir modos y rellenar el paquete

  uint32_t ahora = millis();                 // 3. Hora actual
  if (ahora - tUltimoEnvio >= INTERVALO_ENVIO_MS) {   // ¿Ya toca enviar?
    tUltimoEnvio  = ahora;                   //    Anotar el instante
    ultimoEnvioOk = enviarMando(paquete);    //    4. Enviar el paquete a los esclavos
  }

  hmiActualizar(entradas, paquete, ultimoEnvioOk);    // 5. Mostrar el estado
}
