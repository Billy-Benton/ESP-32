// =====================================================================
// PRACTICA 9 : Guiador de cable A-F - ESCLAVO
// PLACA      : ESP32 WROOM-32 (la que hara de "ESCLAVO")
// PAREJA     : debes cargar MANDO_practica09 en OTRA placa
// NECESITAS  : 4 servos
//
// ¿QUÉ APRENDES AQUÍ?
//   A diferencia de la practica 8 (2 puntos: A y B), aqui se GRABAN
//   VARIOS PUNTOS (6: A,B,C,D,E,F) en un ARREGLO, y luego se RECORREN
//   uno por uno, EN EL MISMO ORDEN en que se grabaron.
//
//   ESTA ES LA CORRECCION QUE PEDISTE: como se usa el MISMO arreglo
//   "puntosGuardados[]" y el MISMO indice tanto para grabar como para
//   recorrer, es FISICAMENTE IMPOSIBLE que el orden de guardado y el
//   de recorrido queden desalineados (a diferencia de una version con
//   nombres sueltos A,B,C,D,E,F donde un error de tipeo si podria
//   desalinearlos).
//
// Diagrama (igual que el proyecto final, ver 03_diagramas_de_estados.md):
//   [GRABANDO] --SWITCH1 (x6)--> [ESPERANDO_PASO]
//   [ESPERANDO_PASO] --SWITCH2--> [MOVIENDO] --(llego)--> [ESPERANDO_PASO]
//                                              (si era el ultimo) --> [GRABANDO]
// =====================================================================

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

const uint8_t PIN_SERVO[4] = { 13, 14, 18, 19 };
const uint16_t ANGULO_MIN[4] = { 10, 10, 10, 10 };
const uint16_t ANGULO_MAX[4] = { 170, 170, 170, 170 };
const uint16_t POSICION_INICIAL[4] = { 90, 90, 90, 90 };
const uint16_t SERVO_US_MIN = 500, SERVO_US_MAX = 2500;
const float VEL_MIN_GRADOS_S = 15.0f, VEL_MAX_GRADOS_S = 90.0f;
const uint8_t CANAL_ESPNOW = 1;
const uint8_t NUM_PUNTOS = 6;                         // A, B, C, D, E, F (igual para grabar y recorrer)

const uint32_t PWM_FRECUENCIA_HZ = 50;
const uint8_t  PWM_RESOLUCION_BITS = 16;

struct __attribute__((packed)) PaquetePractica9 {
  uint8_t firma;
  int8_t  joy1X, joy1Y, joy2X, joy2Y;
  uint8_t velocidad;
  uint8_t evSwitch1;
  uint8_t evSwitch2;
};
const uint8_t FIRMA_PRACTICA9 = 0x99;

volatile PaquetePractica9 ultimoPaquete = {0,0,0,0,0,0,0,0};
portMUX_TYPE candado = portMUX_INITIALIZER_UNLOCKED;

float anguloActual[4];
float puntosGuardados[NUM_PUNTOS][4];                 // Los 6 puntos, cada uno con 4 angulos
uint8_t cantidadGuardada = 0;                          // Cuantos de los 6 ya se grabaron
uint8_t indiceRecorrido = 0;                           // Que punto se esta recorriendo ahora (0=A ... 5=F)
uint8_t ultimoEvSwitch1 = 0, ultimoEvSwitch2 = 0;

enum EstadoGuiador : uint8_t { GRABANDO, ESPERANDO_PASO, MOVIENDO };
EstadoGuiador estado = GRABANDO;

uint32_t anguloADuty(float angulo) {
  angulo = constrain(angulo, 0.0f, 180.0f);
  float us = SERVO_US_MIN + (angulo / 180.0f) * (SERVO_US_MAX - SERVO_US_MIN);
  float periodoMicros = 1000000.0f / PWM_FRECUENCIA_HZ;
  uint32_t maxDuty = (1UL << PWM_RESOLUCION_BITS) - 1;
  return (uint32_t)((us / periodoMicros) * maxDuty);
}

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
  if (largo != sizeof(PaquetePractica9)) return;
  const PaquetePractica9 *p = (const PaquetePractica9 *)datos;
  if (p->firma != FIRMA_PRACTICA9) return;
  portENTER_CRITICAL(&candado);
  memcpy((void *)&ultimoPaquete, p, sizeof(PaquetePractica9));
  portEXIT_CRITICAL(&candado);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== PRACTICA 9: Guiador A-F (ESCLAVO) ==="));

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

  Serial.println(F("Listo. Mueve el brazo y presiona SWITCH1 para grabar A, B, C, D, E y F."));
}

