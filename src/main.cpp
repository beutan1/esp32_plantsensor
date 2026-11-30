
#include "iot_common.h"
#include "iot_ca_certs.h"
#include "iot_display.h"
#include "iot_provision.h"
#include "soil_state.h"
#include "team_config.h"
#include <Adafruit_BMP280.h>
#include <Arduino.h>
#include <Preferences.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <cstdio>
#include <cmath>

#ifdef PLANT_REQUIRE_TLS_TIME
#include <esp_sntp.h>
#include <time.h>
#ifndef CONFIG_MBEDTLS_HAVE_TIME_DATE
#error "TLS date checking requires CONFIG_MBEDTLS_HAVE_TIME_DATE"
#endif
bool timeSynchronized = false;
#endif

Credentials creds;
Preferences prefs;

WiFiClientSecure net;
PubSubClient mqtt(net);

Adafruit_SSD1306 display(128, 64, &SPI, IoTPins::OLED_DC, IoTPins::OLED_RST, IoTPins::OLED_CS);
Adafruit_BMP280 bmp(&Wire);

bool bmpOk = false;

const String TOPIC_TELEMETRY = String("plant/") + TEAM_ID + "/telemetry";
const String TOPIC_STATUS = String("plant/") + TEAM_ID + "/status";
String clientId;

uint32_t backoffMs = BACKOFF_START_MS;
uint32_t lastMqttTry = 0;
uint32_t seqNo = 0;
uint32_t pubOk = 0, pubFail = 0, reconnects = 0;

const int SOIL_PIN = IoTPins::SOIL_MOISTURE_ADC;
const int DRY_VALUE = SOIL_DRY_VALUE;
const int WET_VALUE = SOIL_WET_VALUE;
const int NUM_SAMPLES = 15;
const float SMOOTHING_FACTOR = 0.25f;
float smoothedMoisture = 0.0f;
bool firstReading = true;
int rawMoisture = 0;
float temperatureC = NAN, pressureHpa = NAN;
SoilState soilState = SoilState::Normal;

static_assert(SOIL_DRY_VALUE != SOIL_WET_VALUE, "Soil calibration endpoints must differ");
static_assert(MOISTURE_DRY_THRESHOLD >= 0 && MOISTURE_WET_THRESHOLD <= 100 &&
              MOISTURE_DRY_THRESHOLD < MOISTURE_WET_THRESHOLD &&
              MOISTURE_HYSTERESIS > 0 &&
              MOISTURE_HYSTERESIS < MOISTURE_WET_THRESHOLD - MOISTURE_DRY_THRESHOLD,
              "Invalid soil alert thresholds");

int readFilteredMoisture() {
  int readings[NUM_SAMPLES];
  for (int i = 0; i < NUM_SAMPLES; i++) {
    readings[i] = analogRead(SOIL_PIN);
    delay(5);
  }
  for (int i = 1; i < NUM_SAMPLES; i++) {
    int value = readings[i];
    int j = i - 1;
    while (j >= 0 && readings[j] > value) {
      readings[j + 1] = readings[j];
      j--;
    }
    readings[j + 1] = value;
  }
  return readings[NUM_SAMPLES / 2];
}

bool loadCredentials() {
  prefs.begin(NVS_NAMESPACE, true);
  creds.wifiSsid = prefs.getString("wifi_ssid", "");
  creds.wifiPass = prefs.getString("wifi_pass", "");
  creds.mqttHost = prefs.getString("mqtt_host", "");
  creds.mqttUser = prefs.getString("mqtt_user", "");
  creds.mqttPass = prefs.getString("mqtt_pass", "");
  prefs.end();

  return creds.wifiSsid.length() > 0 && creds.mqttHost.length() > 0 &&
         creds.mqttUser.length() > 0;
}

void saveCredentials() {
  prefs.begin(NVS_NAMESPACE, false);
  prefs.putString("wifi_ssid", creds.wifiSsid);
  prefs.putString("wifi_pass", creds.wifiPass);
  prefs.putString("mqtt_host", creds.mqttHost);
  prefs.putString("mqtt_user", creds.mqttUser);
  prefs.putString("mqtt_pass", creds.mqttPass);
  prefs.end();
}

void forgetCredentials() {
  prefs.begin(NVS_NAMESPACE, false);
  prefs.clear();
  prefs.end();
  creds = Credentials();
  Serial.println("Credentials erased from NVS.");
}

void printCredentials() {
  Serial.print("  Wi-Fi SSID    : ");
  Serial.println(creds.wifiSsid);
  Serial.print("  Wi-Fi password: ");
  Serial.println(iotMasked(creds.wifiPass));
  Serial.print("  MQTT host     : ");
  Serial.println(creds.mqttHost);
  Serial.print("  MQTT username : ");
  Serial.println(creds.mqttUser);
  Serial.print("  MQTT password : ");
  Serial.println(iotMasked(creds.mqttPass));
}

