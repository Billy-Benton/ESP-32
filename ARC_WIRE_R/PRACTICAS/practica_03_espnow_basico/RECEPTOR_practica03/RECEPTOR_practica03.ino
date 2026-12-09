// =====================================================================
// PRACTICA 3 : ESP-NOW basico - RECEPTOR
// PLACA      : ESP32 WROOM-32 (la que hara de "RECEPTOR")
// PAREJA     : debes cargar EMISOR_practica03 en OTRA placa
//
// ¿QUÉ APRENDES AQUÍ?
//   Como recibir datos por ESP-NOW usando un CALLBACK: una funcion que
//   el sistema llama SOLA, automaticamente, cada vez que llega un dato.
//   Nunca la llamamos nosotros a mano.
// =====================================================================

#include <WiFi.h>               // Wi-Fi en modo estacion (lo necesita ESP-NOW)
#include <esp_now.h>             // Funciones de ESP-NOW
#include <esp_wifi.h>            // Para fijar el canal Wi-Fi

#if !defined(ESP_ARDUINO_VERSION_MAJOR) || (ESP_ARDUINO_VERSION_MAJOR < 3)
  #error "Actualiza el core esp32 (Espressif Systems) a la version 3.x o superior en el Gestor de tarjetas."
#endif

const uint8_t CANAL_ESPNOW = 1;          // Debe ser el MISMO canal que configuraste en el EMISOR

volatile uint32_t ultimoValorRecibido = 0;   // "volatile": avisa al compilador que esta variable puede
                                              // cambiar en cualquier momento (la toca el callback), para
                                              // que no la "optimice" asumiendo que nunca cambia sola.
volatile uint32_t cantidadRecibidos = 0;     // Cuantos paquetes llegaron en total

// ---------------------------------------------------------------------
// CALLBACK DE RECEPCION (API del core 3.x)
// El sistema llama a esta funcion automaticamente cuando llega un dato.
//   info  : datos de quien lo envio (en esta practica no los usamos)
//   datos : los bytes que llegaron
//   largo : cuantos bytes llegaron
// IMPORTANTE: debe ser una funcion RAPIDA. Nunca uses delay() ni
// Serial.print() largo aqui dentro; solo guardar el dato y salir.
// ---------------------------------------------------------------------
void alRecibirDatos(const esp_now_recv_info_t *info, const uint8_t *datos, int largo) {
  (void)info;                                  // No usamos "info" en esta practica (se indica a proposito)
  if (largo != sizeof(uint32_t)) return;       // Si no llegaron exactamente 4 bytes, no es nuestro dato: ignorar
  uint32_t valor;                              // Variable temporal para interpretar los bytes recibidos
  memcpy(&valor, datos, sizeof(valor));        // Copiar los bytes crudos dentro de un uint32_t
  ultimoValorRecibido = valor;                 // Guardar el valor para que loop() lo pueda mostrar
  cantidadRecibidos++;                         // Sumar 1 al contador de paquetes recibidos
}

void setup() {
  Serial.begin(115200);                   // Abrir el Monitor Serie
  delay(300);                             // Esperar a que el puerto USB se estabilice
  Serial.println(F("\n=== PRACTICA 3: ESP-NOW basico (RECEPTOR) ==="));

  WiFi.mode(WIFI_STA);                    // Modo estacion (igual que en el emisor)
  WiFi.disconnect();                      // Sin conectarse a ningun router
  esp_wifi_set_channel(CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE); // Mismo canal que el emisor

  Serial.print(F("Mi direccion MAC es: "));
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println(F("ERROR: no se pudo iniciar ESP-NOW"));
    return;
  }

  esp_now_register_recv_cb(alRecibirDatos); // "Avisame llamando a esta funcion cuando llegue algo"

  Serial.println(F("Listo. Esperando numeros del emisor..."));
}

void loop() {
  // loop() NO necesita leer nada activamente: el callback ya actualizo
  // las variables en segundo plano. Aqui solo las mostramos de vez en cuando.
  static uint32_t ultimoMostrado = 0xFFFFFFFF; // Valor imposible al inicio, para forzar el primer mensaje
  if (ultimoValorRecibido != ultimoMostrado) {  // ¿Llego un valor nuevo desde la ultima vez que mostramos?
    ultimoMostrado = ultimoValorRecibido;        // Recordar que ya lo mostramos
    Serial.print(F("Recibido: "));
    Serial.print(ultimoValorRecibido);
    Serial.print(F("   (total de paquetes recibidos: "));
    Serial.print(cantidadRecibidos);
    Serial.println(F(")"));
  }
}

// =====================================================================
// QUE SE SIMPLIFICO (comparado con el proyecto final):
//   - Aqui no hay "candado" (portENTER_CRITICAL) porque solo leemos una
//     variable simple; en el proyecto final se usa un candado porque se
//     copia una struct completa, y eso SI puede causar datos corruptos
//     si loop() la lee justo a la mitad de ser escrita (ver
//     MAESTRO/comunicacion.cpp).
//   - No se valida firma/version del paquete (ver practica 4).
// =====================================================================
