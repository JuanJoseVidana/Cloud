#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

// Objeto para el sensor AHT20
Adafruit_AHTX0 aht;

// Objeto para el sensor BMP280
Adafruit_BMP280 bmp; // Usa la dirección I2C por defecto 0x76

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10); // Espera a que el puerto serial esté disponible

  Serial.println("Inicializando AHT20 y BMP280...");

  // Inicializar AHT20
  if (!aht.begin()) {
    Serial.println("No se pudo encontrar el sensor AHT20. Verifica las conexiones.");
    while (1) delay(10);
  }
  Serial.println("AHT20 encontrado.");

  // Inicializar BMP280
  if (!bmp.begin()) {
    Serial.println("No se pudo encontrar el sensor BMP280. Verifica las conexiones.");
    while (1) delay(10);
  }
  Serial.println("BMP280 encontrado.");

  /* Configuración opcional para el BMP280 */
  bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,     // Modo de muestreo normal
                  Adafruit_BMP280::SAMPLING_X2,     // Muestreo de temperatura x2
                  Adafruit_BMP280::SAMPLING_X16,    // Muestreo de presión x16
                  Adafruit_BMP280::FILTER_X16,      // Filtro de x16
                  Adafruit_BMP280::STANDBY_MS_500); // Tiempo de espera de 500ms
}

void loop() {
  // Leer datos del AHT20
  sensors_event_t humidity, temp_aht;
  aht.getEvent(&humidity, &temp_aht);

  Serial.print("Temperatura (AHT20): ");
  Serial.print(temp_aht.temperature);
  Serial.println(" *C");
  Serial.print("Humedad (AHT20): ");
  Serial.print(humidity.relative_humidity);
  Serial.println(" %");

  // Leer datos del BMP280
  Serial.print("Temperatura (BMP280): ");
  Serial.print(bmp.readTemperature());
  Serial.println(" *C");
  Serial.print("Presión: ");
  Serial.print(bmp.readPressure() / 100); // Presión en hPa (hectopascales)
  Serial.println(" hPa");
  Serial.print("Altitud aproximada: ");
  Serial.print(bmp.readAltitude(1013.25)); // Altitud en metros (usando la presión a nivel del mar por defecto)
  Serial.println(" m");

  Serial.println("----------------------------------------");

  delay(2000); // Espera 2 segundos antes de la siguiente lectura
}