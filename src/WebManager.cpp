#include "WebManager.h"
#include "ConfigManager.h"
#include "WateringController.h"
#include <ArduinoJson.h>

AsyncWebServer WebManager::_server(80);
SensorData     WebManager::_data = {50, 100, 7.4f, 80, -60, false, true};

void WebManager::begin() {
    _setupRoutes();
    _server.begin();
    Serial.println(F("[Web] HTTP sunucusu başlatıldı (port 80)."));
}

void WebManager::updateSensorData(const SensorData& data) {
    _data = data;
}

// ─── JSON durum yanıtı ─────────────────────────────────────────
String WebManager::_buildStatusJson() {
    Config& cfg = ConfigManager::cfg;
    JsonDocument doc;
    doc["soil"]       = _data.soilPercent;
    doc["water"]      = _data.waterPercent;
    doc["battery_v"]  = serialized(String(_data.batteryVoltage, 2));
    doc["battery"]    = _data.batteryPercent;
    doc["rssi"]       = _data.rssi;
    doc["pump"]       = _data.pumpActive;
    doc["auto"]       = _data.autoWatering;
    doc["min"]        = cfg.minMoisture;
    doc["max"]        = cfg.maxMoisture;
    doc["duration"]   = cfg.wateringDurationSec;
    doc["device"]     = cfg.deviceName;
    doc["uptime"]     = millis() / 1000;
    String out;
    serializeJson(doc, out);
    return out;
}

