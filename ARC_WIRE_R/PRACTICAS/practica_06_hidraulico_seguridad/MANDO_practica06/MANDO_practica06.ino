// =====================================================================
// PRACTICA 6 : Hidraulico y seguridad - MANDO
// PLACA      : ESP32 WROOM-32 (la que hara de "MANDO")
// PAREJA     : debes cargar ESCLAVO_practica06 en OTRA placa
// NECESITAS  : 2 pulsadores (L1 sube, R1 baja)
//
// RECORDATORIO: L1/R1 (hidraulico) son botones DISTINTOS de L2/R2
// (motores, practica 5). En el mando real son 4 botones fisicos.
// =====================================================================

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

const uint8_t PIN_L1 = 23;               // Sube el piston
const uint8_t PIN_R1 = 25;               // Baja el piston
const uint8_t CANAL_ESPNOW = 1;
uint8_t direccionBroadcast[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

struct __attribute__((packed)) PaquetePractica6 {
  uint8_t firma;
  uint8_t btnL1;      // 1 = presionado (sube)
  uint8_t btnR1;      // 1 = presionado (baja)
};
const uint8_t FIRMA_PRACTICA6 = 0x66;

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== PRACTICA 6: Hidraulico (MANDO) ==="));

  pinMode(PIN_L1, INPUT_PULLUP);
  pinMode(PIN_R1, INPUT_PULLUP);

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

  Serial.println(F("Listo. Manten L1 (sube) o R1 (baja) presionado."));
}

void loop() {
  static uint32_t tUltimoEnvio = 0;
  uint32_t ahora = millis();
  if (ahora - tUltimoEnvio >= 50) {
    tUltimoEnvio = ahora;
    PaquetePractica6 p;
    p.firma = FIRMA_PRACTICA6;
    p.btnL1 = (digitalRead(PIN_L1) == LOW) ? 1 : 0;
    p.btnR1 = (digitalRead(PIN_R1) == LOW) ? 1 : 0;
    esp_now_send(direccionBroadcast, (uint8_t *)&p, sizeof(p));
  }
}
