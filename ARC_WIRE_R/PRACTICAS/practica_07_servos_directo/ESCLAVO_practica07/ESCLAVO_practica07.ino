// =====================================================================
// PRACTICA 7 : Servos en modo directo - ESCLAVO
// PLACA      : ESP32 WROOM-32 (la que hara de "ESCLAVO")
// PAREJA     : debes cargar MANDO_practica07 en OTRA placa
// NECESITAS  : 4 servos (alimentados aparte, NO desde el ESP32)
//
// ¿QUÉ APRENDES AQUÍ?
//   1. Un servo se controla con un pulso PWM de 50 Hz, donde el ANCHO
//      del pulso (no la frecuencia) indica el angulo (~500us=0°, ~2500us=180°).
//   2. ledcAttach/ledcWrite con 16 bits de resolucion para que el ancho
//      del pulso se pueda ajustar con precision fina.
//   3. INTERPOLACION: en vez de "saltar" al angulo pedido, nos movemos
//      poco a poco (grados/segundo), para que el brazo se vea natural.
// =====================================================================

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

const uint8_t PIN_SERVO[4] = { 13, 14, 18, 19 };     // base, hombro, codo, muñeca
const uint16_t ANGULO_MIN[4] = { 10, 10, 10, 10 };    // Limites mecanicos seguros (ajustar en el brazo real)
const uint16_t ANGULO_MAX[4] = { 170, 170, 170, 170 };
const uint16_t POSICION_INICIAL[4] = { 90, 90, 90, 90 };
const uint16_t SERVO_US_MIN = 500;                    // Microsegundos de pulso para 0°
const uint16_t SERVO_US_MAX = 2500;                   // Microsegundos de pulso para 180°
const float VEL_MIN_GRADOS_S = 15.0f;
const float VEL_MAX_GRADOS_S = 90.0f;
const uint8_t CANAL_ESPNOW = 1;
const uint32_t TIEMPO_PERDIDA_ENLACE_MS = 500;

const uint32_t PWM_FRECUENCIA_HZ = 50;                // Los servos esperan 50 pulsos por segundo
const uint8_t  PWM_RESOLUCION_BITS = 16;              // 16 bits: precision fina en el ancho del pulso

struct __attribute__((packed)) PaquetePractica7 {
  uint8_t firma;
  int8_t  joy1X, joy1Y, joy2X, joy2Y;
  uint8_t velocidad;
};
const uint8_t FIRMA_PRACTICA7 = 0x77;

volatile PaquetePractica7 ultimoPaquete = {0, 0, 0, 0, 0, 0};
volatile uint32_t tUltimoPaqueteMs = 0;
portMUX_TYPE candado = portMUX_INITIALIZER_UNLOCKED;

float anguloActual[4];               // Angulo real aplicado a cada servo ahora mismo

uint32_t anguloADuty(float angulo) {
  angulo = constrain(angulo, 0.0f, 180.0f);
  float microsegundos = SERVO_US_MIN + (angulo / 180.0f) * (SERVO_US_MAX - SERVO_US_MIN);
  float periodoMicros = 1000000.0f / PWM_FRECUENCIA_HZ;         // 20000 us a 50 Hz
  uint32_t maxDuty = (1UL << PWM_RESOLUCION_BITS) - 1;          // 65535 con 16 bits
  return (uint32_t)((microsegundos / periodoMicros) * maxDuty);
}

void alRecibirDatos(const esp_now_recv_info_t *info, const uint8_t *datos, int largo) {
  (void)info;
  if (largo != sizeof(PaquetePractica7)) return;
  const PaquetePractica7 *p = (const PaquetePractica7 *)datos;
  if (p->firma != FIRMA_PRACTICA7) return;
  portENTER_CRITICAL(&candado);
  memcpy((void *)&ultimoPaquete, p, sizeof(PaquetePractica7));
  tUltimoPaqueteMs = millis();
  portEXIT_CRITICAL(&candado);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== PRACTICA 7: Servos directo (ESCLAVO) ==="));

  for (uint8_t i = 0; i < 4; i++) {
    ledcAttach(PIN_SERVO[i], PWM_FRECUENCIA_HZ, PWM_RESOLUCION_BITS);
    anguloActual[i] = POSICION_INICIAL[i];
    ledcWrite(PIN_SERVO[i], anguloADuty(anguloActual[i]));   // Ir a la posicion inicial al encender
  }

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE);
  esp_now_init();
  esp_now_register_recv_cb(alRecibirDatos);

  Serial.println(F("Listo. Esperando ordenes del mando..."));
}

