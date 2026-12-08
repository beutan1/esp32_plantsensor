#pragma once

#define TEAM_ID "T19"

// Soil sensor calibration for one device; see README.md to recalibrate.
constexpr int SOIL_DRY_VALUE = 2521;
constexpr int SOIL_WET_VALUE = 1554;

// Soil moisture alert thresholds.
constexpr float MOISTURE_DRY_THRESHOLD = 30.0f;
constexpr float MOISTURE_WET_THRESHOLD = 70.0f;
constexpr float MOISTURE_HYSTERESIS = 5.0f;

constexpr uint32_t SENSOR_INTERVAL_MS = 60000;
// Milliseconds between publish attempts.
constexpr uint32_t PUBLISH_INTERVAL_MS = 300000;

constexpr uint16_t MQTT_PORT = 8883;
constexpr uint16_t MQTT_KEEPALIVE_S = 15;
constexpr uint32_t WIFI_RETRY_MS = 20000;
constexpr uint32_t BACKOFF_START_MS = 1000;
constexpr uint32_t BACKOFF_MAX_MS = 30000;

constexpr uint32_t SERIAL_BAUD = 115200;
constexpr uint32_t DISPLAY_UPDATE_MS = 1000;
constexpr const char* NVS_NAMESPACE = "plant-t19";
