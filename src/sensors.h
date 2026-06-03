#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>

struct AirQualityData {
    // BME680
    float temperature;
    float humidity;
    float pressure;
    float gas_resistance;
    
    // PMS5003
    uint16_t pm1_0;
    uint16_t pm2_5;
    uint16_t pm10;
    uint16_t particles_03um;
    uint16_t particles_05um;
    uint16_t particles_10um;
    uint16_t particles_25um;
    uint16_t particles_50um;
    uint16_t particles_100um;
    
    // Derived
    float aqi;
    String aqi_label;
    float voc_ppm;
    
    // Timestamp
    unsigned long timestamp;
    
    bool valid;
};

class SensorManager {
public:
    bool begin();
    AirQualityData read();
    bool isReady();
    
private:
    bool _bme680_ready = false;
    bool _pms_ready = false;
    unsigned long _last_read = 0;
    
    float calculateAQI(float pm25);
    String getAQILabel(float aqi);
};

#endif