// ─── Web Arayüzü HTML ──────────────────────────────────────────
String WebManager::_buildIndexHtml() {
    String html = R"rawliteral(
<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>FlowerPot</title>
<style>
  :root{--green:#4caf50;--blue:#2196f3;--orange:#ff9800;--red:#f44336;--bg:#1a1a2e;--card:#16213e;--text:#e0e0e0;}
  *{box-sizing:border-box;margin:0;padding:0;}
  body{background:var(--bg);color:var(--text);font-family:'Segoe UI',sans-serif;padding:16px;}
  h1{text-align:center;margin:12px 0 20px;font-size:1.4em;color:var(--green);}
  .grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:12px;margin-bottom:20px;}
  .card{background:var(--card);border-radius:12px;padding:16px;text-align:center;}
  .card .label{font-size:.75em;opacity:.7;margin-bottom:6px;}
  .card .value{font-size:1.8em;font-weight:700;}
  .bar-wrap{background:#333;border-radius:8px;height:8px;margin-top:8px;overflow:hidden;}
  .bar{height:100%;border-radius:8px;transition:width .5s;}
  .bar.soil{background:var(--orange);}
  .bar.water{background:var(--blue);}
  .bar.bat{background:var(--green);}
  .section{background:var(--card);border-radius:12px;padding:16px;margin-bottom:12px;}
  .section h2{font-size:.9em;margin-bottom:12px;opacity:.8;}
  label{display:block;font-size:.8em;margin-bottom:4px;opacity:.7;}
  input[type=number]{width:100%;padding:8px;border-radius:6px;border:1px solid #444;background:#0f3460;color:#fff;font-size:1em;margin-bottom:10px;}
  .btn{display:block;width:100%;padding:10px;border:none;border-radius:8px;font-size:1em;cursor:pointer;margin-bottom:8px;font-weight:600;}
  .btn.green{background:var(--green);color:#fff;}
  .btn.blue{background:var(--blue);color:#fff;}
  .btn.red{background:var(--red);color:#fff;}
  .status{text-align:center;font-size:.75em;opacity:.5;margin-top:8px;}
  .badge{display:inline-block;padding:2px 8px;border-radius:10px;font-size:.75em;margin-left:6px;}
  .badge.on{background:var(--green);color:#fff;}
  .badge.off{background:#555;color:#fff;}
</style>
</head>
<body>
<h1>🌱 FlowerPot</h1>

<div class="grid">
  <div class="card">
    <div class="label">Toprak Nemi</div>
    <div class="value" id="soil">--%</div>
    <div class="bar-wrap"><div class="bar soil" id="soil-bar" style="width:0%"></div></div>
  </div>
  <div class="card">
    <div class="label">Su Deposu</div>
    <div class="value" id="water">--%</div>
    <div class="bar-wrap"><div class="bar water" id="water-bar" style="width:0%"></div></div>
  </div>
  <div class="card">
    <div class="label">Batarya</div>
    <div class="value" id="battery">--%</div>
    <div class="bar-wrap"><div class="bar bat" id="bat-bar" style="width:0%"></div></div>
  </div>
  <div class="card">
    <div class="label">Voltaj / RSSI</div>
    <div class="value" id="bv">--V</div>
    <div style="font-size:.75em;margin-top:4px;opacity:.6" id="rssi">-- dBm</div>
  </div>
</div>

<div class="section">
  <h2>🔧 Sulama Ayarları</h2>
  <label>Nem Alt Limiti (%)</label>
  <input type="number" id="min" min="0" max="100">
  <label>Nem Üst Limiti (%)</label>
  <input type="number" id="max" min="0" max="100">
  <label>Sulama Süresi (sn)</label>
  <input type="number" id="duration" min="1" max="60">
  <button class="btn green" onclick="saveConfig()">💾 Kaydet</button>
</div>

<div class="section">
  <h2>⚡ Kontrol</h2>
  <button class="btn blue" onclick="waterNow()">💧 Manuel Sulama</button>
  <button class="btn red" onclick="stopWater()">⛔ Sulamayı Durdur</button>
  <button class="btn" style="background:#555;color:#fff" onclick="toggleAuto()">🔄 Oto. Sulama: <span id="auto-badge">--</span></button>
</div>

<div class="status" id="status">Güncelleniyor...</div>

<script>
let autoState = false;
async function fetchStatus() {
  try {
    const r = await fetch('/api/status');
    const d = await r.json();
    document.getElementById('soil').textContent = d.soil + '%';
    document.getElementById('water').textContent = d.water + '%';
    document.getElementById('battery').textContent = d.battery + '%';
    document.getElementById('bv').textContent = d.battery_v + 'V';
    document.getElementById('rssi').textContent = d.rssi + ' dBm';
    document.getElementById('soil-bar').style.width = d.soil + '%';
    document.getElementById('water-bar').style.width = d.water + '%';
    document.getElementById('bat-bar').style.width = d.battery + '%';
    document.getElementById('min').value = d.min;
    document.getElementById('max').value = d.max;
    document.getElementById('duration').value = d.duration;
    autoState = d.auto;
    const badge = document.getElementById('auto-badge');
    badge.textContent = d.auto ? 'AÇIK' : 'KAPALI';
    badge.style.background = d.auto ? '#4caf50' : '#555';
    document.getElementById('status').textContent =
      'Son güncelleme: ' + new Date().toLocaleTimeString('tr-TR') +
      (d.pump ? ' | 💧 Sulama aktif' : '');
  } catch(e) {
    document.getElementById('status').textContent = 'Bağlantı hatası!';
  }
}
async function saveConfig() {
  const body = {
    min: parseInt(document.getElementById('min').value),
    max: parseInt(document.getElementById('max').value),
    duration: parseInt(document.getElementById('duration').value)
  };
  const r = await fetch('/api/config', {
    method:'POST', headers:{'Content-Type':'application/json'},
    body: JSON.stringify(body)
  });
  const d = await r.json();
  alert(d.ok ? '✅ Kaydedildi' : '❌ Hata');
}
async function waterNow() {
  await fetch('/api/water', {method:'POST', body: JSON.stringify({on:true}),
    headers:{'Content-Type':'application/json'}});
}
async function stopWater() {
  await fetch('/api/water', {method:'POST', body: JSON.stringify({on:false}),
    headers:{'Content-Type':'application/json'}});
}
async function toggleAuto() {
  await fetch('/api/auto', {method:'POST',
    body: JSON.stringify({enabled: !autoState}),
    headers:{'Content-Type':'application/json'}});
}
fetchStatus();
setInterval(fetchStatus, 2000);
</script>
</body>
</html>
)rawliteral";
    return html;
}

// ─── Routes ────────────────────────────────────────────────────
void WebManager::_setupRoutes() {
    // Ana sayfa
    _server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
        req->send(200, "text/html", WebManager::_buildIndexHtml());
    });

    // GET /api/status
    _server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest* req) {
        req->send(200, "application/json", WebManager::_buildStatusJson());
    });

    // POST /api/config
    _server.on("/api/config", HTTP_POST,
        [](AsyncWebServerRequest* req) {},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument doc;
            if (deserializeJson(doc, data, len)) {
                req->send(400, "application/json", "{\"ok\":false}");
                return;
            }
            Config& cfg = ConfigManager::cfg;
            if (doc["min"].is<int>()) cfg.minMoisture         = doc["min"];
            if (doc["max"].is<int>()) cfg.maxMoisture         = doc["max"];
            if (doc["duration"].is<int>()) cfg.wateringDurationSec = doc["duration"];
            ConfigManager::save();
            req->send(200, "application/json", "{\"ok\":true}");
        });

    // POST /api/water
    _server.on("/api/water", HTTP_POST,
        [](AsyncWebServerRequest* req) {},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument doc;
            deserializeJson(doc, data, len);
            bool on = doc["on"] | false;
            if (on) WateringController::startWatering(0);
            else    WateringController::stopWatering();
            req->send(200, "application/json", "{\"ok\":true}");
        });

    // POST /api/auto
    _server.on("/api/auto", HTTP_POST,
        [](AsyncWebServerRequest* req) {},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument doc;
            deserializeJson(doc, data, len);
            ConfigManager::cfg.autoWateringEnabled = doc["enabled"] | true;
            ConfigManager::save();
            req->send(200, "application/json", "{\"ok\":true}");
        });

    // 404
    _server.onNotFound([](AsyncWebServerRequest* req) {
        req->send(404, "text/plain", "Bulunamadi");
    });
}
