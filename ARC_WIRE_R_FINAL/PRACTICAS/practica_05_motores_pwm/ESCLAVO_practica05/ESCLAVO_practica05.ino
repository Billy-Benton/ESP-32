// =====================================================================
// PRACTICA 5 : Motores con PWM - ESCLAVO
// PLACA      : ESP32 WROOM-32 (la que hara de "ESCLAVO")
// PAREJA     : debes cargar MANDO_practica05 en OTRA placa
// NECESITAS  : puente H (L298N o similar) + 2 motorreductores
//
// ¿QUÉ APRENDES AQUÍ?
//   1. PWM: como variar la VELOCIDAD de un motor con ledcAttach/ledcWrite
//      (API del core 3.x: ya no se usan "canales" a mano como antes).
//   2. Puente H: cada motor se maneja con un pin de VELOCIDAD (PWM) y
//      pines de SENTIDO (adelante/atras).
//   3. Rampa de arranque: cambiar la velocidad POCO A POCO en vez de
//      de golpe, para no generar tirones ni picos de corriente.
//   4. FAIL-SAFE: si se deja de recibir señal del mando, los motores
//      se detienen solos (no se quedan "pegados" avanzando).
// =====================================================================

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

const uint8_t PIN_MOTOR_IZQ_PWM = 25;    // Velocidad del motor izquierdo (PWM)
const uint8_t PIN_MOTOR_IZQ_IN1 = 26;    // Sentido del motor izquierdo
const uint8_t PIN_MOTOR_DER_PWM = 32;    // Velocidad del motor derecho (PWM)
const uint8_t PIN_MOTOR_DER_IN1 = 33;    // Sentido del motor derecho
const uint8_t CANAL_ESPNOW = 1;

const uint32_t PWM_FRECUENCIA_HZ = 20000;       // 20 kHz: por encima del oido humano (sin zumbido)
const uint8_t  PWM_RESOLUCION_BITS = 8;         // 8 bits = valores de PWM entre 0 y 255
const uint8_t  PWM_MINIMO_ARRANQUE = 60;        // Por debajo de esto, el motor no vence la friccion
const uint16_t RAMPA_PWM_POR_SEGUNDO = 400;     // Cuanto puede cambiar el PWM por segundo (arranque suave)
const uint32_t TIEMPO_PERDIDA_ENLACE_MS = 500;  // Si no llega paquete valido en este tiempo: detener motores

struct __attribute__((packed)) PaquetePractica5 {
  uint8_t firma;
  uint8_t btnL2;
  uint8_t btnR2;
  uint8_t velocidad;
};
const uint8_t FIRMA_PRACTICA5 = 0x55;

volatile PaquetePractica5 ultimoPaquete = {0, 0, 0, 0};
volatile uint32_t tUltimoPaqueteMs = 0;          // Instante en que llego el ultimo paquete valido
portMUX_TYPE candado = portMUX_INITIALIZER_UNLOCKED;

float pwmActualIzq = 0;                           // PWM realmente aplicado ahora (para la rampa)
float pwmActualDer = 0;
uint32_t tUltimoPaso = 0;                         // Para calcular el paso de tiempo (dt) de la rampa

void alRecibirDatos(const esp_now_recv_info_t *info, const uint8_t *datos, int largo) {
  (void)info;
  if (largo != sizeof(PaquetePractica5)) return;
  const PaquetePractica5 *p = (const PaquetePractica5 *)datos;
  if (p->firma != FIRMA_PRACTICA5) return;
  portENTER_CRITICAL(&candado);
  memcpy((void *)&ultimoPaquete, p, sizeof(PaquetePractica5)); // Guardar una copia del paquete
  tUltimoPaqueteMs = millis();                                  // Anotar cuando llego (para el fail-safe)
  portEXIT_CRITICAL(&candado);
}