void loop() {
  PaquetePractica7 p;
  uint32_t tRecibido;
  portENTER_CRITICAL(&candado);
  p = *(PaquetePractica7 *)&ultimoPaquete;
  tRecibido = tUltimoPaqueteMs;
  portEXIT_CRITICAL(&candado);

  bool enlaceOk = (millis() - tRecibido) < TIEMPO_PERDIDA_ENLACE_MS;

  // ---- Calcular el angulo OBJETIVO de cada servo a partir de los joysticks ----
  float objetivo[4];
  if (enlaceOk) {
    objetivo[0] = map(p.joy1X, -100, 100, ANGULO_MIN[0], ANGULO_MAX[0]);  // Base
    objetivo[1] = map(p.joy1Y, -100, 100, ANGULO_MIN[1], ANGULO_MAX[1]);  // Hombro
    objetivo[2] = map(p.joy2Y, -100, 100, ANGULO_MIN[2], ANGULO_MAX[2]);  // Codo
    objetivo[3] = map(p.joy2X, -100, 100, ANGULO_MIN[3], ANGULO_MAX[3]);  // Muñeca
  } else {
    for (uint8_t i = 0; i < 4; i++) objetivo[i] = anguloActual[i];        // Sin señal: quedarse quieto
  }

  // ---- Interpolar: movernos un paso hacia el objetivo, a la velocidad pedida ----
  static uint32_t tUltimoPaso = 0;
  uint32_t ahora = millis();
  float dtSeg = (ahora - tUltimoPaso) / 1000.0f;
  tUltimoPaso = ahora;
  float velocidad = VEL_MIN_GRADOS_S + (p.velocidad / 100.0f) * (VEL_MAX_GRADOS_S - VEL_MIN_GRADOS_S);
  float maxCambio = velocidad * dtSeg;

  for (uint8_t i = 0; i < 4; i++) {
    float objetivoLimitado = constrain(objetivo[i], (float)ANGULO_MIN[i], (float)ANGULO_MAX[i]);
    float diferencia = objetivoLimitado - anguloActual[i];
    if (diferencia >  maxCambio) diferencia =  maxCambio;        // No movernos mas rapido que lo permitido
    if (diferencia < -maxCambio) diferencia = -maxCambio;
    anguloActual[i] += diferencia;                               // Un paso mas cerca del objetivo
    ledcWrite(PIN_SERVO[i], anguloADuty(anguloActual[i]));        // Aplicar el nuevo angulo
  }

  static uint32_t tUltimoReporte = 0;
  if (ahora - tUltimoReporte >= 500) {
    tUltimoReporte = ahora;
    Serial.print(F("Angulos: "));
    for (uint8_t i = 0; i < 4; i++) { Serial.print((int)anguloActual[i]); Serial.print(F(" ")); }
    Serial.println(enlaceOk ? F("(enlace OK)") : F("(SIN ENLACE)"));
  }
}

// =====================================================================
// ADVERTENCIA ELECTRICA: alimenta los servos con una fuente de 5-6V
// aparte (NO desde el pin 5V/3V3 del ESP32) y une el GND de ambas fuentes.
//
// QUE SE SIMPLIFICO (comparado con el proyecto final):
//   - Aqui solo esta el MODO DIRECTO; el proyecto final agrega 2 modos
//     mas (aprendizaje y guiador), que veras en las practicas 8 y 9.
//   - servos.cpp del proyecto final separa estas funciones en su propio
//     archivo para poder reutilizarlas desde los 3 modos del brazo.
// =====================================================================
