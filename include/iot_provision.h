#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "iot_common.h"

// Credential provisioning utilities for WiFi + MQTT

struct Credentials {
  String wifiSsid;
  String wifiPass;
  String mqttHost;
  String mqttUser;
  String mqttPass;
};

inline bool loadCredentials(Credentials& creds, const char* nvs_namespace) {
  Preferences prefs;
  prefs.begin(nvs_namespace, true);  // read-only
  creds.wifiSsid = prefs.getString("wifi_ssid", "");
  creds.wifiPass = prefs.getString("wifi_pass", "");
  creds.mqttHost = prefs.getString("mqtt_host", "");
  creds.mqttUser = prefs.getString("mqtt_user", "");
  creds.mqttPass = prefs.getString("mqtt_pass", "");
  prefs.end();

  return creds.wifiSsid.length() > 0 && creds.mqttHost.length() > 0 &&
         creds.mqttUser.length() > 0;
}

inline void saveCredentials(const Credentials& creds, const char* nvs_namespace) {
  Preferences prefs;
  prefs.begin(nvs_namespace, false);  // read-write
  prefs.putString("wifi_ssid", creds.wifiSsid);
  prefs.putString("wifi_pass", creds.wifiPass);
  prefs.putString("mqtt_host", creds.mqttHost);
  prefs.putString("mqtt_user", creds.mqttUser);
  prefs.putString("mqtt_pass", creds.mqttPass);
  prefs.end();
}

inline void forgetCredentials(const char* nvs_namespace) {
  Preferences prefs;
  prefs.begin(nvs_namespace, false);
  prefs.clear();
  prefs.end();
  Serial.println("Credentials erased from NVS.");
}

inline void printCredentials(const Credentials& creds) {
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

inline void runProvisioning(Credentials& creds) {
  Serial.println();
  Serial.println("=== Provisioning ===");
  Serial.println("Values are stored in this board's NVS flash, never in your source code.");
  Serial.println("Type each value and press Enter.");
  
  do {
    creds.wifiSsid = iotAsk("Wi-Fi SSID:");
  } while (creds.wifiSsid.length() == 0);
  
  creds.wifiPass = iotAsk("Wi-Fi password (leave empty for open network):");
  
  do {
    creds.mqttHost = iotCleanHost(iotAsk("MQTT host (e.g. abc123.s1.eu.hivemq.cloud):"));
  } while (creds.mqttHost.length() == 0);
  
  do {
    creds.mqttUser = iotAsk("MQTT username:");
  } while (creds.mqttUser.length() == 0);
  
  creds.mqttPass = iotAsk("MQTT password:");

  Serial.println();
  Serial.println("Credentials to be saved:");
  printCredentials(creds);
}
