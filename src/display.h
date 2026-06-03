/*
 * ESP32 Air Quality Monitor - OLED Display
 * 
 * Updates SSD1306 OLED with current sensor readings.
 */

#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"
#include "sensors.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

bool oledInitialized = false;

void setupDisplay() {
    if (!ENABLE_OLED) return;
    
    Wire.begin(OLED_SDA, OLED_SCL);
    
    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        Serial.println("[OLED] Initialization failed!");
        return;
    }
    
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("Air Quality Monitor");
    display.println("Initializing...");
    display.display();
    
    oledInitialized = true;
    Serial.println("[OLED] Initialized");
}

void updateDisplay(SensorData &data) {
    if (!oledInitialized || !ENABLE_OLED) return;
    
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    
    // Header
    display.setCursor(0, 0);
    display.printf("AQI: %.0f %s\n", data.aqi, data.quality.c_str());
    
    // Divider
    display.drawLine(0, 10, 127, 10, SSD1306_WHITE);
    
    // Sensor readings
    display.setCursor(0, 14);
    display.printf("T: %.1fC  H: %.0f%%\n", data.temperature, data.humidity);
    
    display.setCursor(0, 26);
    display.printf("P: %.0f hPa\n", data.pressure);
    
    display.setCursor(0, 38);
    display.printf("PM2.5: %d ug/m3\n", data.pm25);
    
    display.setCursor(0, 50);
    display.printf("VOC: %.0f  PM10: %d\n", data.voc_index, data.pm100);
    
    display.display();
}

#endif // DISPLAY_H
