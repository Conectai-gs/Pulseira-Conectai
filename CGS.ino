#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include "MPU6050_light.h"

// -------------------------------------------------------------
// CONFIGURAÇÕES DA REDE E MQTT
// -------------------------------------------------------------
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

const char* MQTT_BROKER_IP = "20.151.77.156";
const int  MQTT_BROKER_PORT = 1883;
const char* MQTT_CLIENT_ID = "worker001";

// ID e tópicos no estilo TEF
const char* DEVICE_ID = "worker001";
char MQTT_TOPIC_ATTRS[64];

// -------------------------------------------------------------
// PINAGEM 
// -------------------------------------------------------------
const int PIN_LED_R = 14;  // Vermelho
const int PIN_LED_G = 27;  // Verde
const int PIN_LED_B = 26;  // Azul
const int PIN_LED_ONBOARD = 2; // LED azul onboard

const int PIN_BUTTON1 = 13; // "Start"
const int PIN_BUTTON2 = 12; // "Stop"

// -------------------------------------------------------------
// SENSOR MPU6050
// -------------------------------------------------------------
MPU6050 mpu(Wire);

// -------------------------------------------------------------
// ESTADOS DO TRABALHADOR
// -------------------------------------------------------------
enum WorkerState {
 IDLE,
 IN_PROGRESS,
 PAUSED,
 RECOMMEND_PAUSE,
 FINISHED
};

WorkerState currentState = IDLE;

// -------------------------------------------------------------
// VARIÁVEIS
// -------------------------------------------------------------
unsigned long lastPublish = 0;
const long PUBLISH_INTERVAL_MS = 5000;

unsigned long lastMotionSample = 0;
const unsigned long MOTION_SAMPLE_MS = 200;

float motionAccumulator = 0;
int motionSamples = 0;
float motionLevel = 0.0;

unsigned long workStartTime = 0;
unsigned long lastPauseSuggestion = 0;
const unsigned long WORK_LIMIT_MS = 45UL * 60UL * 1000UL; // 45 minutos

// debounce
unsigned long lastButton1 = 0;
unsigned long lastButton2 = 0;
const unsigned long DEBOUNCE_MS = 80;

// WiFi e MQTT
WiFiClient espClient;
PubSubClient mqttClient(espClient);

// -------------------------------------------------------------
// PROTÓTIPOS
// -------------------------------------------------------------
void setupWiFi();
void reconnectWiFi();
void setupMQTT();
void reconnectMQTT();

void lerSensores();
void publicarUL();
void processarEstado();
void avaliarPausa();

void setLEDForState(WorkerState s);

// -------------------------------------------------------------
// SETUP
// -------------------------------------------------------------
void setup() {
 Serial.begin(115200);
 delay(300);
 Serial.println("\n--- Pulseira Inteligente :: Worker (Autonomo) ---");

 snprintf(MQTT_TOPIC_ATTRS, sizeof(MQTT_TOPIC_ATTRS), "/TEF/%s/attrs", DEVICE_ID);

 // Botões
 pinMode(PIN_BUTTON1, INPUT_PULLUP);
 pinMode(PIN_BUTTON2, INPUT_PULLUP);

 // LEDs simples
 pinMode(PIN_LED_R, OUTPUT);
 pinMode(PIN_LED_G, OUTPUT);
 pinMode(PIN_LED_B, OUTPUT);
 pinMode(PIN_LED_ONBOARD, OUTPUT);

 digitalWrite(PIN_LED_R, LOW);
 digitalWrite(PIN_LED_G, LOW);
 digitalWrite(PIN_LED_B, LOW);
 digitalWrite(PIN_LED_ONBOARD, LOW);

 // MPU6050
 Wire.begin();
 if (mpu.begin() != 0) {
  Serial.println("Falha ao iniciar MPU6050");
 } else {
  Serial.println("MPU OK");
 }
 mpu.calcGyroOffsets();

 setupWiFi();
 setupMQTT();
}

// -------------------------------------------------------------
// LOOP
// -------------------------------------------------------------
void loop() {
 if (WiFi.status() != WL_CONNECTED) reconnectWiFi();
 if (!mqttClient.connected()) reconnectMQTT();

 mqttClient.loop();

 lerSensores();
 processarEstado();

 unsigned long now = millis();
 if (now - lastPublish >= PUBLISH_INTERVAL_MS) {
  lastPublish = now;
  publicarUL();
 }
}

// -------------------------------------------------------------
// WI-FI e MQTT
// -------------------------------------------------------------
void setupWiFi() {
 Serial.print("Conectando WiFi...");
 WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
 reconnectWiFi();
}

void reconnectWiFi() {
 while (WiFi.status() != WL_CONNECTED) {
  delay(500);
  Serial.print(".");
 }
 Serial.println(" OK");
 Serial.println(WiFi.localIP());
}

void setupMQTT() {
 mqttClient.setServer(MQTT_BROKER_IP, MQTT_BROKER_PORT);
}

