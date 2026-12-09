// =====================================================================
// PROYECTO : ARC WIRE-R CTRL-01
// ARCHIVO  : ESCLAVO2_ROBOT/ESCLAVO2_ROBOT.ino
// PLACA    : ESCLAVO 2 - Brazo robótico - ESP32 WROOM-32
// CORE     : esp32 de Espressif 3.x   |   Placa: "ESP32 Dev Module"
//
// ¿QUÉ HACE ESTE PROGRAMA?
//   Es el "director de orquesta" del brazo: según el modo elegido en el
//   mando (Pulsador 1), delega el trabajo a uno de estos 3 módulos:
//     - MODO 1 DIRECTO     -> mueve los servos según los joysticks
//     - MODO 2 APRENDIZAJE -> aprendizaje.cpp (graba A-B y suelda)
//     - MODO 3 GUIADOR     -> guiador.cpp (graba y recorre A-F)
//   Por encima de todos los modos atiende, con máxima prioridad, el
//   STOP/RESET (Pulsador 2) y la pérdida de señal del mando.
// =====================================================================

#include "config.h"                  // Pines y ajustes
#include "protocolo.h"               // Formato de los paquetes
#include "comunicacion.h"            // ESP-NOW
#include "servos.h"                  // Control de bajo nivel de los 4 servos
#include "aprendizaje.h"             // MODO 2
#include "guiador.h"                 // MODO 3

PaqueteMando mandoActual;            // Último paquete de mando recibido
uint8_t  modoVigente = MODO_ROBOT_SIN_MODO; // Modo que está activo AHORA MISMO (puede diferir del pedido durante un RESET)
uint8_t  ultimoEvStopRobot  = 0;     // Último valor visto del contador evStopRobot
uint8_t  ultimoEvResetRobot = 0;     // Último valor visto del contador evResetRobot
uint8_t  ultimoEvSwitch1    = 0;     // Último valor visto del contador evSwitch1 (SWITCH 1: guardar posición)
uint8_t  ultimoEvSwitch2    = 0;     // Último valor visto del contador evSwitch2 (SWITCH 2: iniciar / avanzar)
bool     brazoParado = false;        // true mientras el STOP está activo

uint32_t tUltimoParpadeo = 0;        // Para el parpadeo del LED
bool ledEncendido = false;           // Estado actual del LED
uint32_t tUltimoEstado = 0;          // Para enviar el estado cada cierto tiempo
const uint32_t INTERVALO_ESTADO_MS = 100; // Enviar el informe de estado 10 veces por segundo

// Lee el contacto del acople (sin antirrebote detallado: solo se usa para informar, no para seguridad crítica)
bool leerAcople() {
  return digitalRead(PIN_CONTACTOS_ACOPLE) == LOW;  // LOW = acoplado (ver config.h y mapa de pines)
}

// Mueve el brazo en MODO DIRECTO: cada eje del joystick controla un servo.
void ejecutarModoDirecto(const PaqueteMando &m) {
  // Convertir -100..100 (joystick) a un ángulo dentro del rango de cada servo.
  float objetivo[4];
  objetivo[0] = map(m.joy1X, -100, 100, SERVO_ANGULO_MIN[0], SERVO_ANGULO_MAX[0]); // Base
  objetivo[1] = map(m.joy1Y, -100, 100, SERVO_ANGULO_MIN[1], SERVO_ANGULO_MAX[1]); // Hombro
  objetivo[2] = map(m.joy2Y, -100, 100, SERVO_ANGULO_MIN[2], SERVO_ANGULO_MAX[2]); // Codo
  objetivo[3] = map(m.joy2X, -100, 100, SERVO_ANGULO_MIN[3], SERVO_ANGULO_MAX[3]); // Muñeca
  float velocidad = VEL_MIN_GRADOS_S + (m.velocidad / 100.0f) * (VEL_MAX_GRADOS_S - VEL_MIN_GRADOS_S);
  servosFijarObjetivo(objetivo, velocidad);   // Pedir el movimiento
  servosMoverUnPaso();                        // Avanzar un paso hacia ese objetivo
}

