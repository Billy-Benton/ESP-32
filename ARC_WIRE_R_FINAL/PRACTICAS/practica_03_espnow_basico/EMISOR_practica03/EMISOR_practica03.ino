// =====================================================================
// PRACTICA 3 : ESP-NOW basico - EMISOR
// PLACA      : ESP32 WROOM-32 (la que hara de "EMISOR")
// PAREJA     : debes cargar RECEPTOR_practica03 en OTRA placa
//
// ¿QUÉ APRENDES AQUÍ?
//   Lo MINIMO para que 2 ESP32 se hablen por ESP-NOW: encender el
//   Wi-Fi en modo estacion, iniciar ESP-NOW, registrar un "peer" (a
//   quien le hablamos) y enviar un numero. Esto es el corazon de TODA
//   la comunicacion del proyecto (mando <-> esclavos).
//
// ¿POR QUE "BROADCAST"?
//   FF:FF:FF:FF:FF:FF significa "para cualquiera que este escuchando".
//   Asi no necesitas saber la direccion MAC de la otra placa: mas
//   facil para empezar a aprender. El proyecto final usa el mismo truco.
// =====================================================================

#include <WiFi.h>               // Para encender el Wi-Fi en modo estacion (ESP-NOW lo necesita)
#include <esp_now.h>             // Funciones de ESP-NOW
#include <esp_wifi.h>            // Para fijar el canal Wi-Fi manualmente

// Verificacion de que el core instalado es el 3.x (el que usa este proyecto)
#if !defined(ESP_ARDUINO_VERSION_MAJOR) || (ESP_ARDUINO_VERSION_MAJOR < 3)
  #error "Actualiza el core esp32 (Espressif Systems) a la version 3.x o superior en el Gestor de tarjetas."
#endif

const uint8_t CANAL_ESPNOW = 1;                     // Canal Wi-Fi: debe ser IGUAL en el emisor y el receptor
// Direccion especial de "broadcast": enviar a TODOS los que escuchen este canal.
uint8_t direccionBroadcast[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

uint32_t contador = 0;           // Numero que vamos a enviar; sube de 1 en 1
uint32_t tUltimoEnvio = 0;       // Instante (ms) del ultimo envio

void setup() {
  Serial.begin(115200);                   // Abrir el Monitor Serie
  delay(300);                             // Esperar a que el puerto USB se estabilice
  Serial.println(F("\n=== PRACTICA 3: ESP-NOW basico (EMISOR) ==="));

  WiFi.mode(WIFI_STA);                    // ESP-NOW exige el Wi-Fi en modo "estacion" (STA)
  WiFi.disconnect();                      // No nos conectamos a ningun router; solo usamos el radio Wi-Fi
  esp_wifi_set_channel(CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE); // Fijar el canal (debe coincidir con el receptor)

  Serial.print(F("Mi direccion MAC es: "));
  Serial.println(WiFi.macAddress());      // Informativo: cada placa tiene una MAC distinta

  if (esp_now_init() != ESP_OK) {         // Iniciar el servicio ESP-NOW; ESP_OK = exito
    Serial.println(F("ERROR: no se pudo iniciar ESP-NOW"));
    return;                               // Si falla, no seguimos configurando (pero el programa no se detiene)
  }

  esp_now_peer_info_t peer = {};          // Ficha de "a quien le voy a hablar" (empieza toda en ceros)
  memcpy(peer.peer_addr, direccionBroadcast, 6); // Copiar la direccion de broadcast dentro de la ficha
  peer.channel = 0;                       // 0 = usar el canal que ya configuramos arriba
  peer.ifidx   = WIFI_IF_STA;             // Usar la interfaz de Wi-Fi en modo estacion
  peer.encrypt = false;                   // Sin cifrado (el broadcast no lo permite)
  esp_now_add_peer(&peer);                // Registrar a "todos" como destinatario valido

  Serial.println(F("Listo. Enviando un numero cada segundo..."));
}

void loop() {
  uint32_t ahora = millis();
  if (ahora - tUltimoEnvio >= 1000) {      // ¿Ya paso 1 segundo desde el ultimo envio?
    tUltimoEnvio = ahora;                  // Anotar este instante
    contador++;                            // Subir el numero que vamos a mandar

    // esp_now_send(direccion destino, puntero a los datos, cuantos bytes son)
    esp_err_t resultado = esp_now_send(direccionBroadcast, (uint8_t *)&contador, sizeof(contador));

    Serial.print(F("Enviado: "));
    Serial.print(contador);
    Serial.println((resultado == ESP_OK) ? F("  (aceptado por ESP-NOW)") : F("  (ERROR al enviar)"));
  }
}

// =====================================================================
// QUE SE SIMPLIFICO (comparado con el proyecto final):
//   - Aqui se envia un solo numero (4 bytes); en el proyecto final se
//     envia una struct con muchos campos a la vez (ver practica 4).
//   - No hay "firma" ni "version" para validar que el paquete es
//     nuestro: cualquier numero que llegue se acepta. El proyecto final
//     valida eso en protocolo.h (esPaqueteMandoValido).
//   - No se revisa si se perdio la señal (eso aparece desde la practica 5).
// =====================================================================
