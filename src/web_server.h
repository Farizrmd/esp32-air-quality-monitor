/*
 * ESP32 Air Quality Monitor - Web Server
 * 
 * Serves the web dashboard and provides REST API endpoints.
 */

#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <Arduino.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "config.h"
#include "sensors.h"

WebServer server(WEB_SERVER_PORT);

// External reference to current sensor data
extern SensorData currentData;

// HTML dashboard stored in PROGMEM
const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Air Quality Monitor</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body {
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
            background: #0f0f23;
            color: #e0e0e0;
            min-height: 100vh;
        }
        .header {
            background: linear-gradient(135deg, #1a1a2e 0%, #16213e 100%);
            padding: 20px;
            text-align: center;
            border-bottom: 2px solid #00d4ff;
        }
        .header h1 { color: #00d4ff; font-size: 1.8em; }
        .header p { color: #888; margin-top: 5px; }
        .container {
            max-width: 1200px;
            margin: 0 auto;
            padding: 20px;
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(280px, 1fr));
            gap: 20px;
        }
        .card {
            background: #1a1a2e;
            border-radius: 12px;
            padding: 20px;
            border: 1px solid #2a2a4a;
            transition: transform 0.2s;
        }
        .card:hover { transform: translateY(-2px); }
        .card-title {
            color: #00d4ff;
            font-size: 0.9em;
            text-transform: uppercase;
            letter-spacing: 1px;
            margin-bottom: 10px;
        }
        .card-value {
            font-size: 2.5em;
            font-weight: bold;
            color: #fff;
        }
        .card-unit {
            font-size: 0.5em;
            color: #888;
        }
        .card-status {
            margin-top: 10px;
            padding: 4px 12px;
            border-radius: 20px;
            font-size: 0.8em;
            display: inline-block;
        }
        .status-good { background: #00c853; color: #fff; }
        .status-moderate { background: #ffd600; color: #000; }
        .status-poor { background: #ff1744; color: #fff; }
        .aqi-card {
            grid-column: 1 / -1;
            text-align: center;
            padding: 30px;
        }
        .aqi-value {
            font-size: 5em;
            font-weight: bold;
        }
        .aqi-label {
            font-size: 1.5em;
            margin-top: 10px;
        }
        .aqi-good { color: #00c853; }
        .aqi-moderate { color: #ffd600; }
        .aqi-poor { color: #ff1744; }
        .timestamp {
            text-align: center;
            color: #555;
            padding: 20px;
            font-size: 0.8em;
        }
        .refresh-indicator {
            display: inline-block;
            width: 8px;
            height: 8px;
            background: #00c853;
            border-radius: 50%;
            margin-right: 5px;
            animation: pulse 2s infinite;
        }
        @keyframes pulse {
            0%, 100% { opacity: 1; }
            50% { opacity: 0.3; }
        }
    </style>
</head>
<body>
    <div class="header">
        <h1>🌬️ Air Quality Monitor</h1>
        <p><span class="refresh-indicator"></span>Live Data — Auto-refresh every %REFRESH%s</p>
    </div>
    
    <div class="container">
        <div class="card aqi-card">
            <div class="card-title">Air Quality Index</div>
            <div class="aqi-value" id="aqi">--</div>
            <div class="aqi-label" id="aqi-label">Loading...</div>
        </div>
        
        <div class="card">
            <div class="card-title">🌡️ Temperature</div>
            <div class="card-value"><span id="temp">--</span><span class="card-unit">°C</span></div>
        </div>
        
        <div class="card">
            <div class="card-title">💧 Humidity</div>
            <div class="card-value"><span id="humidity">--</span><span class="card-unit">%</span></div>
        </div>
        
        <div class="card">
            <div class="card-title">🔽 Pressure</div>
            <div class="card-value"><span id="pressure">--</span><span class="card-unit">hPa</span></div>
        </div>
        
        <div class="card">
            <div class="card-title">🔬 PM1.0</div>
            <div class="card-value"><span id="pm10">--</span><span class="card-unit">µg/m³</span></div>
        </div>
        
        <div class="card">
            <div class="card-title">⚠️ PM2.5</div>
            <div class="card-value"><span id="pm25">--</span><span class="card-unit">µg/m³</span></div>
            <div class="card-status" id="pm25-status">--</div>
        </div>
        
        <div class="card">
            <div class="card-title">🌫️ PM10</div>
            <div class="card-value"><span id="pm100">--</span><span class="card-unit">µg/m³</span></div>
        </div>
        
        <div class="card">
            <div class="card-title">🧪 VOC Index</div>
            <div class="card-value"><span id="voc">--</span></div>
            <div class="card-status" id="voc-status">--</div>
        </div>
        
        <div class="card">
            <div class="card-title">⛰️ Altitude</div>
            <div class="card-value"><span id="altitude">--</span><span class="card-unit">m</span></div>
        </div>
    </div>
    
    <div class="timestamp">
        Last updated: <span id="last-update">--</span>
    </div>
    
    <script>
        const REFRESH_MS = %REFRESH_MS%;
        
        function getStatusClass(value, good, moderate) {
            if (value <= good) return 'good';
            if (value <= moderate) return 'moderate';
            return 'poor';
        }
        
        function updateData() {
            fetch('/api/data')
                .then(r => r.json())
                .then(data => {
                    // Update values
                    document.getElementById('temp').textContent = data.temperature?.toFixed(1) || '--';
                    document.getElementById('humidity').textContent = data.humidity?.toFixed(1) || '--';
                    document.getElementById('pressure').textContent = data.pressure?.toFixed(1) || '--';
                    document.getElementById('pm10').textContent = data.pm10 || '--';
                    document.getElementById('pm25').textContent = data.pm25 || '--';
                    document.getElementById('pm100').textContent = data.pm100 || '--';
                    document.getElementById('voc').textContent = data.voc_index?.toFixed(0) || '--';
                    document.getElementById('altitude').textContent = data.altitude?.toFixed(0) || '--';
                    
                    // AQI
                    const aqi = data.aqi || 0;
                    const aqiEl = document.getElementById('aqi');
                    const aqiLabel = document.getElementById('aqi-label');
                    aqiEl.textContent = aqi.toFixed(0);
                    aqiLabel.textContent = data.quality || '--';
                    
                    if (aqi <= 50) { aqiEl.className = 'aqi-value aqi-good'; aqiLabel.className = 'aqi-label aqi-good'; }
                    else if (aqi <= 100) { aqiEl.className = 'aqi-value aqi-moderate'; aqiLabel.className = 'aqi-label aqi-moderate'; }
                    else { aqiEl.className = 'aqi-value aqi-poor'; aqiLabel.className = 'aqi-label aqi-poor'; }
                    
                    // Status badges
                    const pm25Status = document.getElementById('pm25-status');
                    const pm25Class = getStatusClass(data.pm25, 12, 35);
                    pm25Status.textContent = pm25Class.charAt(0).toUpperCase() + pm25Class.slice(1);
                    pm25Status.className = 'card-status status-' + pm25Class;
                    
                    const vocStatus = document.getElementById('voc-status');
                    const vocClass = getStatusClass(data.voc_index, 100, 200);
                    vocStatus.textContent = vocClass.charAt(0).toUpperCase() + vocClass.slice(1);
                    vocStatus.className = 'card-status status-' + vocClass;
                    
                    // Timestamp
                    document.getElementById('last-update').textContent = new Date().toLocaleTimeString();
                })
                .catch(err => console.error('Fetch error:', err));
        }
        
        updateData();
        setInterval(updateData, REFRESH_MS);
    </script>
</body>
</html>
)rawliteral";

void setupWebServer() {
    // Serve dashboard
    server.on("/", HTTP_GET, []() {
        String html = DASHBOARD_HTML;
        html.replace("%REFRESH%", String(DASHBOARD_REFRESH / 1000));
        html.replace("%REFRESH_MS%", String(DASHBOARD_REFRESH));
        server.send(200, "text/html", html);
    });
    
    // API endpoint - JSON sensor data
    server.on("/api/data", HTTP_GET, []() {
        JsonDocument doc;
        doc["temperature"] = round(currentData.temperature * 10) / 10.0;
        doc["humidity"] = round(currentData.humidity * 10) / 10.0;
        doc["pressure"] = round(currentData.pressure * 10) / 10.0;
        doc["gas_resistance"] = currentData.gas_resistance;
        doc["voc_index"] = round(currentData.voc_index);
        doc["altitude"] = round(currentData.altitude);
        doc["pm10"] = currentData.pm10;
        doc["pm25"] = currentData.pm25;
        doc["pm100"] = currentData.pm100;
        doc["aqi"] = round(currentData.aqi);
        doc["quality"] = currentData.quality;
        doc["bme680_ok"] = currentData.bme680_ok;
        doc["pms5003_ok"] = currentData.pms5003_ok;
        doc["uptime"] = millis() / 1000;
        doc["free_heap"] = ESP.getFreeHeap();
        doc["wifi_rssi"] = WiFi.RSSI();
        
        String response;
        serializeJson(doc, response);
        server.send(200, "application/json", response);
    });
    
    // API endpoint - System info
    server.on("/api/info", HTTP_GET, []() {
        JsonDocument doc;
        doc["device"] = "ESP32 Air Quality Monitor";
        doc["version"] = "1.0.0";
        doc["uptime_seconds"] = millis() / 1000;
        doc["free_heap"] = ESP.getFreeHeap();
        doc["chip_model"] = ESP.getChipModel();
        doc["wifi_ssid"] = WiFi.SSID();
        doc["wifi_rssi"] = WiFi.RSSI();
        doc["ip"] = WiFi.localIP().toString();
        
        String response;
        serializeJson(doc, response);
        server.send(200, "application/json", response);
    });
    
    // CORS headers for external access
    server.enableCORS(true);
    
    server.begin();
    Serial.println("[WebServer] Started on port 80");
}

void handleWebClients() {
    server.handleClient();
}

#endif // WEB_SERVER_H
