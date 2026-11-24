#pragma once
#include <Arduino.h>

// Fall 2026 kit pin map for the ESP32 DevKit V1 (ESP32-WROOM-32).
// Plant sensor specific: soil moisture on ADC 34, BMP280 on I2C

namespace IoTPins {
  // Soil moisture sensor
  constexpr uint8_t SOIL_MOISTURE_ADC = 34;  // ADC1 input-only pin

  // Basic I/O (from kit, available but not all needed)
  constexpr uint8_t LED_1      = 2;    // Red LED
  constexpr uint8_t LED_2      = 4;    // Yellow LED
  constexpr uint8_t LED_3      = 15;   // Green LED
  constexpr uint8_t BUZZER     = 27;   // Passive buzzer
  constexpr uint8_t POT_ADC    = 35;   // Potentiometer ADC

  // I2C bus: BMP280 temperature/pressure sensor
  constexpr uint8_t I2C_SDA    = 21;
  constexpr uint8_t I2C_SCL    = 22;
  constexpr uint8_t BMP280_ADDR = 0x76;

  // Shared VSPI bus: SPI OLED display
  constexpr uint8_t SPI_SCK    = 18;
  constexpr uint8_t SPI_MISO   = 19;
  constexpr uint8_t SPI_MOSI   = 23;

  // SPI OLED display pins (128x64 SSD1306)
  constexpr uint8_t OLED_CS    = 5;
  constexpr uint8_t OLED_DC    = 16;
  constexpr uint8_t OLED_RST   = 17;
}
