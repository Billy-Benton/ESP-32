// =====================================================================
// PRACTICA 7 : Servos en modo directo - MANDO
// PLACA      : ESP32 WROOM-32 (la que hara de "MANDO")
// PAREJA     : debes cargar ESCLAVO_practica07 en OTRA placa
// NECESITAS  : 2 joysticks (4 ejes), 1 potenciometro (velocidad)
// =====================================================================

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

const uint8_t PIN_JOY1_X = 34;           // Base
const uint8_t PIN_JOY1_Y = 35;           // Hombro
const uint8_t PIN_JOY2_X = 32;           // Muñeca
const uint8_t PIN_JOY2_Y = 33;           // Codo
const uint8_t PIN_POT1   = 36;           // Velocidad de movimiento
const uint8_t CANAL_ESPNOW = 1;
uint8_t direccionBroadcast[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

const int ZONA_MUERTA_PORC = 8;          // Igual que en la practica 2

int centroJoy1X = 2048, centroJoy1Y = 2048, centroJoy2X = 2048, centroJoy2Y = 2048;

struct __attribute__((packed)) PaquetePractica7 {
  uint8_t firma;
  int8_t  joy1X, joy1Y, joy2X, joy2Y;    // -100..100 cada uno
  uint8_t velocidad;                      // 0..100 %
};
const uint8_t FIRMA_PRACTICA7 = 0x77;

int leerPromedio(uint8_t pin, uint8_t muestras) {
  long suma = 0;
  for (uint8_t i = 0; i < muestras; i++) suma += analogRead(pin);
  return (int)(suma / muestras);
}

int8_t ejeAPorcentaje(uint8_t pin, int centro) {
  int  crudo = leerPromedio(pin, 4);
  long delta = (long)crudo - centro;
  long tramo = (delta >= 0) ? (4095L - centro) : (long)centro;
  if (tramo < 1) tramo = 1;
  long pct = constrain(delta * 100L / tramo, -100L, 100L);
  long absPct = (pct < 0) ? -pct : pct;
  if (absPct < ZONA_MUERTA_PORC) return 0;
  return (int8_t)pct;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== PRACTICA 7: Servos directo (MANDO) ==="));

  analogReadResolution(12);
  centroJoy1X = leerPromedio(PIN_JOY1_X, 32);
  centroJoy1Y = leerPromedio(PIN_JOY1_Y, 32);
  centroJoy2X = leerPromedio(PIN_JOY2_X, 32);
  centroJoy2Y = leerPromedio(PIN_JOY2_Y, 32);
  Serial.println(F("Joysticks calibrados."));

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

  Serial.println(F("Listo. Mueve los joysticks para mover el brazo."));
}

void loop() {
  static uint32_t tUltimoEnvio = 0;
  uint32_t ahora = millis();
  if (ahora - tUltimoEnvio >= 20) {        // 50 veces por segundo: movimiento fluido
    tUltimoEnvio = ahora;
    PaquetePractica7 p;
    p.firma = FIRMA_PRACTICA7;
    p.joy1X = ejeAPorcentaje(PIN_JOY1_X, centroJoy1X);
    p.joy1Y = ejeAPorcentaje(PIN_JOY1_Y, centroJoy1Y);
    p.joy2X = ejeAPorcentaje(PIN_JOY2_X, centroJoy2X);
    p.joy2Y = ejeAPorcentaje(PIN_JOY2_Y, centroJoy2Y);
    p.velocidad = map(analogRead(PIN_POT1), 0, 4095, 0, 100);
    esp_now_send(direccionBroadcast, (uint8_t *)&p, sizeof(p));
  }
}