void configureMqtt() {
  net.setCACert(DIGICERT_GLOBAL_ROOT_G2_PEM);
  mqtt.setServer(creds.mqttHost.c_str(), MQTT_PORT);
  mqtt.setKeepAlive(MQTT_KEEPALIVE_S);
  mqtt.setSocketTimeout(5);
  mqtt.setBufferSize(512);
}

const char *mqttStateText(int s) {
  switch (s) {
  case MQTT_CONNECTION_TIMEOUT:
    return "-4 TIMEOUT (host/port/firewall?)";
  case MQTT_CONNECTION_LOST:
    return "-3 LOST (network dropped)";
  case MQTT_CONNECT_FAILED:
    return "-2 FAILED (TCP/TLS: host name? WiFi blocks 8883?)";
  case MQTT_DISCONNECTED:
    return "-1 DISCONNECTED";
  case MQTT_CONNECTED:
    return "0 CONNECTED";
  case MQTT_CONNECT_BAD_PROTOCOL:
    return "1 BAD_PROTOCOL";
  case MQTT_CONNECT_BAD_CLIENT_ID:
    return "2 BAD_CLIENT_ID";
  case MQTT_CONNECT_UNAVAILABLE:
    return "3 UNAVAILABLE (broker busy)";
  case MQTT_CONNECT_BAD_CREDENTIALS:
    return "4 BAD_CREDENTIALS (user/pass)";
  case MQTT_CONNECT_UNAUTHORIZED:
    return "5 UNAUTHORIZED (insufficient permission)";
  default:
    return "unknown";
  }
}

bool mqttConnect() {
  Serial.print("MQTT: connecting to ");
  Serial.print(creds.mqttHost);
  Serial.print(":");
  Serial.print(MQTT_PORT);
  Serial.print(" as ");
  Serial.println(clientId);

  if (!mqtt.connect(clientId.c_str(), creds.mqttUser.c_str(),
                    creds.mqttPass.c_str(), TOPIC_STATUS.c_str(), 1, true,
                    "offline")) {
    char error[128];
    int code = net.lastError(error, sizeof error);
    if (code != 0) {
      Serial.print("TLS error ");
      Serial.print(code);
      Serial.print(": ");
      Serial.println(error);
    }
    return false;
  }
  mqtt.publish(TOPIC_STATUS.c_str(), "online", true);
  return true;
}

void maintainWiFi() {
  static uint32_t lastBegin = 0;
  static bool started = false, wasUp = false;
  const bool up = (WiFi.status() == WL_CONNECTED);
  if (up && !wasUp) {
    Serial.print("Wi-Fi: connected, IP ");
    Serial.println(WiFi.localIP());
#ifdef PLANT_REQUIRE_TLS_TIME
    if (!timeSynchronized) {
      Serial.println("Time: waiting for NTP before connecting to MQTT");
      configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    }
#endif
  }
  if (!up && wasUp)
    Serial.println("Wi-Fi: connection lost");
  wasUp = up;
  if (!up && (!started || millis() - lastBegin >= WIFI_RETRY_MS)) {
    started = true;
    lastBegin = millis();
    Serial.print("Wi-Fi: connecting to ");
    Serial.println(creds.wifiSsid);
    WiFi.begin(creds.wifiSsid.c_str(), creds.wifiPass.c_str());
  }
}

void maintainMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected())
    return;

#ifdef PLANT_REQUIRE_TLS_TIME
  if (!timeSynchronized && sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) {
    timeSynchronized = time(nullptr) >= 1735689600;  // 2025-01-01 UTC
    if (timeSynchronized)
      Serial.println("Time: synchronized; MQTT can connect");
    else
      Serial.println("Time: synchronized clock is invalid; waiting for a valid update");
  }
  if (!timeSynchronized)
    return;
#endif

  uint32_t now = millis();
  if (now - lastMqttTry < backoffMs)
    return;

  lastMqttTry = now;

  if (mqttConnect()) {
    Serial.println("MQTT: connected");
    backoffMs = BACKOFF_START_MS;
    reconnects++;
  } else {
    Serial.print("MQTT: connection failed: ");
    Serial.println(mqttStateText(mqtt.state()));
    backoffMs *= 2;
    if (backoffMs > BACKOFF_MAX_MS) {
      backoffMs = BACKOFF_MAX_MS;
    }
    backoffMs += (millis() % 500);
  }
}

