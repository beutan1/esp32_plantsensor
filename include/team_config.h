/**
 * Team 19 Plant Sensor Configuration
 * 
 * This file contains team-specific settings.
 * Each team member should update these values for their local setup.
 * 
 * IMPORTANT: Never commit credentials to GitHub!
 * Credentials are entered at runtime via Serial Monitor (PROVISION command).
 */

#pragma once

// ============================================================================
// TEAM IDENTIFICATION
// ============================================================================

// Your team ID (from Canvas)
#define TEAM_ID "T19"

// MQTT topics (automatically generated from TEAM_ID)
// Topics will be: plant/T19/telemetry, plant/T19/status, etc.

// ============================================================================
// SENSOR CALIBRATION
// ============================================================================

// Soil Moisture Calibration
// These values should be measured after initial sensor testing
// See README.md for calibration instructions

// ADC reading when sensor is in AIR (dry)
// Typical range: 2000-3000 (depends on your sensor)
// Measure by: Hold sensor in air away from moisture, record raw_adc
constexpr int SOIL_DRY_VALUE = 1120;  // TODO: Calibrate with your sensor

// ADC reading when sensor is in WATER (wet)
// Typical range: 100-500 (depends on your sensor)
// Measure by: Place the sensing section in water, keeping electronics dry
constexpr int SOIL_WET_VALUE = 120;   // TODO: Calibrate with your sensor

// Moisture percentage threshold for "dry" alert
constexpr float MOISTURE_DRY_THRESHOLD = 30.0f;

// Moisture percentage threshold for "wet" alert
constexpr float MOISTURE_WET_THRESHOLD = 70.0f;

// ============================================================================
// PUBLISH INTERVAL (Critical for 72-hour test)
// ============================================================================

// How often to send telemetry (milliseconds)
//
// For TESTING (verify WiFi/MQTT works):
//   Use: 60000 (every 60 seconds)
//   Benefits: Quick feedback, can see issues fast
//   Duration: 1 hour test = 60 messages
//
// For 72-HOUR RELIABILITY TEST:
//   Use: 1200000 (every 20 minutes)
//   Benefits: Lower power, sustainable for 72 hours, still good data
//   Duration: 72 hours = ~216 messages
//
// For PRODUCTION (long-term monitoring):
//   Use: 3600000 (every 60 minutes)
//   Benefits: Minimal power, long battery life
//   Duration: Per month = ~720 messages

constexpr uint32_t PUBLISH_INTERVAL_MS = 60000;  // TODO: Change to 1200000 for 72-hour test

// ============================================================================
// WIFI & MQTT CONFIGURATION
// ============================================================================

// MQTT broker connection settings
// (Credentials are entered at runtime via PROVISION command, not stored here)

constexpr uint16_t MQTT_PORT = 8883;           // TLS port (do not change)
constexpr uint16_t MQTT_KEEPALIVE_S = 15;      // Ping broker every 15 seconds
constexpr uint32_t WIFI_RETRY_MS = 20000;      // Retry WiFi every 20 seconds if down
constexpr uint32_t BACKOFF_START_MS = 1000;    // Start MQTT retry at 1 second
constexpr uint32_t BACKOFF_MAX_MS = 30000;     // Max MQTT retry interval: 30 seconds

// ============================================================================
// DISPLAY & SERIAL CONFIGURATION
// ============================================================================

// Serial Monitor baud rate
constexpr uint32_t SERIAL_BAUD = 115200;

// OLED display update interval (how often to refresh screen)
constexpr uint32_t DISPLAY_UPDATE_MS = 1000;   // Update every 1 second

// NVS namespace for storing credentials (do not change)
constexpr const char* NVS_NAMESPACE = "plant-t19";

// ============================================================================
// OPTIONAL: FEATURES NOT YET IMPLEMENTED
// ============================================================================

// TODO: Watering alert GPIO (buzzer/LED when moisture < threshold)
// constexpr uint8_t ALERT_PIN = IoTPins::BUZZER;

// TODO: Data logging to SD card during test
// constexpr bool ENABLE_SD_LOGGING = false;

// TODO: Battery voltage monitoring (requires ADC setup)
// constexpr bool ENABLE_BATTERY_MONITOR = false;

// ============================================================================
// NOTES FOR TEAM MEMBERS
// ============================================================================

/*
SETUP STEPS:
1. Each team member uploads this firmware to their ESP32
2. First run: Type "PROVISION" in Serial Monitor
3. Enter your WiFi SSID, password, and HiveMQ credentials
4. Credentials are stored in NVS flash (never committed to GitHub)
5. Device runs standalone after provisioning

BEFORE 72-HOUR TEST:
1. Update PUBLISH_INTERVAL_MS to 1200000 (20 minutes)
2. Calibrate soil sensor (update SOIL_DRY_VALUE and SOIL_WET_VALUE)
3. Run 1-hour test to verify everything works
4. Then run full 72-hour test

DURING 72-HOUR TEST:
1. Leave device plugged into USB power adapter
2. Keep WiFi stable (avoid network reboots)
3. Monitor HiveMQ Web Client occasionally
4. Document any issues or WiFi drops

SECURITY NOTES:
1. Credentials entered at runtime (not in source code)
2. TLS encryption enabled (net.setInsecure() for lab only)
3. For production: Implement Lab 6 (certificate pinning)
4. Each device has unique client ID based on ESP32 chip ID

TROUBLESHOOTING:
1. "MQTT : -4 TIMEOUT" → Check MQTT host spelling from HiveMQ
2. "MQTT : 4 BAD_CREDENTIALS" → Verify username/password in HiveMQ
3. "Wi-Fi: down" → Check WiFi SSID/password, move closer to router
4. Garbage in Serial → Set baud rate to 115200

For setup, troubleshooting, and calibration, see README.md.
*/
