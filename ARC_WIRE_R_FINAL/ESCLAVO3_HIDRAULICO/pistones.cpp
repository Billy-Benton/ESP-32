// =====================================================================
// ARCHIVO : ESCLAVO3_HIDRAULICO/pistones.cpp
// PLACA   : ESCLAVO 3 - Hidráulico
//
// ¿QUÉ HACE?  Controla el pistón (solenoides Y+ / Y-) con UN SOLO modo:
//   CONTROL ABSOLUTO ("hombre muerto"): el pistón se mueve SOLO MIENTRAS
//   se mantiene presionado L1 (sube) o R1 (baja). Al soltar, queda donde está.
//
//   (VERSIÓN FINAL: el antiguo modo 1 "desplazamiento total" fue eliminado.)
//
// REGLA DEL FIN DE CARRERA (bloqueo con desbloqueo contrario):
//   Si al subir el pistón llega al sensor SUPERIOR, queda BLOQUEADA la subida
//   y solo se permite BAJAR. Si al bajar llega al sensor INFERIOR, queda
//   BLOQUEADA la bajada y solo se permite SUBIR. El movimiento contrario es
//   la única forma de desbloquear.
//
// Además atiende, con la MÁXIMA prioridad, la EMERGENCIA EXTERNA, y la
// secuencia STOP/RESET del Pulsador 4 (ver 03_diagramas_de_estados.md).
//
// CONCEPTO CLAVE: MÁQUINA DE ESTADOS SIN delay()
//   Cada vuelta del loop se pregunta "¿en qué estado estoy?" y actúa en
//   consecuencia. Los tiempos de espera se miden con millis(), nunca
//   con delay(), para que la emergencia siga respondiendo siempre.
// =====================================================================

#include "pistones.h"                          // Las declaraciones de este módulo
#include "config.h"                            // Pines y ajustes
#include "protocolo.h"                         // Códigos de EstadoHidraulico y ModoHidraulico
#include "seguridad.h"                         // Sensores y emergencia

namespace {                                   // Privado de este archivo

uint8_t estadoActual = HID_APAGADO;           // Estado de la máquina (empieza apagado)
uint8_t ultimoEvStop = 0;                     // Último valor visto del contador evStop (para detectar clics)
uint32_t tEntradaEstado = 0;                  // Instante en que se entró al estado actual (para las esperas)

// BLOQUEOS POR FIN DE CARRERA (memoria): se activan al tocar el sensor y SOLO se liberan
// con el movimiento contrario. Así una lectura que parpadea no re-habilita el movimiento peligroso.
bool bloqueoSuperior = false;                 // true = la SUBIDA está bloqueada (el pistón llegó arriba)
bool bloqueoInferior = false;                 // true = la BAJADA está bloqueada (el pistón llegó abajo)

// RE-ARME OBLIGATORIO: tras una emergencia, falla o Stop/Reset el sistema NO debe volver a
// moverse solo aunque el mando siga en modo activo. Se exige apagar y volver a activar el modo (Pulsador 3).
bool requiereRearme = false;

// Direcciones posibles de movimiento del pistón.
enum Direccion : uint8_t { PARADO, SUBE, BAJA };
Direccion direccionActual = PARADO;           // Dirección que de verdad se está aplicando ahora mismo

// Aplica el PWM a los solenoides según la dirección pedida.
void aplicarDireccion(Direccion dir) {
  direccionActual = dir;                                    // Recordar la dirección aplicada
  uint8_t pwm = (uint8_t)((PORCENTAJE_SOLENOIDE / 100.0f) * 255); // Convertir 30% a un valor de PWM (0..255)
  ledcWrite(PIN_SOLENOIDE_SUBE, (dir == SUBE) ? pwm : 0);   // Y+ solo si la dirección es SUBE
  ledcWrite(PIN_SOLENOIDE_BAJA, (dir == BAJA) ? pwm : 0);   // Y- solo si la dirección es BAJA
}

// Cambia de estado y anota el instante, para poder medir esperas (3 s, etc.)
void irA(uint8_t nuevoEstado) {
  // Si venimos de una situación de seguridad y pasamos a APAGADO, exigir re-armar el modo.
  if (nuevoEstado == HID_APAGADO &&
      (estadoActual == HID_EMERGENCIA || estadoActual == HID_APAGANDO_ESPERA ||
       estadoActual == HID_FALLA_TIEMPO)) {
    requiereRearme = true;                                   // Se limpiará cuando el mando pase por "sin modo"
  }
  estadoActual   = nuevoEstado;                              // Guardar el nuevo estado
  tEntradaEstado = millis();                                 // Anotar cuándo se entró
}

// Cuánto tiempo (ms) llevamos en el estado actual.
uint32_t tiempoEnEstado() {
  return millis() - tEntradaEstado;
}

// ---------------------------------------------------------------------
// CONTROL ABSOLUTO con bloqueo por fin de carrera.
//   btnL1 : L1 mantenido (quiere SUBIR)     btnR1 : R1 mantenido (quiere BAJAR)
// ---------------------------------------------------------------------
void controlAbsoluto(bool btnL1, bool btnR1) {
  // 1) Memorizar los fines de carrera: tocar un sensor bloquea ese sentido.
  if (sensorSuperiorActivo()) bloqueoSuperior = true;        // Llegó arriba -> bloquear SUBIDA
  if (sensorInferiorActivo()) bloqueoInferior = true;        // Llegó abajo  -> bloquear BAJADA

  // 2) Ambos botones a la vez: orden contradictoria -> por seguridad no mover nada.
  bool quiereSubir = btnL1 && !btnR1;                        // Solo L1 presionado
  bool quiereBajar = btnR1 && !btnL1;                        // Solo R1 presionado

  // 3) DESBLOQUEO: SOLO el movimiento contrario libera el bloqueo.
  //    (Se hace ANTES de decidir, para que el primer instante de movimiento contrario ya cuente.)
  if (quiereBajar) bloqueoSuperior = false;                  // Bajar libera el tope de ARRIBA
  if (quiereSubir) bloqueoInferior = false;                  // Subir libera el tope de ABAJO

  // 4) Permisos: además del bloqueo memorizado, se revisa el sensor en vivo (doble seguridad).
  bool puedeSubir = !bloqueoSuperior && !sensorSuperiorActivo();  // Subir solo si NO está arriba
  bool puedeBajar = !bloqueoInferior && !sensorInferiorActivo();  // Bajar solo si NO está abajo

  // 5) Decidir la acción.
  if (quiereSubir && puedeSubir) {
    aplicarDireccion(SUBE); irA(HID_SUBIENDO);               // L1 mantenido y permitido: sube
  } else if (quiereBajar && puedeBajar) {
    aplicarDireccion(BAJA); irA(HID_BAJANDO);                // R1 mantenido y permitido: baja
  } else {
    aplicarDireccion(PARADO);                                // Nada presionado, orden contradictoria o bloqueado: parar
    if (bloqueoSuperior)      irA(HID_LIMITE_SUPERIOR);      // Informar: tope arriba (solo se puede bajar)
    else if (bloqueoInferior) irA(HID_LIMITE_INFERIOR);      // Informar: tope abajo (solo se puede subir)
    else                      irA(HID_REPOSO);               // Libre y detenido
  }
}

}  // fin del namespace privado

