// Emotion_Share: two lamps that share a feeling. Press the button to choose an
// emotion and both lamps glow in its colour.
// Works on the ESP32 DevKit and the ESP32-C3; see platformio.ini.
#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include "config.h"
#include "root_ca.h"
#if !__has_include("secrets.h")
#error "Copy include/secrets.example.h to include/secrets.h and fill it in"
#endif
#include "secrets.h"

#define SHADOW "$aws/things/" THING_NAME "/shadow"

WiFiClientSecure net;
PubSubClient mqtt(net);
EmotionLamp lamp(EMOTIONS, sizeof(EMOTIONS) / sizeof(EMOTIONS[0]));
char myId[24];
bool partnerSeen = false;
uint32_t partnerAt = 0;
bool askShadow = false;

void showLamp() {
  static uint32_t last = 0xFFFFFFFF;
  const Emotion& e = lamp.shown();
  if (e.color == last) return;
  last = e.color;
  uint8_t r = e.color >> 16, g = e.color >> 8, b = e.color;
#if LED_IS_4PIN_RGB
  if (LED_COMMON_ANODE) {
    r = 255 - r;
    g = 255 - g;
    b = 255 - b;
  }
  analogWrite(LED_R_PIN, r);
  analogWrite(LED_G_PIN, g);
  analogWrite(LED_B_PIN, b);
#else
  neopixelWrite(LED_DATA_PIN, r, g, b);
#endif
  Serial.printf("Lamp: %s\n", e.name);
}

bool publishJson(const char* topic, const JsonDocument& doc) {
  char text[256];
  serializeJson(doc, text, sizeof(text));
  return mqtt.publish(topic, text);
}

void sendPing() {
  JsonDocument doc;
  doc["id"] = myId;
  doc["emotion"] = lamp.shown().name;
  doc["version"] = lamp.version();
  publishJson(PING_TOPIC, doc);
}

void sendChoice() {
  JsonDocument doc;
  char color[8], token[40];
  snprintf(color, sizeof(color), "%06lx", (unsigned long)lamp.shown().color);
  snprintf(token, sizeof(token), "%s:%lu", myId, (unsigned long)lamp.choiceNumber());
  doc["state"]["desired"]["emotion"] = lamp.shown().name;
  doc["state"]["desired"]["color"] = color;
  doc["state"]["desired"]["by"] = myId;
  doc["clientToken"] = token;
  publishJson(SHADOW "/update", doc);
  lamp.markSent(millis());
}

void onMessage(char* topic, byte* data, unsigned int len) {
  JsonDocument doc;
  if (deserializeJson(doc, data, len)) return;

  if (strcmp(topic, PING_TOPIC) == 0) {
    const char* id = doc["id"] | "";
    if (!*id || strcmp(id, myId) == 0) return;
    partnerSeen = true;
    partnerAt = millis();
    // The partner has a newer emotion: we missed a message, so read the shadow.
    if ((doc["version"] | 0UL) > lamp.version()) askShadow = true;
    return;
  }

  if (strcmp(topic, SHADOW "/update/rejected") == 0) {
    Serial.printf("AWS rejected the update: %s\n", doc["message"] | "?");
    return;
  }

  // shadow/get/accepted or shadow/update/accepted
  const char* name = doc["state"]["desired"]["emotion"] | "";
  const char* color = doc["state"]["desired"]["color"] | "";
  if (*name && *color)
    lamp.onShadow(doc["version"] | 0UL, name, strtoul(color, nullptr, 16) & 0xFFFFFF);

  const char* token = doc["clientToken"] | "";
  size_t n = strlen(myId);
  if (strncmp(token, myId, n) == 0 && token[n] == ':')
    lamp.confirmed(strtoul(token + n + 1, nullptr, 10));
}

void keepConnected() {
  static uint32_t lastTry = 0;
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  if (lastTry && millis() - lastTry < 5000) return;

  Serial.print("Connecting to AWS IoT... ");
  if (mqtt.connect(myId) && mqtt.subscribe(PING_TOPIC) &&
      mqtt.subscribe(SHADOW "/get/accepted") && mqtt.subscribe(SHADOW "/update/accepted") &&
      mqtt.subscribe(SHADOW "/update/rejected")) {
    Serial.println("connected");
    askShadow = true;
  } else {
    char err[80] = "";
    net.lastError(err, sizeof(err));
    Serial.printf("failed, state %d %s\n", mqtt.state(), err);
  }
  lastTry = millis();
}

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);  // do not wait when no PC is connected
#endif
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(STATUS_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, !STATUS_LED_ON);
  showLamp();

  // The first MAC bytes are the same on every ESP32, so use the last four.
  // The AWS policy only accepts IDs that start with "emotion-".
  snprintf(myId, sizeof(myId), "emotion-%08lx",
           (unsigned long)(uint32_t)(ESP.getEfuseMac() >> 16));
  Serial.printf("Board %s\n", myId);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  net.setCACert(ROOT_CA);
  net.setCertificate(DEVICE_CERT);
  net.setPrivateKey(DEVICE_KEY);
  net.setHandshakeTimeout(10);
  mqtt.setServer(AWS_ENDPOINT, 8883);
  mqtt.setBufferSize(1024);
  mqtt.setSocketTimeout(5);
  mqtt.setCallback(onMessage);
}

void loop() {
  static uint32_t lastPing = 0;

  lamp.button(digitalRead(BUTTON_PIN) == LOW, millis());
  showLamp();
  keepConnected();
  mqtt.loop();

  uint32_t now = millis();
  if (mqtt.connected()) {
    if (askShadow && mqtt.publish(SHADOW "/get", "{}")) askShadow = false;
    if (lamp.needSend(now)) sendChoice();
    if (now - lastPing >= PING_MS) {
      lastPing = now;
      sendPing();
    }
  }

  // Offline after 3 missed pings.
  if (partnerSeen && now - partnerAt > 3 * PING_MS) partnerSeen = false;
  digitalWrite(STATUS_LED_PIN, partnerSeen ? STATUS_LED_ON : !STATUS_LED_ON);
  delay(5);
}