// Lleva "actual" hacia "objetivo" sin pasarse de "maxCambio" en este paso (rampa).
float acercarA(float actual, float objetivo, float maxCambio) {
  float diferencia = objetivo - actual;
  if (diferencia >  maxCambio) diferencia =  maxCambio;
  if (diferencia < -maxCambio) diferencia = -maxCambio;
  return actual + diferencia;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== PRACTICA 5: Motores PWM (ESCLAVO) ==="));

  pinMode(PIN_MOTOR_IZQ_IN1, OUTPUT);
  pinMode(PIN_MOTOR_DER_IN1, OUTPUT);
  // ledcAttach: API del core 3.x. Le decimos al PIN su frecuencia y resolucion;
  // ya no hace falta elegir "canales" de PWM a mano como en versiones viejas.
  ledcAttach(PIN_MOTOR_IZQ_PWM, PWM_FRECUENCIA_HZ, PWM_RESOLUCION_BITS);
  ledcAttach(PIN_MOTOR_DER_PWM, PWM_FRECUENCIA_HZ, PWM_RESOLUCION_BITS);
  ledcWrite(PIN_MOTOR_IZQ_PWM, 0);          // Empezar con los motores detenidos
  ledcWrite(PIN_MOTOR_DER_PWM, 0);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE);
  esp_now_init();
  esp_now_register_recv_cb(alRecibirDatos);

  tUltimoPaso = millis();
  Serial.println(F("Listo. Esperando ordenes del mando..."));
}

void loop() {
  // ---- Copiar el ultimo paquete recibido, con seguridad ----
  PaquetePractica5 p;
  uint32_t tRecibido;
  portENTER_CRITICAL(&candado);
  p = *(PaquetePractica5 *)&ultimoPaquete;
  tRecibido = tUltimoPaqueteMs;
  portEXIT_CRITICAL(&candado);

  bool enlaceOk = (millis() - tRecibido) < TIEMPO_PERDIDA_ENLACE_MS; // ¿Sigue viva la señal?
  bool girarIzq = enlaceOk && (p.btnL2 == 1);    // Si se perdio la señal, forzamos "no girar" (fail-safe)
  bool girarDer = enlaceOk && (p.btnR2 == 1);

  // ---- Calcular la rampa (cuanto puede cambiar el PWM en este instante) ----
  uint32_t ahora = millis();
  float dtSeg = (ahora - tUltimoPaso) / 1000.0f;
  tUltimoPaso = ahora;
  float maxCambio = RAMPA_PWM_POR_SEGUNDO * dtSeg;

  // ---- Convertir el % recibido a un valor de PWM, con un minimo de arranque ----
  float objetivoPwm = PWM_MINIMO_ARRANQUE + (p.velocidad / 100.0f) * (255 - PWM_MINIMO_ARRANQUE);

  pwmActualIzq = acercarA(pwmActualIzq, girarIzq ? objetivoPwm : 0, maxCambio); // Un paso hacia el objetivo
  pwmActualDer = acercarA(pwmActualDer, girarDer ? objetivoPwm : 0, maxCambio);

  digitalWrite(PIN_MOTOR_IZQ_IN1, (pwmActualIzq > 0.5f) ? HIGH : LOW); // Sentido "adelante" si hay PWM
  digitalWrite(PIN_MOTOR_DER_IN1, (pwmActualDer > 0.5f) ? HIGH : LOW);
  ledcWrite(PIN_MOTOR_IZQ_PWM, (uint32_t)pwmActualIzq);                 // Aplicar el PWM calculado
  ledcWrite(PIN_MOTOR_DER_PWM, (uint32_t)pwmActualDer);

  // ---- Reporte cada medio segundo ----
  static uint32_t tUltimoReporte = 0;
  if (ahora - tUltimoReporte >= 500) {
    tUltimoReporte = ahora;
    Serial.print(F("Enlace: ")); Serial.print(enlaceOk ? F("OK") : F("PERDIDO"));
    Serial.print(F("  | PWM izq=")); Serial.print((int)pwmActualIzq);
    Serial.print(F("  der="));       Serial.println((int)pwmActualDer);
  }
}

// =====================================================================
// QUE SE SIMPLIFICO (comparado con el proyecto final):
//   - Aqui no se reporta el ESTADO de vuelta al mando (eso lo veras
//     en ESCLAVO1_TRANSPORTE/comunicacion.cpp del proyecto final).
//   - Solo hay sentido "adelante" (IN2 no se usa); el proyecto final
//     deja el pin IN2 preparado para agregar reversa en el futuro.
// =====================================================================
