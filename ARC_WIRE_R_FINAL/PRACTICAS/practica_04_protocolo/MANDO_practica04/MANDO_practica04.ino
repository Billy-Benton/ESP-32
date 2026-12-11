// =====================================================================
// PRACTICA 4 : Protocolo (enviar una struct completa) - MANDO
// PLACA      : ESP32 WROOM-32 (la que hara de "MANDO")
// PAREJA     : debes cargar ESCLAVO_practica04 en OTRA placa
// NECESITAS  : 1 potenciometro, 1 pulsador
//
// ¿QUÉ APRENDES AQUÍ?
//   En la practica 3 enviamos UN SOLO numero. Aqui enviamos VARIOS
//   datos JUNTOS, agrupados en una "struct" (como una caja con varios
//   compartimentos). Esto es exactamente lo que hace el proyecto final
//   con PaqueteMando (ver COMUN/protocolo.h), solo que mas simple.
//
//   Tambien aprendes el truco de los "CONTADORES DE EVENTOS": en vez
//   de enviar "se hizo clic" (que dura un instante y se puede perder),
//   enviamos un NUMERO que sube con cada clic. El otro lado detecta el
//   clic comparando "¿cambio el numero desde la ultima vez?".
// =====================================================================

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#if !defined(ESP_ARDUINO_VERSION_MAJOR) || (ESP_ARDUINO_VERSION_MAJOR < 3)
  #error "Actualiza el core esp32 (Espressif Systems) a la version 3.x o superior."
#endif

const uint8_t PIN_POT1   = 36;           // Potenciometro de prueba
const uint8_t PIN_BOTON1 = 18;           // Pulsador de prueba
const uint8_t CANAL_ESPNOW = 1;          // Debe coincidir con el ESCLAVO
uint8_t direccionBroadcast[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

// ---------------------------------------------------------------------
// LA "STRUCT": nuestro paquete de datos. Agrupa varios campos en UN
// SOLO bloque de memoria, que se puede enviar entero de una sola vez.
// "packed" evita que el compilador meta espacios vacios entre campos,
// para que el ESCLAVO reciba EXACTAMENTE los mismos bytes.
// ---------------------------------------------------------------------
struct __attribute__((packed)) PaquetePractica4 {
  uint8_t  firma;           // Numero fijo para reconocer que el paquete es nuestro (no de otro dispositivo)
  uint8_t  velocidad;       // 0..100 : lo que mide el potenciometro
  uint8_t  contadorClics;   // Sube de a 1 cada vez que se presiona el boton (ver explicacion arriba)
};
const uint8_t FIRMA_PRACTICA4 = 0x44;    // 0x44 = 'D' en ASCII; podria ser cualquier numero acordado entre las 2 placas

uint8_t contadorClics = 0;               // Nuestra cuenta de clics (crece, nunca se reinicia a mano)
bool    ultimaLecturaBoton = HIGH;       // Para detectar el flanco (el instante justo en que se presiona)
uint32_t tUltimoEnvio = 0;               // Para enviar a ritmo constante

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== PRACTICA 4: Protocolo (MANDO) ==="));

  pinMode(PIN_BOTON1, INPUT_PULLUP);      // Pulsador con pull-up interno

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE);
  esp_now_init();

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, direccionBroadcast, 6);
  peer.channel = 0;
  peer.ifidx   = WIFI_IF_STA;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  Serial.println(F("Listo. Mueve el potenciometro y presiona el boton."));
}

void loop() {
  // ---- Detectar el CLIC del boton (sin antirrebote completo, para no repetir la practica 2) ----
  bool lecturaActual = digitalRead(PIN_BOTON1);           // Leer el pin ahora
  if (lecturaActual == LOW && ultimaLecturaBoton == HIGH) { // ¿Justo paso de suelto a presionado?
    contadorClics++;                                       // Si: subir el contador de eventos
    Serial.print(F(">>> Clic! Contador ahora en: "));
    Serial.println(contadorClics);
  }
  ultimaLecturaBoton = lecturaActual;                      // Recordar esta lectura para la proxima vuelta

  // ---- Armar y enviar el paquete, 10 veces por segundo ----
  uint32_t ahora = millis();
  if (ahora - tUltimoEnvio >= 100) {                        // Cada 100 ms = 10 veces por segundo
    tUltimoEnvio = ahora;

    PaquetePractica4 paquete;                               // Crear el paquete (la "caja" con los datos)
    paquete.firma = FIRMA_PRACTICA4;                         // Rellenar la firma
    int potCrudo = analogRead(PIN_POT1);                     // Leer el potenciometro (0..4095)
    paquete.velocidad = map(potCrudo, 0, 4095, 0, 100);      // Convertir a 0..100 % y guardarlo
    paquete.contadorClics = contadorClics;                   // Guardar el contador de clics actual

    // Enviamos la DIRECCION de la struct (&paquete) convertida a bytes, y su tamano con sizeof().
    esp_now_send(direccionBroadcast, (uint8_t *)&paquete, sizeof(paquete));
  }
}

// =====================================================================
// QUE SE SIMPLIFICO (comparado con el proyecto final):
//   - Esta struct tiene 3 campos; PaqueteMando (COMUN/protocolo.h) tiene
//     20 campos, pero la IDEA es identica: una struct con firma y datos.
//   - Aqui no se valida version de protocolo, solo la firma.
//   - El boton no tiene antirrebote con tiempo (ver practica 2); se dejo
//     asi para que el foco de esta practica sea el envio de la struct.
// =====================================================================