void setup() {
  Serial.begin(BAUDIOS_SERIAL);      // Abrir el Monitor Serie
  delay(300);                        // Pausa para estabilizar el puerto USB
  Serial.println(F("\n[ESCLAVO2-ROBOT] Iniciando..."));

  memset(&mandoActual, 0, sizeof(mandoActual)); // Empezar con el paquete en ceros
  pinMode(PIN_LED_ESTADO, OUTPUT);              // LED de estado como salida
  pinMode(PIN_CONTACTOS_ACOPLE, INPUT_PULLUP);  // Contacto del acople con pull-up
  servosIniciar();                              // Configurar los 4 servos (van a su posición inicial)
  aprendizajeIniciar();                         // Dejar listo el modo 2
  guiadorIniciar();                             // Dejar listo el modo 3
  if (!comunicacionIniciar()) {                 // Iniciar ESP-NOW
    Serial.println(F("[ESCLAVO2-ROBOT] Fallo ESP-NOW. Reinicia la placa."));
  }
  Serial.println(F("[ESCLAVO2-ROBOT] Listo."));
}

void loop() {
  // 1) Si llegó un paquete de mando nuevo, lo guardamos como "el actual"
  PaqueteMando recibido;                                 // Variable temporal para la lectura
  if (hayMandoNuevo(recibido)) {                         // ¿Había un paquete sin leer?
    mandoActual = recibido;                              // Sí: reemplazar el paquete actual
  }

  // 2) Revisar si la señal del mando sigue viva
  bool enlaceOk = (milisegundosDesdeUltimoMando() < TIEMPO_PERDIDA_ENLACE_MS);

  // 3) Detectar eventos a partir de los contadores del paquete (ver protocolo.h: hayEvento())
  //    IMPORTANTE: llamamos a hayEvento() UNA SOLA VEZ por contador y por vuelta del loop,
  //    porque cada llamada actualiza la memoria de ese contador (si se llamara dos veces
  //    con el mismo contador, la segunda ya no detectaría el clic).
  bool huboStop    = hayEvento(mandoActual.evStopRobot,  ultimoEvStopRobot);
  bool huboReset   = hayEvento(mandoActual.evResetRobot, ultimoEvResetRobot);
  bool huboSwitch1 = hayEvento(mandoActual.evSwitch1,    ultimoEvSwitch1);
  bool huboSwitch2 = hayEvento(mandoActual.evSwitch2,    ultimoEvSwitch2);

  uint8_t estadoAInformar = ROB_SIN_MODO;    // Estado que se reportará al maestro en esta vuelta
  uint8_t releActivo = 0;                    // Para informar si el relé de soldadura está encendido

  // -------------------------------------------------------------------
  // PRIORIDAD MÁXIMA: pérdida de señal del mando
  // -------------------------------------------------------------------
  if (!enlaceOk) {
    // No tocamos los servos (quedan "congelados" en su última posición: no se les pide nada nuevo)
    digitalWrite(PIN_RELE_SOLDADURA, LOW);   // Por seguridad, apagar el relé si se perdió la señal
    estadoAInformar = ROB_SIN_ENLACE;
  }
  // -------------------------------------------------------------------
  // PRIORIDAD ALTA: STOP / RESET (Pulsador 2 del mando)
  // -------------------------------------------------------------------
  else if (huboStop) {
    brazoParado = true;                       // Marcar el brazo como detenido
    float actual[4];
    servosObtenerAngulos(actual);             // Leer dónde está AHORA el brazo...
    servosFijarObjetivo(actual, VEL_MAX_GRADOS_S); // ...y pedirle que se quede justo ahí (congelado)
    digitalWrite(PIN_RELE_SOLDADURA, LOW);    // Apagar el relé de soldadura por seguridad
    estadoAInformar = ROB_PARADO;
  }
  else if (huboReset) {
    brazoParado = false;                      // Ya no está en STOP
    modoVigente = MODO_ROBOT_SIN_MODO;        // Forzar a elegir el modo de nuevo con el Pulsador 1
    aprendizajeIniciar();                     // Borra A y B
    guiadorIniciar();                         // Borra los puntos A-F
    digitalWrite(PIN_RELE_SOLDADURA, LOW);    // Apagar el relé
    float objetivo[4] = { (float)POSICION_INICIAL[0], (float)POSICION_INICIAL[1],
                           (float)POSICION_INICIAL[2], (float)POSICION_INICIAL[3] };
    servosFijarObjetivo(objetivo, VEL_MAX_GRADOS_S); // Pedir ir a la posición inicial (se completará en varias vueltas)
    estadoAInformar = ROB_REINICIANDO;
  }
  else if (brazoParado) {
    // Seguir "congelado": no se mueve nada hasta que llegue un RESET
    estadoAInformar = ROB_PARADO;
  }
  // -------------------------------------------------------------------
  // FUNCIONAMIENTO NORMAL: según el modo elegido con el Pulsador 1
  // -------------------------------------------------------------------
  else {
    // Si el modo pedido por el mando cambió, reiniciamos el módulo correspondiente
    if (mandoActual.modoRobot != modoVigente) {
      modoVigente = mandoActual.modoRobot;              // Adoptar el nuevo modo
      if (modoVigente == MODO_ROBOT_APRENDIZAJE) aprendizajeIniciar(); // Empezar limpio
      if (modoVigente == MODO_ROBOT_GUIADOR)     guiadorIniciar();     // Empezar limpio
    }

    switch (modoVigente) {
      case MODO_ROBOT_DIRECTO:
        ejecutarModoDirecto(mandoActual);                // Joysticks mueven los servos directamente
        estadoAInformar = ROB_DIRECTO;
        break;

      case MODO_ROBOT_APRENDIZAJE:
        aprendizajeActualizar(huboSwitch1, huboSwitch2, mandoActual.velocidad); // Delegar en aprendizaje.cpp
        estadoAInformar = aprendizajeEstadoActual();     // El propio módulo informa en qué paso va
        releActivo = aprendizajeReleActivo() ? 1 : 0;    // Informar si el relé de soldadura está encendido
        break;

      case MODO_ROBOT_GUIADOR:
        guiadorActualizar(huboSwitch1, huboSwitch2, mandoActual.velocidad); // Delegar en guiador.cpp
        estadoAInformar = guiadorEstadoActual();         // El propio módulo informa en qué paso va
        break;

      default:
        servosMoverUnPaso();                             // Mantener lo que ya estaba (sin modo o modo libre)
        estadoAInformar = (modoVigente == MODO_ROBOT_LIBRE) ? ROB_LIBRE : ROB_SIN_MODO;
        break;
    }
  }

  // 4) Informar el estado al maestro
  uint32_t ahora = millis();
  if (ahora - tUltimoEstado >= INTERVALO_ESTADO_MS) {
    tUltimoEstado = ahora;
    uint8_t puntos = 0;
    if (modoVigente == MODO_ROBOT_APRENDIZAJE) puntos = aprendizajePuntosGuardados();
    if (modoVigente == MODO_ROBOT_GUIADOR)     puntos = guiadorPuntosGuardados();
    enviarEstado(estadoAInformar, puntos, leerAcople() ? 1 : 0, releActivo);
  }

  // 5) LED: parpadeo lento si hay enlace, rápido si se perdió la señal
  uint32_t periodo = enlaceOk ? 500 : 100;
  if (ahora - tUltimoParpadeo >= periodo) {
    tUltimoParpadeo = ahora;
    ledEncendido = !ledEncendido;
    digitalWrite(PIN_LED_ESTADO, ledEncendido ? HIGH : LOW);
  }
}
