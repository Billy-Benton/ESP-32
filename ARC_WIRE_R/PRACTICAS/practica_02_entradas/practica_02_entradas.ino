// =====================================================================
// PRACTICA 2 : Entradas (joysticks, potenciometro y pulsadores)
// PLACA      : ESP32 WROOM-32, 1 sola placa (la del futuro MANDO)
// NECESITAS  : 2 joysticks analogicos, 1 potenciometro, 2 pulsadores
//
// ¿QUÉ APRENDES AQUÍ?
//   1. analogRead(): leer un voltaje variable (joystick, potenciometro).
//   2. digitalRead() con INPUT_PULLUP: leer un pulsador sin resistencias externas.
//   3. "Zona muerta": por que hay que ignorar pequenos temblores cerca
//      del centro de un joystick.
//   4. Antirrebote (debounce) basico: por que un boton "rebota" al
//      presionarlo y como evitar que eso se cuente como varios clics.
// =====================================================================

// ---------------------------------------------------------------------
// PINES (mismos que usara el MANDO del proyecto final)
// ---------------------------------------------------------------------
const uint8_t PIN_JOY1_X = 34;           // Joystick 1, eje horizontal (ADC1: funciona junto con ESP-NOW)
const uint8_t PIN_JOY1_Y = 35;           // Joystick 1, eje vertical
const uint8_t PIN_POT1   = 36;           // Potenciometro 1 (pin "VP" del DevKit)
const uint8_t PIN_BOTON1 = 18;           // Pulsador de prueba 1 (entre el pin y GND)
const uint8_t PIN_BOTON2 = 19;           // Pulsador de prueba 2 (entre el pin y GND)

// ---------------------------------------------------------------------
// AJUSTES
// ---------------------------------------------------------------------
const int ZONA_MUERTA_PORC = 8;          // % cerca del centro del joystick que se ignora (evita temblores)
const uint32_t TIEMPO_ANTIREBOTE_MS = 30; // Un boton debe estar estable este tiempo para aceptar su cambio
const uint32_t INTERVALO_IMPRESION_MS = 300; // Cada cuanto se imprime el panel completo

// ---------------------------------------------------------------------
// VARIABLES PARA LA CALIBRACION DEL JOYSTICK
// ---------------------------------------------------------------------
int centroJoy1X = 2048;                  // Valor "en reposo" del eje X (se mide en setup)
int centroJoy1Y = 2048;                  // Valor "en reposo" del eje Y

// ---------------------------------------------------------------------
// ESTRUCTURA PARA EL ANTIRREBOTE DE CADA BOTON
// Agrupamos en un solo "paquete" todo lo que necesitamos recordar de
// un boton, en lugar de tener 4 variables sueltas por cada uno.
// ---------------------------------------------------------------------
struct Boton {
  uint8_t  pin;                          // En que pin esta conectado
  bool     estable;                      // Ultimo nivel que aceptamos como "real" (sin rebotes)
  bool     ultimaLectura;                // Ultima lectura cruda (puede estar rebotando)
  uint32_t tCambio;                      // Instante del ultimo cambio de la lectura cruda
};

Boton boton1 = { PIN_BOTON1, HIGH, HIGH, 0 }; // Empieza "suelto" (HIGH) porque usamos pull-up
Boton boton2 = { PIN_BOTON2, HIGH, HIGH, 0 }; // Idem

// ---------------------------------------------------------------------
// Promedia varias lecturas para reducir el ruido electrico del ADC.
// ---------------------------------------------------------------------
int leerPromedio(uint8_t pin, uint8_t muestras) {
  long suma = 0;                                    // Acumulador (long: puede sumar muchos numeros grandes)
  for (uint8_t i = 0; i < muestras; i++) {          // Repetir "muestras" veces...
    suma += analogRead(pin);                        // ...sumar una lectura nueva del ADC (0 a 4095)
  }
  return (int)(suma / muestras);                    // Devolver el promedio
}

// ---------------------------------------------------------------------
// Convierte la lectura cruda de un eje a un porcentaje -100..+100,
// ignorando los pequenos temblores cerca del centro (zona muerta).
// ---------------------------------------------------------------------
int ejeAPorcentaje(uint8_t pin, int centro) {
  int  crudo = leerPromedio(pin, 4);                       // Lectura promediada (0..4095)
  long delta = (long)crudo - centro;                       // Cuanto se alejo del centro (puede ser negativo)
  long tramo = (delta >= 0) ? (4095L - centro) : (long)centro; // Recorrido disponible hacia ese lado
  if (tramo < 1) tramo = 1;                                // Evitar dividir entre cero
  long pct = constrain(delta * 100L / tramo, -100L, 100L); // Convertir a porcentaje y limitar a -100..100
  long absPct = (pct < 0) ? -pct : pct;                    // Valor absoluto (sin signo), para comparar con la zona muerta
  if (absPct < ZONA_MUERTA_PORC) return 0;                 // Dentro de la zona muerta: tratamos como "centro" (0)
  return (int)pct;                                         // Fuera de la zona muerta: devolver el valor real
}

