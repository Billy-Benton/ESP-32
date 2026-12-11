// =====================================================================
// PRACTICA 1 : Hola ESP32
// PLACA      : cualquiera (ESP32 WROOM-32), 1 sola placa
// NECESITAS  : nada extra, solo la placa y el cable USB
//
// ¿QUÉ APRENDES AQUÍ?
//   1. La estructura de TODO programa de Arduino: setup() y loop().
//   2. Cómo escribir texto en el Monitor Serie (para "ver" lo que hace
//      el programa, ya que no hay pantalla).
//   3. Cómo encender y apagar una salida digital (el LED integrado).
//   4. Qué es millis() y por qué es mejor que delay() para programas
//      que deben seguir "vivos" (como nuestro mando a distancia).
// =====================================================================

// ---------------------------------------------------------------------
// CONSTANTES: número de pin y tiempos. Usamos "const" para que el valor
// no pueda cambiar por accidente en otra parte del programa.
// ---------------------------------------------------------------------
const uint8_t  PIN_LED = 2;              // El ESP32 DevKit trae un LED soldado en el GPIO 2
const uint32_t BAUDIOS = 115200;         // Velocidad del Monitor Serie (debe coincidir con la del IDE)
const uint32_t PERIODO_PARPADEO_MS = 500; // Cada cuánto cambia el LED (medio segundo)

// ---------------------------------------------------------------------
// VARIABLES GLOBALES: existen durante TODA la vida del programa (no se
// borran al salir de una función, a diferencia de las variables locales).
// ---------------------------------------------------------------------
bool     ledEncendido = false;           // Recuerda si el LED está prendido o apagado AHORA
uint32_t tUltimoCambio = 0;              // Recuerda en qué milisegundo cambiamos el LED por última vez
uint32_t contadorVueltas = 0;            // Cuenta cuántas veces pasó por loop() (solo para mostrarlo)

// ---------------------------------------------------------------------
// setup() se ejecuta UNA SOLA VEZ, apenas enciendes o reinicias la placa.
// Aquí se configuran los pines y se arranca la comunicación serie.
// ---------------------------------------------------------------------
void setup() {
  Serial.begin(BAUDIOS);                 // Abrir el canal de comunicación con el computador
  delay(300);                            // Pausa corta: le da tiempo al puerto USB-Serie a estabilizarse
  Serial.println();                      // Imprime una línea vacía (separa de mensajes previos del monitor)
  Serial.println(F("=== PRACTICA 1: Hola ESP32 ==="));  // Mensaje de bienvenida (F() lo guarda en flash, no en RAM)

  pinMode(PIN_LED, OUTPUT);              // Le decimos al ESP32: "el pin 2 va a ser una SALIDA" (nosotros lo controlamos)
  digitalWrite(PIN_LED, LOW);            // Empezar con el LED apagado (LOW = 0 V = apagado en este LED)

  tUltimoCambio = millis();              // Guardamos "ahora" como el instante de referencia para parpadear
}

// ---------------------------------------------------------------------
// loop() se ejecuta una y otra vez, sin parar, mientras la placa tenga
// energía. Aquí va todo lo que debe repetirse constantemente.
// ---------------------------------------------------------------------
void loop() {
  uint32_t ahora = millis();             // millis(): milisegundos desde que la placa se encendió (no se detiene nunca)

  // -------------------------------------------------------------------
  // ¿Por qué millis() y no delay(500)?
  //   delay(500) "congela" el programa medio segundo completo: durante
  //   ese tiempo el ESP32 NO puede leer botones, ni recibir datos por
  //   ESP-NOW, ni reaccionar a una emergencia. En nuestro proyecto final
  //   eso sería peligroso. Con millis() el programa sigue "vivo": solo
  //   consultamos "¿ya pasó el tiempo?" y seguimos de largo si no.
  // -------------------------------------------------------------------
  if (ahora - tUltimoCambio >= PERIODO_PARPADEO_MS) {   // ¿Ya pasó medio segundo desde el último cambio?
    tUltimoCambio = ahora;                               // Si sí: anotamos este instante como el nuevo "último cambio"
    ledEncendido = !ledEncendido;                        // Invertimos el estado: si estaba prendido, se apaga (y viceversa)
    digitalWrite(PIN_LED, ledEncendido ? HIGH : LOW);    // Aplicamos el nuevo estado al pin físico
    Serial.print(F("LED ahora esta: "));                 // Avisamos en el Monitor Serie...
    Serial.println(ledEncendido ? F("ENCENDIDO") : F("APAGADO")); // ...si quedó encendido o apagado
  }

  contadorVueltas++;                     // Cada vuelta del loop suma 1 (loop() se repite miles de veces por segundo)

  // Cada 2 segundos mostramos cuántas vueltas dio el loop, para que
  // VEAS que el programa sigue corriendo sin parar, aunque no cambie el LED.
  static uint32_t tUltimoReporte = 0;    // "static" = se recuerda entre llamadas a loop(), pero solo existe aquí
  if (ahora - tUltimoReporte >= 2000) {  // ¿Ya pasaron 2000 ms (2 segundos)?
    tUltimoReporte = ahora;              // Anotar este instante
    Serial.print(F("El programa lleva funcionando (ms): "));
    Serial.println(ahora);               // Mostrar hace cuánto se encendió la placa
    Serial.print(F("Vueltas del loop desde el ultimo reporte: "));
    Serial.println(contadorVueltas);     // Mostrar cuántas vueltas dio el loop en esos 2 segundos
    contadorVueltas = 0;                 // Reiniciar el contador para el próximo reporte
  }
}

// =====================================================================
// QUE SE SIMPLIFICO (comparado con el proyecto final):
//   - No hay lectura de botones ni joysticks todavia (eso es la practica 2).
//   - No hay ESP-NOW todavia (eso es la practica 3).
//   - El LED aqui solo parpadea; en el proyecto final su velocidad
//     cambia segun si el envio de datos funciona o no (ver MAESTRO/hmi.cpp).
// =====================================================================
