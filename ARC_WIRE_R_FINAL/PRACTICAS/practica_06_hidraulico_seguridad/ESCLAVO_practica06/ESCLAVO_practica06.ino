// =====================================================================
// PRACTICA 6 : Hidraulico y seguridad - ESCLAVO
// PLACA      : ESP32 WROOM-32 (la que hara de "ESCLAVO")
// PAREJA     : debes cargar MANDO_practica06 en OTRA placa
// NECESITAS  : 2 "solenoides" de prueba (o LEDs), 2 sensores (o botones
//              simulandolos), 1 boton de EMERGENCIA con contacto NC
//
// ¿QUÉ APRENDES AQUÍ?
//   1. Un sensor que DETIENE el movimiento automaticamente al llegar
//      (igual que un fin de carrera).
//   2. Un boton de EMERGENCIA con contacto NC (normalmente cerrado):
//      si se presiona O SE CORTA EL CABLE, el sistema se detiene =
//      "falla segura" (fail-safe).
//   3. Una MAQUINA DE ESTADOS sencilla con un enum, SIN delay(), para
//      que la emergencia siga respondiendo en todo momento.
//
// MODO USADO AQUI: "desplazamiento total" (modo 1 del proyecto final):
// al presionar L1 o R1, el piston se mueve HASTA el sensor, aunque se
// suelte el boton (salvo que se presione el boton contrario).
// =====================================================================

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

const uint8_t PIN_SOLENOIDE_SUBE  = 25;     // Y+ : simula el solenoide que hace subir
const uint8_t PIN_SOLENOIDE_BAJA  = 26;     // Y- : simula el solenoide que hace bajar
const uint8_t PIN_SENSOR_SUPERIOR = 34;     // Detecta el piston arriba (entrada simple)
const uint8_t PIN_SENSOR_INFERIOR = 35;     // Detecta el piston abajo (entrada simple)
const uint8_t PIN_EMERGENCIA      = 27;     // Contacto NC a GND: LOW=normal, HIGH=emergencia
const uint8_t CANAL_ESPNOW = 1;

const uint32_t PWM_FRECUENCIA_HZ = 2000;
const uint8_t  PWM_RESOLUCION_BITS = 8;
const uint8_t  PORCENTAJE_SOLENOIDE = 30;          // Igual que en el proyecto final: 30 % de potencia
const uint32_t TIEMPO_PERDIDA_ENLACE_MS = 500;
const uint32_t TIEMPO_MAX_RECORRIDO_MS = 15000;    // Si tarda mas que esto: posible sensor dañado

struct __attribute__((packed)) PaquetePractica6 {
  uint8_t firma;
  uint8_t btnL1;
  uint8_t btnR1;
};
const uint8_t FIRMA_PRACTICA6 = 0x66;

volatile PaquetePractica6 ultimoPaquete = {0, 0, 0};
volatile uint32_t tUltimoPaqueteMs = 0;
portMUX_TYPE candado = portMUX_INITIALIZER_UNLOCKED;

// ---------------------------------------------------------------------
// MAQUINA DE ESTADOS: un enum con los posibles "modos" en que puede
// estar el piston. Cada vuelta del loop preguntamos "¿en que estado
// estoy?" y actuamos; NUNCA usamos delay().
// ---------------------------------------------------------------------
enum EstadoPiston : uint8_t { REPOSO, SUBIENDO, BAJANDO, EMERGENCIA_ACTIVA, FALLA_TIEMPO };
EstadoPiston estado = REPOSO;
uint32_t tEntradaEstado = 0;

void alRecibirDatos(const esp_now_recv_info_t *info, const uint8_t *datos, int largo) {
  (void)info;
  if (largo != sizeof(PaquetePractica6)) return;
  const PaquetePractica6 *p = (const PaquetePractica6 *)datos;
  if (p->firma != FIRMA_PRACTICA6) return;
  portENTER_CRITICAL(&candado);
  memcpy((void *)&ultimoPaquete, p, sizeof(PaquetePractica6));
  tUltimoPaqueteMs = millis();
  portEXIT_CRITICAL(&candado);
}

void aplicarDireccion(bool sube, bool baja) {             // Enciende como maximo UN solenoide a la vez
  uint8_t pwm = (uint8_t)((PORCENTAJE_SOLENOIDE / 100.0f) * 255); // 30% de 255
  ledcWrite(PIN_SOLENOIDE_SUBE, sube ? pwm : 0);
  ledcWrite(PIN_SOLENOIDE_BAJA, baja ? pwm : 0);
}

void irA(EstadoPiston nuevo) { estado = nuevo; tEntradaEstado = millis(); } // Cambiar de estado y anotar cuando

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== PRACTICA 6: Hidraulico (ESCLAVO) ==="));

  pinMode(PIN_SENSOR_SUPERIOR, INPUT);         // Entrada simple (ya acondicionada a 3.3V; ver advertencia abajo)
  pinMode(PIN_SENSOR_INFERIOR, INPUT);
  pinMode(PIN_EMERGENCIA, INPUT_PULLUP);       // Pull-up: contacto NC mantiene el pin en LOW en reposo

  ledcAttach(PIN_SOLENOIDE_SUBE, PWM_FRECUENCIA_HZ, PWM_RESOLUCION_BITS);
  ledcAttach(PIN_SOLENOIDE_BAJA, PWM_FRECUENCIA_HZ, PWM_RESOLUCION_BITS);
  aplicarDireccion(false, false);              // Empezar con todo apagado

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE);
  esp_now_init();
  esp_now_register_recv_cb(alRecibirDatos);

  irA(REPOSO);
  Serial.println(F("Listo. Esperando ordenes del mando..."));
}

