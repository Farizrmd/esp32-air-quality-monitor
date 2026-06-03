# 🌍 ESP32 Air Quality Monitor

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Platform: ESP32](https://img.shields.io/badge/Platform-ESP32-green.svg)](https://www.espressif.com/)

> Real-time air quality monitoring with ESP32, BME680, and PMS5003 sensors. Features a beautiful web dashboard, MQTT integration, and US EPA AQI calculations.

## ✨ Features

- 📊 **Real-time Monitoring** — PM2.5, PM10, Temperature, Humidity, Pressure, VOC
- 🎨 **Beautiful Dashboard** — Responsive web UI with dark theme
- 📈 **History Charts** — 24-hour data visualization
- 🔔 **AQI Alerts** — US EPA standard air quality index
- 📡 **MQTT Support** — Home Assistant, Node-RED integration
- ☁️ **Thinger.io** — Cloud IoT platform ready
- 🔌 **Plug & Play** — Auto-detects connected sensors

## 🔧 Hardware

| Component | Price | Where |
|-----------|-------|-------|
| ESP32 DevKit | $5 | AliExpress |
| BME680 Sensor | $8 | AliExpress |
| PMS5003 Sensor | $10 | AliExpress |
| Jumper Wires | $2 | Any |
| **Total** | **~$25** | |

### Wiring

```
ESP32          BME680          PMS5003
─────          ──────          ───────
3.3V  ──────── VIN
GND   ──────── GND
GPIO21 (SDA) ─ SDA
GPIO22 (SCL) ─ SCL

GPIO16 (RX2) ──────────────── TX
GPIO17 (TX2) ──────────────── RX
5V    ──────────────────────── VCC
GND   ──────────────── ─────── GND
```

## 📦 Installation

### PlatformIO (Recommended)

```bash
git clone https://github.com/Farizrmd/esp32-air-quality-monitor.git
cd esp32-air-quality-monitor

# Edit WiFi credentials
nano src/config.h

# Build and upload
pio run -t upload

# Monitor serial output
pio device monitor
```

### Arduino IDE

1. Install ESP32 board support
2. Install libraries: Adafruit BME680, PubSubClient, ArduinoJson
3. Open `src/main.cpp`
4. Edit `config.h` with your WiFi credentials
5. Upload to ESP32

## 🚀 Usage

1. Power on the ESP32
2. Connect to WiFi (or AP: `AirQuality-Monitor` / `airquality123`)
3. Open browser: `http://<esp32-ip>/`
4. View real-time air quality data

### API Endpoints

```
GET /api/current    # Current readings (JSON)
GET /api/history    # 24-hour history (JSON)
GET /               # Web dashboard
```

### MQTT Topics

```
sensors/air_quality/temperature    # °C
sensors/air_quality/humidity       # %
sensors/air_quality/pressure       # hPa
sensors/air_quality/pm25           # µg/m³
sensors/air_quality/pm10           # µg/m³
sensors/air_quality/aqi            # 0-500
```

## 📊 AQI Reference

| AQI | Level | Health Implications |
|-----|-------|-------------------|
| 0-50 | Good 🟢 | Air quality is satisfactory |
| 51-100 | Moderate 🟡 | Acceptable; moderate concern for sensitive people |
| 101-150 | Unhealthy (Sensitive) 🟠 | Sensitive groups may experience effects |
| 151-200 | Unhealthy 🔴 | Everyone may experience health effects |
| 201-300 | Very Unhealthy 🟣 | Health alert; serious effects |
| 301-500 | Hazardous 🔴 | Emergency conditions |

## 🤝 Contributing

1. Fork the repo
2. Create feature branch
3. Commit changes
4. Push and open PR

## 📄 License

MIT License - see [LICENSE](LICENSE)
