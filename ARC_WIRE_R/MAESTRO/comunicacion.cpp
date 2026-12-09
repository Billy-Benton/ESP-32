// =====================================================================
// ARCHIVO : MAESTRO/comunicacion.cpp
// PLACA   : MAESTRO
//
// ¿QUÉ HACE?  Implementa el envío y la recepción ESP-NOW del mando.
//
// CONCEPTOS QUE ENSEÑA:
//   1. ESP-NOW necesita el Wi-Fi encendido (modo STA), aunque no se conecte a ningún router.
//   2. Registrar un "peer" (destinatario). Aquí el destinatario es el broadcast.
//   3. Callback: función que el sistema llama SOLA cuando llega un mensaje.
//   4. Sección crítica: proteger datos compartidos entre el callback (otra tarea) y el loop.
//   5. API del CORE 3.x: el callback recibe "const esp_now_recv_info_t *info".
// =====================================================================

#include "comunicacion.h"                      // Las declaraciones de este módulo
#include "config.h"                            // Ajustes del mando
#include "direcciones_mac.h"                   // Canal y dirección broadcast
#include <WiFi.h>                              // Para encender el Wi-Fi en modo STA
#include <esp_now.h>                           // Funciones de ESP-NOW
#include <esp_wifi.h>                          // Funciones de bajo nivel del Wi-Fi (canal, ahorro de energía)

namespace {                                    // Todo lo de aquí es privado de este archivo

PaqueteEstado ultimoEstado[4];                 // Último estado de cada módulo (se usan los índices 1, 2 y 3)
uint32_t tUltimaRecepcion[4] = {0, 0, 0, 0};   // Instante (ms) en que llegó cada uno
bool recibidoAlgunaVez[4] = {false, false, false, false}; // ¿Ya llegó al menos un paquete de ese módulo?
uint8_t secuenciaEnvio = 0;                    // Contador de paquetes enviados (da la vuelta en 255)

// "Candado" para que el loop y el callback no lean/escriban a la vez el mismo dato.
portMUX_TYPE candado = portMUX_INITIALIZER_UNLOCKED;

// ---------------------------------------------------------------------
// CALLBACK DE RECEPCIÓN (core 3.x)
// El sistema la llama automáticamente cuando llega un paquete ESP-NOW.
//   info  : datos de quién lo envió (MAC, etc.). Aquí no lo necesitamos.
//   datos : los bytes recibidos
//   largo : cuántos bytes llegaron
// IMPORTANTE: debe ser rápida; no uses delay() ni imprimas aquí.
// ---------------------------------------------------------------------
void alRecibir(const esp_now_recv_info_t *info, const uint8_t *datos, int largo) {
  (void)info;                                              // Indicamos que no usamos "info" a propósito
  if (!esPaqueteEstadoValido(datos, largo)) return;        // Si no es un paquete nuestro, ignorarlo
  const PaqueteEstado *p = (const PaqueteEstado *)datos;   // Ver los bytes como PaqueteEstado
  if (p->origen < 1 || p->origen > 3) return;              // El origen debe ser 1, 2 o 3
  portENTER_CRITICAL(&candado);                            // Cerrar el candado: nadie más toca los datos
  memcpy(&ultimoEstado[p->origen], p, sizeof(PaqueteEstado)); // Guardar una copia del paquete
  tUltimaRecepcion[p->origen] = millis();                  // Anotar cuándo llegó
  recibidoAlgunaVez[p->origen] = true;                     // Marcar que ya hubo comunicación con ese módulo
  portEXIT_CRITICAL(&candado);                             // Abrir el candado
}

}  // fin del namespace privado

// =====================================================================
// FUNCIONES PÚBLICAS
// =====================================================================

bool comunicacionIniciar() {
  WiFi.mode(WIFI_STA);                                     // Wi-Fi en modo estación (requisito de ESP-NOW)
  WiFi.disconnect();                                       // No queremos conectarnos a ningún router
  esp_wifi_set_ps(WIFI_PS_NONE);                           // Desactivar ahorro de energía: menor latencia
  if (esp_wifi_set_channel(CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE) != ESP_OK) { // Fijar el canal común
    Serial.println(F("[COM] Aviso: no se pudo fijar el canal (se usara el actual)")); // Solo advertir
  }

  Serial.print(F("[COM] MAC de este mando: "));            // Informativo: la MAC propia
  Serial.println(WiFi.macAddress());                       // Se imprime en el Monitor Serie

  if (esp_now_init() != ESP_OK) {                          // Iniciar ESP-NOW; ESP_OK = todo bien
    Serial.println(F("[COM] ERROR: no se pudo iniciar ESP-NOW")); // Informar el fallo
    return false;                                          // Salir indicando error
  }

  esp_now_register_recv_cb(alRecibir);                     // Decir: "cuando llegue algo, llama a alRecibir"

  esp_now_peer_info_t peer = {};                           // Ficha del destinatario, toda en ceros
  memcpy(peer.peer_addr, DIRECCION_BROADCAST, 6);          // Dirección: broadcast (todos)
  peer.channel = 0;                                        // 0 = usar el canal actual
  peer.ifidx   = WIFI_IF_STA;                              // Usar la interfaz de estación
  peer.encrypt = false;                                    // Sin cifrado (el broadcast no lo permite)
  if (esp_now_add_peer(&peer) != ESP_OK) {                 // Registrar el destinatario
    Serial.println(F("[COM] ERROR: no se pudo agregar el peer broadcast")); // Informar el fallo
    return false;                                          // Salir indicando error
  }

  Serial.println(F("[COM] ESP-NOW listo"));                // Todo correcto
  return true;                                             // Éxito
}

bool enviarMando(PaqueteMando &paquete) {
  paquete.firma     = FIRMA_PAQUETE;                       // Cabecera: firma
  paquete.version   = VERSION_PROTOCOLO;                   // Cabecera: versión
  paquete.tipo      = MSG_MANDO;                           // Cabecera: tipo de mensaje
  paquete.secuencia = secuenciaEnvio++;                    // Numerar el paquete y avanzar el contador

  // Enviar a la dirección broadcast. El resultado ESP_OK solo significa "ESP-NOW lo aceptó".
  esp_err_t resultado = esp_now_send(DIRECCION_BROADCAST, (const uint8_t *)&paquete, sizeof(PaqueteMando));
  return (resultado == ESP_OK);                            // true si fue aceptado
}

bool obtenerEstadoModulo(uint8_t origen, PaqueteEstado &copia, uint32_t &edadMs) {
  if (origen < 1 || origen > 3) return false;              // Origen inválido
  bool hayDato = false;                                    // Resultado a devolver
  portENTER_CRITICAL(&candado);                            // Cerrar el candado para leer con seguridad
  hayDato = recibidoAlgunaVez[origen];                     // ¿Ya llegó algo de este módulo?
  if (hayDato) {                                           // Si sí...
    copia  = ultimoEstado[origen];                         // ...copiar el último paquete
    edadMs = millis() - tUltimaRecepcion[origen];          // ...y calcular cuánto hace que llegó
  }
  portEXIT_CRITICAL(&candado);                             // Abrir el candado
  return hayDato;                                          // Informar si hubo dato
}
