#include "sensors.h"
#include "config.h"
#include <Wire.h>
#include <Adafruit_BME680.h>
#include <HardwareSerial.h>

Adafruit_BME680 bme;
HardwareSerial pmsSerial(2);

bool SensorManager::begin() {
    // Initialize I2C
    Wire.begin(I2C_SDA, I2C_SCL);
    
    // Initialize BME680
    if (bme.begin(0x76) || bme.begin(0x77)) {
        bme.setTemperatureOversampling(BME680_OS_8X);
        bme.setHumidityOversampling(BME680_OS_2X);
        bme.setPressureOversampling(BME680_OS_4X);
        bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
        bme.setGasHeater(320, 150); // 320°C for 150ms
        _bme680_ready = true;
        Serial.println("✅ BME680 initialized");
    } else {
        Serial.println("❌ BME680 not found!");
    }
    
    // Initialize PMS5003
    pmsSerial.begin(9600, SERIAL_8N1, PMS_RX, PMS_TX);
    _pms_ready = true; // Assume present, validate on first read
    Serial.println("✅ PMS5003 initialized");
    
    return _bme680_ready || _pms_ready;
}

AirQualityData SensorManager::read() {
    AirQualityData data = {};
    data.timestamp = millis();
    data.valid = false;
    
    // Read BME680
    if (_bme680_ready && bme.performReading()) {
        data.temperature = bme.temperature;
        data.humidity = bme.humidity;
        data.pressure = bme.pressure / 100.0; // hPa
        data.gas_resistance = bme.gas_resistance / 1000.0; // kΩ
        
        // Estimate VOC from gas resistance
        data.voc_ppm = (data.gas_resistance > 0) ? 
            constrain(500.0 / data.gas_resistance, 0, 5.0) : 0;
        data.valid = true;
    }
    
    // Read PMS5003
    if (_pms_ready) {
        uint8_t buffer[32];
        unsigned long start = millis();
        
        // Wait for data
        while (pmsSerial.available() < 32) {
            if (millis() - start > 2000) break;
            delay(10);
        }
        
        if (pmsSerial.available() >= 32) {
            // Verify start bytes
            if (pmsSerial.read() == 0x42 && pmsSerial.read() == 0x4D) {
                buffer[0] = 0x42; buffer[1] = 0x4D;
                pmsSerial.readBytes(buffer + 2, 30);
                
                data.pm1_0 = (buffer[10] << 8) | buffer[11];
                data.pm2_5 = (buffer[12] << 8) | buffer[13];
                data.pm10  = (buffer[14] << 8) | buffer[15];
                
                data.particles_03um = (buffer[16] << 8) | buffer[17];
                data.particles_05um = (buffer[18] << 8) | buffer[19];
                data.particles_10um = (buffer[20] << 8) | buffer[21];
                data.particles_25um = (buffer[22] << 8) | buffer[23];
                data.particles_50um = (buffer[24] << 8) | buffer[25];
                data.particles_100um = (buffer[26] << 8) | buffer[27];
                
                // Calculate AQI
                data.aqi = calculateAQI(data.pm2_5);
                data.aqi_label = getAQILabel(data.aqi);
                data.valid = true;
            }
        }
        // Flush remaining
        while (pmsSerial.available()) pmsSerial.read();
    }
    
    return data;
}

float SensorManager::calculateAQI(float pm25) {
    // US EPA AQI breakpoints for PM2.5
    struct { float cLow, cHigh, iLow, iHigh; } breakpoints[] = {
        {0.0, 12.0, 0, 50},
        {12.1, 35.4, 51, 100},
        {35.5, 55.4, 101, 150},
        {55.5, 150.4, 151, 200},
        {150.5, 250.4, 201, 300},
        {250.5, 500.4, 301, 500}
    };
    
    for (int i = 0; i < 6; i++) {
        if (pm25 >= breakpoints[i].cLow && pm25 <= breakpoints[i].cHigh) {
            return breakpoints[i].iLow + 
                (breakpoints[i].iHigh - breakpoints[i].iLow) * 
                (pm25 - breakpoints[i].cLow) / 
                (breakpoints[i].cHigh - breakpoints[i].cLow);
        }
    }
    return 500; // Hazardous
}

String SensorManager::getAQILabel(float aqi) {
    if (aqi <= AQI_GOOD) return "Good";
    if (aqi <= AQI_MODERATE) return "Moderate";
    if (aqi <= AQI_UNHEALTHY_SENSITIVE) return "Unhealthy (Sensitive)";
    if (aqi <= AQI_UNHEALTHY) return "Unhealthy";
    if (aqi <= AQI_VERY_UNHEALTHY) return "Very Unhealthy";
    return "Hazardous";
}

bool SensorManager::isReady() {
    return _bme680_ready || _pms_ready;
}
