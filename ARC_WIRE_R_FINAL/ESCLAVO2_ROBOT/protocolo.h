// =====================================================================
// ARCHIVO : protocolo.h
// PROYECTO: ARC WIRE-R CTRL-01
// UBICACIÓN: COMUN/  (copia maestra; se copia idéntico a las 4 placas)
//
// ¿QUÉ HACE ESTE ARCHIVO?
//   Define el "IDIOMA" que hablan el MAESTRO (mando) y los ESCLAVOS.
//   Si el maestro y los esclavos no se ponen de acuerdo en el formato
//   de los mensajes, no se entienden. Aquí se define ese formato.
//
// CONCEPTOS QUE ENSEÑA:
//   - enum   : lista de nombres con valor numérico (más legible que números sueltos)
//   - struct : un "paquete" que agrupa varios datos en un solo bloque de bytes
//   - packed : empaquetado sin huecos, para que ambos lados vean los mismos bytes
//   - static_assert: verificación en tiempo de compilación
//
// ¡IMPORTANTE! Si cambias algo aquí, ejecuta sincronizar_comun para
// copiarlo a las 4 carpetas y vuelve a cargar las 4 placas.
// =====================================================================

#pragma once                       // Evita que este archivo se incluya dos veces por error
#include <Arduino.h>               // Tipos básicos de Arduino (uint8_t, int8_t, etc.)

// ---------------------------------------------------------------------
// VERIFICACIÓN DEL CORE
// ---------------------------------------------------------------------
// ESP_ARDUINO_VERSION_MAJOR es el primer número de la versión del core (3 en "3.0.5").
#if !defined(ESP_ARDUINO_VERSION_MAJOR) || (ESP_ARDUINO_VERSION_MAJOR < 3)
  // #error detiene la compilación y muestra este mensaje al estudiante.
  #error "Este proyecto necesita el core ESP32 version 3.x o superior. Actualizalo en Gestor de tarjetas > esp32 (Espressif Systems)."
#endif

// ---------------------------------------------------------------------
// CONSTANTES DE VALIDACIÓN
// ---------------------------------------------------------------------
const uint8_t FIRMA_PAQUETE     = 0xA5;   // Número "secreto": todo paquete nuestro empieza con él
const uint8_t VERSION_PROTOCOLO = 2;      // Sube este número si cambias el formato o el significado de los paquetes
                                          // (v2 = versión final: sin soldadura y con un solo modo hidráulico)

// ---------------------------------------------------------------------
// TIPO DE MENSAJE (qué clase de paquete es)
// ---------------------------------------------------------------------
enum TipoMensaje : uint8_t {              // ": uint8_t" = ocupa 1 solo byte
  MSG_MANDO  = 1,                         // Maestro -> esclavos: órdenes del usuario
  MSG_ESTADO = 2                          // Esclavo -> maestro: informe de cómo está
};

// ---------------------------------------------------------------------
// QUIÉN ENVÍA EL ESTADO
// ---------------------------------------------------------------------
enum OrigenModulo : uint8_t {
  ORIGEN_TRANSPORTE = 1,                  // Esclavo 1: base con motorreductores
  ORIGEN_ROBOT      = 2,                  // Esclavo 2: brazo robótico
  ORIGEN_HIDRAULICO = 3                   // Esclavo 3: elevador hidráulico
};

// ---------------------------------------------------------------------
// MODOS (los elige el usuario con los pulsadores del mando)
// ---------------------------------------------------------------------
enum ModoRobot : uint8_t {                // Se cambia con el PULSADOR 1
  MODO_ROBOT_SIN_MODO   = 0,              // Al encender: el brazo no se mueve
  MODO_ROBOT_DIRECTO    = 1,              // 1 pulso: control total del brazo con los joysticks (control incremental)
  MODO_ROBOT_GUIADOR    = 2,              // 2 pulsos: graba A-B-C-D-E-F con los joysticks y luego los recorre
  MODO_ROBOT_LIBRE      = 3               // 3 pulsos: reservado para futuras actualizaciones
  // (El antiguo modo de aprendizaje A-B con soldadura fue ELIMINADO en la versión final)
};

enum ModoHidraulico : uint8_t {           // Se cambia con el PULSADOR 3 (alterna entre los dos valores)
  MODO_HID_SIN_MODO = 0,                  // Al encender: el pistón no se mueve
  MODO_HID_ABSOLUTO = 1                   // Control absoluto: el pistón se mueve SOLO mientras se mantiene el botón
  // (El antiguo modo 1 "desplazamiento total" fue ELIMINADO en la versión final)
};