// ---------------------------------------------------------------------
// Actualiza un boton con antirrebote. Devuelve true SOLO en el instante
// en que se confirma que paso de "suelto" a "presionado".
// ---------------------------------------------------------------------
bool actualizarBoton(Boton &b) {                        // "&" = recibimos el boton "de verdad", no una copia
  bool lectura = digitalRead(b.pin);                    // Leer el pin ahora mismo
  if (lectura != b.ultimaLectura) {                     // ¿La lectura cruda cambio respecto a la anterior?
    b.ultimaLectura = lectura;                           // Recordar la nueva lectura cruda
    b.tCambio = millis();                                // Anotar en que momento cambio
  }
  bool huboClic = false;                                 // Por defecto: no hubo clic en esta vuelta
  // Si la lectura lleva estable el tiempo minimo Y es distinta de lo que ya teniamos aceptado...
  if ((millis() - b.tCambio) >= TIEMPO_ANTIREBOTE_MS && lectura != b.estable) {
    b.estable = lectura;                                 // Aceptamos el nuevo nivel como "real"
    if (b.estable == LOW) huboClic = true;               // Si paso a LOW, es que se acaba de presionar
  }
  return huboClic;
}

void setup() {
  Serial.begin(115200);                  // Abrir el Monitor Serie
  delay(300);                            // Esperar a que el puerto USB se estabilice
  Serial.println(F("\n=== PRACTICA 2: Entradas ==="));

  analogReadResolution(12);              // El ADC del ESP32 trabaja con 12 bits: valores de 0 a 4095
  pinMode(PIN_BOTON1, INPUT_PULLUP);     // Pull-up interno: el pin queda en HIGH hasta que el boton lo una a GND
  pinMode(PIN_BOTON2, INPUT_PULLUP);     // Idem para el segundo boton

  // CALIBRACION: se asume que al encender, los joysticks estan sueltos (en el centro).
  Serial.println(F("Calibrando centro de los joysticks... no los toques."));
  centroJoy1X = leerPromedio(PIN_JOY1_X, 32); // Promediar 32 lecturas para un centro mas preciso
  centroJoy1Y = leerPromedio(PIN_JOY1_Y, 32); // Idem para el eje Y
  Serial.print(F("Centro X = ")); Serial.print(centroJoy1X);
  Serial.print(F("   Centro Y = ")); Serial.println(centroJoy1Y);
}

void loop() {
  // ---- Leer los 2 botones con antirrebote ----
  bool clic1 = actualizarBoton(boton1);           // true SOLO en el instante del clic
  bool clic2 = actualizarBoton(boton2);
  if (clic1) Serial.println(F(">>> CLIC en Boton 1"));   // Avisar de inmediato cuando ocurre (no esperar al panel)
  if (clic2) Serial.println(F(">>> CLIC en Boton 2"));

  // ---- Imprimir el panel completo cada cierto tiempo (para no saturar el Monitor Serie) ----
  static uint32_t tUltimaImpresion = 0;           // Recordado entre llamadas a loop()
  uint32_t ahora = millis();
  if (ahora - tUltimaImpresion >= INTERVALO_IMPRESION_MS) {
    tUltimaImpresion = ahora;

    int joyX = ejeAPorcentaje(PIN_JOY1_X, centroJoy1X);   // -100..100
    int joyY = ejeAPorcentaje(PIN_JOY1_Y, centroJoy1Y);   // -100..100
    int potCrudo = analogRead(PIN_POT1);                  // 0..4095
    int potPct = map(potCrudo, 0, 4095, 0, 100);          // Convertir a 0..100 %

    Serial.print(F("Joy1 X=")); Serial.print(joyX);
    Serial.print(F("  Y="));    Serial.print(joyY);
    Serial.print(F("   | Pot=")); Serial.print(potPct); Serial.print(F("%"));
    Serial.print(F("   | Boton1=")); Serial.print(boton1.estable == LOW ? F("PRESIONADO") : F("suelto"));
    Serial.print(F("   | Boton2=")); Serial.println(boton2.estable == LOW ? F("PRESIONADO") : F("suelto"));
  }
}

// =====================================================================
// QUE SE SIMPLIFICO (comparado con el proyecto final):
//   - Aqui solo hay 2 pulsadores de prueba; MAESTRO/entradas.cpp lee 10.
//   - El filtro del potenciometro aqui es una simple lectura; en
//     MAESTRO/entradas.cpp se usa ademas un filtro exponencial (mas suave).
//   - Todavia no se envia nada por ESP-NOW (eso empieza en la practica 3).
// =====================================================================
