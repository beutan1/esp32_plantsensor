
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// =====================================
// OLED SETTINGS (SPI)
// =====================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_MOSI 23
#define OLED_CLK 18
#define OLED_DC 16
#define OLED_CS 5
#define OLED_RESET 17

Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    OLED_MOSI,
    OLED_CLK,
    OLED_DC,
    OLED_RESET,
    OLED_CS
);

// =====================================
// SOIL MOISTURE SETTINGS
// =====================================

const int SOIL_PIN = 34;

// Temporary calibration values
// Replace with measured dry and wet
// soil readings after calibration.
const int DRY_VALUE = 1120;
const int WET_VALUE = 120;

// Number of samples per measurement
const int NUM_SAMPLES = 15;

// Smoothing:
// Smaller = smoother but slower
// Larger = faster but more noise
const float SMOOTHING_FACTOR = 0.25f;

float smoothedMoisture = 0.0f;
bool firstReading = true;

// =====================================
// MEDIAN FILTER
// =====================================

int readFilteredMoisture() {
    int readings[NUM_SAMPLES];

    // Collect samples
    for (int i = 0; i < NUM_SAMPLES; i++) {
        readings[i] = analogRead(SOIL_PIN);
        delay(5);
    }

    // Sort readings
    for (int i = 1; i < NUM_SAMPLES; i++) {
        int value = readings[i];
        int j = i - 1;

        while (j >= 0 && readings[j] > value) {
            readings[j + 1] = readings[j];
            j--;
        }

        readings[j + 1] = value;
    }

    // Return middle value
    return readings[NUM_SAMPLES / 2];
}

// =====================================
// SETUP
// =====================================

void setup() {
    Serial.begin(115200);
    delay(1000);

    analogReadResolution(12);

    // Initialize OLED
    if (!display.begin(SSD1306_SWITCHCAPVCC)) {
        Serial.println("OLED initialization failed!");
        while (true) {
            delay(1000);
        }
    }

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    display.setTextSize(1);
    display.setCursor(15, 20);
    display.println("SOIL MOISTURE");

    display.setCursor(40, 35);
    display.println("MONITOR");

    display.display();
    delay(1500);

    Serial.println("Soil Moisture Monitor Ready");
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

    // Step 1: Read filtered sensor data
    int rawMoisture = readFilteredMoisture();

    // Step 2: Convert to moisture percentage
    float moisturePercent =
        100.0f * (DRY_VALUE - rawMoisture) /
        (DRY_VALUE - WET_VALUE);

    moisturePercent = constrain(
        moisturePercent,
        0.0f,
        100.0f
    );

    // Step 3: Apply exponential smoothing
    if (firstReading) {
        smoothedMoisture = moisturePercent;
        firstReading = false;
    }
    else {
        smoothedMoisture =
            SMOOTHING_FACTOR * moisturePercent +
            (1.0f - SMOOTHING_FACTOR)
            * smoothedMoisture;
    }

    // Step 4: Determine condition
    const char* status;

    if (smoothedMoisture < 30.0f) {
        status = "DRY";
    }
    else if (smoothedMoisture < 70.0f) {
        status = "MOIST";
    }
    else {
        status = "WET";
    }

    // =================================
    // SERIAL MONITOR
    // =================================

    Serial.print("Filtered Raw: ");
    Serial.print(rawMoisture);

    Serial.print(" | Unsmoothed: ");
    Serial.print(moisturePercent, 1);

    Serial.print("% | Smoothed: ");
    Serial.print(smoothedMoisture, 1);

    Serial.print("% | Status: ");
    Serial.println(status);

    // =================================
    // OLED DISPLAY
    // =================================

    display.clearDisplay();

    // Title
    display.setTextSize(1);
    display.setCursor(20, 0);
    display.println("SOIL MOISTURE");

    // Moisture percentage
    display.setTextSize(2);
    display.setCursor(25, 15);
    display.print(smoothedMoisture, 1);
    display.print("%");

    // Moisture status
    display.setTextSize(1);
    display.setCursor(45, 37);
    display.println(status);

    // Progress bar outline
    display.drawRect(
        10, 49, 108, 10,
        SSD1306_WHITE
    );

    // Progress bar fill
    int barWidth = (int)(
        smoothedMoisture * 104.0f / 100.0f
    );

    display.fillRect(
        12, 51, barWidth, 6,
        SSD1306_WHITE
    );

    display.display();

    delay(1000);
}