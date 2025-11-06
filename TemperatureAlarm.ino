#include <DHT.h>

// --- Definiciones de Pines ---
#define DHTPIN 2      // Pin del sensor DHT
#define DHTTYPE DHT11   // Tipo de sensor DHT (puede ser DHT11, DHT22, etc.)

// --- Pines para Arduino Play Shield V2 ---
#define RED_LED_PIN 3   // Pin para el LED rojo (temperatura alta)
#define BLUE_LED_PIN 6  // Pin para el LED azul (temperatura baja)
#define GREEN_LED_PIN 5 // Pin para el LED verde (temperatura normal)
#define YELLOW_LED_PIN 11 // Pin para el LED amarillo (error de componente)
#define BUZZER_PIN 7    // Pin para el zumbador (VERIFICAR)

// --- Inicialización de Componentes ---
DHT dht(DHTPIN, DHTTYPE);

// --- Variables Globales ---
unsigned long buzzerStartTime = 0; // Para controlar el tiempo del zumbador
const unsigned long buzzerDuration = 5 * 60 * 1000; // 5 minutos en milisegundos
bool lowTempAlarmActive = false; // Estado de la alarma de baja temperatura
bool buzzerTimerExpired = false; // Indica si el temporizador del zumbador ha expirado

void setup() {
  // Configurar los pines de los LEDs como salidas
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BLUE_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);

  // Configurar el pin del zumbador como salida
  pinMode(BUZZER_PIN, OUTPUT);

  // Iniciar la comunicación serie para depuración
  Serial.begin(9600);
  Serial.println("Sistema de Alarma de Temperatura Iniciado");

  // Iniciar el sensor DHT
  dht.begin();

  // Comprobación inicial de componentes
  // Esperar un par de segundos para que el sensor se estabilice
  delay(2000);

  float t = dht.readTemperature();
  // isnan (is not a number) se usa para verificar si la lectura es válida
  if (isnan(t)) {
    Serial.println("Error al leer del sensor DHT!");
    // Encender el LED amarillo si hay un error
    digitalWrite(YELLOW_LED_PIN, HIGH);
    // Mantener el LED amarillo encendido indefinidamente si el sensor falla al inicio
    while(1);
  } else {
    Serial.println("Sensor DHT detectado correctamente.");
    // Apagar todos los LEDs al inicio si el sensor funciona
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(BLUE_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(YELLOW_LED_PIN, LOW);
  }
}

void loop() {
  // Esperar 2 segundos entre mediciones para no sobrecargar el sensor
  delay(2000);

  // Leer la temperatura
  float t = dht.readTemperature();

  // --- Manejo de Errores del Sensor ---
  if (isnan(t)) {
    Serial.println("Error al leer del sensor DHT!");
    digitalWrite(YELLOW_LED_PIN, HIGH);
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(BLUE_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, LOW);
    noTone(BUZZER_PIN);
    return; // Salir de la función loop si hay error
  } else {
    // Si el sensor funciona, asegurarse que el LED amarillo esté apagado
    digitalWrite(YELLOW_LED_PIN, LOW);
  }

  Serial.print("Temperatura: ");
  Serial.print(t);
  Serial.println(" *C");

  // --- Lógica de Control de Temperatura ---

  // Condición de Temperatura Alta
  if (t > 38.0) {
    Serial.println("ALERTA: Temperatura ALTA");

    // Zumbador con pitido secuencial (ej: 2 pitidos por segundo)
    tone(BUZZER_PIN, 1000, 100); // Tono de 1000Hz por 100ms
    delay(500);
    noTone(BUZZER_PIN);
    delay(500);

    digitalWrite(RED_LED_PIN, HIGH);
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(BLUE_LED_PIN, LOW);

    // Reiniciar estado de alarma de baja temperatura
    lowTempAlarmActive = false;
    buzzerTimerExpired = false;
  }
  // Condición de Temperatura Baja
  else if (t < 18.0) {
    Serial.println("ALERTA: Temperatura BAJA");

    // Activar el zumbador continuo si no se ha activado ya
    if (!lowTempAlarmActive) {
      Serial.println("Activando alarma de baja temperatura.");
      lowTempAlarmActive = true;
      buzzerTimerExpired = false;
      buzzerStartTime = millis();
      tone(BUZZER_PIN, 800); // Tono continuo
    }

    digitalWrite(BLUE_LED_PIN, HIGH);
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(RED_LED_PIN, LOW);
  }
  // Condición de Temperatura Normal
  else {
    Serial.println("Temperatura Normal");
    digitalWrite(GREEN_LED_PIN, HIGH);
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(BLUE_LED_PIN, LOW);
    noTone(BUZZER_PIN); // Apagar el zumbador

    // Reiniciar estado de alarma de baja temperatura
    lowTempAlarmActive = false;
    buzzerTimerExpired = false;
  }

  // --- Manejo del Temporizador del Zumbador para Baja Temperatura ---
  // Si la alarma de baja temperatura está activa y el tiempo no ha expirado
  if (lowTempAlarmActive && !buzzerTimerExpired) {
    // Comprobar si han pasado 5 minutos
    if (millis() - buzzerStartTime >= buzzerDuration) {
      Serial.println("5 minutos han pasado. Apagando zumbador.");
      noTone(BUZZER_PIN);
      buzzerTimerExpired = true; // Marcar que el tiempo ha expirado
    }
  }
}