void sampleSensors() {
  rawMoisture = readFilteredMoisture();
  float moisturePercent = 100.0f * (DRY_VALUE - rawMoisture) / (DRY_VALUE - WET_VALUE);
  moisturePercent = constrain(moisturePercent, 0.0f, 100.0f);

  if (firstReading) {
    smoothedMoisture = moisturePercent;
    firstReading = false;
  } else {
    smoothedMoisture = SMOOTHING_FACTOR * moisturePercent +
                       (1.0f - SMOOTHING_FACTOR) * smoothedMoisture;
  }

  SoilState previous = soilState;
  soilState = nextSoilState(soilState, smoothedMoisture, MOISTURE_DRY_THRESHOLD,
                            MOISTURE_WET_THRESHOLD, MOISTURE_HYSTERESIS);
  digitalWrite(IoTPins::LED_1, soilState == SoilState::Dry ? HIGH : LOW);
  digitalWrite(IoTPins::LED_2, soilState == SoilState::Wet ? HIGH : LOW);
  digitalWrite(IoTPins::LED_3, soilState == SoilState::Normal ? HIGH : LOW);
  if (soilState != previous) {
    Serial.print("Soil state: ");
    Serial.println(soilStateText(soilState));
    if (soilState != SoilState::Normal)
      tone(IoTPins::BUZZER, 2000, 200);
  }
  temperatureC = bmpOk ? bmp.readTemperature() : NAN;
  pressureHpa = bmpOk ? bmp.readPressure() / 100.0f : NAN;
}

bool publishTelemetry() {
  if (!mqtt.connected())
    return false;

  char temp[16] = "null", press[16] = "null";
  if (std::isfinite(temperatureC))
    snprintf(temp, sizeof temp, "%.2f", temperatureC);
  if (std::isfinite(pressureHpa))
    snprintf(press, sizeof press, "%.2f", pressureHpa);

  char buf[256];
  snprintf(buf, sizeof buf,
           "{\"seq\":%u,\"soil_pct\":%.1f,\"temp_c\":%s,\"press_hpa\":%s,"
           "\"raw_adc\":%d,\"soil_state\":\"%s\",\"rssi\":%d,\"uptime_s\":%lu}",
           ++seqNo, smoothedMoisture, temp, press, rawMoisture, soilStateText(soilState), WiFi.RSSI(),
           millis() / 1000);

  bool result = mqtt.publish(TOPIC_TELEMETRY.c_str(), buf, false);
  if (result) {
    Serial.print("MQTT: published (seq ");
    Serial.print(seqNo);
    Serial.println(")");
    Serial.print("  Soil moisture: ");
    Serial.print(smoothedMoisture, 1);
    Serial.print(" %  |  Raw ADC: ");
    Serial.println(rawMoisture);
    if (std::isfinite(temperatureC) && std::isfinite(pressureHpa)) {
      Serial.print("  Temperature: ");
      Serial.print(temp);
      Serial.print(" C  |  Pressure: ");
      Serial.print(press);
      Serial.println(" hPa");
    }
  } else {
    Serial.print("MQTT: publish failed (seq ");
    Serial.print(seqNo);
    Serial.println(")");
  }
  return result;
}

void printHelp() {
  Serial.println();
  Serial.println("=== Commands ===");
  Serial.println("  HELP      Show these commands");
  Serial.println("  STATUS    Show device and connection status");
  Serial.println("  PUB       Publish a reading now");
  Serial.println("  PROVISION Set Wi-Fi and MQTT credentials");
  Serial.println("  FORGET    Erase credentials and reboot");
  Serial.println();
}

void printStatus() {
  Serial.println();
  Serial.println("=== Device status ===");
  Serial.print("  Team: ");
  Serial.print(TEAM_ID);
  Serial.print("  |  Client ID: ");
  Serial.println(clientId);
  printCredentials();
  Serial.print("  Wi-Fi: ");
  Serial.println(WiFi.status() == WL_CONNECTED ? "connected" : "down");
  Serial.print("  MQTT : ");
  Serial.println(mqttStateText(mqtt.state()));
  Serial.print("  Published ok/failed: ");
  Serial.print(pubOk);
  Serial.print("/");
  Serial.print(pubFail);
  Serial.print("  |  MQTT connections: ");
  Serial.println(reconnects);
  Serial.print("  Publish interval: ");
  Serial.print(PUBLISH_INTERVAL_MS);
  Serial.println(" ms");
  Serial.print("  Smoothed moisture: ");
  if (firstReading) {
    Serial.println("not yet sampled");
  } else {
    Serial.print(smoothedMoisture, 1);
    Serial.println(" %");
  }
  Serial.println("=====================");
  Serial.println();
}

void goOfflineCleanly() {
  if (mqtt.connected()) {
    mqtt.publish(TOPIC_STATUS.c_str(), "offline", true);
    mqtt.disconnect();
  }
}

