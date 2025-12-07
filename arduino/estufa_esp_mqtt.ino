/*
  estufa_esp_mqtt.ino
  Sketch alternativo para ESP8266 / ESP32 com publish MQTT + HTTP control

  Dependências:
  - PubSubClient
  - DHT sensor library
  - Para ESP8266: ESP8266 core (inclui ESP8266WiFi, ESP8266WebServer)
  - Para ESP32: ESP32 core (inclui WiFi, WebServer)

  Configure os parâmetros de rede/MQTT abaixo antes de compilar.
*/

#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266WebServer.h>
#elif defined(ESP32)
  #include <WiFi.h>
  #include <WebServer.h>
#else
  #error "Este sketch é para ESP8266 ou ESP32"
#endif

#include <PubSubClient.h>
#include <DHT.h>

// --------- CONFIGURAÇÃO (edite antes de compilar) ---------
const char* WIFI_SSID = "YOUR_SSID";
const char* WIFI_PASS = "YOUR_PASSWORD";
const char* MQTT_SERVER = "192.168.1.10"; // IP do broker MQTT
const uint16_t MQTT_PORT = 1883;
const char* MQTT_USER = ""; // deixe vazio se não usar
const char* MQTT_PASS = "";
const char* CLIENT_ID = "estufa_esp"; // mude se precisar

// Tópicos MQTT
const char* TOPIC_TELEMETRY_BASE = "estufa/telemetry"; // publica: estufa/telemetry/temperature, /humidity, /soil
const char* TOPIC_CONTROL_FAN = "estufa/control/fan"; // subscreve: payload "ON"/"OFF"
const char* TOPIC_CONTROL_PUMP = "estufa/control/pump";

// Pines (ajuste conforme sua placa)
#define DHTPIN 2           // GPIO onde o DHT está conectado (GPIO2 é um valor comum)
#define DHTTYPE DHT11

#if defined(ESP8266)
  const int SOIL_PIN = A0;      // ESP8266 tem A0
#else
  const int SOIL_PIN = 34;      // Exemplo para ESP32 (ADC1_CH6) - ajuste conforme seu hardware
#endif

const int RELAY_FAN_PIN = 5;    // alterar conforme fiação (GPIO5 como exemplo)
const int RELAY_PUMP_PIN = 4;   // alterar conforme fiação

// Controle
const float TEMP_MAX = 30.0;
const float TEMP_HYST = 1.5;
const int SOIL_THRESHOLD = 500; // 0-1023
const unsigned long SOIL_WATER_INTERVAL = 1000UL * 60UL * 60UL * 6UL; // 6 horas
const unsigned long PUMP_ON_DURATION = 15UL * 1000UL; // 15 segundos
const bool RELAY_ACTIVE_LOW = true;

// Periodicidade
const unsigned long TELEMETRY_INTERVAL = 10UL * 1000UL; // publica telemetria a cada 10s

// ----------------------------------------------------------

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient mqtt(espClient);

#if defined(ESP8266)
  ESP8266WebServer server(80);
#else
  WebServer server(80);
#endif

bool fanOn = false;
unsigned long lastWaterTime = 0;
unsigned long lastTelemetry = 0;

// Helpers
void setRelay(int pin, bool on) {
  if (RELAY_ACTIVE_LOW) digitalWrite(pin, on ? LOW : HIGH);
  else digitalWrite(pin, on ? HIGH : LOW);
}

void publishTelemetry(const char* subtopic, String &payload) {
  String topic = String(TOPIC_TELEMETRY_BASE) + "/" + subtopic;
  mqtt.publish(topic.c_str(), payload.c_str());
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String t = String(topic);
  String message;
  for (unsigned int i=0;i<length;i++) message += (char)payload[i];

  message.trim();

  if (t == String(TOPIC_CONTROL_FAN)) {
    if (message.equalsIgnoreCase("ON") || message == "1") {
      fanOn = true;
      setRelay(RELAY_FAN_PIN, true);
    } else if (message.equalsIgnoreCase("OFF") || message == "0") {
      fanOn = false;
      setRelay(RELAY_FAN_PIN, false);
    }
  } else if (t == String(TOPIC_CONTROL_PUMP)) {
    if (message.equalsIgnoreCase("ON") || message == "1") {
      setRelay(RELAY_PUMP_PIN, true);
      delay( (unsigned long)PUMP_ON_DURATION );
      setRelay(RELAY_PUMP_PIN, false);
      lastWaterTime = millis();
    }
  }
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    if (millis() - start > 20000) break; // timeout 20s
  }
}

