#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "config.h"
#include "sensors.h"

// Globals
SensorManager sensors;
WebServer server(WEB_SERVER_PORT);
AirQualityData currentData;
AirQualityData history[DATA_HISTORY_SIZE];
int historyIndex = 0;
unsigned long lastRead = 0;

// WiFi setup
void setupWiFi() {
    Serial.printf("Connecting to %s", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("\n✅ Connected! IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
        Serial.println("\n❌ WiFi failed! Starting AP mode...");
        WiFi.softAP("AirQuality-Monitor", "airquality123");
        Serial.printf("📡 AP IP: %s\n", WiFi.softAPIP().toString().c_str());
    }
}

// API handlers
void handleCurrent() {
    StaticJsonDocument<512> doc;
    doc["temperature"] = currentData.temperature;
    doc["humidity"] = currentData.humidity;
    doc["pressure"] = currentData.pressure;
    doc["gas_resistance"] = currentData.gas_resistance;
    doc["pm1_0"] = currentData.pm1_0;
    doc["pm2_5"] = currentData.pm2_5;
    doc["pm10"] = currentData.pm10;
    doc["aqi"] = currentData.aqi;
    doc["aqi_label"] = currentData.aqi_label;
    doc["voc_ppm"] = currentData.voc_ppm;
    doc["uptime"] = millis() / 1000;
    doc["free_heap"] = ESP.getFreeHeap();
    doc["wifi_rssi"] = WiFi.RSSI();
    doc["valid"] = currentData.valid;
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

void handleHistory() {
    DynamicJsonDocument doc(16384);
    JsonArray arr = doc.to<JsonArray>();
    
    int count = min(historyIndex, DATA_HISTORY_SIZE);
    for (int i = 0; i < count; i++) {
        JsonObject obj = arr.createNestedObject();
        int idx = (historyIndex - count + i) % DATA_HISTORY_SIZE;
        obj["t"] = history[idx].temperature;
        obj["h"] = history[idx].humidity;
        obj["p"] = history[idx].pressure;
        obj["pm25"] = history[idx].pm2_5;
        obj["pm10"] = history[idx].pm10;
        obj["aqi"] = history[idx].aqi;
        obj["ts"] = history[idx].timestamp;
    }
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

void handleDashboard() {
    String html = R"rawliteral(
<!DOCTYPE html>
<html><head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Air Quality Monitor</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;background:#0f172a;color:#e2e8f0;min-height:100vh}
.header{background:linear-gradient(135deg,#1e293b,#334155);padding:20px;text-align:center;border-bottom:2px solid #3b82f6}
.header h1{font-size:1.5rem;color:#60a5fa}
.header .subtitle{color:#94a3b8;font-size:0.9rem;margin-top:4px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:16px;padding:20px;max-width:1200px;margin:0 auto}
.card{background:#1e293b;border-radius:12px;padding:20px;border:1px solid #334155;transition:transform 0.2s}
.card:hover{transform:translateY(-2px);border-color:#3b82f6}
.card .label{color:#94a3b8;font-size:0.85rem;text-transform:uppercase;letter-spacing:1px}
.card .value{font-size:2.5rem;font-weight:700;margin:8px 0}
.card .unit{color:#64748b;font-size:1rem}
.aqi-good{color:#22c55e}.aqi-moderate{color:#eab308}.aqi-unhealthy-s{color:#f97316}
.aqi-unhealthy{color:#ef4444}.aqi-very-unhealthy{color:#a855f7}.aqi-hazardous{color:#7f1d1d}
.chart-container{background:#1e293b;border-radius:12px;padding:20px;margin:0 20px 20px;border:1px solid #334155}
.status{text-align:center;padding:8px;color:#94a3b8;font-size:0.8rem}
.refresh-btn{position:fixed;bottom:20px;right:20px;background:#3b82f6;color:white;border:none;border-radius:50%;width:48px;height:48px;font-size:1.2rem;cursor:pointer;box-shadow:0 4px 12px rgba(59,130,246,0.4)}
</style>
</head><body>
<div class="header">
<h1>🌍 Air Quality Monitor</h1>
<div class="subtitle">ESP32 + BME680 + PMS5003</div>
</div>
<div class="grid">
<div class="card"><div class="label">🌡️ Temperature</div><div class="value" id="temp">--</div><div class="unit">°C</div></div>
<div class="card"><div class="label">💧 Humidity</div><div class="value" id="hum">--</div><div class="unit">%</div></div>
<div class="card"><div class="label">🔵 Pressure</div><div class="value" id="pres">--</div><div class="unit">hPa</div></div>
<div class="card"><div class="label">🌫️ PM2.5</div><div class="value" id="pm25">--</div><div class="unit">µg/m³</div></div>
<div class="card"><div class="label">🏔️ PM10</div><div class="value" id="pm10">--</div><div class="unit">µg/m³</div></div>
<div class="card"><div class="label">📊 AQI</div><div class="value" id="aqi">--</div><div class="unit" id="aqi-label">--</div></div>
<div class="card"><div class="label">🧪 VOC</div><div class="value" id="voc">--</div><div class="unit">ppm</div></div>
<div class="card"><div class="label">🔬 Gas Resistance</div><div class="value" id="gas">--</div><div class="unit">kΩ</div></div>
</div>
<div class="chart-container"><div class="label" style="margin-bottom:12px">📈 PM2.5 History</div><canvas id="chart" height="200"></canvas></div>
<div class="status" id="status">Loading...</div>
<button class="refresh-btn" onclick="update()">🔄</button>
<script>
function getAqiClass(a){if(a<=50)return'aqi-good';if(a<=100)return'aqi-moderate';if(a<=150)return'aqi-unhealthy-s';if(a<=200)return'aqi-unhealthy';if(a<=300)return'aqi-very-unhealthy';return'aqi-hazardous'}
async function update(){
try{const r=await fetch('/api/current');const d=await r.json();
document.getElementById('temp').textContent=d.temperature?.toFixed(1)||'--';
document.getElementById('hum').textContent=d.humidity?.toFixed(0)||'--';
document.getElementById('pres').textContent=d.pressure?.toFixed(0)||'--';
document.getElementById('pm25').textContent=d.pm2_5||'--';
document.getElementById('pm10').textContent=d.pm10||'--';
document.getElementById('aqi').textContent=d.aqi?.toFixed(0)||'--';
document.getElementById('aqi').className='value '+getAqiClass(d.aqi);
document.getElementById('aqi-label').textContent=d.aqi_label||'--';
document.getElementById('voc').textContent=d.voc_ppm?.toFixed(2)||'--';
document.getElementById('gas').textContent=d.gas_resistance?.toFixed(0)||'--';
document.getElementById('status').textContent='Updated: '+new Date().toLocaleString()+' | Uptime: '+(d.uptime/3600).toFixed(1)+'h | Heap: '+(d.free_heap/1024).toFixed(0)+'KB';
}catch(e){document.getElementById('status').textContent='Error: '+e}
}
update();setInterval(update,5000);
</script></body></html>
)rawliteral";
    server.send(200, "text/html", html);
}

void setup() {
    Serial.begin(115200);
    Serial.println("\n🌍 Air Quality Monitor v1.0");
    
    sensors.begin();
    setupWiFi();
    
    // API routes
    server.on("/", handleDashboard);
    server.on("/api/current", handleCurrent);
    server.on("/api/history", handleHistory);
    server.begin();
    Serial.println("🌐 Web server started");
}

void loop() {
    server.handleClient();
    
    if (millis() - lastRead >= SENSOR_READ_INTERVAL) {
        currentData = sensors.read();
        
        if (currentData.valid) {
            // Store in history
            history[historyIndex % DATA_HISTORY_SIZE] = currentData;
            historyIndex++;
            
            // Log
            Serial.printf("📊 AQI:%.0f PM2.5:%d T:%.1f°C H:%.0f%%\n",
                currentData.aqi, currentData.pm2_5, 
                currentData.temperature, currentData.humidity);
        }
        
        lastRead = millis();
    }
}
