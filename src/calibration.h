/*
 * ESP32 Air Quality Monitor - Calibration
 * 
 * BME680 baseline calibration routines.
 */

#ifndef CALIBRATION_H
#define CALIBRATION_H

#include <Arduino.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>
#include "config.h"
#include "sensors.h"

extern float vocBaseline;

struct CalibrationData {
    float voc_baseline;
    float temp_offset;
    float humidity_offset;
    unsigned long timestamp;
    bool valid;
};

CalibrationData loadCalibration() {
    CalibrationData data = {};
    data.valid = false;
    
    if (!SPIFFS.exists(CALIBRATION_FILE)) {
        Serial.println("[Calibration] No calibration file found, using defaults");
        return data;
    }
    
    File file = SPIFFS.open(CALIBRATION_FILE, "r");
    if (!file) return data;
    
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, file);
    file.close();
    
    if (error) {
        Serial.printf("[Calibration] Parse error: %s\n", error.c_str());
        return data;
    }
    
    data.voc_baseline = doc["voc_baseline"] | 50000.0;
    data.temp_offset = doc["temp_offset"] | 0.0;
    data.humidity_offset = doc["humidity_offset"] | 0.0;
    data.timestamp = doc["timestamp"] | 0;
    data.valid = true;
    
    vocBaseline = data.voc_baseline;
    
    Serial.printf("[Calibration] Loaded: VOC baseline=%.0f, temp_offset=%.1f\n",
        data.voc_baseline, data.temp_offset);
    
    return data;
}

void saveCalibration(CalibrationData &data) {
    JsonDocument doc;
    doc["voc_baseline"] = data.voc_baseline;
    doc["temp_offset"] = data.temp_offset;
    doc["humidity_offset"] = data.humidity_offset;
    doc["timestamp"] = millis();
    
    File file = SPIFFS.open(CALIBRATION_FILE, "w");
    if (!file) {
        Serial.println("[Calibration] Failed to save!");
        return;
    }
    
    serializeJson(doc, file);
    file.close();
    Serial.println("[Calibration] Saved to SPIFFS");
}

CalibrationData runCalibration() {
    Serial.println("[Calibration] Starting 30-minute calibration...");
    Serial.println("[Calibration] Place sensor in clean air!");
    
    CalibrationData data = {};
    float gasSum = 0;
    float tempSum = 0;
    float humSum = 0;
    int readings = 0;
    unsigned long startTime = millis();
    unsigned long duration = CALIBRATION_DURATION_MS;
    
    while (millis() - startTime < duration) {
        SensorData reading = readSensors();
        
        if (reading.bme680_ok && reading.gas_resistance > 0) {
            gasSum += reading.gas_resistance;
            tempSum += reading.temperature;
            humSum += reading.humidity;
            readings++;
        }
        
        // Progress update every minute
        unsigned long elapsed = millis() - startTime;
        if (elapsed % 60000 < 1000) {
            int minutes = elapsed / 60000;
            Serial.printf("[Calibration] Progress: %d/30 min (%d readings)\n",
                minutes, readings);
        }
        
        delay(1000);
    }
    
    if (readings > 0) {
        data.voc_baseline = gasSum / readings;
        data.temp_offset = 0;  // Would need reference sensor
        data.humidity_offset = 0;
        data.valid = true;
        
        vocBaseline = data.voc_baseline;
        saveCalibration(data);
        
        Serial.printf("[Calibration] Complete! VOC baseline: %.0f (from %d readings)\n",
            data.voc_baseline, readings);
    } else {
        Serial.println("[Calibration] FAILED - no valid readings!");
    }
    
    return data;
}

#endif // CALIBRATION_H