void loop() {
  PaquetePractica6 p;
  uint32_t tRecibido;
  portENTER_CRITICAL(&candado);
  p = *(PaquetePractica6 *)&ultimoPaquete;
  tRecibido = tUltimoPaqueteMs;
  portEXIT_CRITICAL(&candado);

  bool enlaceOk = (millis() - tRecibido) < TIEMPO_PERDIDA_ENLACE_MS;
  bool btnL1 = enlaceOk && (p.btnL1 == 1);        // Sin señal del mando: se tratan como "no presionados"
  bool btnR1 = enlaceOk && (p.btnR1 == 1);
  bool sensorSup = digitalRead(PIN_SENSOR_SUPERIOR) == HIGH;  // HIGH = detecto el piston arriba
  bool sensorInf = digitalRead(PIN_SENSOR_INFERIOR) == HIGH;  // HIGH = detecto el piston abajo
  bool emergencia = digitalRead(PIN_EMERGENCIA) == HIGH;      // HIGH = contacto NC abierto = EMERGENCIA

  // ---- PRIORIDAD MAXIMA: emergencia o perdida de señal ----
  if (emergencia || !enlaceOk) {
    aplicarDireccion(false, false);                            // Apagar los solenoides YA
    if (estado != EMERGENCIA_ACTIVA) irA(EMERGENCIA_ACTIVA);    // Marcar el estado (una sola vez)
  }
  // ---- Si veniamos de una emergencia y ya se libero, NO rearrancar solo ----
  else if (estado == EMERGENCIA_ACTIVA) {
    irA(REPOSO);                                                // Volver a reposo; el usuario debe pedir de nuevo
  }
  else {
    switch (estado) {
      case REPOSO:
        if (btnL1 && !sensorSup) { aplicarDireccion(true, false); irA(SUBIENDO); }       // Empezar a subir
        else if (btnR1 && !sensorInf) { aplicarDireccion(false, true); irA(BAJANDO); }   // Empezar a bajar
        else { aplicarDireccion(false, false); }                                         // Nada que hacer
        break;

      case SUBIENDO:
        if (sensorSup || btnR1) { aplicarDireccion(false, false); irA(REPOSO); }         // Llego arriba o se frenó
        else if (millis() - tEntradaEstado > TIEMPO_MAX_RECORRIDO_MS) {                  // Tardo demasiado
          aplicarDireccion(false, false); irA(FALLA_TIEMPO);
        }
        break;

      case BAJANDO:
        if (sensorInf || btnL1) { aplicarDireccion(false, false); irA(REPOSO); }
        else if (millis() - tEntradaEstado > TIEMPO_MAX_RECORRIDO_MS) {
          aplicarDireccion(false, false); irA(FALLA_TIEMPO);
        }
        break;

      case FALLA_TIEMPO:
        aplicarDireccion(false, false);                          // Quedar apagado hasta soltar ambos botones
        if (!btnL1 && !btnR1) irA(REPOSO);
        break;

      default:
        break;
    }
  }

  static uint32_t tUltimoReporte = 0;
  if (millis() - tUltimoReporte >= 500) {
    tUltimoReporte = millis();
    const char *nombre =
      (estado == REPOSO) ? "REPOSO" : (estado == SUBIENDO) ? "SUBIENDO" :
      (estado == BAJANDO) ? "BAJANDO" : (estado == EMERGENCIA_ACTIVA) ? "EMERGENCIA" : "FALLA_TIEMPO";
    Serial.print(F("Estado: ")); Serial.print(nombre);
    Serial.print(F(" | sensorSup=")); Serial.print(sensorSup);
    Serial.print(F(" sensorInf="));   Serial.println(sensorInf);
  }
}

// =====================================================================
// ADVERTENCIA ELECTRICA (igual que en el proyecto final):
//   Los sensores inductivos reales suelen ser de 12-24V. NUNCA conectes
//   su salida directo al ESP32: usa un optoacoplador o un divisor de
//   tension que entregue 3.3V. Para pruebas de banco sin sensores
//   reales, puedes simularlos con 2 pulsadores a GND con INPUT_PULLUP
//   (invirtiendo la logica: LOW = detectado).
//
// QUE SE SIMPLIFICO (comparado con el proyecto final):
//   - Solo esta el MODO 1 (desplazamiento total); el proyecto final
//     agrega el MODO 2 (control absoluto) y la secuencia completa de
//     Stop/Reset del Pulsador 4 con sus 2 esperas de 3 segundos (ver
//     ESCLAVO3_HIDRAULICO/pistones.cpp).
//   - No se informa el estado de vuelta al mando todavia.
// =====================================================================
