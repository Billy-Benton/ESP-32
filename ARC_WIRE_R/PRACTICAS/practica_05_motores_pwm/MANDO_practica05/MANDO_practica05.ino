// =====================================================================
// PRACTICA 5 : Motores con PWM - MANDO
// PLACA      : ESP32 WROOM-32 (la que hara de "MANDO")
// PAREJA     : debes cargar ESCLAVO_practica05 en OTRA placa
// NECESITAS  : 1 potenciometro, 2 pulsadores (L2 y R2)
//
// ¿QUÉ APRENDES AQUÍ?
//   Nada nuevo de comunicacion (ya lo viste en la practica 4): este
//   mando solo envia 2 botones + 1 velocidad. Lo nuevo esta en el
//   ESCLAVO de esta practica: alli se aprende PWM para motores.
// =====================================================================

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

const uint8_t PIN_POT1 = 36;             // Potenciometro: velocidad de los motores
const uint8_t PIN_L2    = 26;            // Pulsador L2: motor izquierdo
const uint8_t PIN_R2    = 27;            // Pulsador R2: motor derecho
const uint8_t CANAL_ESPNOW = 1;
uint8_t direccionBroadcast[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

// Paquete simple: solo lo que el esclavo de motores necesita.
struct __attribute__((packed)) PaquetePractica5 {
  uint8_t firma;
  uint8_t btnL2;        // 1 = presionado
  uint8_t btnR2;        // 1 = presionado
  uint8_t velocidad;    // 0..100 %
};
const uint8_t FIRMA_PRACTICA5 = 0x55;

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== PRACTICA 5: Motores PWM (MANDO) ==="));

  pinMode(PIN_L2, INPUT_PULLUP);          // Pulsadores con pull-up: presionado = LOW
  pinMode(PIN_R2, INPUT_PULLUP);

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

  Serial.println(F("Listo. Manten L2 y/o R2 presionados para mover los motores."));
}

void loop() {
  static uint32_t tUltimoEnvio = 0;       // Recordado entre llamadas a loop()
  uint32_t ahora = millis();
  if (ahora - tUltimoEnvio >= 50) {       // Enviar 20 veces por segundo (suficiente para motores)
    tUltimoEnvio = ahora;

    PaquetePractica5 p;
    p.firma = FIRMA_PRACTICA5;
    p.btnL2 = (digitalRead(PIN_L2) == LOW) ? 1 : 0;   // LOW (por el pull-up) = presionado
    p.btnR2 = (digitalRead(PIN_R2) == LOW) ? 1 : 0;
    int potCrudo = analogRead(PIN_POT1);
    p.velocidad = map(potCrudo, 0, 4095, 0, 100);      // Convertir a 0..100 %

    esp_now_send(direccionBroadcast, (uint8_t *)&p, sizeof(p));
  }
}
