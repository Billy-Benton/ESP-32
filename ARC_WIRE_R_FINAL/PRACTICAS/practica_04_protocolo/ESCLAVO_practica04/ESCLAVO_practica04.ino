// =====================================================================
// PRACTICA 4 : Protocolo (enviar una struct completa) - ESCLAVO
// PLACA      : ESP32 WROOM-32 (la que hara de "ESCLAVO")
// PAREJA     : debes cargar MANDO_practica04 en OTRA placa
//
// ¿QUÉ APRENDES AQUÍ?
//   Recibir la struct completa, VALIDARLA (comprobar la firma antes de
//   confiar en los datos) y detectar el evento del clic comparando el
//   contador recibido contra el ultimo que vimos.
// =====================================================================

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#if !defined(ESP_ARDUINO_VERSION_MAJOR) || (ESP_ARDUINO_VERSION_MAJOR < 3)
  #error "Actualiza el core esp32 (Espressif Systems) a la version 3.x o superior."
#endif

const uint8_t CANAL_ESPNOW = 1;          // Debe coincidir con el MANDO

// ---------------------------------------------------------------------
// MISMA struct que en el MANDO. ¡Debe ser IDENTICA en ambos lados!
// Si cambias un campo aqui, debes cambiarlo tambien en el otro .ino.
// ---------------------------------------------------------------------
struct __attribute__((packed)) PaquetePractica4 {
  uint8_t  firma;
  uint8_t  velocidad;
  uint8_t  contadorClics;
};
const uint8_t FIRMA_PRACTICA4 = 0x44;    // Debe ser el MISMO valor que en el MANDO

volatile PaquetePractica4 ultimoPaquete = {0, 0, 0}; // Copia del ultimo paquete valido recibido
volatile bool huboPaqueteNuevo = false;               // true si llego uno que loop() todavia no proceso
portMUX_TYPE candado = portMUX_INITIALIZER_UNLOCKED;  // "Candado" para proteger el paquete compartido

uint8_t ultimoContadorVisto = 0;         // Memoria del contador de clics, para detectar el evento

// ---------------------------------------------------------------------
// CALLBACK DE RECEPCION
// ---------------------------------------------------------------------
void alRecibirDatos(const esp_now_recv_info_t *info, const uint8_t *datos, int largo) {
  (void)info;                                           // No lo usamos en esta practica
  if (largo != sizeof(PaquetePractica4)) return;        // ¿El tamano no coincide? -> no es nuestro paquete
  const PaquetePractica4 *p = (const PaquetePractica4 *)datos; // Interpretar los bytes recibidos como nuestra struct
  if (p->firma != FIRMA_PRACTICA4) return;              // ¿La firma no coincide? -> descartar (no es confiable)

  portENTER_CRITICAL(&candado);                         // Cerrar el candado antes de tocar la variable compartida
  memcpy((void *)&ultimoPaquete, p, sizeof(PaquetePractica4)); // Copiar el paquete completo y validado
  huboPaqueteNuevo = true;                               // Avisar a loop() que hay algo nuevo para procesar
  portEXIT_CRITICAL(&candado);                          // Abrir el candado
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== PRACTICA 4: Protocolo (ESCLAVO) ==="));

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE);
  esp_now_init();
  esp_now_register_recv_cb(alRecibirDatos);

  Serial.println(F("Listo. Esperando paquetes del mando..."));
}

void loop() {
  bool hayAlgoNuevo = false;             // ¿Llego un paquete que todavia no mostramos?
  PaquetePractica4 copia;                 // Aqui copiaremos el paquete, para trabajar fuera del candado

  portENTER_CRITICAL(&candado);          // Cerrar el candado para leer con seguridad
  if (huboPaqueteNuevo) {                // ¿El callback marco que hay algo nuevo?
    copia = *(PaquetePractica4 *)&ultimoPaquete; // Copiarlo a nuestra variable local
    huboPaqueteNuevo = false;             // Marcar como "ya procesado"
    hayAlgoNuevo = true;                  // Recordar que debemos mostrarlo
  }
  portEXIT_CRITICAL(&candado);           // Abrir el candado

  if (hayAlgoNuevo) {                     // Si llego un paquete nuevo...
    Serial.print(F("Velocidad recibida: "));
    Serial.print(copia.velocidad);
    Serial.println(F(" %"));

    // DETECCION DEL EVENTO: comparamos el contador recibido con el ultimo que vimos.
    if (copia.contadorClics != ultimoContadorVisto) {   // ¿Cambio desde la ultima vez?
      ultimoContadorVisto = copia.contadorClics;         // Recordar el nuevo valor
      Serial.println(F(">>> EVENTO: se detecto un clic nuevo en el mando!"));
    }
  }
}

// =====================================================================
// QUE SE SIMPLIFICO (comparado con el proyecto final):
//   - Aqui solo se valida la "firma"; en protocolo.h tambien se valida
//     "version" y "tipo" (MSG_MANDO vs MSG_ESTADO), porque alli circulan
//     2 tipos de paquete distintos (mando y estado) por la misma red.
//   - No hay "secuencia" para contar paquetes perdidos (se agrega en el
//     proyecto final dentro de PaqueteMando).
// =====================================================================
