// =====================================================================
// ARCHIVO : ESCLAVO3_HIDRAULICO/config.h
// PLACA   : ESCLAVO 3 - Hidráulico (pistón con 2 solenoides)
//
// RECORDATORIO IMPORTANTE (para no confundir botones):
//   L1 / R1 = botones del PISTÓN HIDRÁULICO (sube / baja). Van en el
//             paquete de mando como btnL1 / btnR1.
//   L2 / R2 = botones de los MOTORES de transporte (los usa el Esclavo 1).
//   Son 4 botones físicos distintos en el mando; aquí solo leemos L1 y R1.
// =====================================================================

#pragma once                                   // Evita inclusiones duplicadas
#include <Arduino.h>                           // Tipos básicos de Arduino

// ---------------------------------------------------------------------
// COMUNICACIÓN SERIAL
// ---------------------------------------------------------------------
const uint32_t BAUDIOS_SERIAL = 115200;        // Velocidad del Monitor Serie

// ---------------------------------------------------------------------
// SALIDAS A LOS SOLENOIDES (a través de MOSFET + diodo de rueda libre)
// ---------------------------------------------------------------------
const uint8_t PIN_SOLENOIDE_SUBE = 25;         // Y+ : hace subir el pistón
const uint8_t PIN_SOLENOIDE_BAJA = 26;         // Y- : hace bajar el pistón

// ---------------------------------------------------------------------
// ENTRADAS DE SENSORES Y SEGURIDAD
// ---------------------------------------------------------------------
// ¡ADVERTENCIA! Los sensores inductivos industriales suelen ser de 12-24V.
// NUNCA conectar su salida directo al ESP32: usar un optoacoplador o un
// divisor de tensión que entregue 3.3V al pin.
const uint8_t PIN_SENSOR_SUPERIOR = 34;        // Detecta el pistón totalmente arriba
const uint8_t PIN_SENSOR_INFERIOR = 35;        // Detecta el pistón totalmente abajo
const uint8_t PIN_EMERGENCIA      = 27;        // Boton de EMERGENCIA EXTERNO, contacto NC a GND

// ---------------------------------------------------------------------
// SALIDA DE ESTADO
// ---------------------------------------------------------------------
const uint8_t PIN_LED_ESTADO = 2;              // LED integrado de la placa

// ---------------------------------------------------------------------
// PWM de los solenoides (para poder aplicar el 30% suavemente)
// ---------------------------------------------------------------------
const uint32_t PWM_FRECUENCIA_HZ   = 2000;     // 2 kHz: razonable para un MOSFET controlando un solenoide
const uint8_t  PWM_RESOLUCION_BITS = 8;        // 8 bits = valores de PWM entre 0 y 255

// ---------------------------------------------------------------------
// COMPORTAMIENTO
// ---------------------------------------------------------------------
// El PDF menciona un 30% de potencia para el solenoide. Se aplica igual
// en ambos modos (total y absoluto); si luego deben ser distintos, se
// separa fácilmente en 2 constantes.
const uint8_t  PORCENTAJE_SOLENOIDE = 30;              // 30 % de 255 ≈ 77
const uint32_t TIEMPO_ANTIREBOTE_MS = 30;              // Estabilidad mínima de un botón/sensor
const uint32_t TIEMPO_PERDIDA_ENLACE_MS = 500;         // Si no llega paquete válido en este tiempo: apagar todo
const uint32_t TIEMPO_MAX_RECORRIDO_MS  = 15000;       // Si tarda más que esto en llegar a un sensor: posible falla
const uint32_t ESPERA_STOP_MS = 3000;                  // Las 2 esperas de 3 s de la secuencia Stop/Reset (Pulsador 4)
