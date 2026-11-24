#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include "iot_pins.h"

inline void iotStartSerial(const char* activityName) {
  Serial.begin(115200);
  delay(600);
  Serial.println();
  Serial.println("========================================");
  Serial.print("Plant Sensor: ");
  Serial.println(activityName);
  Serial.println("========================================");
}

inline void iotInitI2C() {
  Wire.begin(IoTPins::I2C_SDA, IoTPins::I2C_SCL);
}

inline void iotInitSPI() {
  SPI.begin(IoTPins::SPI_SCK, IoTPins::SPI_MISO, IoTPins::SPI_MOSI);
}

inline void iotPrintDeviceId() {
  uint64_t chipid = ESP.getEfuseMac();
  Serial.print("ESP32 chip id: 0x");
  Serial.println((uint32_t)(chipid & 0xFFFFFFFF), HEX);
}

inline bool iotEvery(uint32_t intervalMs, uint32_t& lastMs) {
  const uint32_t now = millis();
  if (now - lastMs >= intervalMs) {
    lastMs = now;
    return true;
  }
  return false;
}

// Mask sensitive data for console output
inline String iotMasked(const String& s) {
  if (s.length() <= 3)
    return String("***");
  return s.substring(0, 3) + String("***");
}

// Blocking readline on Serial with timeout
inline String iotReadLine(uint32_t timeoutMs) {
  uint32_t start = millis();
  String line = "";
  while (millis() - start < timeoutMs) {
    if (Serial.available()) {
      char c = Serial.read();
      if (c == '\r')
        continue;
      if (c == '\n') {
        return line;
      }
      if (line.length() < 60)
        line += c;
    }
  }
  return line;
}

// Blocking serial prompt
inline String iotAsk(const char* prompt) {
  Serial.print(prompt);
  Serial.print(" > ");
  String answer = iotReadLine(30000);  // 30 second timeout
  Serial.println();
  return answer;
}

// Clean up host string (remove mqtts://, port, etc.)
inline String iotCleanHost(const String& raw) {
  String s = raw;
  s.trim();
  // Remove common prefixes
  if (s.startsWith("mqtts://"))
    s = s.substring(8);
  if (s.startsWith("mqtt://"))
    s = s.substring(7);
  // Remove port
  int colon = s.indexOf(':');
  if (colon > 0)
    s = s.substring(0, colon);
  return s;
}

// Forward declaration (defined in iot_display.h)
void iotDisplayLines(const char* line1, const char* line2, 
                     const char* line3, const char* line4);