void connectMQTT() {
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  while (!mqtt.connected()) {
    String id = String(CLIENT_ID) + "-" + String(random(0xffff), HEX);
    if (mqtt.connect(id.c_str(), MQTT_USER, MQTT_PASS)) {
      mqtt.subscribe(TOPIC_CONTROL_FAN);
      mqtt.subscribe(TOPIC_CONTROL_PUMP);
      break;
    }
    delay(2000);
  }
}

String getStatusJson(float t, float h, int soil) {
  String s = "{";
  s += "\"temp\":" + String(t,1) + ",";
  s += "\"hum\":" + String(h,1) + ",";
  s += "\"soil\":" + String(soil) + ",";
  s += "\"fan\":" + String(fanOn?1:0);
  s += "}";
  return s;
}

// HTTP handlers
void handleRoot() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  int soil = analogRead(SOIL_PIN);
  String s = getStatusJson(t,h,soil);
  server.send(200, "application/json", s);
}

void handleControl() {
  String device = server.arg("device");
  String action = server.arg("action");
  if (device.length() && action.length()) {
    device.toLowerCase(); action.toLowerCase();
    if (device == "fan") {
      if (action == "on") { fanOn = true; setRelay(RELAY_FAN_PIN, true); }
      else if (action == "off") { fanOn = false; setRelay(RELAY_FAN_PIN, false); }
    } else if (device == "pump") {
      if (action == "on") {
        setRelay(RELAY_PUMP_PIN, true);
        delay(PUMP_ON_DURATION);
        setRelay(RELAY_PUMP_PIN, false);
        lastWaterTime = millis();
      }
    }
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "missing params");
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(RELAY_FAN_PIN, OUTPUT);
  pinMode(RELAY_PUMP_PIN, OUTPUT);
  setRelay(RELAY_FAN_PIN, false);
  setRelay(RELAY_PUMP_PIN, false);

  connectWiFi();
  connectMQTT();

  server.on("/", handleRoot);
  server.on("/control", handleControl);
  server.begin();

  lastTelemetry = millis();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqtt.connected()) connectMQTT();
  mqtt.loop();
  server.handleClient();

  unsigned long now = millis();
  if (now - lastTelemetry >= TELEMETRY_INTERVAL) {
    lastTelemetry = now;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    int soil = analogRead(SOIL_PIN);

    if (!isnan(t)) {
      String p = String(t,1);
      publishTelemetry("temperature", p);
    }
    if (!isnan(h)) {
      String p = String(h,1);
      publishTelemetry("humidity", p);
    }
    publishTelemetry("soil", String(soil));

    // Controle automático do ventilador com histerese
    if (!fanOn && t >= TEMP_MAX) {
      fanOn = true;
      setRelay(RELAY_FAN_PIN, true);
      mqtt.publish("estufa/alerts", "fan_on_by_temp");
    } else if (fanOn && t <= (TEMP_MAX - TEMP_HYST)) {
      fanOn = false;
      setRelay(RELAY_FAN_PIN, false);
      mqtt.publish("estufa/alerts", "fan_off_by_temp");
    }

    // Irrigação automática
    if (soil < SOIL_THRESHOLD) {
      if (now - lastWaterTime >= SOIL_WATER_INTERVAL) {
        setRelay(RELAY_PUMP_PIN, true);
        delay(PUMP_ON_DURATION);
        setRelay(RELAY_PUMP_PIN, false);
        lastWaterTime = now;
        mqtt.publish("estufa/alerts", "watered");
      }
    }
  }
}
