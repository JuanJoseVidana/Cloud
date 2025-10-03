#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_MPU6050.h>

// Crea un objeto MPU6050
Adafruit_MPU6050 mpu;

// --- Variables para la integración de velocidad ---
float vel_x = 0.0; // Velocidad en el eje X (m/s)
float vel_y = 0.0; // Velocidad en el eje Y (m/s)
float vel_z = 0.0; // Velocidad en el eje Z (m/s)

unsigned long last_time = 0; // Para medir el tiempo entre lecturas (en micros)
const float GRAVITY_MAGNITUDE = 9.81; // Magnitud de la gravedad en m/s^2

// Umbral para considerar que el sensor está quieto (para evitar deriva al no moverse)
// Ajusta este valor según el ruido de tu sensor y la sensibilidad deseada.
const float ACCEL_NOISE_THRESHOLD = 0.2; // m/s^2 (un valor bajo, puede necesitar ajuste)

void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial.println("Inicializando MPU6050 (Adafruit) para medir velocidad...");

  if (!mpu.begin()) {
    Serial.println("Error: No se pudo encontrar el MPU6050. Verifica las conexiones.");
    while (1) delay(100);
  }
  Serial.println("MPU6050 encontrado.");

  // Configurar el rango del acelerómetro y giroscopio
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G); // Rango de +/- 8G
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);     // Rango de +/- 500 deg/s
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);  // Filtro de 21 Hz

  // Inicializar el temporizador
  last_time = micros();

  Serial.println("Listo para medir. ¡Mueve el sensor!");
  Serial.println("----------------------------------------");
}

void loop() {
  // Obtener un nuevo evento de los sensores
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  // Calcular el tiempo transcurrido (dt) en segundos
  unsigned long current_time = micros();
  float dt = (float)(current_time - last_time) / 1000000.0; // dt en segundos
  last_time = current_time;

  // --- Detección y Sustracción de la Gravedad (APROXIMACIÓN MUY BÁSICA) ---
  // Esta es la parte más difícil sin fusión de sensores.
  // Asumiremos que el sensor está en una orientación relativamente plana
  // y que la gravedad afecta principalmente al eje Z.
  // Esto NO funcionará si el sensor se inclina significativamente.
  float accel_x_linear = a.acceleration.x;
  float accel_y_linear = a.acceleration.y;
  float accel_z_linear = a.acceleration.z;

  // Si el sensor está en reposo y plano, el eje Z medirá la gravedad.
  // Para obtener la aceleración *lineal* (sin gravedad), restamos la gravedad.
  // Esta sustracción es la fuente principal de errores si el sensor no está plano.
  // También, necesitamos un valor de "bias" para el eje Z que compense el valor de gravedad.
  // Una forma sencilla es asumir que cuando está quieto, la lectura del eje Z es 9.81 m/s^2
  // y cualquier exceso o defecto es aceleración lineal.

  // Si el sensor está quieto, la aceleración total es la gravedad.
  // Cuando se mueve, la aceleración total es (aceleración_lineal + gravedad).
  // Para obtener aceleración_lineal, necesitamos (aceleración_total - gravedad).
  // La dirección de la gravedad cambia con la orientación.

  // Simplificación extrema: Si no hay movimiento, la velocidad debe ser 0.
  // Usaremos un umbral para decidir si hay movimiento real o solo ruido/gravedad.
  // Si la magnitud total de la aceleración *sin considerar la gravedad*
  // es menor que un umbral, consideramos que no hay movimiento y la velocidad es cero.

  // Para hacer esto, primero intentamos compensar la gravedad en Z.
  // Esto es una HEURÍSTICA, NO una solución robusta.
  // Esto solo funciona bien si el sensor está mayormente plano.
  accel_z_linear -= GRAVITY_MAGNITUDE; // Asume que la gravedad está en -Z

  // --- Integración de Velocidad (Velocidad = Velocidad Anterior + Aceleración * dt) ---
  // Detectar si la aceleración en un eje es mayor que el ruido/umbral.
  // Si es menor, asumimos que el sensor está quieto en ese eje y reiniciamos la velocidad.
  // Esto es para combatir la deriva cuando el sensor no se mueve.

  if (abs(accel_x_linear) > ACCEL_NOISE_THRESHOLD) {
    vel_x += accel_x_linear * dt;
  } else {
    vel_x = 0; // Si no hay aceleración significativa, la velocidad es 0
  }

  if (abs(accel_y_linear) > ACCEL_NOISE_THRESHOLD) {
    vel_y += accel_y_linear * dt;
  } else {
    vel_y = 0;
  }

  // Para el eje Z, la compensación de gravedad es más crítica y compleja.
  // Si el sensor se mueve verticalmente, accel_z_linear debería reflejarlo.
  // La "resta de gravedad" ya se hizo arriba, pero es muy rudimentaria.
  if (abs(accel_z_linear) > ACCEL_NOISE_THRESHOLD) {
    vel_z += accel_z_linear * dt;
  } else {
    vel_z = 0;
  }

  // --- Imprimir resultados ---
  Serial.print("Accel (X,Y,Z): ");
  Serial.print(a.acceleration.x, 2); Serial.print(", ");
  Serial.print(a.acceleration.y, 2); Serial.print(", ");
  Serial.print(a.acceleration.z, 2);
  Serial.print(" | Vel (X,Y,Z) [m/s]: ");
  Serial.print(vel_x, 2); Serial.print(", ");
  Serial.print(vel_y, 2); Serial.print(", ");
  Serial.print(vel_z, 2);
  Serial.println();

  delay(10); // Pequeña pausa para no saturar el monitor serial
}