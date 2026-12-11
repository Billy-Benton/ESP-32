// =====================================================================
// ARCHIVO : MAESTRO/modos.cpp
// PLACA   : MAESTRO
//
// ¿QUÉ HACE?  Es el "cerebro" del mando. Decide:
//   - En qué MODO está el brazo (Pulsador 1) y el hidráulico (Pulsador 3).
//   - Cuándo ocurre un STOP o RESET (Pulsadores 2 y 4).
//   - Cuenta los clics de SWITCH 1 y SWITCH 2.
//   Con todo eso rellena el PaqueteMando que se enviará a los esclavos.
//
// CONCEPTO CLAVE: CONTADORES DE EVENTOS
//   Un clic dura milisegundos y el paquete podría perderse justo en ese
//   instante. Por eso, en vez de enviar "se hizo clic", enviamos un
//   CONTADOR que sube de uno en uno. El esclavo detecta que el contador
//   cambió y entiende que hubo un clic. Aunque se pierdan paquetes, el
//   contador sigue llegando con el siguiente. (Ver 02_protocolo_espnow.md)
// =====================================================================

#include "modos.h"                             // Las declaraciones de este módulo

namespace {                                    // Variables privadas de este archivo

uint8_t modoRobot       = MODO_ROBOT_SIN_MODO; // Modo actual del brazo (empieza sin modo)
uint8_t modoHidraulico  = MODO_HID_SIN_MODO;   // Modo actual del hidráulico (empieza sin modo)

uint8_t contSwitch1     = 0;                   // Cuenta de clics del SWITCH 1
uint8_t contSwitch2     = 0;                   // Cuenta de clics del SWITCH 2
uint8_t contStopRobot   = 0;                   // Cuenta de órdenes STOP del brazo
uint8_t contResetRobot  = 0;                   // Cuenta de órdenes RESET del brazo
uint8_t contStopHid     = 0;                   // Cuenta de pulsos del Pulsador 4

bool robotDetenido      = false;               // true si el último pulso del Pulsador 2 fue un STOP

}  // fin del namespace privado

void modosIniciar() {
  modoRobot      = MODO_ROBOT_SIN_MODO;        // Al encender: el brazo no hace nada
  modoHidraulico = MODO_HID_SIN_MODO;          // Al encender: el pistón no hace nada
  robotDetenido  = false;                      // Sin STOP activo
}

void modosActualizar(const EntradasMando &e, PaqueteMando &p) {
  // -------------------------------------------------------------------
  // PULSADOR 1: cambia el modo del brazo.
  // Secuencia: 1 directo -> 2 guiador -> 3 libre -> vuelve a 1
  // (el antiguo modo de aprendizaje/soldadura fue eliminado en la versión final)
  // -------------------------------------------------------------------
  if (e.clicP1) {                              // ¿Se presionó el Pulsador 1?
    modoRobot++;                               // Pasar al siguiente modo
    if (modoRobot > MODO_ROBOT_LIBRE) {        // Si se pasó del último modo...
      modoRobot = MODO_ROBOT_DIRECTO;          // ...volver al primero
    }
    robotDetenido = false;                     // Cambiar de modo cancela un STOP pendiente
  }

  // -------------------------------------------------------------------
  // PULSADOR 3: activa / desactiva el modo del hidráulico.
  // Ahora existe un SOLO modo (control absoluto). El pulsador alterna:
  //   SIN MODO (pistón apagado)  <->  ABSOLUTO (pistón activo)
  // -------------------------------------------------------------------
  if (e.clicP3) {                              // ¿Se presionó el Pulsador 3?
    if (modoHidraulico == MODO_HID_SIN_MODO) { // Si estaba apagado...
      modoHidraulico = MODO_HID_ABSOLUTO;      // ...activar el control absoluto
    } else {                                   // Si estaba activo...
      modoHidraulico = MODO_HID_SIN_MODO;      // ...volver a apagado (pistón sin movimiento)
    }
  }

  // -------------------------------------------------------------------
  // PULSADOR 2: STOP / RESET del brazo.
  // Primer pulso = STOP; segundo pulso = RESET; y así sucesivamente.
  // -------------------------------------------------------------------
  if (e.clicP2) {                              // ¿Se presionó el Pulsador 2?
    if (!robotDetenido) {                      // Si el brazo NO estaba detenido...
      contStopRobot++;                         // ...ordenar STOP (sube el contador)
      robotDetenido = true;                    // ...y recordar que quedó detenido
    } else {                                   // Si ya estaba detenido...
      contResetRobot++;                        // ...ordenar RESET (sube el contador)
      robotDetenido = false;                   // ...y recordar que ya no está detenido
    }
  }

  // -------------------------------------------------------------------
  // PULSADOR 4: STOP / RESET del hidráulico (cada pulso inicia la secuencia).
  // -------------------------------------------------------------------
  if (e.clicP4) {                              // ¿Se presionó el Pulsador 4?
    contStopHid++;                             // Subir el contador
    modoHidraulico = MODO_HID_SIN_MODO;        // "Apagar todo el sistema": hay que volver a activar con el Pulsador 3
  }

  // -------------------------------------------------------------------
  // CLICS DE LOS JOYSTICKS
  // Su significado depende del modo; lo interpreta el esclavo del brazo.
  // -------------------------------------------------------------------
  if (e.clicSwitch1) contSwitch1++;            // SWITCH 1: guardar posición
  if (e.clicSwitch2) contSwitch2++;            // SWITCH 2: iniciar / avanzar

  // -------------------------------------------------------------------
  // RELLENAR EL PAQUETE (la cabecera la completa enviarMando())
  // -------------------------------------------------------------------
  p.btnL2 = e.l2 ? 1 : 0;                      // L2 mantenido -> motor izquierdo
  p.btnR2 = e.r2 ? 1 : 0;                      // R2 mantenido -> motor derecho
  p.velocidad = e.velocidad;                   // Potenciómetro 1 (0..100 %)

  p.modoRobot = modoRobot;                     // Modo del brazo
  p.joy1X = e.joy1X;                           // Joystick 1 horizontal -> base
  p.joy1Y = e.joy1Y;                           // Joystick 1 vertical   -> hombro
  p.joy2X = e.joy2X;                           // Joystick 2 horizontal -> muñeca
  p.joy2Y = e.joy2Y;                           // Joystick 2 vertical   -> codo
  p.evSwitch1   = contSwitch1;                 // Contador SWITCH 1
  p.evSwitch2   = contSwitch2;                 // Contador SWITCH 2
  p.evStopRobot = contStopRobot;               // Contador STOP del brazo
  p.evResetRobot = contResetRobot;             // Contador RESET del brazo

  p.modoHidraulico = modoHidraulico;           // Modo del hidráulico
  p.btnL1 = e.l1 ? 1 : 0;                      // L1 mantenido -> pistón sube
  p.btnR1 = e.r1 ? 1 : 0;                      // R1 mantenido -> pistón baja
  p.evStopHidraulico = contStopHid;            // Contador del Pulsador 4
}