void loop() {
  PaquetePractica9 p;
  portENTER_CRITICAL(&candado);
  p = *(PaquetePractica9 *)&ultimoPaquete;
  portEXIT_CRITICAL(&candado);

  bool huboSwitch1 = (p.evSwitch1 != ultimoEvSwitch1); ultimoEvSwitch1 = p.evSwitch1;
  bool huboSwitch2 = (p.evSwitch2 != ultimoEvSwitch2); ultimoEvSwitch2 = p.evSwitch2;

  static uint32_t tUltimoPaso = 0;
  uint32_t ahora = millis();
  float dtSeg = (ahora - tUltimoPaso) / 1000.0f;
  tUltimoPaso = ahora;
  float velocidad = VEL_MIN_GRADOS_S + (p.velocidad / 100.0f) * (VEL_MAX_GRADOS_S - VEL_MIN_GRADOS_S);

  const char *letras[6] = { "A", "B", "C", "D", "E", "F" };    // Solo para mostrar mensajes legibles

  switch (estado) {

    // ---- Grabando los 6 puntos, en orden: A, B, C, D, E, F ----
    case GRABANDO: {
      float objetivo[4] = {
        (float)map(p.joy1X, -100, 100, ANGULO_MIN[0], ANGULO_MAX[0]),
        (float)map(p.joy1Y, -100, 100, ANGULO_MIN[1], ANGULO_MAX[1]),
        (float)map(p.joy2Y, -100, 100, ANGULO_MIN[2], ANGULO_MAX[2]),
        (float)map(p.joy2X, -100, 100, ANGULO_MIN[3], ANGULO_MAX[3]) };
      moverHacia(objetivo, velocidad, dtSeg);                   // Mover en vivo con los joysticks

      if (huboSwitch1 && cantidadGuardada < NUM_PUNTOS) {        // ¿Hay clic y aun faltan puntos por grabar?
        // Usamos "cantidadGuardada" COMO INDICE: el primer clic llena la posicion 0 (A),
        // el segundo la posicion 1 (B), y asi sucesivamente hasta la posicion 5 (F).
        memcpy(puntosGuardados[cantidadGuardada], anguloActual, sizeof(float) * 4);
        Serial.print(F(">>> Punto "));
        Serial.print(letras[cantidadGuardada]);
        Serial.println(F(" guardado"));
        cantidadGuardada++;                                      // Avanzar al siguiente indice (A->B->...->F)
        if (cantidadGuardada >= NUM_PUNTOS) {                     // ¿Ya se grabaron los 6 (hasta F)?
          indiceRecorrido = 0;                                    // El recorrido empezara desde el indice 0 (A)
          estado = ESPERANDO_PASO;
          Serial.println(F(">>> Los 6 puntos estan grabados. Presiona SWITCH2 para recorrerlos."));
        }
      }
      break;
    }

    // ---- Esperando SWITCH2 para ir al siguiente punto del recorrido ----
    case ESPERANDO_PASO:
      if (huboSwitch2) {
        Serial.print(F(">>> Yendo al punto ")); Serial.println(letras[indiceRecorrido]);
        estado = MOVIENDO;
      }
      break;

    // ---- Moviendose hacia puntosGuardados[indiceRecorrido] (MISMO indice que al grabar) ----
    case MOVIENDO:
      if (moverHacia(puntosGuardados[indiceRecorrido], velocidad, dtSeg)) { // ¿Ya llego?
        if (indiceRecorrido >= NUM_PUNTOS - 1) {                  // ¿Ese punto era el ultimo (F, indice 5)?
          Serial.println(F(">>> Se completo el recorrido A..F. Listo para grabar de nuevo."));
          cantidadGuardada = 0;                                    // Borrar los puntos grabados
          indiceRecorrido = 0;
          estado = GRABANDO;                                       // Volver a empezar, grabando desde A
        } else {
          indiceRecorrido++;                                       // Avanzar al siguiente punto (B, C, ...)
          estado = ESPERANDO_PASO;                                  // Esperar el proximo SWITCH2
        }
      }
      break;
  }
}

// =====================================================================
// QUE SE SIMPLIFICO (comparado con el proyecto final):
//   - El proyecto final separa esto en servos.cpp + guiador.cpp; aqui
//     va todo en un solo archivo para ver el flujo completo junto.
//   - NUM_PUNTOS esta fijo en 6 (A-F); en el proyecto final es la
//     constante GUIADOR_NUM_PUNTOS en ESCLAVO2_ROBOT/config.h, por si
//     alguna vez decides agregar o quitar puntos.
// =====================================================================
