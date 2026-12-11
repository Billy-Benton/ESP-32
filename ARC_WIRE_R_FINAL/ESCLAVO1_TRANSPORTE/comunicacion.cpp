// =====================================================================
// ARCHIVO : ESCLAVO1_TRANSPORTE/comunicacion.cpp
// PLACA   : ESCLAVO 1 - Transporte
//
// ¿QUÉ HACE?  Recibe el PaqueteMando del maestro (por broadcast) y envía
//             de vuelta un PaqueteEstado. Es casi igual al mismo archivo
//             del maestro, pero "al revés": aquí se RECIBE el mando y se
//             ENVÍA el estado.
// =====================================================================

#include "comunicacion.h"                      // Las declaraciones de este módulo
#include "direcciones_mac.h"                   // Canal y dirección broadcast
#include <WiFi.h>                              // Wi-Fi en modo STA
#include <esp_now.h>                           // ESP-NOW
#include <esp_wifi.h>                          // Fijar el canal Wi-Fi

namespace {                                    // Privado de este archivo

PaqueteMando ultimoMando;                      // Copia del último paquete de mando válido recibido
bool huboMandoNuevo = false;                   // true si llegó uno nuevo desde la última lectura
uint32_t tUltimoMando = 0;                     // Instante (ms) del último paquete válido recibido
uint8_t secuenciaEnvioEstado = 0;              // Contador de paquetes de estado enviados

portMUX_TYPE candado = portMUX_INITIALIZER_UNLOCKED; // Protege las variables compartidas con el callback

// Callback de recepción (API del core 3.x: recibe esp_now_recv_info_t).
void alRecibir(const esp_now_recv_info_t *info, const uint8_t *datos, int largo) {
  (void)info;                                              // No necesitamos la MAC de origen
  if (!esPaqueteMandoValido(datos, largo)) return;         // Descartar si no es nuestro paquete de mando
  portENTER_CRITICAL(&candado);                            // Cerrar el candado
  memcpy(&ultimoMando, datos, sizeof(PaqueteMando));       // Guardar una copia
  tUltimoMando = millis();                                 // Anotar cuándo llegó
  huboMandoNuevo = true;                                   // Marcar que hay un paquete sin leer
  portEXIT_CRITICAL(&candado);                             // Abrir el candado
}

}  // fin del namespace privado

bool comunicacionIniciar() {
  WiFi.mode(WIFI_STA);                                     // ESP-NOW necesita el Wi-Fi en modo estación
  WiFi.disconnect();                                       // Sin conectarse a ningún router
  esp_wifi_set_ps(WIFI_PS_NONE);                           // Sin ahorro de energía: menor latencia
  esp_wifi_set_channel(CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE); // Mismo canal que el maestro

  if (esp_now_init() != ESP_OK) {                          // Iniciar ESP-NOW
    Serial.println(F("[COM] ERROR: no se pudo iniciar ESP-NOW"));
    return false;
  }
  esp_now_register_recv_cb(alRecibir);                     // Registrar la función que atiende la llegada

  esp_now_peer_info_t peer = {};                           // Ficha del destinatario (para responder)
  memcpy(peer.peer_addr, DIRECCION_BROADCAST, 6);          // Responder también por broadcast
  peer.channel = 0;                                        // Usar el canal actual
  peer.ifidx   = WIFI_IF_STA;                              // Interfaz de estación
  peer.encrypt = false;                                    // Sin cifrado
  if (esp_now_add_peer(&peer) != ESP_OK) {                 // Registrar el peer
    Serial.println(F("[COM] ERROR: no se pudo agregar el peer broadcast"));
    return false;
  }
  Serial.println(F("[COM] ESP-NOW listo"));
  return true;
}

bool hayMandoNuevo(PaqueteMando &copia) {
  bool hubo = false;                                       // Resultado a devolver
  portENTER_CRITICAL(&candado);                            // Cerrar el candado para leer con seguridad
  if (huboMandoNuevo) {                                    // ¿Llegó algo desde la última vez que se llamó?
    copia = ultimoMando;                                    // Copiar el paquete
    huboMandoNuevo = false;                                 // Marcar como "ya leído"
    hubo = true;                                            // Avisar que sí había un paquete nuevo
  }
  portEXIT_CRITICAL(&candado);                             // Abrir el candado
  return hubo;                                             // Informar el resultado
}

uint32_t milisegundosDesdeUltimoMando() {
  uint32_t resultado;                                      // Variable para el resultado
  portENTER_CRITICAL(&candado);                            // Cerrar el candado
  resultado = millis() - tUltimoMando;                      // Calcular cuánto tiempo pasó
  portEXIT_CRITICAL(&candado);                             // Abrir el candado
  return resultado;                                        // Devolver el resultado
}

void enviarEstado(uint8_t estado, uint8_t datoA, uint8_t datoB, uint8_t datoC) {
  PaqueteEstado p;                                         // Armar el paquete de estado
  p.firma     = FIRMA_PAQUETE;                             // Cabecera: firma
  p.version   = VERSION_PROTOCOLO;                         // Cabecera: versión
  p.tipo      = MSG_ESTADO;                                // Cabecera: tipo de mensaje
  p.origen    = ORIGEN_TRANSPORTE;                         // Identifica a este módulo
  p.secuencia = secuenciaEnvioEstado++;                    // Numerar y avanzar el contador
  p.estado    = estado;                                    // Estado actual (ver EstadoTransporte)
  p.datoA     = datoA;                                     // Dato extra 1
  p.datoB     = datoB;                                     // Dato extra 2
  p.datoC     = datoC;                                     // Dato extra 3
  esp_now_send(DIRECCION_BROADCAST, (const uint8_t *)&p, sizeof(p)); // Enviar al maestro (por broadcast)
}
