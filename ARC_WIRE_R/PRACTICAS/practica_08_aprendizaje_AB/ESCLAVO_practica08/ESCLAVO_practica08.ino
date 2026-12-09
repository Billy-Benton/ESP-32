// =====================================================================
// PRACTICA 8 : Aprendizaje A-B + soldadura - ESCLAVO
// PLACA      : ESP32 WROOM-32 (la que hara de "ESCLAVO")
// PAREJA     : debes cargar MANDO_practica08 en OTRA placa
// NECESITAS  : 4 servos + 1 rele (o LED) de "soldadura"
//
// ¿QUÉ APRENDES AQUÍ?
//   1. GRABAR una posicion del brazo (leer sus angulos actuales y
//      guardarlos en variables), en vez de solo moverlo en vivo.
//   2. INTERPOLAR entre 2 posiciones guardadas (A y B) para generar
//      varios puntos intermedios: A + (B-A) * (i/N).
//   3. Una MAQUINA DE ESTADOS con 4 pasos: ESPERANDO_A -> ESPERANDO_B
//      -> LISTO -> SOLDANDO (y dentro de SOLDANDO, un sub-estado para
//      ir al punto, encender el rele, apagarlo, y repetir).
//
// Diagrama (igual que el proyecto final, ver 03_diagramas_de_estados.md):
//   [ESPERANDO_A] --SWITCH1--> guarda A --> [ESPERANDO_B]
//   [ESPERANDO_B] --SWITCH1--> guarda B --> [LISTO]
//   [LISTO]       --SWITCH2--> [SOLDANDO] --(recorre e interpola)--> [ESPERANDO_A]
// =====================================================================

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

const uint8_t PIN_SERVO[4] = { 13, 14, 18, 19 };
const uint8_t PIN_RELE = 23;                          // Salida: relé de soldadura (o un LED de prueba)
const uint16_t ANGULO_MIN[4] = { 10, 10, 10, 10 };
const uint16_t ANGULO_MAX[4] = { 170, 170, 170, 170 };
const uint16_t POSICION_INICIAL[4] = { 90, 90, 90, 90 };
const uint16_t SERVO_US_MIN = 500, SERVO_US_MAX = 2500;
const float VEL_MIN_GRADOS_S = 15.0f, VEL_MAX_GRADOS_S = 90.0f;
const uint8_t CANAL_ESPNOW = 1;

const uint8_t  NUM_PUNTOS_INTERMEDIOS = 5;            // Puntos entre A (incluido) y B (sin incluir)
const uint32_t TIEMPO_RELE_ON_MS  = 400;              // Cuanto dura encendido el rele en cada punto
const uint32_t TIEMPO_RELE_OFF_MS = 200;              // Pausa entre un punto y el siguiente

const uint32_t PWM_FRECUENCIA_HZ = 50;
const uint8_t  PWM_RESOLUCION_BITS = 16;

struct __attribute__((packed)) PaquetePractica8 {
  uint8_t firma;
  int8_t  joy1X, joy1Y, joy2X, joy2Y;
  uint8_t velocidad;
  uint8_t evSwitch1;
  uint8_t evSwitch2;
};
const uint8_t FIRMA_PRACTICA8 = 0x88;

volatile PaquetePractica8 ultimoPaquete = {0,0,0,0,0,0,0,0};
portMUX_TYPE candado = portMUX_INITIALIZER_UNLOCKED;

float anguloActual[4];
float puntoA[4], puntoB[4];
bool hayA = false, hayB = false;
uint8_t ultimoEvSwitch1 = 0, ultimoEvSwitch2 = 0;      // Memoria de los contadores (ver practica 4)

// ---- Maquina de estados principal ----
enum EstadoAprendizaje : uint8_t { ESPERANDO_A, ESPERANDO_B, LISTO, SOLDANDO };
EstadoAprendizaje estado = ESPERANDO_A;

// ---- Sub-estados dentro de SOLDANDO ----
enum SubPaso : uint8_t { IR_AL_PUNTO, RELE_ON, RELE_OFF, IR_A_B };
SubPaso subPaso = IR_AL_PUNTO;
uint8_t indicePunto = 0;
uint32_t tEntradaSubPaso = 0;
bool releEncendido = false;

