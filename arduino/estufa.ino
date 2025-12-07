/*
  estufa.ino
  Projeto de Estufa IoT (versão local para TinkerCAD / Arduino UNO)

  Sensores e atuadores propostos:
  - DHT11 (Temperatura e Umidade) -> digital pin 2
  - Sensor de Umidade do Solo (analógico) -> A0
  - Relé para Ventilador -> digital pin 8
  - Relé para Bomba de Irrigação -> digital pin 9

  Observações:
  - Este código usa a biblioteca DHT (Adafruit/DHT). No Arduino IDE, instale "DHT sensor library"
  - Em TinkerCAD, conecte o DHT11 ao pino digital 2 (VCC a 5V, GND a GND, Data a D2)
  - Sensores de solo analógicos entregam valores 0-1023; calibrar conforme seu módulo
  - Relés podem ser "active LOW" dependendo do módulo. Ajuste RELAY_ACTIVE_LOW para true/false

  Funcionalidade:
  - Faz leituras periódicas do DHT11 e do sensor de solo
  - Liga/desliga ventilador com base na temperatura (histerese)
  - Aciona bomba por tempo fixo quando solo abaixo do limiar, com intervalo mínimo entre regas
  - Mostra estado no Serial Monitor
*/

#include <DHT.h>

// Configurações de hardware
#define DHTPIN 2           // Pino digital do DHT11
#define DHTTYPE DHT11
#define SOIL_PIN A0        // Pino analógico do sensor de umidade do solo
#define RELAY_FAN 8        // Pino do relé do ventilador
#define RELAY_PUMP 9       // Pino do relé da bomba

// Parâmetros de controle (ajuste conforme necessário)
const float TEMP_MAX = 30.0;       // Temperatura acima da qual ventilador liga (°C)
const float TEMP_HYST = 1.5;       // Histerese para evitar toggling rápido (°C)
const int SOIL_THRESHOLD = 500;    // Valor analógico abaixo do qual consideramos solo seco (0-1023)
const unsigned long SOIL_WATER_INTERVAL = 1000UL * 60UL * 60UL * 6UL; // intervalo mínimo entre regas (6 horas)
const unsigned long PUMP_ON_DURATION = 1000UL * 15UL; // tempo de bomba ligada por rega (15 segundos)

// Ajuste se o seu módulo relé é ativo LOW (true) ou ativo HIGH (false)
const bool RELAY_ACTIVE_LOW = true;

DHT dht(DHTPIN, DHTTYPE);

// Estado do sistema
bool fanOn = false;
unsigned long lastSoilCheck = 0;
unsigned long lastWaterTime = 0;

void setup() {
  Serial.begin(9600);
  dht.begin();

  pinMode(SOIL_PIN, INPUT);
  pinMode(RELAY_FAN, OUTPUT);
  pinMode(RELAY_PUMP, OUTPUT);

  // Inicializa relés no estado desligado
  setRelay(RELAY_FAN, false);
  setRelay(RELAY_PUMP, false);

  Serial.println("=== Estufa IoT - Inicializando ===");
}

void loop() {
  // Leitura de sensores a cada 2 segundos
  static unsigned long lastRead = 0;
  unsigned long now = millis();
  if (now - lastRead >= 2000) {
    lastRead = now;
    readAndControl();
  }
}

void readAndControl() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("Falha ao ler DHT11");
  } else {
    Serial.print("Temperatura: "); Serial.print(t); Serial.print(" °C");
    Serial.print("  |  Umidade: "); Serial.print(h); Serial.println(" %");
  }

  int soilRaw = analogRead(SOIL_PIN);
  Serial.print("Solo (raw): "); Serial.println(soilRaw);

  controlFan(t);
  checkAndWaterSoil(soilRaw);
}

void controlFan(float temperature) {
  // Lógica com histerese
  if (!fanOn && temperature >= TEMP_MAX) {
    fanOn = true;
    setRelay(RELAY_FAN, true);
    Serial.println("Ventilador: LIGADO");
  } else if (fanOn && temperature <= (TEMP_MAX - TEMP_HYST)) {
    fanOn = false;
    setRelay(RELAY_FAN, false);
    Serial.println("Ventilador: DESLIGADO");
  }
}

void checkAndWaterSoil(int soilValue) {
  unsigned long now = millis();
  if (soilValue >= SOIL_THRESHOLD) {
    // Considerando: valores maiores -> solo mais úmido (depende do sensor). Ajuste conforme o seu módulo.
    Serial.println("Solo: OK (úmido)");
    return;
  }

  // Solo seco detectado
  Serial.println("Solo: SECO -> Avaliando irrigação...");

  // Verifica último tempo de rega
  if (now - lastWaterTime < SOIL_WATER_INTERVAL) {
    unsigned long left = (SOIL_WATER_INTERVAL - (now - lastWaterTime)) / 1000;
    Serial.print("Irrigação bloqueada: aguardar "); Serial.print(left); Serial.println(" s");
    return;
  }

  // Aciona bomba por um tempo fixo
  Serial.println("Acionando bomba...");
  setRelay(RELAY_PUMP, true);
  delay(PUMP_ON_DURATION);
  setRelay(RELAY_PUMP, false);
  lastWaterTime = now;
  Serial.println("Rega concluída");
}

void setRelay(int pin, bool on) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(pin, on ? LOW : HIGH);
  } else {
    digitalWrite(pin, on ? HIGH : LOW);
  }
}
