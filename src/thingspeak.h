/*
 * ESP32 Air Quality Monitor - ThingSpeak Integration
 * 
 * Uploads sensor data to ThingSpeak cloud.
 */

#ifndef THINGSPEAK_H
#define THINGSPEAK_H

#include <Arduino.h>
#include <HTTPClient.h>
#include "config.h"
#include "sensors.h"

const char* THINGSPEAK_URL = "https://api.thingspeak.com/update";

void setupThingSpeak() {
    Serial.printf("[ThingSpeak] Channel: %d\n", THINGSPEAK_CHANNEL);
}

void updateThingSpeak(SensorData &data) {
    if (WiFi.status() != WL_CONNECTED) return;
    
    HTTPClient http;
    http.begin(THINGSPEAK_URL);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    
    // Build POST data
    String postData = "api_key=" + String(THINGSPEAK_API_KEY);
    postData += "&field1=" + String(data.temperature, 1);
    postData += "&field2=" + String(data.humidity, 1);
    postData += "&field3=" + String(data.pressure, 1);
    postData += "&field4=" + String(data.pm25);
    postData += "&field5=" + String(data.pm100);
    postData += "&field6=" + String(data.voc_index, 0);
    postData += "&field7=" + String(data.aqi, 0);
    postData += "&field8=" + String(data.gas_resistance, 0);
    
    int httpCode = http.POST(postData);
    
    if (httpCode == 200) {
        Serial.println("[ThingSpeak] Data uploaded");
    } else {
        Serial.printf("[ThingSpeak] Upload failed: %d\n", httpCode);
    }
    
    http.end();
}

#endif // THINGSPEAK_H