void pistonesIniciar() {
  seguridadIniciar();                                        // Preparar sensores y emergencia
  ledcAttach(PIN_SOLENOIDE_SUBE, PWM_FRECUENCIA_HZ, PWM_RESOLUCION_BITS); // PWM del solenoide Y+ (core 3.x)
  ledcAttach(PIN_SOLENOIDE_BAJA, PWM_FRECUENCIA_HZ, PWM_RESOLUCION_BITS); // PWM del solenoide Y-
  aplicarDireccion(PARADO);                                  // Empezar con los solenoides apagados
  irA(HID_APAGADO);                                          // Estado inicial: apagado (sin modo elegido)
}

void pistonesActualizar(uint8_t modo, bool btnL1, bool btnR1, uint8_t evStop, bool enlaceOk) {
  seguridadActualizar();                                     // 1) Refrescar lectura de sensores y emergencia
  bool huboClicStop = hayEvento(evStop, ultimoEvStop);        // 2) ¿Hubo un pulso nuevo del Pulsador 4?

  // -------------------------------------------------------------------
  // PRIORIDAD MÁXIMA 1: pérdida de señal del mando
  // -------------------------------------------------------------------
  if (!enlaceOk) {                                           // Si no hay comunicación con el mando...
    aplicarDireccion(PARADO);                                // ...apagar los solenoides YA
    irA(HID_SIN_ENLACE);                                     // ...y mostrarlo en el estado
    return;                                                   // No seguir evaluando nada más
  }

  // -------------------------------------------------------------------
  // PRIORIDAD MÁXIMA 2: emergencia externa
  // -------------------------------------------------------------------
  if (emergenciaActiva()) {                                  // Si el botón de EMERGENCIA está activo...
    aplicarDireccion(PARADO);                                // ...apagar los solenoides YA
    irA(HID_EMERGENCIA);                                      // ...y quedar en estado de emergencia
    return;                                                   // No seguir evaluando nada más
  }
  if (estadoActual == HID_EMERGENCIA) {                       // Si veníamos de una emergencia y ya se liberó...
    irA(HID_APAGADO);                                          // ...NO rearrancar solo: exigir elegir modo de nuevo
  }

  // -------------------------------------------------------------------
  // Si todavía no se eligió un modo (Pulsador 3), quedar apagado
  // -------------------------------------------------------------------
  if (modo == MODO_HID_SIN_MODO) {
    aplicarDireccion(PARADO);                                 // Solenoides apagados
    if (estadoActual != HID_PARANDO_ESPERA && estadoActual != HID_BAJADA_LENTA &&
        estadoActual != HID_APAGANDO_ESPERA) {                 // No interrumpir una secuencia Stop/Reset en curso
      irA(HID_APAGADO);
    }
  }

  // -------------------------------------------------------------------
  // SECUENCIA STOP/RESET (Pulsador 4): tiene prioridad sobre los modos,
  // salvo sobre la emergencia (ya resuelta arriba).
  // -------------------------------------------------------------------
  if (huboClicStop && estadoActual != HID_PARANDO_ESPERA &&
      estadoActual != HID_BAJADA_LENTA && estadoActual != HID_APAGANDO_ESPERA) {
    aplicarDireccion(PARADO);                                 // 1) Detener todo de inmediato
    irA(HID_PARANDO_ESPERA);                                   // 2) Entrar a la primera espera de 3 s
  }

  switch (estadoActual) {

    // ---- Secuencia Stop/Reset: paso 1, esperar 3 s con todo detenido ----
    case HID_PARANDO_ESPERA:
      if (tiempoEnEstado() >= ESPERA_STOP_MS) {                // ¿Ya pasaron los 3 s?
        irA(HID_BAJADA_LENTA);                                  // Sí: pasar a bajar lentamente
      }
      break;

    // ---- Secuencia Stop/Reset: paso 2, bajar lento hasta el sensor inferior ----
    case HID_BAJADA_LENTA:
      if (sensorInferiorActivo()) {                             // ¿Ya llegó abajo?
        aplicarDireccion(PARADO);                                // Detener el solenoide
        irA(HID_APAGANDO_ESPERA);                                 // Pasar a la segunda espera de 3 s
      } else {
        aplicarDireccion(BAJA);                                  // Seguir bajando (con el 30% de potencia)
        if (tiempoEnEstado() >= TIEMPO_MAX_RECORRIDO_MS) {        // ¿Tardó demasiado? (posible sensor dañado)
          aplicarDireccion(PARADO);
          irA(HID_FALLA_TIEMPO);
        }
      }
      break;

    // ---- Secuencia Stop/Reset: paso 3, esperar 3 s y apagar ----
    case HID_APAGANDO_ESPERA:
      if (tiempoEnEstado() >= ESPERA_STOP_MS) {                 // ¿Ya pasaron los 3 s?
        irA(HID_APAGADO);                                        // Sí: quedar apagado (listo para elegir modo)
      }
      break;

    // ---- CONTROL ABSOLUTO (único modo): estados de movimiento y de tope ----
    case HID_REPOSO:
    case HID_SUBIENDO:
    case HID_BAJANDO:
    case HID_LIMITE_SUPERIOR:
    case HID_LIMITE_INFERIOR:
      if (modo == MODO_HID_ABSOLUTO) {
        controlAbsoluto(btnL1, btnR1);                          // Toda la lógica vive en controlAbsoluto()
      } else {
        aplicarDireccion(PARADO);                               // Modo no válido: no mover nada
      }
      break;

    // ---- Tras una falla de tiempo, esperar a que cambie el modo para reintentar ----
    case HID_FALLA_TIEMPO:
      aplicarDireccion(PARADO);                                  // Mantener todo apagado
      if (modo == MODO_HID_SIN_MODO) irA(HID_APAGADO);           // Solo se sale cambiando de modo (Pulsador 3)
      break;

    // ---- Estado apagado: esperar a que se elija el modo (y que se haya re-armado) ----
    case HID_APAGADO:
    default:
      aplicarDireccion(PARADO);                                  // Mantener apagado
      if (modo == MODO_HID_SIN_MODO) {                           // Mientras el mando esté en "sin modo"...
        requiereRearme = false;                                  // ...el re-armado queda cumplido
      } else if (modo == MODO_HID_ABSOLUTO && !requiereRearme) { // Modo activo y sin re-armado pendiente
        bloqueoSuperior = sensorSuperiorActivo();                // Empezar con los bloqueos según los sensores reales
        bloqueoInferior = sensorInferiorActivo();                //   (si arrancamos abajo, la bajada queda bloqueada)
        irA(HID_REPOSO);                                         // Pasar a reposo (listo para moverse)
      }
      break;
  }
}

uint8_t pistonesEstadoActual() {
  return estadoActual;                          // Estado actual (para informar al maestro)
}