void handleCommand(String line) {
  line.trim();
  line.toUpperCase();
  if (line.length() == 0)
    return;
  if (line == "HELP") {
    printHelp();
    return;
  }
  if (line == "STATUS") {
    printStatus();
    return;
  }
  if (line == "PUB") {
    if (!mqtt.connected()) {
      Serial.println("ERR not connected to MQTT broker");
      return;
    }
    sampleSensors();
    if (publishTelemetry())
      pubOk++;
    else
      pubFail++;
    return;
  }
  if (line == "FORGET") {
    goOfflineCleanly();
    forgetCredentials();
    Serial.println("Rebooting...");
    ESP.restart();
    return;
  }
  if (line == "PROVISION") {
    goOfflineCleanly();
    runProvisioning(creds);
    saveCredentials();
    Serial.println("Rebooting...");
    ESP.restart();
    return;
  }
  Serial.println("ERR unknown command. Type HELP");
}

void pollConsole() {
  static String buf;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r')
      continue;
    if (c == '\n') {
      handleCommand(buf);
      buf = "";
      continue;
    }
    if (buf.length() < 60)
      buf += c;
  }
}

void setup() {
  iotStartSerial("WiFi + MQTT + Plant Sensors");
  iotInitI2C();
  iotInitSPI();
  iotInitDisplay();

  pinMode(SOIL_PIN, INPUT);
  analogReadResolution(12);

  // Initialize LEDs and buzzer
  pinMode(IoTPins::LED_1, OUTPUT);    // Red - dry alert
  pinMode(IoTPins::LED_2, OUTPUT);    // Yellow - wet alert
  pinMode(IoTPins::LED_3, OUTPUT);    // Green - healthy
  pinMode(IoTPins::BUZZER, OUTPUT);   // Buzzer
  digitalWrite(IoTPins::LED_1, LOW);
  digitalWrite(IoTPins::LED_2, LOW);
  digitalWrite(IoTPins::LED_3, LOW);
  digitalWrite(IoTPins::BUZZER, LOW);

  bmpOk = bmp.begin(IoTPins::BMP280_ADDR);
  Serial.println(bmpOk ? "BMP280 OK at 0x76" : "BMP280 not found (temp/pressure disabled)");

  uint64_t chip = ESP.getEfuseMac();
  char idbuf[32];
  snprintf(idbuf, sizeof idbuf, "esp32-%s-%08lX", TEAM_ID, (unsigned long)(chip & 0xFFFFFFFF));
  clientId = idbuf;

  // Startup window: 3 s to type PROVISION or FORGET
  Serial.println("Type PROVISION (new credentials) or FORGET (erase) within 3 s...");
  iotDisplayLines("Plant Sensor", "PROVISION/FORGET?", "(3 s, Serial)");
  String cmd = iotReadLine(3000);
  cmd.toUpperCase();
  if (cmd == "FORGET")
    forgetCredentials();

  bool haveCreds = loadCredentials();
  if (cmd == "PROVISION" || !haveCreds) {
    if (!haveCreds)
      Serial.println("No credentials in NVS yet.");
    iotDisplayLines("Plant Sensor", "Provisioning:", "see Serial Monitor");
    runProvisioning(creds);
    saveCredentials();
  } else {
    Serial.println("Credentials loaded from NVS:");
    printCredentials();
  }

  WiFi.mode(WIFI_STA);
  configureMqtt();
  sampleSensors();
  printHelp();

  iotDisplayLines("Plant Sensor", "Starting", "WiFi + MQTT");
}

void loop() {
  pollConsole();
  maintainWiFi();
  maintainMqtt();
  mqtt.loop();

  static uint32_t lastSample = millis();
  if (iotEvery(SENSOR_INTERVAL_MS, lastSample))
    sampleSensors();

  static uint32_t lastPub = 0;
  if (iotEvery(PUBLISH_INTERVAL_MS, lastPub)) {
    if (mqtt.connected()) {
      if (publishTelemetry())
        pubOk++;
      else
        pubFail++;
    }
  }

  static uint32_t lastDraw = 0;
  if (iotEvery(DISPLAY_UPDATE_MS, lastDraw)) {
    const bool wifiConnected = (WiFi.status() == WL_CONNECTED);
    const bool mqttConnected = mqtt.connected();
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.printf("Plant %s  %s\n", TEAM_ID, soilStateText(soilState));
    display.printf("Soil: %.1f%% ADC:%d\n", smoothedMoisture, rawMoisture);
    if (std::isfinite(temperatureC))
      display.printf("Temp: %.1f C\n", temperatureC);
    else
      display.println("Temp: unavailable");
    if (std::isfinite(pressureHpa))
      display.printf("Press: %.1f hPa\n", pressureHpa);
    else
      display.println("Press: unavailable");
    display.printf("WiFi:%s MQTT:%s\n", wifiConnected ? "OK" : "down",
                   mqttConnected ? "OK" : "down");
    display.display();
  }
}