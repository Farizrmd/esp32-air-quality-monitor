#ifndef CONFIG_H
#define CONFIG_H

// WiFi
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// MQTT (optional)
#define MQTT_ENABLED false
#define MQTT_BROKER "192.168.1.100"
#define MQTT_PORT 1883
#define MQTT_TOPIC "sensors/air_quality"
#define MQTT_USER ""
#define MQTT_PASS ""

// Thinger.io (optional)
#define THINGER_ENABLED false
#define THINGER_USER "your_username"
#define THINGER_DEVICE "your_device"
#define THINGER_DEVICE_CREDENTIAL "your_credential"

// Sensor pins
#define PMS_RX 16
#define PMS_TX 17
#define I2C_SDA 21
#define I2C_SCL 22

// Reading intervals
#define SENSOR_READ_INTERVAL 5000   // 5 seconds
#define WEB_SERVER_PORT 80
#define DATA_HISTORY_SIZE 288       // 24 hours at 5-min intervals

// AQI thresholds (US EPA standard)
#define AQI_GOOD 50
#define AQI_MODERATE 100
#define AQI_UNHEALTHY_SENSITIVE 150
#define AQI_UNHEALTHY 200
#define AQI_VERY_UNHEALTHY 300

#endif