// ---------------------------------------------------------------------
// CÓDIGOS DE ESTADO QUE CADA ESCLAVO INFORMA AL MAESTRO (para el HMI)
// ---------------------------------------------------------------------
enum EstadoTransporte : uint8_t {
  TRANS_DETENIDO  = 0,                    // Ningún motor gira
  TRANS_AVANZA    = 1,                    // Ambos motores giran
  TRANS_GIRA_IZQ  = 2,                    // Solo gira el motor derecho -> la base gira a la izquierda
  TRANS_GIRA_DER  = 3,                    // Solo gira el motor izquierdo -> la base gira a la derecha
  TRANS_SIN_ENLACE= 4                     // Se perdió la señal del mando: motores detenidos por seguridad
};

enum EstadoRobot : uint8_t {
  ROB_SIN_MODO        = 0,                // Esperando que se elija un modo
  ROB_DIRECTO         = 1,                // Control total con joysticks (incremental)
  ROB_GUI_GRABANDO    = 2,                // Guiador: guardando puntos A..F (moviendo con los joysticks)
  ROB_GUI_ESPERA_PASO = 3,                // Guiador: esperando SWITCH 2 para ir al siguiente punto
  ROB_GUI_MOVIENDO    = 4,                // Guiador: el brazo se está moviendo hacia un punto
  ROB_LIBRE           = 5,                // Modo reservado
  ROB_PARADO          = 6,                // STOP activo
  ROB_REINICIANDO     = 7,                // RESET: volviendo a la posición inicial
  ROB_SIN_ENLACE      = 8                 // Señal perdida: brazo congelado
};

enum EstadoHidraulico : uint8_t {
  HID_APAGADO          = 0,               // Sistema apagado: ignora órdenes hasta que se elija un modo
  HID_REPOSO           = 1,               // Activo pero sin mover el pistón
  HID_SUBIENDO         = 2,               // Solenoide Y+ activo
  HID_BAJANDO          = 3,               // Solenoide Y- activo
  HID_EMERGENCIA       = 4,               // Paro de emergencia externo presionado
  HID_PARANDO_ESPERA   = 5,               // Stop/Reset: primera espera de 3 s
  HID_BAJADA_LENTA     = 6,               // Stop/Reset: bajando lentamente la plataforma
  HID_APAGANDO_ESPERA  = 7,               // Stop/Reset: segunda espera de 3 s antes de apagar
  HID_FALLA_TIEMPO     = 8,               // El recorrido tardó demasiado (posible sensor dañado)
  HID_SIN_ENLACE       = 9,               // Señal perdida: solenoides apagados
  HID_LIMITE_SUPERIOR  = 10,              // Pistón detenido por el fin de carrera de ARRIBA: solo se permite BAJAR
  HID_LIMITE_INFERIOR  = 11               // Pistón detenido por el fin de carrera de ABAJO: solo se permite SUBIR
};

// ---------------------------------------------------------------------
// PAQUETE DE MANDO  (MAESTRO -> TODOS LOS ESCLAVOS)  = 20 bytes
// ---------------------------------------------------------------------
// "__attribute__((packed))" le dice al compilador: no dejes huecos entre
// los campos. Así el paquete mide exactamente la suma de sus campos.
struct __attribute__((packed)) PaqueteMando {
  // ---- Cabecera (validación) ----
  uint8_t firma;              // Siempre FIRMA_PAQUETE; si no coincide, se descarta
  uint8_t version;            // Siempre VERSION_PROTOCOLO
  uint8_t tipo;               // Siempre MSG_MANDO
  uint8_t secuencia;          // Cuenta 0..255 y vuelve a 0; sirve para detectar paquetes perdidos

  // ---- Para el ESCLAVO 1 (transporte) ----
  uint8_t btnL2;              // 1 = pulsador L2 presionado (motor izquierdo)
  uint8_t btnR2;              // 1 = pulsador R2 presionado (motor derecho)
  uint8_t velocidad;          // 0..100 (%) leído del potenciómetro 1