uint32_t anguloADuty(float angulo) {
  angulo = constrain(angulo, 0.0f, 180.0f);
  float us = SERVO_US_MIN + (angulo / 180.0f) * (SERVO_US_MAX - SERVO_US_MIN);
  float periodoMicros = 1000000.0f / PWM_FRECUENCIA_HZ;
  uint32_t maxDuty = (1UL << PWM_RESOLUCION_BITS) - 1;
  return (uint32_t)((us / periodoMicros) * maxDuty);
}

// Un paso de interpolacion hacia "objetivo" a la velocidad "velGradosSeg". Devuelve true si ya llego.
bool moverHacia(const float objetivo[4], float velGradosSeg, float dtSeg) {
  bool llego = true;
  float maxCambio = velGradosSeg * dtSeg;
  for (uint8_t i = 0; i < 4; i++) {
    float obj = constrain(objetivo[i], (float)ANGULO_MIN[i], (float)ANGULO_MAX[i]);
    float diferencia = obj - anguloActual[i];
    if (diferencia >  maxCambio) diferencia =  maxCambio;
    if (diferencia < -maxCambio) diferencia = -maxCambio;
    anguloActual[i] += diferencia;
    ledcWrite(PIN_SERVO[i], anguloADuty(anguloActual[i]));
    if (fabs(obj - anguloActual[i]) > 0.5f) llego = false;
  }
  return llego;
}

void alRecibirDatos(const esp_now_recv_info_t *info, const uint8_t *datos, int largo) {
  (void)info;
  if (largo != sizeof(PaquetePractica8)) return;
  const PaquetePractica8 *p = (const PaquetePractica8 *)datos;
  if (p->firma != FIRMA_PRACTICA8) return;
  portENTER_CRITICAL(&candado);
  memcpy((void *)&ultimoPaquete, p, sizeof(PaquetePractica8));
  portEXIT_CRITICAL(&candado);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== PRACTICA 8: Aprendizaje A-B (ESCLAVO) ==="));

  pinMode(PIN_RELE, OUTPUT);
  digitalWrite(PIN_RELE, LOW);
  for (uint8_t i = 0; i < 4; i++) {
    ledcAttach(PIN_SERVO[i], PWM_FRECUENCIA_HZ, PWM_RESOLUCION_BITS);
    anguloActual[i] = POSICION_INICIAL[i];
    ledcWrite(PIN_SERVO[i], anguloADuty(anguloActual[i]));
  }

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE);
  esp_now_init();
  esp_now_register_recv_cb(alRecibirDatos);

  Serial.println(F("Listo. Mueve el brazo y presiona SWITCH1 para guardar A, luego B."));
}