void reconnectMQTT() {
 Serial.print("MQTT conectando...");
 while (!mqttClient.connected()) {
  if (mqttClient.connect(MQTT_CLIENT_ID)) {
   Serial.println(" OK");
  } else {
   Serial.println(" falhou, tentando em 5s");
   delay(5000);
  }
 }
}

// -------------------------------------------------------------
// SENSORES
// -------------------------------------------------------------
void lerSensores() {
 unsigned long now = millis();

 // Botão Start
 if (digitalRead(PIN_BUTTON1) == LOW && now - lastButton1 > DEBOUNCE_MS) {
  lastButton1 = now;
  Serial.println("START acionado");
  currentState = IN_PROGRESS;
  workStartTime = millis();
 }

 // Botão Stop
 if (digitalRead(PIN_BUTTON2) == LOW && now - lastButton2 > DEBOUNCE_MS) {
  lastButton2 = now;
  Serial.println("STOP acionado");
  if (currentState == IN_PROGRESS || currentState == RECOMMEND_PAUSE) {
      unsigned long tempoTrabalho_ms = millis() - workStartTime;
      unsigned long tempoTrabalho_sec = tempoTrabalho_ms / 1000;
      
      char buf[64];
      snprintf(buf, sizeof(buf), "time|%lu", tempoTrabalho_sec);
      mqttClient.publish(MQTT_TOPIC_ATTRS, buf);
      Serial.println(String("Publicado: ") + buf);
    }
    currentState = FINISHED;
 }

 // Motion sample
 if (now - lastMotionSample >= MOTION_SAMPLE_MS) {
  mpu.update();

  float ax = mpu.getAccX();
  float ay = mpu.getAccY();
  float az = mpu.getAccZ();
  float magnitude = sqrt(ax*ax + ay*ay + az*az);
  float motion = fabs(magnitude - 1.0);

  motionAccumulator += motion;
  motionSamples++;
  lastMotionSample = now;
 }

 // Calcula média do movimento
 static unsigned long lastMotionCalc = 0;
 if (now - lastMotionCalc >= 1000) {
  motionLevel = motionSamples > 0 ? motionAccumulator / motionSamples : 0.0;
  motionAccumulator = 0;
  motionSamples = 0;
  lastMotionCalc = now;

  Serial.print("Motion level: ");
  Serial.println(motionLevel, 4);
 }
}

// -------------------------------------------------------------
// PROCESSAMENTO DE ESTADO
// -------------------------------------------------------------
void processarEstado() {
 switch (currentState) {

  case IDLE:
   setLEDForState(IDLE);
   break;

  case IN_PROGRESS:
   setLEDForState(IN_PROGRESS);
   avaliarPausa();
   break;

  case PAUSED:
   setLEDForState(PAUSED);
   break;

  case RECOMMEND_PAUSE:
   setLEDForState(RECOMMEND_PAUSE);
   break;

  case FINISHED:
   setLEDForState(FINISHED);
   break;
 }
}

// -------------------------------------------------------------
// SUGESTÃO AUTOMÁTICA DE PAUSA
// -------------------------------------------------------------
void avaliarPausa() {
 unsigned long tempoTrabalho = millis() - workStartTime;

 if (tempoTrabalho >= WORK_LIMIT_MS) {
  currentState = RECOMMEND_PAUSE;
 }
}

// -------------------------------------------------------------
// PUBLICAÇÃO ULTRALIGHT
// -------------------------------------------------------------
void publicarUL() {
 char buf[64];

 snprintf(buf, sizeof(buf), "m|%.3f", motionLevel);
 mqttClient.publish(MQTT_TOPIC_ATTRS, buf);
 Serial.println(String("Publicado: ") + buf);

 snprintf(buf, sizeof(buf), "state|%d", currentState);
 mqttClient.publish(MQTT_TOPIC_ATTRS, buf);
 Serial.println(String("Publicado: ") + buf);
}

// -------------------------------------------------------------
// LEDS SIMPLES PARA CADA ESTADO
// -------------------------------------------------------------
void setLEDForState(WorkerState s) {
 // Desliga tudo primeiro
 digitalWrite(PIN_LED_R, LOW);
 digitalWrite(PIN_LED_G, LOW);
 digitalWrite(PIN_LED_B, LOW);

 switch (s) {
  case IDLE:
   break;

  case IN_PROGRESS:
   digitalWrite(PIN_LED_G, HIGH); // VERDE
   break;

  case PAUSED:
   digitalWrite(PIN_LED_B, HIGH); // AZUL
   break;

  case RECOMMEND_PAUSE:
   digitalWrite(PIN_LED_R, HIGH); //  VERMELHO E VERDE
   digitalWrite(PIN_LED_G, HIGH);
   break;

  case FINISHED:
   digitalWrite(PIN_LED_R, HIGH); // VERMELHO
   break;
 }
}

// FEITO POR: 
// KAUE SOARES MADARAZOO     RM: 562100
// NICOLAS MENDES DOS SANTOS RM: 566290