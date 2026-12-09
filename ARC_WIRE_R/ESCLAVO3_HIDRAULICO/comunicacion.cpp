// =====================================================================
// ARCHIVO : ESCLAVO3_HIDRAULICO/comunicacion.cpp
// PLACA   : ESCLAVO 3 - Hidráulico
//
// ¿QUÉ HACE?  Idéntico en estructura al del Esclavo 1 (ver sus comentarios
//             detallados allá); aquí el origen que se reporta es ORIGEN_HIDRAULICO.
// =====================================================================

#include "comunicacion.h"                      // Las declaraciones de este módulo
#include "direcciones_mac.h"                   // Canal y dirección broadcast
#include <WiFi.h>                              // Wi-Fi en modo STA
#include <esp_now.h>                           // ESP-NOW
#include <esp_wifi.h>                          // Fijar el canal Wi-Fi

namespace {                                    // Privado de este archivo

PaqueteMando ultimoMando;                      // Copia del último paquete de mando válido
bool huboMandoNuevo = false;                   // true si llegó uno nuevo desde la última lectura
uint32_t tUltimoMando = 0;                     // Instante (ms) del último paquete válido
uint8_t secuenciaEnvioEstado = 0;              // Contador de paquetes de estado enviados

portMUX_TYPE candado = portMUX_INITIALIZER_UNLOCKED; // Protege las variables compartidas con el callback

void alRecibir(const esp_now_recv_info_t *info, const uint8_t *datos, int largo) {
  (void)info;                                              // No necesitamos la MAC de origen
  if (!esPaqueteMandoValido(datos, largo)) return;         // Descartar si no es nuestro paquete
  portENTER_CRITICAL(&candado);                            // Cerrar el candado
  memcpy(&ultimoMando, datos, sizeof(PaqueteMando));       // Guardar una copia
  tUltimoMando = millis();                                 // Anotar cuándo llegó
  huboMandoNuevo = true;                                   // Marcar que hay un paquete sin leer
  portEXIT_CRITICAL(&candado);                             // Abrir el candado
}

}  // fin del namespace privado

bool comunicacionIniciar() {
  WiFi.mode(WIFI_STA);                                     // Modo estación (requisito de ESP-NOW)
  WiFi.disconnect();                                       // Sin conectarse a ningún router
  esp_wifi_set_ps(WIFI_PS_NONE);                           // Sin ahorro de energía
  esp_wifi_set_channel(CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE); // Mismo canal que el maestro

  if (esp_now_init() != ESP_OK) {
    Serial.println(F("[COM] ERROR: no se pudo iniciar ESP-NOW"));
    return false;
  }
  esp_now_register_recv_cb(alRecibir);                     // Registrar el callback de recepción

  esp_now_peer_info_t peer = {};                           // Ficha del destinatario
  memcpy(peer.peer_addr, DIRECCION_BROADCAST, 6);          // Responder por broadcast
  peer.channel = 0;                                        // Canal actual
  peer.ifidx   = WIFI_IF_STA;                              // Interfaz de estación
  peer.encrypt = false;                                    // Sin cifrado
  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println(F("[COM] ERROR: no se pudo agregar el peer broadcast"));
    return false;
  }
  Serial.println(F("[COM] ESP-NOW listo"));
  return true;
}

bool hayMandoNuevo(PaqueteMando &copia) {
  bool hubo = false;                                       // Resultado a devolver
  portENTER_CRITICAL(&candado);                            // Cerrar el candado
  if (huboMandoNuevo) {                                    // ¿Hay un paquete sin leer?
    copia = ultimoMando;                                    // Copiarlo
    huboMandoNuevo = false;                                 // Marcarlo como leído
    hubo = true;                                            // Avisar que sí había uno nuevo
  }
  portEXIT_CRITICAL(&candado);                             // Abrir el candado
  return hubo;                                             // Informar el resultado
}

uint32_t milisegundosDesdeUltimoMando() {
  uint32_t resultado;                                      // Variable para el resultado
  portENTER_CRITICAL(&candado);                            // Cerrar el candado
  resultado = millis() - tUltimoMando;                      // Calcular el tiempo transcurrido
  portEXIT_CRITICAL(&candado);                             // Abrir el candado
  return resultado;                                        // Devolver el resultado
}

void enviarEstado(uint8_t estado, uint8_t datoA, uint8_t datoB, uint8_t datoC) {
  PaqueteEstado p;                                         // Armar el paquete de estado
  p.firma     = FIRMA_PAQUETE;                             // Cabecera: firma
  p.version   = VERSION_PROTOCOLO;                         // Cabecera: versión
  p.tipo      = MSG_ESTADO;                                // Cabecera: tipo de mensaje
  p.origen    = ORIGEN_HIDRAULICO;                         // Identifica a este módulo
  p.secuencia = secuenciaEnvioEstado++;                    // Numerar y avanzar
  p.estado    = estado;                                    // Estado actual (ver EstadoHidraulico)
  p.datoA     = datoA;                                     // Dato extra 1 (sensor superior)
  p.datoB     = datoB;                                     // Dato extra 2 (sensor inferior)
  p.datoC     = datoC;                                     // Dato extra 3 (emergencia)
  esp_now_send(DIRECCION_BROADCAST, (const uint8_t *)&p, sizeof(p)); // Enviar al maestro
}
