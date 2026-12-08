/*
 * LDR + 3 LEDs controlled from anywhere via MQTT (public broker broker.emqx.io) - ESP32
 *
 * Modes (sent from the web page):
 *   AUTO -> LEDs follow the LDR (dark = ON, light = OFF)
 *   ON   -> LEDs forced ON
 *   OFF  -> LEDs forced OFF
 *
 * Library:   PubSubClient (MIT, by Nick O'Leary) is bundled in src/PubSubClient
 * Board:     ESP32 Dev Module
 *
 * The LEDs keep working in AUTO mode even if WiFi/Internet is down.
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "src/PubSubClient/PubSubClient.h"   // bundled in the sketch folder

// ---------- TO FILL IN ----------
const char* WIFI_SSID     = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// --------------------------------

// Free public broker (no account). TLS on port 8883.
const char* MQTT_HOST = "broker.emqx.io";
const int   MQTT_PORT = 8883;

// Secret device key: the web page asks for the same key.
// Keep it private: anyone who knows it can control the LEDs.
#define DEVICE_KEY "YOUR_DEVICE_KEY"   // e.g. lc- followed by 12 random characters

// MQTT topics (must match the web page)
const char* TOPIC_CMD    = DEVICE_KEY "/cmd";     // page -> ESP : AUTO / ON / OFF
const char* TOPIC_STATE  = DEVICE_KEY "/state";   // ESP -> page : JSON state
const char* TOPIC_STATUS = DEVICE_KEY "/status";  // ESP -> page : online / offline

// Pins
const int LED_RED    = 25;
const int LED_GREEN  = 26;
const int LED_ORANGE = 33;
const int LDR        = 34;   // digital output of the LDR module

// Your module: HIGH = dark, LOW = light. If it's the other way, set to true.
const bool INVERT_LDR = false;

enum Mode { MODE_AUTO, MODE_ON, MODE_OFF };
Mode mode = MODE_AUTO;

bool ledsOn   = false;
bool isDark   = false;
bool firstRun = true;

WiFiClientSecure net;
PubSubClient mqtt(net);
unsigned long lastMqttTry = 0;

const char* modeName() {
  switch (mode) {
    case MODE_ON:  return "ON";
    case MODE_OFF: return "OFF";
    default:       return "AUTO";
  }
}

void setLeds(bool on) {
  digitalWrite(LED_RED,    on ? HIGH : LOW);
  digitalWrite(LED_GREEN,  on ? HIGH : LOW);
  digitalWrite(LED_ORANGE, on ? HIGH : LOW);
}

void publishState() {
  if (!mqtt.connected()) return;
  char json[96];
  snprintf(json, sizeof(json),
           "{\"mode\":\"%s\",\"leds\":\"%s\",\"light\":\"%s\"}",
           modeName(), ledsOn ? "ON" : "OFF", isDark ? "DARK" : "LIGHT");
  mqtt.publish(TOPIC_STATE, json, true);   // retained: the page sees it on open
  Serial.print("State sent: ");
  Serial.println(json);
}

// Reads the LDR, updates the LEDs, publishes only when something changed
void update() {
  bool dark = digitalRead(LDR) == HIGH;
  if (INVERT_LDR) dark = !dark;

  bool on = (mode == MODE_ON) || (mode == MODE_AUTO && dark);

  if (firstRun || dark != isDark || on != ledsOn) {
    firstRun = false;
    isDark = dark;
    ledsOn = on;
    setLeds(on);
    publishState();
  }
}

// Called when a message arrives from the web page
void onMessage(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  msg.toUpperCase();
  Serial.print("Command received: ");
  Serial.println(msg);

  if      (msg == "ON")   mode = MODE_ON;
  else if (msg == "OFF")  mode = MODE_OFF;
  else if (msg == "AUTO") mode = MODE_AUTO;
  else return;

  firstRun = true;   // force LED update + publish
  update();
}

void connectMqtt() {
  String clientId = "esp32-light-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.print("Connecting to MQTT... ");

  // Last will: if the ESP disappears, the broker publishes "offline"
  if (mqtt.connect(clientId.c_str(), nullptr, nullptr,
                   TOPIC_STATUS, 1, true, "offline")) {
    Serial.println("OK");
    mqtt.publish(TOPIC_STATUS, "online", true);
    mqtt.subscribe(TOPIC_CMD);
    publishState();
  } else {
    Serial.print("failed, code = ");
    Serial.println(mqtt.state());
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_ORANGE, OUTPUT);
  pinMode(LDR, INPUT);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {
    delay(250);
    Serial.print(".");
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? " OK" : " not yet (will retry)");

  net.setInsecure();   // TLS without certificate check (simple; fine for this project)
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setKeepAlive(30);
}

void loop() {
  // Reconnect to MQTT every 5 s if needed (without blocking the LEDs)
  if (WiFi.status() == WL_CONNECTED && !mqtt.connected()
      && millis() - lastMqttTry > 5000) {
    lastMqttTry = millis();
    connectMqtt();
  }
  mqtt.loop();

  update();
  delay(50);
}
