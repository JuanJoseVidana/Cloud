#includ0e <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_AHTX0.h> // Para el AHT20
#include <Adafruit_BMP280.h> // Para el BMP280

// --- Objetos de los Sensores ---
Adafruit_MPU6050 mpu; // Objeto para el MPU6050
Adafruit_AHTX0 aht;   // Objeto para el AHT20
Adafruit_BMP280 bmp;  // Objeto para el BMP280 (usa dirección I2C por defecto 0x76)

// --- Variables para la integración de velocidad y desplazamiento del MPU6050 ---
float vel_x = 0.0; // Velocidad en el eje X (m/s)
float vel_y = 0.0; // Velocidad en el eje Y (m/s)
float vel_z = 0.0; // Velocidad en el eje Z (m/s)

float pos_x = 0.0; // Desplazamiento en el eje X (metros)
float pos_y = 0.0; // Desplazamiento en el eje Y (metros)
float pos_z = 0.0; // Desplazamiento en el eje Z (metros)

unsigned long last_time_mpu = 0; // Para medir el tiempo entre lecturas del MPU6050 (en micros)
const float GRAVITY_MAGNITUDE = 9.81; // Magnitud de la gravedad en m/s^2

// Umbral para considerar que el sensor MPU6050 está quieto (para evitar deriva al no moverse)
// Ajusta este valor según el ruido de tu sensor y la sensibilidad deseada.
const float ACCEL_NOISE_THRESHOLD = 0.2; // m/s^2

// --- Variables para promediar temperaturas ---
float temp_mpu = 0.0;
float temp_aht = 0.0;
float temp_bmp = 0.0;

void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial.println("--- Inicializando todos los sensores ---");

  // --- Inicialización del MPU6050 ---
  if (!mpu.begin()) {
    Serial.println("Error: No se pudo encontrar el MPU6050. Verifica las conexiones.");
    while (1) delay(100);
  }
  Serial.println("MPU6050 encontrado.");
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  last_time_mpu = micros(); // Inicializar el temporizador del MPU6050

  // --- Inicialización del AHT20 ---
  if (!aht.begin()) {
    Serial.println("No se pudo encontrar el sensor AHT20. Verifica las conexiones.");
    while (1) delay(10);
  }
  Serial.println("AHT20 encontrado.");

  // --- Inicialización del BMP280 ---
  if (!bmp.begin()) {
    Serial.println("No se pudo encontrar el sensor BMP280. Verifica las conexiones.");
    while (1) delay(10);
  }
  Serial.println("BMP280 encontrado.");
  bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                  Adafruit_BMP280::SAMPLING_X2,
                  Adafruit_BMP280::SAMPLING_X16,
                  Adafruit_BMP280::FILTER_X16,
                  Adafruit_BMP280::STANDBY_MS_500);

  Serial.println("--- Todos los sensores inicializados. ---");
  Serial.println("Mantén el MPU6050 quieto inicialmente para minimizar la deriva.");
  Serial.println("------------------------------------------------------------------");
}

void loop() {
  // --- Lecturas y Cálculos del MPU6050 ---
  sensors_event_t a, g, temp_event_mpu;
  mpu.getEvent(&a, &g, &temp_event_mpu);
  temp_mpu = temp_event_mpu.temperature; // Almacenar la temperatura del MPU

  // Calcular el tiempo transcurrido (dt) para el MPU6050 en segundos
  unsigned long current_time_mpu = micros();
  float dt = (float)(current_time_mpu - last_time_mpu) / 1000000.0; // dt en segundos
  last_time_mpu = current_time_mpu;

  // Aceleración Lineal (Estimación muy básica, sin compensación de rotación)
  float accel_x_linear = a.acceleration.x;
  float accel_y_linear = a.acceleration.y;
  float accel_z_linear = a.acceleration.z - GRAVITY_MAGNITUDE; // Asumimos gravedad en -Z

  // Integración de Velocidad y Desplazamiento para MPU6050
  if (abs(accel_x_linear) > ACCEL_NOISE_THRESHOLD) {
    vel_x += accel_x_linear * dt;
    pos_x += vel_x * dt;
  } else {
    vel_x = 0;
    pos_x = 0;
  }

  if (abs(accel_y_linear) > ACCEL_NOISE_THRESHOLD) {
    vel_y += accel_y_linear * dt;
    pos_y += vel_y * dt;
  } else {
    vel_y = 0;
    pos_y = 0;
  }

  if (abs(accel_z_linear) > ACCEL_NOISE_THRESHOLD) {
    vel_z += accel_z_linear * dt;
    pos_z += vel_z * dt;
  } else {
    vel_z = 0;
    pos_z = 0;
  }

  // --- Lecturas del AHT20 ---
  sensors_event_t humidity_aht, temp_event_aht;
  aht.getEvent(&humidity_aht, &temp_event_aht);
  temp_aht = temp_event_aht.temperature; // Almacenar la temperatura del AHT20

  // --- Lecturas del BMP280 ---
  temp_bmp = bmp.readTemperature(); // Almacenar la temperatura del BMP280
  float pressure_bmp = bmp.readPressure() / 100; // Presión en hPa
  float altitude_bmp = bmp.readAltitude(1013.25); // Altitud en metros

  // --- Cálculo del promedio de temperatura ---
  float temp_promedio = (temp_mpu + temp_aht + temp_bmp) / 3.0;

  // --- Imprimir TODOS los resultados ---
  Serial.print("--- MPU6050 ---");
  Serial.print(" Acel (m/s^2): X="); Serial.print(a.acceleration.x, 2);
  Serial.print(" Y="); Serial.print(a.acceleration.y, 2);
  Serial.print(" Z="); Serial.print(a.acceleration.z, 2);
  Serial.print(" | Giro (rad/s): X="); Serial.print(g.gyro.x, 2);
  Serial.print(" Y="); Serial.print(g.gyro.y, 2);
  Serial.print(" Z="); Serial.print(g.gyro.z, 2);
  Serial.print(" | Vel (m/s): X="); Serial.print(vel_x, 2);
  Serial.print(" Y="); Serial.print(vel_y, 2);
  Serial.print(" Z="); Serial.print(vel_z, 2);
  Serial.print(" | Pos (m): X="); Serial.print(pos_x, 2);
  Serial.print(" Y="); Serial.print(pos_y, 2);
  Serial.print(" Z="); Serial.print(pos_z, 2);
  Serial.println();

  Serial.print("--- AHT20 ---");
  Serial.print(" Temp: "); Serial.print(temp_aht, 2); Serial.print(" *C");
  Serial.print(" | Humedad: "); Serial.print(humidity_aht.relative_humidity, 2); Serial.print(" %");
  Serial.println();

  Serial.print("--- BMP280 ---");
  Serial.print(" Temp: "); Serial.print(temp_bmp, 2); Serial.print(" *C");
  Serial.print(" | Presión: "); Serial.print(pressure_bmp, 2); Serial.print(" hPa");
  Serial.print(" | Altitud: "); Serial.print(altitude_bmp, 2); Serial.print(" m");
  Serial.println();

  Serial.print(">>> Temperaturas: MPU6050="); Serial.print(temp_mpu, 2);
  Serial.print(" *C | AHT20="); Serial.print(temp_aht, 2);
  Serial.print(" *C | BMP280="); Serial.print(temp_bmp, 2);
  Serial.print(" *C | Promedio="); Serial.print(temp_promedio, 2); Serial.println(" *C");
  Serial.println("------------------------------------------------------------------");

  delay(3000); // Un delay para no saturar el Monitor Serial con tantas lecturas
}