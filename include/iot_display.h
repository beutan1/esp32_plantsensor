#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "iot_pins.h"

extern Adafruit_SSD1306 display;

inline void iotInitDisplay() {
  if (!display.begin(SSD1306_SWITCHCAPVCC)) {
    Serial.println("OLED initialization failed!");
    while (true) delay(1000);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Initializing...");
  display.display();
}

inline void iotDisplayLines(const char* line1 = "", const char* line2 = "", 
                            const char* line3 = "", const char* line4 = "") {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  if (line1[0])
    display.println(line1);
  if (line2[0])
    display.println(line2);
  if (line3[0])
    display.println(line3);
  if (line4[0])
    display.println(line4);
  display.display();
}

inline void iotDisplayStatus(const String& title, const String& status1, 
                            const String& status2, const String& extra = "") {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(title);
  display.println(status1);
  display.println(status2);
  if (extra.length() > 0)
    display.println(extra);
  display.display();
}