  // ---- Para el ESCLAVO 2 (brazo robótico) ----
  uint8_t modoRobot;          // Valor de ModoRobot
  int8_t  joy1X;              // -100..100  base (servo 1)
  int8_t  joy1Y;              // -100..100  hombro (servo 2)
  int8_t  joy2X;              // -100..100  muñeca (servo 4)
  int8_t  joy2Y;              // -100..100  codo (servo 3)
  uint8_t evSwitch1;          // CONTADOR de clics del SWITCH 1 (guardar posición)
  uint8_t evSwitch2;          // CONTADOR de clics del SWITCH 2 (iniciar / avanzar)
  uint8_t evStopRobot;        // CONTADOR de órdenes STOP del brazo
  uint8_t evResetRobot;       // CONTADOR de órdenes RESET del brazo

  // ---- Para el ESCLAVO 3 (hidráulico) ----
  uint8_t modoHidraulico;     // Valor de ModoHidraulico
  uint8_t btnL1;              // 1 = L1 presionado (Y+ sube)
  uint8_t btnR1;              // 1 = R1 presionado (Y- baja)
  uint8_t evStopHidraulico;   // CONTADOR de pulsos del PULSADOR 4 (stop/reset hidráulico)
};

// ---------------------------------------------------------------------
// PAQUETE DE ESTADO  (ESCLAVO -> MAESTRO)  = 9 bytes
// ---------------------------------------------------------------------
struct __attribute__((packed)) PaqueteEstado {
  uint8_t firma;              // Siempre FIRMA_PAQUETE
  uint8_t version;            // Siempre VERSION_PROTOCOLO
  uint8_t tipo;               // Siempre MSG_ESTADO
  uint8_t origen;             // Valor de OrigenModulo: quién lo envía
  uint8_t secuencia;          // Contador de envíos de ese esclavo
  uint8_t estado;             // EstadoTransporte / EstadoRobot / EstadoHidraulico según el origen
  uint8_t datoA;              // Dato extra 1 (ver 02_protocolo_espnow.md)
  uint8_t datoB;              // Dato extra 2
  uint8_t datoC;              // Dato extra 3
};

// Comprobaciones en tiempo de compilación: si alguien agrega un campo y
// olvida actualizar el tamaño esperado, el compilador avisa de inmediato.
static_assert(sizeof(PaqueteMando)  == 20, "PaqueteMando debe medir 20 bytes");
static_assert(sizeof(PaqueteEstado) == 9,  "PaqueteEstado debe medir 9 bytes");

// ---------------------------------------------------------------------
// FUNCIONES AUXILIARES (pequeñas, compartidas por todas las placas)
// ---------------------------------------------------------------------

// Devuelve true si "datos" es realmente un PaqueteMando nuestro y sano.
inline bool esPaqueteMandoValido(const uint8_t *datos, int largo) {
  if (largo != (int)sizeof(PaqueteMando)) return false;          // Tamaño incorrecto -> no es nuestro
  const PaqueteMando *p = (const PaqueteMando *)datos;           // Ver los bytes recibidos como PaqueteMando
  return (p->firma == FIRMA_PAQUETE) &&                          // La firma debe coincidir
         (p->version == VERSION_PROTOCOLO) &&                    // La versión debe coincidir
         (p->tipo == MSG_MANDO);                                 // Debe ser un paquete de mando
}

// Devuelve true si "datos" es realmente un PaqueteEstado nuestro y sano.
inline bool esPaqueteEstadoValido(const uint8_t *datos, int largo) {
  if (largo != (int)sizeof(PaqueteEstado)) return false;         // Tamaño incorrecto
  const PaqueteEstado *p = (const PaqueteEstado *)datos;         // Interpretar los bytes como PaqueteEstado
  return (p->firma == FIRMA_PAQUETE) &&                          // Firma correcta
         (p->version == VERSION_PROTOCOLO) &&                    // Versión correcta
         (p->tipo == MSG_ESTADO);                                // Tipo correcto
}

// Detecta un EVENTO comparando un contador nuevo con el último que recordamos.
//   contadorNuevo : valor que llegó en el paquete
//   memorizado    : última cifra que vimos (se actualiza aquí; por eso va con &)
// Devuelve true si el contador cambió, o sea, si el usuario hizo "clic".
inline bool hayEvento(uint8_t contadorNuevo, uint8_t &memorizado) {
  if (contadorNuevo != memorizado) {                             // ¿Cambió el contador?
    memorizado = contadorNuevo;                                  // Sí: recordar el nuevo valor
    return true;                                                 // ...y avisar que hubo un evento
  }
  return false;                                                  // No cambió: no hubo evento
}
