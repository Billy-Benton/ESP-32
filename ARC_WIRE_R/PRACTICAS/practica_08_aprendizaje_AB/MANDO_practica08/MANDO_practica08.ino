// =====================================================================
// PRACTICA 8 : Aprendizaje A-B + soldadura - MANDO
// PLACA      : ESP32 WROOM-32 (la que hara de "MANDO")
// PAREJA     : debes cargar ESCLAVO_practica08 en OTRA placa
// NECESITAS  : 2 joysticks, 1 potenciometro, 2 pulsadores (SWITCH1, SWITCH2)
//
// Igual que la practica 7, pero ahora se agregan los 2 "clics" que el
// esclavo usara para: SWITCH1 = guardar una posicion, SWITCH2 = iniciar.
// Reutilizamos el truco de CONTADORES DE EVENTOS visto en la practica 4.
// =====================================================================

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

const uint8_t PIN_JOY1_X = 34, PIN_JOY1_Y = 35, PIN_JOY2_X = 32, PIN_JOY2_Y = 33, PIN_POT1 = 36;
const uint8_t PIN_SWITCH1 = 13;          // Clic: guardar posicion (A, luego B)
const uint8_t PIN_SWITCH2 = 14;          // Clic: iniciar la soldadura
const uint8_t CANAL_ESPNOW = 1;
uint8_t direccionBroadcast[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
const int ZONA_MUERTA_PORC = 8;

int centroJoy1X = 2048, centroJoy1Y = 2048, centroJoy2X = 2048, centroJoy2Y = 2048;
uint8_t contadorSwitch1 = 0, contadorSwitch2 = 0;      // Suben de a 1 con cada clic (ver practica 4)
bool ultimaLecturaSwitch1 = HIGH, ultimaLecturaSwitch2 = HIGH;

struct __attribute__((packed)) PaquetePractica8 {
  uint8_t firma;
  int8_t  joy1X, joy1Y, joy2X, joy2Y;
  uint8_t velocidad;
  uint8_t evSwitch1;      // Contador de clics de SWITCH1
  uint8_t evSwitch2;      // Contador de clics de SWITCH2
};
const uint8_t FIRMA_PRACTICA8 = 0x88;

int leerPromedio(uint8_t pin, uint8_t muestras) {
  long suma = 0; for (uint8_t i = 0; i < muestras; i++) suma += analogRead(pin); return (int)(suma / muestras);
}
int8_t ejeAPorcentaje(uint8_t pin, int centro) {
  int crudo = leerPromedio(pin, 4);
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
  Serial.println(F("\n=== PRACTICA 8: Aprendizaje A-B (MANDO) ==="));

  analogReadResolution(12);
  pinMode(PIN_SWITCH1, INPUT_PULLUP);
  pinMode(PIN_SWITCH2, INPUT_PULLUP);
  centroJoy1X = leerPromedio(PIN_JOY1_X, 32);
  centroJoy1Y = leerPromedio(PIN_JOY1_Y, 32);
  centroJoy2X = leerPromedio(PIN_JOY2_X, 32);
  centroJoy2Y = leerPromedio(PIN_JOY2_Y, 32);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE);
  esp_now_init();
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, direccionBroadcast, 6);
  peer.channel = 0; peer.ifidx = WIFI_IF_STA; peer.encrypt = false;
  esp_now_add_peer(&peer);

  Serial.println(F("Listo. SWITCH1=guardar A y B | SWITCH2=iniciar soldadura."));
}

void loop() {
  // ---- Detectar clics (sin antirrebote completo, igual que en la practica 4) ----
  bool l1 = digitalRead(PIN_SWITCH1);
  if (l1 == LOW && ultimaLecturaSwitch1 == HIGH) { contadorSwitch1++; Serial.println(F(">>> SWITCH1")); }
  ultimaLecturaSwitch1 = l1;

  bool l2 = digitalRead(PIN_SWITCH2);
  if (l2 == LOW && ultimaLecturaSwitch2 == HIGH) { contadorSwitch2++; Serial.println(F(">>> SWITCH2")); }
  ultimaLecturaSwitch2 = l2;

  static uint32_t tUltimoEnvio = 0;
  uint32_t ahora = millis();
  if (ahora - tUltimoEnvio >= 20) {
    tUltimoEnvio = ahora;
    PaquetePractica8 p;
    p.firma = FIRMA_PRACTICA8;
    p.joy1X = ejeAPorcentaje(PIN_JOY1_X, centroJoy1X);
    p.joy1Y = ejeAPorcentaje(PIN_JOY1_Y, centroJoy1Y);
    p.joy2X = ejeAPorcentaje(PIN_JOY2_X, centroJoy2X);
    p.joy2Y = ejeAPorcentaje(PIN_JOY2_Y, centroJoy2Y);
    p.velocidad = map(analogRead(PIN_POT1), 0, 4095, 0, 100);
    p.evSwitch1 = contadorSwitch1;
    p.evSwitch2 = contadorSwitch2;
    esp_now_send(direccionBroadcast, (uint8_t *)&p, sizeof(p));
  }
}
