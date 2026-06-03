/*
 * ESP32 Air Quality Monitor - MQTT Client
 * 
 * Publishes sensor data to MQTT broker.
 */

#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H

#include <Arduino.h>
#include <WiFiClient.h>
#include <PubSubClient.h>
#include "config.h"
#include "sensors.h"

WiFiClient mqttWifiClient;
PubSubClient mqttClient(mqttWifiClient);

extern SensorData currentData;

unsigned long lastMQTTReconnect = 0;
const unsigned long MQTT_RECONNECT_INTERVAL = 5000;

bool setupMQTT() {
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    
    Serial.printf("[MQTT] Broker: %s:%d\n", MQTT_BROKER, MQTT_PORT);
    
    return reconnectMQTT();
}

bool reconnectMQTT() {
    if (mqttClient.connected()) return true;
    
    Serial.print("[MQTT] Connecting...");
    
    bool connected;
    if (strlen(MQTT_USER) > 0) {
        connected = mqttClient.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS);
    } else {
        connected = mqttClient.connect(MQTT_CLIENT_ID);
    }
    
    if (connected) {
        Serial.println(" Connected!");
        
        // Publish online status
        mqttClient.publish(MQTT_TOPIC_PREFIX "status", "online", true);
        
        return true;
    } else {
        Serial.printf(" Failed (rc=%d)\n", mqttClient.state());
        return false;
    }
}

void publishMQTT(SensorData &data) {
    if (!mqttClient.connected()) {
        unsigned long now = millis();
        if (now - lastMQTTReconnect > MQTT_RECONNECT_INTERVAL) {
            lastMQTTReconnect = now;
            reconnectMQTT();
        }
        return;
    }
    
    char valueStr[16];
    
    // Temperature
    dtostrf(data.temperature, 4, 1, valueStr);
    mqttClient.publish(MQTT_TOPIC_PREFIX "temperature", valueStr);
    
    // Humidity
    dtostrf(data.humidity, 4, 1, valueStr);
    mqttClient.publish(MQTT_TOPIC_PREFIX "humidity", valueStr);
    
    // Pressure
    dtostrf(data.pressure, 6, 1, valueStr);
    mqttClient.publish(MQTT_TOPIC_PREFIX "pressure", valueStr);
    
    // VOC Index
    dtostrf(data.voc_index, 4, 0, valueStr);
    mqttClient.publish(MQTT_TOPIC_PREFIX "voc_index", valueStr);
    
    // Gas Resistance
    dtostrf(data.gas_resistance, 8, 0, valueStr);
    mqttClient.publish(MQTT_TOPIC_PREFIX "gas_resistance", valueStr);
    
    // PM values
    itoa(data.pm10, valueStr, 10);
    mqttClient.publish(MQTT_TOPIC_PREFIX "pm10", valueStr);
    
    itoa(data.pm25, valueStr, 10);
    mqttClient.publish(MQTT_TOPIC_PREFIX "pm25", valueStr);
    
    itoa(data.pm100, valueStr, 10);
    mqttClient.publish(MQTT_TOPIC_PREFIX "pm100", valueStr);
    
    // AQI
    dtostrf(data.aqi, 4, 0, valueStr);
    mqttClient.publish(MQTT_TOPIC_PREFIX "aqi", valueStr);
    
    // Quality label
    mqttClient.publish(MQTT_TOPIC_PREFIX "quality", data.quality.c_str());
    
    // JSON payload (all-in-one)
    JsonDocument doc;
    doc["temperature"] = data.temperature;
    doc["humidity"] = data.humidity;
    doc["pressure"] = data.pressure;
    doc["voc_index"] = data.voc_index;
    doc["pm10"] = data.pm10;
    doc["pm25"] = data.pm25;
    doc["pm100"] = data.pm100;
    doc["aqi"] = data.aqi;
    doc["quality"] = data.quality;
    
    String jsonPayload;
    serializeJson(doc, jsonPayload);
    mqttClient.publish(MQTT_TOPIC_PREFIX "all", jsonPayload.c_str());
}

void loopMQTT() {
    mqttClient.loop();
}

#endif // MQTT_CLIENT_H
