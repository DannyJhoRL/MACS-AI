/************************************************************
 * Proyecto: MACS-AI - Control Ambiental Inteligente
 * Integrantes: Lizbeth Andrea Castillo Maldonado, Daniela Jhoan Rosas Landeros
 * Fecha: Dic/2025
 *
 * Descripción general:
 * Este programa implementa la lógica principal del sistema 
 * MACS-AI utilizando un ESP32. Se leen sensores ambientales, 
 * se toman entradas del usuario (potenciómetro y botón) y se 
 * controla un módulo de relés y un NeoPixel como feedback 
 * visual. 
 *
 * Para efectos de demostración, la parte de “IA en la nube” 
 * se simula mediante una función local que devuelve una 
 * decisión como si viniera del backend.
 ************************************************************/

#include <Wire.h>
#include <Adafruit_BME280.h>
#include <Adafruit_NeoPixel.h>

// -------------------------
// Definición de Pines
// -------------------------

// Sensor BME280 (I2C)
#define I2C_SDA  32   // Conectado a C34 según tu montaje
#define I2C_SCL  33   // Conectado a C32

// Potenciómetro (ADC)
#define PIN_POT  35   // Conectado a G35 → ADC

// Botón
#define PIN_BTN  25   // Según tu montaje en el ESP32 (confírmalo)
                      // Aquí se asume D25 basado en tus restricciones

// NeoPixel
#define PIN_NEOPIXEL 4    // DIN conectado a D4
#define NUM_PIXELS   1    // Solo 1 LED

// Módulo de relés
#define RELAY_1 5
#define RELAY_2 18
#define RELAY_3 19
#define RELAY_4 21

// -------------------------
// Objetos globales
// -------------------------
Adafruit_BME280 bme; 
Adafruit_NeoPixel pixel(NUM_PIXELS, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

// Variables para lógica interna
unsigned long lastSend = 0;
unsigned long interval = 5000;  // Cada 5 s se simula comunicación
bool iaCommandActive = false;


// ---------------------------------------------------------------
// Función simulada: Representa una llamada al backend + Gemini AI
// ---------------------------------------------------------------
String simularDecisionIA(float temp, float hum, float voc, int setpoint)
{
    // Esta función devuelve una “decisión” falsa solo para la demo.
    // Se puede modificar para tus pruebas o presentación.

    if (hum > 60) {
        return "encender_ventilador";
    }
    if (temp > setpoint) {
        return "activar_enfriamiento";
    }
    if (voc > 200) {
        return "alerta_calidad_aire";
    }

    return "sin_cambios";
}


// ---------------------------------------------------------------
// Control del NeoPixel según el estado del sistema
// ---------------------------------------------------------------
void actualizarPixel(String comando)
{
    if (comando == "encender_ventilador") {
        pixel.setPixelColor(0, pixel.Color(0, 0, 255));  // Azul
    }
    else if (comando == "activar_enfriamiento") {
        pixel.setPixelColor(0, pixel.Color(0, 255, 255)); // Aqua
    }
    else if (comando == "alerta_calidad_aire") {
        pixel.setPixelColor(0, pixel.Color(255, 0, 0)); // Rojo
    }
    else {
        pixel.setPixelColor(0, pixel.Color(0, 255, 0)); // Verde = normal
    }

    pixel.show();
}


// ---------------------------------------------------------------
// Configuración inicial del programa
// ---------------------------------------------------------------
void setup() {

    Serial.begin(115200);
    delay(2000);

    // Inicializar I2C
    Wire.begin(I2C_SDA, I2C_SCL);

    // Inicializar sensor BME280
    if (!bme.begin(0x76)) {
        Serial.println("Error: No se detectó el BME280.");
        while (1);
    }

    // Configurar pines de relés
    pinMode(RELAY_1, OUTPUT);
    pinMode(RELAY_2, OUTPUT);
    pinMode(RELAY_3, OUTPUT);
    pinMode(RELAY_4, OUTPUT);

    // Estado inicial: todo apagado
    digitalWrite(RELAY_1, LOW);
    digitalWrite(RELAY_2, LOW);
    digitalWrite(RELAY_3, LOW);
    digitalWrite(RELAY_4, LOW);

    // Botón
    pinMode(PIN_BTN, INPUT);

    // NeoPixel
    pixel.begin();
    pixel.setBrightness(50);
    pixel.show();

    Serial.println("=== Sistema MACS-AI Iniciado ===");
}


// ---------------------------------------------------------------
// Bucle principal
// ---------------------------------------------------------------
void loop() {

    // 1) Leer sensor BME280
    float temp = bme.readTemperature();
    float hum  = bme.readHumidity();
    float voc  = random(50, 350); 
    // Nota: El BME280 real NO mide VOC, así que simulamos valor.

    // 2) Leer potenciómetro (valor deseado)
    int potRaw = analogRead(PIN_POT);
    int setTemp = map(potRaw, 0, 4095, 15, 30);

    // 3) Leer botón
    bool boton = digitalRead(PIN_BTN);

    if (boton) {
        Serial.println("Botón presionado → forzar actualización inmediata.");
        lastSend = 0;  
    }

    // 4) Simulación de "envío" cada 5 s
    if (millis() - lastSend >= interval) {

        lastSend = millis();
        Serial.println("\n--- Envío de datos al backend ---");
        Serial.print("Temp: "); Serial.println(temp);
        Serial.print("Hum:  "); Serial.println(hum);
        Serial.print("VOC:  "); Serial.println(voc);
        Serial.print("Setpoint usuario: "); Serial.println(setTemp);

        // --- Simular respuesta IA ---
        String comandoIA = simularDecisionIA(temp, hum, voc, setTemp);
        Serial.print("Respuesta IA: ");
        Serial.println(comandoIA);

        // --- Actuar según orden ---
        if (comandoIA == "encender_ventilador") {
            digitalWrite(RELAY_1, HIGH);
        }
        else if (comandoIA == "activar_enfriamiento") {
            digitalWrite(RELAY_2, HIGH);
        }
        else if (comandoIA == "alerta_calidad_aire") {
            digitalWrite(RELAY_3, HIGH);
        }
        else {
            digitalWrite(RELAY_1, LOW);
            digitalWrite(RELAY_2, LOW);
            digitalWrite(RELAY_3, LOW);
            digitalWrite(RELAY_4, LOW);
        }

        // Actualizar NeoPixel según comando
        actualizarPixel(comandoIA);
    }

    delay(50);
}
// Fin de src/main.cpp