void loop() {
  PaquetePractica8 p;
  portENTER_CRITICAL(&candado);
  p = *(PaquetePractica8 *)&ultimoPaquete;
  portEXIT_CRITICAL(&candado);

  bool huboSwitch1 = (p.evSwitch1 != ultimoEvSwitch1); ultimoEvSwitch1 = p.evSwitch1; // Detectar clic 1
  bool huboSwitch2 = (p.evSwitch2 != ultimoEvSwitch2); ultimoEvSwitch2 = p.evSwitch2; // Detectar clic 2

  static uint32_t tUltimoPaso = 0;
  uint32_t ahora = millis();
  float dtSeg = (ahora - tUltimoPaso) / 1000.0f;
  tUltimoPaso = ahora;
  float velocidad = VEL_MIN_GRADOS_S + (p.velocidad / 100.0f) * (VEL_MAX_GRADOS_S - VEL_MIN_GRADOS_S);

  switch (estado) {

    // ---- En modo directo mientras no se ha grabado nada: el usuario posiciona el brazo a mano ----
    case ESPERANDO_A: {
      float objetivo[4] = {
        (float)map(p.joy1X, -100, 100, ANGULO_MIN[0], ANGULO_MAX[0]),
        (float)map(p.joy1Y, -100, 100, ANGULO_MIN[1], ANGULO_MAX[1]),
        (float)map(p.joy2Y, -100, 100, ANGULO_MIN[2], ANGULO_MAX[2]),
        (float)map(p.joy2X, -100, 100, ANGULO_MIN[3], ANGULO_MAX[3]) };
      moverHacia(objetivo, velocidad, dtSeg);               // Mover en vivo con los joysticks
      if (huboSwitch1) {                                     // ¿Se presiono SWITCH1?
        memcpy(puntoA, anguloActual, sizeof(puntoA));        // Guardar la posicion ACTUAL como A
        hayA = true;
        Serial.println(F(">>> Punto A guardado"));
        estado = ESPERANDO_B;
      }
      break;
    }

    case ESPERANDO_B: {
      float objetivo[4] = {
        (float)map(p.joy1X, -100, 100, ANGULO_MIN[0], ANGULO_MAX[0]),
        (float)map(p.joy1Y, -100, 100, ANGULO_MIN[1], ANGULO_MAX[1]),
        (float)map(p.joy2Y, -100, 100, ANGULO_MIN[2], ANGULO_MAX[2]),
        (float)map(p.joy2X, -100, 100, ANGULO_MIN[3], ANGULO_MAX[3]) };
      moverHacia(objetivo, velocidad, dtSeg);
      if (huboSwitch1) {
        memcpy(puntoB, anguloActual, sizeof(puntoB));        // Guardar la posicion ACTUAL como B
        hayB = true;
        Serial.println(F(">>> Punto B guardado. Presiona SWITCH2 para soldar."));
        estado = LISTO;
      }
      break;
    }

    case LISTO:
      if (huboSwitch2) {                                      // ¿Se pidio iniciar la soldadura?
        indicePunto = 0;
        subPaso = IR_AL_PUNTO;
        estado = SOLDANDO;
        Serial.println(F(">>> Iniciando soldadura A -> B"));
      }
      break;

    case SOLDANDO:
      switch (subPaso) {
        case IR_AL_PUNTO: {
          float objetivo[4];
          float fraccion = (float)indicePunto / (float)NUM_PUNTOS_INTERMEDIOS; // 0/N, 1/N, ... (nunca llega a 1=B)
          for (uint8_t eje = 0; eje < 4; eje++) {
            objetivo[eje] = puntoA[eje] + (puntoB[eje] - puntoA[eje]) * fraccion; // Interpolacion A->B
          }
          if (moverHacia(objetivo, velocidad, dtSeg)) {         // ¿Ya llego a ese punto intermedio?
            digitalWrite(PIN_RELE, HIGH); releEncendido = true; // Empezar a "soldar" ahi
            tEntradaSubPaso = ahora;
            subPaso = RELE_ON;
          }
          break;
        }
        case RELE_ON:
          if (ahora - tEntradaSubPaso >= TIEMPO_RELE_ON_MS) {
            digitalWrite(PIN_RELE, LOW); releEncendido = false;
            tEntradaSubPaso = ahora;
            subPaso = RELE_OFF;
          }
          break;
        case RELE_OFF:
          if (ahora - tEntradaSubPaso >= TIEMPO_RELE_OFF_MS) {
            indicePunto++;
            subPaso = (indicePunto >= NUM_PUNTOS_INTERMEDIOS) ? IR_A_B : IR_AL_PUNTO;
          }
          break;
        case IR_A_B:
          if (moverHacia(puntoB, velocidad, dtSeg)) {           // Ultimo tramo: llegar hasta B
            Serial.println(F(">>> Soldadura terminada. Listo para un nuevo A."));
            hayA = false; hayB = false;
            estado = ESPERANDO_A;                                // Volver a empezar, borrando A y B
          }
          break;
      }
      break;
  }
}

// =====================================================================
// QUE SE SIMPLIFICO (comparado con el proyecto final):
//   - El proyecto final separa esto en servos.cpp + aprendizaje.cpp
//     (modularidad); aqui va todo junto para que veas el flujo completo
//     en un solo lugar.
//   - No hay STOP/RESET (Pulsador 2) todavia; eso lo maneja el
//     ESCLAVO2_ROBOT.ino del proyecto final por encima de este modo.
// =====================================================================
