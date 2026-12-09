// =====================================================================
// ARCHIVO : ESCLAVO3_HIDRAULICO/pistones.cpp
// PLACA   : ESCLAVO 3 - Hidráulico
//
// ¿QUÉ HACE?  Controla el pistón (solenoides Y+ / Y-) con dos modos:
//   MODO 1 - DESPLAZAMIENTO TOTAL: al presionar L1 o R1, el pistón se
//            mueve SOLO hasta llegar al sensor correspondiente (aunque
//            se suelte el botón), salvo que se presione el botón contrario.
//   MODO 2 - CONTROL ABSOLUTO: el pistón se mueve SOLO MIENTRAS se
//            mantiene presionado el botón (como un "hombre muerto").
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
  estadoActual   = nuevoEstado;                              // Guardar el nuevo estado
  tEntradaEstado = millis();                                 // Anotar cuándo se entró
}

// Cuánto tiempo (ms) llevamos en el estado actual.
uint32_t tiempoEnEstado() {
  return millis() - tEntradaEstado;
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

    // ---- MODO 1: desplazamiento total (automático hasta el sensor) ----
    case HID_REPOSO:
    case HID_SUBIENDO:
    case HID_BAJANDO:
      if (modo == MODO_HID_TOTAL) {
        // Un botón recién presionado decide la dirección; si se presiona el
        // contrario mientras se mueve, se detiene por seguridad.
        if (btnL1 && !sensorSuperiorActivo() && estadoActual != HID_BAJANDO) {
          aplicarDireccion(SUBE); irA(HID_SUBIENDO);
        } else if (btnR1 && !sensorInferiorActivo() && estadoActual != HID_SUBIENDO) {
          aplicarDireccion(BAJA); irA(HID_BAJANDO);
        } else if (estadoActual == HID_SUBIENDO) {
          if (sensorSuperiorActivo() || (btnR1 && btnL1)) { aplicarDireccion(PARADO); irA(HID_REPOSO); }
          else if (tiempoEnEstado() >= TIEMPO_MAX_RECORRIDO_MS) { aplicarDireccion(PARADO); irA(HID_FALLA_TIEMPO); }
        } else if (estadoActual == HID_BAJANDO) {
          if (sensorInferiorActivo() || (btnR1 && btnL1)) { aplicarDireccion(PARADO); irA(HID_REPOSO); }
          else if (tiempoEnEstado() >= TIEMPO_MAX_RECORRIDO_MS) { aplicarDireccion(PARADO); irA(HID_FALLA_TIEMPO); }
        } else {
          aplicarDireccion(PARADO);                             // Nada presionado: reposo
        }
      }
      // ---- MODO 2: control absoluto ("hombre muerto": solo mientras se mantiene) ----
      else if (modo == MODO_HID_ABSOLUTO) {
        if (btnL1 && btnR1) {                                    // Ambos a la vez: por seguridad, detener
          aplicarDireccion(PARADO); irA(HID_REPOSO);
        } else if (btnL1 && !sensorSuperiorActivo()) {           // Mantener L1: sube mientras no llegue arriba
          aplicarDireccion(SUBE); irA(HID_SUBIENDO);
        } else if (btnR1 && !sensorInferiorActivo()) {           // Mantener R1: baja mientras no llegue abajo
          aplicarDireccion(BAJA); irA(HID_BAJANDO);
        } else {
          aplicarDireccion(PARADO); irA(HID_REPOSO);              // Nada presionado o límite alcanzado: parar
        }
      }
      break;

    // ---- Tras una falla de tiempo, esperar a que cambie el modo para reintentar ----
    case HID_FALLA_TIEMPO:
      aplicarDireccion(PARADO);                                  // Mantener todo apagado
      if (modo == MODO_HID_SIN_MODO) irA(HID_APAGADO);           // Solo se sale cambiando de modo (Pulsador 3)
      break;

    // ---- Estado apagado: esperar a que se elija un modo válido ----
    case HID_APAGADO:
    default:
      aplicarDireccion(PARADO);                                  // Mantener apagado
      if (modo == MODO_HID_TOTAL || modo == MODO_HID_ABSOLUTO) {  // ¿Ya se eligió un modo?
        irA(HID_REPOSO);                                          // Pasar a reposo (listo para moverse)
      }
      break;
  }
}

uint8_t pistonesEstadoActual() {
  return estadoActual;                          // Estado actual (para informar al maestro)
}
