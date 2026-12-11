// =====================================================================
// PROYECTO : ARC WIRE-R CTRL-01
// ARCHIVO  : ESCLAVO2_ROBOT/ESCLAVO2_ROBOT.ino
// PLACA    : ESCLAVO 2 - Brazo robótico - ESP32 WROOM-32
// CORE     : esp32 de Espressif 3.x   |   Placa: "ESP32 Dev Module"
//
// ¿QUÉ HACE ESTE PROGRAMA?
//   Es el "director de orquesta" del brazo: según el modo elegido en el
//   mando (Pulsador 1), delega el trabajo a uno de estos módulos:
//     - MODO 1 CONTROL TOTAL -> los joysticks mueven los servos (control INCREMENTAL:
//                               al soltar el joystick el servo se queda donde está)
//     - MODO 2 GUIADOR       -> guiador.cpp (graba y recorre A-F)
//   VERSIÓN FINAL: se eliminó el sistema de soldadura (relé y aprendizaje A-B).
//   Por encima de todos los modos atiende, con máxima prioridad, el
//   STOP/RESET (Pulsador 2) y la pérdida de señal del mando.
// =====================================================================

#include "config.h"                  // Pines y ajustes
#include "protocolo.h"               // Formato de los paquetes
#include "comunicacion.h"            // ESP-NOW
#include "servos.h"                  // Control de bajo nivel de los 4 servos
#include "guiador.h"                 // MODO 2: guiador de cable

PaqueteMando mandoActual;            // Último paquete de mando recibido
uint8_t  modoVigente = MODO_ROBOT_SIN_MODO; // Modo que está activo AHORA MISMO (puede diferir del pedido durante un RESET)
uint8_t  ultimoEvStopRobot  = 0;     // Último valor visto del contador evStopRobot
uint8_t  ultimoEvResetRobot = 0;     // Último valor visto del contador evResetRobot
uint8_t  ultimoEvSwitch1    = 0;     // Último valor visto del contador evSwitch1 (SWITCH 1: guardar posición)
uint8_t  ultimoEvSwitch2    = 0;     // Último valor visto del contador evSwitch2 (SWITCH 2: iniciar / avanzar)
bool     brazoParado = false;        // true mientras el STOP está activo
bool     reiniciando = false;        // true mientras el brazo vuelve a la posición inicial tras un RESET

uint32_t tUltimoParpadeo = 0;        // Para el parpadeo del LED
bool ledEncendido = false;           // Estado actual del LED
uint32_t tUltimoEstado = 0;          // Para enviar el estado cada cierto tiempo
const uint32_t INTERVALO_ESTADO_MS = 100; // Enviar el informe de estado 10 veces por segundo

// Lee el contacto del acople (sin antirrebote detallado: solo se usa para informar, no para seguridad crítica)
bool leerAcople() {
  return digitalRead(PIN_CONTACTOS_ACOPLE) == LOW;  // LOW = acoplado (ver config.h y mapa de pines)
}

// Reúne los 4 joysticks en el ORDEN DE LOS SERVOS (0 base, 1 hombro, 2 codo, 3 muñeca).
void juntarEjes(const PaqueteMando &m, int8_t ejes[4]) {
  ejes[0] = m.joy1X;                          // Servo 1 (base)    <- joystick 1 horizontal
  ejes[1] = m.joy1Y;                          // Servo 2 (hombro)  <- joystick 1 vertical
  ejes[2] = m.joy2Y;                          // Servo 3 (codo)    <- joystick 2 vertical
  ejes[3] = m.joy2X;                          // Servo 4 (muñeca)  <- joystick 2 horizontal
}

// Mueve el brazo en MODO CONTROL TOTAL con control INCREMENTAL (jog).
// La inclinación del joystick es una VELOCIDAD, no un ángulo: soltarlo = quedarse quieto.
void ejecutarModoDirecto(const PaqueteMando &m) {
  int8_t ejes[4];                             // Joysticks ordenados por servo
  juntarEjes(m, ejes);                        // Rellenar el arreglo
  servosJog(ejes, m.velocidad);               // Integrar el movimiento (ver servos.cpp)
}

