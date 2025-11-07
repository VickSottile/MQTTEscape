#include <WiFi.h>
#include <AsyncMqttClient.h>
#include <Adafruit_NeoPixel.h>

// --- CONFIGURACIÓN WiFi ---
const char* ssid = "Personal-AA1-2.4GHz";
const char* password = "17EFB6CAA1";

// --- CONFIGURACIÓN MQTT ---
const char* mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;

// --- CONFIGURACIÓN NEOPIXEL ---
#define LED_PIN 5        // Pin donde está conectada la tira
#define LED_COUNT 8      // 8 grupos = 8 neopixels

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// --- CLIENTE MQTT ---
AsyncMqttClient mqttClient;

// Tópicos para cada grupo
const char* topics[LED_COUNT] = {
  "sala1/esim",
  "sala2/esim",
  "sala3/esim",
  "sala4/esim",
  "sala5/esim",
  "sala6/esim",
  "sala7/esim",
  "sala8/esim"
};

// --- FUNCIONES ---
void connectToWifi() {
  Serial.print("Conectando a WiFi ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
}

void connectToMqtt() {
  Serial.println("Conectando a MQTT...");
  mqttClient.connect();
}

void onWifiEvent(WiFiEvent_t event) {
  if(event == SYSTEM_EVENT_STA_GOT_IP) {
    Serial.println("WiFi conectado ✅");
    Serial.println(WiFi.localIP());
    connectToMqtt();
  }
  else if(event == SYSTEM_EVENT_STA_DISCONNECTED) {
    Serial.println("WiFi desconectado ❌ - Reintentando...");
    WiFi.begin(ssid, password);
  }
}

void onMqttConnect(bool sessionPresent) {
  Serial.println("MQTT conectado ✅");

  for (int i = 0; i < LED_COUNT; i++) {
    mqttClient.subscribe(topics[i], 1);
    Serial.print("Suscripto a: ");
    Serial.println(topics[i]);
  }
}

void onMqttDisconnect(AsyncMqttClientDisconnectReason reason) {
  Serial.println("MQTT desconectado ❌ - Reintentando...");
  delay(2000);
  connectToMqtt();
}

void onMqttMessage(char* topic, char* payload,
                   AsyncMqttClientMessageProperties properties,
                   size_t len, size_t index, size_t total) {

  // Convertimos payload a String para usarlo
  String message;
  for (size_t i = 0; i < len; i++) {
    message += (char)payload[i];
  }

  Serial.print("Mensaje recibido en ");
  Serial.print(topic);
  Serial.print(": ");
  Serial.println(message);

  // Determinar qué LED encender
  for (int i = 0; i < LED_COUNT; i++) {
    if (String(topic) == topics[i]) {

      if (message == "OK" || message == "on" || message == "trigger") {
        // Enciende el LED VERDE para ese grupo
        strip.setPixelColor(i, strip.Color(0, 150, 0));
        strip.show();
        Serial.printf("➡ LED del grupo %d encendido (VERDE)\n", i+1);

      } else if (message == "OFF") {
        // Apaga el LED
        strip.setPixelColor(i, strip.Color(0, 0, 0));
        strip.show();
        Serial.printf("⬅ LED del grupo %d apagado\n", i+1);
      }
    }
  }
}

// --- SETUP ---
void setup() {
  Serial.begin(115200);

  strip.begin();
  strip.clear();
  strip.show();

  WiFi.onEvent(onWifiEvent);

  mqttClient.onConnect(onMqttConnect);
  mqttClient.onDisconnect(onMqttDisconnect);
  mqttClient.onMessage(onMqttMessage);
  mqttClient.setServer(mqttServer, mqttPort);

  connectToWifi();
}

// --- LOOP ---
void loop() {
  // Todo se maneja por eventos, no hace falta escribir nada acá
}