void setup() {
  Serial.begin(BAUDIOS_SERIAL);      // Abrir el Monitor Serie
  delay(300);                        // Pausa para estabilizar el puerto USB
  Serial.println(F("\n[ESCLAVO2-ROBOT] Iniciando..."));

  memset(&mandoActual, 0, sizeof(mandoActual)); // Empezar con el paquete en ceros
  pinMode(PIN_LED_ESTADO, OUTPUT);              // LED de estado como salida
  pinMode(PIN_CONTACTOS_ACOPLE, INPUT_PULLUP);  // Contacto del acople con pull-up
  servosIniciar();                              // Configurar los 4 servos (van a su posición inicial)
  guiadorIniciar();                             // Dejar listo el modo 2 (guiador)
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

  // -------------------------------------------------------------------
  // PRIORIDAD MÁXIMA: pérdida de señal del mando
  // -------------------------------------------------------------------
  if (!enlaceOk) {
    // No tocamos los servos (quedan "congelados" en su última posición: no se les pide nada nuevo)
    estadoAInformar = ROB_SIN_ENLACE;
  }
  // -------------------------------------------------------------------
  // PRIORIDAD ALTA: STOP / RESET (Pulsador 2 del mando)
  // -------------------------------------------------------------------
  else if (huboStop) {
    brazoParado = true;                       // Marcar el brazo como detenido
    reiniciando = false;                      // Un STOP cancela cualquier regreso a la posición inicial
    servosSincronizarObjetivo();              // El objetivo pasa a ser la posición actual: el brazo se congela donde está
    estadoAInformar = ROB_PARADO;
  }
  else if (huboReset) {
    brazoParado = false;                      // Ya no está en STOP
    reiniciando = true;                       // Empieza el regreso a la posición inicial (dura varias vueltas del loop)
    modoVigente = MODO_ROBOT_SIN_MODO;        // Forzar a elegir el modo de nuevo con el Pulsador 1
    guiadorIniciar();                         // Borra los puntos A-F
    float objetivo[4] = { (float)POSICION_INICIAL[0], (float)POSICION_INICIAL[1],
                           (float)POSICION_INICIAL[2], (float)POSICION_INICIAL[3] };
    servosFijarObjetivo(objetivo, VEL_MAX_GRADOS_S); // Pedir ir a la posición inicial (se completará en varias vueltas)
    estadoAInformar = ROB_REINICIANDO;
  }
  else if (brazoParado) {
    // Seguir "congelado": no se mueve nada hasta que llegue un RESET
    estadoAInformar = ROB_PARADO;
  }
  else if (reiniciando) {
    // RESET en curso: dejar que el brazo termine de volver a la posición inicial antes de aceptar joysticks
    if (servosMoverUnPaso()) reiniciando = false;   // true = ya llegó a casa
    estadoAInformar = ROB_REINICIANDO;
  }
  // -------------------------------------------------------------------
  // FUNCIONAMIENTO NORMAL: según el modo elegido con el Pulsador 1
  // -------------------------------------------------------------------
  else {
    // Si el modo pedido por el mando cambió, reiniciamos el módulo correspondiente
    if (mandoActual.modoRobot != modoVigente) {
      modoVigente = mandoActual.modoRobot;              // Adoptar el nuevo modo
      servosSincronizarObjetivo();                      // El brazo se queda donde está: sin saltos al cambiar de modo
      if (modoVigente == MODO_ROBOT_GUIADOR)     guiadorIniciar();     // Empezar limpio
    }

    switch (modoVigente) {
      case MODO_ROBOT_DIRECTO:
        ejecutarModoDirecto(mandoActual);                // Joysticks mueven los servos directamente
        estadoAInformar = ROB_DIRECTO;
        break;

      case MODO_ROBOT_GUIADOR: {
        int8_t ejes[4];                                  // Joysticks ordenados por servo
        juntarEjes(mandoActual, ejes);                   // Rellenar el arreglo
        guiadorActualizar(huboSwitch1, huboSwitch2, mandoActual.velocidad, ejes); // Delegar en guiador.cpp
        estadoAInformar = guiadorEstadoActual();         // El propio módulo informa en qué paso va
        break;
      }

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
    if (modoVigente == MODO_ROBOT_GUIADOR)     puntos = guiadorPuntosGuardados();
    enviarEstado(estadoAInformar, puntos, leerAcople() ? 1 : 0, 0);   // datoC = 0: reservado (antes era el relé)
  }

  // 5) LED: parpadeo lento si hay enlace, rápido si se perdió la señal
  uint32_t periodo = enlaceOk ? 500 : 100;
  if (ahora - tUltimoParpadeo >= periodo) {
    tUltimoParpadeo = ahora;
    ledEncendido = !ledEncendido;
    digitalWrite(PIN_LED_ESTADO, ledEncendido ? HIGH : LOW);
  }
}
