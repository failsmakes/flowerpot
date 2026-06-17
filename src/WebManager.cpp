// ESPAsyncWebServer ÖNCE include edilmeli — WiFiManager'dan gelen
// ESP8266WebServer.h ile HTTP_GET/POST enum çakışmasını önler.
#include <ESPAsyncWebServer.h>
#include "WebManager.h"
#include "ConfigManager.h"
#include "WiFiSetup.h"
#include "WateringController.h"
#include "AnalogManager.h"
#include <ArduinoJson.h>

// main.cpp'deki global sensör değişkenleri
extern uint8_t g_soilPct;
extern uint8_t g_waterPct;
extern float   g_batV;
extern uint8_t g_batPct;

// Pointer — static tanımı
AsyncWebServer* WebManager::_server = nullptr;
SensorData      WebManager::_data   = {50, 100, 7.4f, 80, -60, false, true};

void WebManager::begin() {
    if (!_server) _server = new AsyncWebServer(80);
    _setupRoutes();
    _server->begin();
    Serial.println(F("[Web] HTTP sunucusu port 80'de başlatıldı."));
}

void WebManager::updateSensorData(const SensorData& data) {
    _data = data;
}

// ─── /api/status ──────────────────────────────────────────────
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
    doc["mode"]       = cfg.operatingMode;
    String out; serializeJson(doc, out); return out;
}

// ─── Ana sayfa HTML ───────────────────────────────────────────
String WebManager::_buildIndexHtml() {
    Config& cfg = ConfigManager::cfg;

    // Değerleri doğrudan HTML içine gömüyoruz (form pre-fill için)
    String tgToken  = String(cfg.telegramBotToken);
    String tgChat   = String(cfg.telegramChatId);
    String waPhone  = String(cfg.whatsappPhone);
    String waKey    = String(cfg.whatsappApiKey);
    String devName  = String(cfg.deviceName);

    String html = R"rawliteral(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>FlowerPot</title>
<style>
:root{--g:#4caf50;--b:#2196f3;--o:#ff9800;--r:#f44336;--p:#9c27b0;
      --bg:#0d1117;--card:#161b22;--border:#30363d;--txt:#c9d1d9;--sub:#8b949e;}
*{box-sizing:border-box;margin:0;padding:0;}
body{background:var(--bg);color:var(--txt);font-family:'Segoe UI',sans-serif;padding:12px;max-width:600px;margin:0 auto;}
h1{text-align:center;color:var(--g);margin:12px 0 16px;font-size:1.3em;}

/* Tabs */
.tabs{display:flex;gap:4px;margin-bottom:16px;background:var(--card);
      border-radius:10px;padding:4px;border:1px solid var(--border);}
.tab{flex:1;padding:8px 4px;border:none;background:none;color:var(--sub);
     border-radius:7px;cursor:pointer;font-size:.78em;font-weight:600;transition:.2s;}
.tab.active{background:var(--g);color:#fff;}
.panel{display:none;} .panel.active{display:block;}

/* Cards */
.grid{display:grid;grid-template-columns:repeat(2,1fr);gap:10px;margin-bottom:14px;}
.card{background:var(--card);border:1px solid var(--border);border-radius:10px;
      padding:14px;text-align:center;}
.card .lbl{font-size:.7em;color:var(--sub);margin-bottom:5px;}
.card .val{font-size:1.7em;font-weight:700;}
.bar-w{background:#21262d;border-radius:6px;height:6px;margin-top:8px;overflow:hidden;}
.bar{height:100%;border-radius:6px;transition:width .5s;}
.bar.soil{background:var(--o);} .bar.water{background:var(--b);}
.bar.bat{background:var(--g);}

/* Section */
.sec{background:var(--card);border:1px solid var(--border);border-radius:10px;
     padding:14px;margin-bottom:12px;}
.sec h2{font-size:.85em;color:var(--sub);margin-bottom:12px;
        text-transform:uppercase;letter-spacing:.05em;}
label{display:block;font-size:.78em;color:var(--sub);margin-bottom:4px;}
input[type=text],input[type=number],input[type=password],select{
  width:100%;padding:9px 10px;border-radius:7px;border:1px solid var(--border);
  background:#0d1117;color:var(--txt);font-size:.9em;margin-bottom:10px;}
.row2{display:grid;grid-template-columns:1fr 1fr;gap:10px;}
.toggle-row{display:flex;align-items:center;justify-content:space-between;
            padding:8px 0;border-bottom:1px solid var(--border);}
.toggle-row:last-child{border-bottom:none;}
.toggle-row span{font-size:.85em;}
/* Toggle switch */
.sw{position:relative;width:40px;height:22px;}
.sw input{opacity:0;width:0;height:0;}
.sl{position:absolute;inset:0;background:#444;border-radius:11px;cursor:pointer;transition:.2s;}
.sl:before{content:'';position:absolute;width:16px;height:16px;left:3px;top:3px;
           background:#fff;border-radius:50%;transition:.2s;}
input:checked+.sl{background:var(--g);}
input:checked+.sl:before{transform:translateX(18px);}

/* Buttons */
.btn{display:block;width:100%;padding:11px;border:none;border-radius:8px;
     font-size:.92em;cursor:pointer;margin-bottom:8px;font-weight:600;transition:.15s;}
.btn:active{opacity:.8;}
.btn.green{background:var(--g);color:#fff;}
.btn.blue{background:var(--b);color:#fff;}
.btn.red{background:var(--r);color:#fff;}
.btn.grey{background:#21262d;color:var(--txt);border:1px solid var(--border);}
.btn.purple{background:var(--p);color:#fff;}
.btn-row{display:grid;grid-template-columns:1fr 1fr;gap:8px;}

/* Badge */
.badge{display:inline-block;padding:2px 8px;border-radius:8px;font-size:.72em;font-weight:600;}
.badge.on{background:var(--g);color:#fff;} .badge.off{background:#444;color:#fff;}

/* Calibrate */
.cal-box{background:#0d1117;border:1px solid var(--border);border-radius:8px;
         padding:12px;margin-bottom:10px;}
.cal-box .raw{font-size:.8em;color:var(--sub);margin-bottom:8px;}

/* Status bar */
.statusbar{text-align:center;font-size:.72em;color:var(--sub);margin-top:10px;}
.pulse{display:inline-block;width:7px;height:7px;border-radius:50%;
       background:var(--g);margin-right:5px;animation:pulse 2s infinite;}
@keyframes pulse{0%,100%{opacity:1}50%{opacity:.3}}
.pump-on{color:var(--b);font-weight:700;}

/* Mode selector */
.mode-card{border:2px solid var(--border);border-radius:8px;padding:10px 12px;
           margin-bottom:8px;cursor:pointer;transition:.2s;}
.mode-card.sel{border-color:var(--g);background:#1a2e1a;}
.mode-card h3{font-size:.85em;margin-bottom:3px;}
.mode-card p{font-size:.72em;color:var(--sub);}
</style>
</head>
<body>
<h1>🌱 FlowerPot</h1>

<!-- Tab bar -->
<div class="tabs">
  <button class="tab active" onclick="showTab('dash')">📊 Durum</button>
  <button class="tab" onclick="showTab('water')">💧 Sulama</button>
  <button class="tab" onclick="showTab('cal')">🔧 Kalibrasyon</button>
  <button class="tab" onclick="showTab('notify')">🔔 Bildirimler</button>
  <button class="tab" onclick="showTab('sleep')">💤 Güç</button>
</div>

<!-- ════════════════ PANEL: DURUM ════════════════ -->
<div id="panel-dash" class="panel active">
  <div class="grid">
    <div class="card">
      <div class="lbl">🌱 Toprak Nemi</div>
      <div class="val" id="soil">--%</div>
      <div class="bar-w"><div class="bar soil" id="soil-bar" style="width:0%"></div></div>
    </div>
    <div class="card">
      <div class="lbl">💧 Su Deposu</div>
      <div class="val" id="water">--%</div>
      <div class="bar-w"><div class="bar water" id="water-bar" style="width:0%"></div></div>
    </div>
    <div class="card">
      <div class="lbl">🔋 Batarya</div>
      <div class="val" id="battery">--%</div>
      <div class="bar-w"><div class="bar bat" id="bat-bar" style="width:0%"></div></div>
    </div>
    <div class="card">
      <div class="lbl">📡 WiFi / Voltaj</div>
      <div class="val" id="bv" style="font-size:1.2em">--V</div>
      <div style="font-size:.75em;margin-top:4px;color:var(--sub)" id="rssi">-- dBm</div>
    </div>
  </div>
  <div class="sec">
    <div class="toggle-row">
      <span>Pompa Durumu</span>
      <span id="pump-badge" class="badge off">KAPALI</span>
    </div>
    <div class="toggle-row">
      <span>Otomatik Sulama</span>
      <span id="auto-badge" class="badge off">--</span>
    </div>
    <div class="toggle-row">
      <span>Çalışma Modu</span>
      <span id="mode-badge" class="badge off">--</span>
    </div>
  </div>
  <div class="statusbar">
    <span class="pulse"></span>
    <span id="status">Bağlanıyor...</span>
  </div>
</div>

<!-- ════════════════ PANEL: SULAMA ════════════════ -->
<div id="panel-water" class="panel">
  <div class="sec">
    <h2>Nem Eşikleri</h2>
    <div class="row2">
      <div><label>Alt Limit (%)</label><input type="number" id="min" min="0" max="100"></div>
      <div><label>Üst Limit (%)</label><input type="number" id="max" min="0" max="100"></div>
    </div>
    <label>Sulama Süresi (sn)</label>
    <input type="number" id="duration" min="1" max="60">
    <label>Maks Sulama Süresi (sn)</label>
    <input type="number" id="maxdur" min="5" max="120">
    <button class="btn green" onclick="saveWaterConfig()">💾 Kaydet</button>
  </div>
  <div class="sec">
    <h2>Manuel Kontrol</h2>
    <div class="btn-row">
      <button class="btn blue" onclick="waterNow()">💧 Sulamayı Başlat</button>
      <button class="btn red"  onclick="stopWater()">⛔ Durdur</button>
    </div>
    <div class="toggle-row" style="margin-top:8px">
      <span>Otomatik Sulama</span>
      <label class="sw"><input type="checkbox" id="auto-sw" onchange="toggleAuto()"><span class="sl"></span></label>
    </div>
  </div>
  <div class="sec">
    <h2>Güvenlik Eşikleri</h2>
    <div class="row2">
      <div><label>Min Batarya (%)</label><input type="number" id="minbat" min="5" max="50"></div>
      <div><label>Min Su Seviyesi (%)</label><input type="number" id="minwater" min="5" max="50"></div>
    </div>
    <button class="btn grey" onclick="saveSafetyConfig()">💾 Güvenlik Kaydet</button>
  </div>
</div>

<!-- ════════════════ PANEL: KALİBRASYON ════════════════ -->
<div id="panel-cal" class="panel">
  <div class="sec">
    <h2>Toprak Nem Sensörü</h2>
    <div class="cal-box">
      <div class="raw">Ham ADC değeri: <b id="soil-raw">--</b></div>
      <label>Sensör Tipi</label>
      <select id="soil-type">
        <option value="0">Capacitive (Kapasitif)</option>
        <option value="1">Resistive (Dirençli)</option>
      </select>
      <label>Kuru Değer (ADC - havada ölç)</label>
      <input type="number" id="soil-dry" min="0" max="4095">
      <label>Islak Değer (ADC - suda ölç)</label>
      <input type="number" id="soil-wet" min="0" max="4095">
      <div class="btn-row">
        <button class="btn grey" onclick="captureDry()">📷 Kuru Değer Al</button>
        <button class="btn grey" onclick="captureWet()">📷 Islak Değer Al</button>
      </div>
      <button class="btn green" onclick="saveSoilCal()" style="margin-top:8px">💾 Kaydet</button>
    </div>
  </div>
  <div class="sec">
    <h2>Batarya</h2>
    <div class="cal-box">
      <div class="raw">Ölçülen voltaj: <b id="bat-measured">-- V</b></div>
      <label>Gerçek Voltaj (multimetre ile ölç)</label>
      <input type="number" id="bat-real" step="0.01" min="0" max="25" placeholder="örn: 8.20">
      <label>Batarya Tipi</label>
      <select id="bat-type">
        <option value="0">2S LiPo (6.4V – 8.4V)</option>
        <option value="1">3S LiPo (9.6V – 12.6V)</option>
        <option value="2">2S Li-Ion (6.0V – 8.4V)</option>
        <option value="3">3S Li-Ion (9.0V – 12.6V)</option>
      </select>
      <label>Kalibrasyon Faktörü (otomatik hesaplanır)</label>
      <input type="number" id="bat-factor" step="0.0001" min="0.5" max="2.0">
      <div class="btn-row">
        <button class="btn grey" onclick="calcBatFactor()">🔢 Hesapla</button>
        <button class="btn green" onclick="saveBatCal()">💾 Kaydet</button>
      </div>
    </div>
  </div>
  <div class="sec">
    <h2>Servo Ayarları</h2>
    <div class="toggle-row">
      <span>Servo Aktif</span>
      <label class="sw"><input type="checkbox" id="servo-en" onchange="saveServoEnabled()"><span class="sl"></span></label>
    </div>
    <div class="row2" style="margin-top:10px">
      <div><label>Açık Açı (°)</label><input type="number" id="servo-open" min="0" max="180"></div>
      <div><label>Kapalı Açı (°)</label><input type="number" id="servo-close" min="0" max="180"></div>
    </div>
    <label>Preset</label>
    <select id="servo-preset" onchange="applyServoPreset()">
      <option value="">— Seç —</option>
      <option value="500,2400">SG90 / MG90S</option>
      <option value="1000,2000">MG996R</option>
      <option value="500,2500">DS3218</option>
    </select>
    <div class="row2">
      <div><label>Min Pulse (μs)</label><input type="number" id="servo-min" min="400" max="1500"></div>
      <div><label>Max Pulse (μs)</label><input type="number" id="servo-max" min="1500" max="2600"></div>
    </div>
    <button class="btn green" onclick="saveServoCal()">💾 Servo Kaydet</button>
  </div>
</div>

<!-- ════════════════ PANEL: BİLDİRİMLER ════════════════ -->
<div id="panel-notify" class="panel">
  <!-- Telegram -->
  <div class="sec">
    <h2>📱 Telegram</h2>
    <div class="toggle-row">
      <span>Telegram Aktif</span>
      <label class="sw"><input type="checkbox" id="tg-en"><span class="sl"></span></label>
    </div>
    <div style="margin-top:10px">
      <label>Bot Token</label>
      <input type="text" id="tg-token" placeholder="1234567890:ABCdef...">
      <label>Chat ID</label>
      <input type="text" id="tg-chat" placeholder="-1001234567890">
    </div>
    <div class="toggle-row"><span>Pompa açılınca/kapanınca</span>
      <label class="sw"><input type="checkbox" id="tg-pump"><span class="sl"></span></label></div>
    <div class="toggle-row"><span>Kritik alarm</span>
      <label class="sw"><input type="checkbox" id="tg-alarm"><span class="sl"></span></label></div>
    <div class="toggle-row"><span>12 saatlik rapor</span>
      <label class="sw"><input type="checkbox" id="tg-report"><span class="sl"></span></label></div>
    <button class="btn purple" onclick="saveNotifyConfig()" style="margin-top:10px">💾 Telegram Kaydet</button>
    <button class="btn grey" onclick="testTelegram()">🧪 Test Mesajı Gönder</button>
  </div>
  <!-- WhatsApp -->
  <div class="sec">
    <h2>💬 WhatsApp (CallMeBot)</h2>
    <div class="toggle-row">
      <span>WhatsApp Aktif</span>
      <label class="sw"><input type="checkbox" id="wa-en"><span class="sl"></span></label>
    </div>
    <div style="margin-top:10px">
      <label>Telefon Numarası (+ülkekodu)</label>
      <input type="text" id="wa-phone" placeholder="+905xxxxxxxxx">
      <label>CallMeBot API Key</label>
      <input type="text" id="wa-key" placeholder="1234567">
    </div>
    <div class="toggle-row"><span>Pompa açılınca/kapanınca</span>
      <label class="sw"><input type="checkbox" id="wa-pump"><span class="sl"></span></label></div>
    <div class="toggle-row"><span>Kritik alarm</span>
      <label class="sw"><input type="checkbox" id="wa-alarm"><span class="sl"></span></label></div>
    <div class="toggle-row"><span>12 saatlik rapor</span>
      <label class="sw"><input type="checkbox" id="wa-report"><span class="sl"></span></label></div>
    <button class="btn green" onclick="saveWaConfig()" style="margin-top:10px">💾 WhatsApp Kaydet</button>
    <button class="btn grey" onclick="testWhatsApp()">🧪 Test Mesajı Gönder</button>
  </div>
  <!-- Alarm eşikleri -->
  <div class="sec">
    <h2>🚨 Alarm Eşikleri</h2>
    <div class="row2">
      <div><label>Kritik Su Seviyesi (%)</label><input type="number" id="alarm-water" min="5" max="50"></div>
      <div><label>Kritik Batarya (%)</label><input type="number" id="alarm-bat" min="5" max="50"></div>
    </div>
    <button class="btn grey" onclick="saveAlarmConfig()">💾 Kaydet</button>
  </div>
</div>

<!-- ════════════════ PANEL: GÜÇ YÖNETİMİ ════════════════ -->
<div id="panel-sleep" class="panel">
  <div class="sec">
    <h2>Çalışma Modu</h2>
    <div class="mode-card" id="mode0" onclick="selectMode(0)">
      <h3>⚡ Sürekli Açık</h3>
      <p>WiFi ve web sunucusu sürekli aktif. Adaptör veya büyük batarya için.</p>
    </div>
    <div class="mode-card" id="mode1" onclick="selectMode(1)">
      <h3>🔄 Hibrit Mod</h3>
      <p>Ölç → MQTT/WhatsApp gönder → Web portali aç (ayarlanabilir süre) → Uyu. Dengeli pil tasarrufu.</p>
    </div>
    <div class="mode-card" id="mode2" onclick="selectMode(2)">
      <h3>💤 Tam Deep Sleep</h3>
      <p>Sadece ölç → gönder → uyu. Maksimum batarya tasarrufu. Web arayüzü uyku sırasında erişilemez.</p>
    </div>
  </div>
  <div class="sec" id="sleep-settings">
    <h2>Uyku Ayarları</h2>
    <label>Uyku Süresi (dakika)</label>
    <input type="number" id="sleep-min" min="1" max="1440" value="5">
    <label>Hibrit: Portal Açık Kalma Süresi (sn)</label>
    <input type="number" id="portal-sec" min="10" max="300" value="30">
    <label>Ölçüm Aralığı (sn - sürekli modda)</label>
    <input type="number" id="measure-sec" min="10" max="3600" value="30">
    <button class="btn green" onclick="saveSleepConfig()">💾 Kaydet & Yeniden Başlat</button>
  </div>
  <div class="sec">
    <h2>Cihaz</h2>
    <label>Cihaz Adı (MQTT prefix)</label>
    <input type="text" id="dev-name" maxlength="31">
    <button class="btn grey" onclick="saveDevName()">💾 Kaydet</button>
    <button class="btn red"  onclick="if(confirm('Fabrika ayarlarına dön?')) factoryReset()" style="margin-top:4px">🔄 Fabrika Sıfırlama</button>
    <button class="btn grey" onclick="if(confirm('WiFi bilgileri silinecek, kurulum portalı açılacak. Devam?')) wifiReset()" style="margin-top:4px">📡 WiFi Yeniden Kur</button>
  </div>
</div>

<script>
// ─── Tab yönetimi ────────────────────────────────────────────
function showTab(id) {
  document.querySelectorAll('.panel').forEach(p=>p.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(t=>t.classList.remove('active'));
  document.getElementById('panel-'+id).classList.add('active');
  event.target.classList.add('active');
  if(id==='cal') fetchCalData();
  if(id==='notify') fillNotifyForm();
  if(id==='sleep') fillSleepForm();
}

// ─── Durum güncelleme ─────────────────────────────────────────
let lastData = {};
async function fetchStatus() {
  try {
    const r = await fetch('/api/status');
    const d = await r.json();
    lastData = d;
    document.getElementById('soil').textContent     = d.soil+'%';
    document.getElementById('water').textContent    = d.water+'%';
    document.getElementById('battery').textContent  = d.battery+'%';
    document.getElementById('bv').textContent       = d.battery_v+'V';
    document.getElementById('rssi').textContent     = d.rssi+' dBm';
    document.getElementById('soil-bar').style.width  = d.soil+'%';
    document.getElementById('water-bar').style.width = d.water+'%';
    document.getElementById('bat-bar').style.width   = d.battery+'%';
    setBadge('pump-badge', d.pump, 'AÇIK','KAPALI');
    setBadge('auto-badge', d.auto, 'AÇIK','KAPALI');
    const modes=['Sürekli','Hibrit','Deep Sleep'];
    document.getElementById('mode-badge').textContent = modes[d.mode]||'--';
    document.getElementById('mode-badge').className = 'badge on';
    // Sulama paneli doldur
    document.getElementById('min').value      = d.min;
    document.getElementById('max').value      = d.max;
    document.getElementById('duration').value = d.duration;
    document.getElementById('auto-sw').checked = d.auto;
    const pump = d.pump;
    document.getElementById('status').innerHTML =
      (pump?'<span class="pump-on">💧 Sulama aktif</span> | ':'') +
      'Son: ' + new Date().toLocaleTimeString('tr-TR') +
      ' | Uptime: ' + fmtUptime(d.uptime);
  } catch(e) {
    document.getElementById('status').textContent = '❌ Bağlantı hatası';
  }
}
function setBadge(id, on, onTxt, offTxt){
  const el = document.getElementById(id);
  el.textContent = on ? onTxt : offTxt;
  el.className = 'badge '+(on?'on':'off');
}
function fmtUptime(s){
  const h=Math.floor(s/3600), m=Math.floor((s%3600)/60), ss=s%60;
  return `${h}s${m}d${ss}sn`;
}

// ─── Sulama ───────────────────────────────────────────────────
async function saveWaterConfig(){
  await postJson('/api/config',{
    min:+document.getElementById('min').value,
    max:+document.getElementById('max').value,
    duration:+document.getElementById('duration').value,
    maxduration:+document.getElementById('maxdur').value
  });
  alert('✅ Sulama ayarları kaydedildi');
}
async function saveSafetyConfig(){
  await postJson('/api/config',{
    minbat:+document.getElementById('minbat').value,
    minwater:+document.getElementById('minwater').value
  });
  alert('✅ Güvenlik ayarları kaydedildi');
}
async function waterNow(){
  await postJson('/api/water',{on:true});
}
async function stopWater(){
  await postJson('/api/water',{on:false});
}
async function toggleAuto(){
  await postJson('/api/auto',{enabled:document.getElementById('auto-sw').checked});
}

// ─── Kalibrasyon ──────────────────────────────────────────────
async function fetchCalData(){
  const r = await fetch('/api/cal');
  const d = await r.json();
  document.getElementById('soil-raw').textContent  = d.soil_raw;
  document.getElementById('soil-dry').value        = d.soil_dry;
  document.getElementById('soil-wet').value        = d.soil_wet;
  document.getElementById('soil-type').value       = d.soil_type;
  document.getElementById('bat-measured').textContent = d.bat_v + ' V';
  document.getElementById('bat-factor').value      = d.bat_factor;
  document.getElementById('bat-type').value        = d.bat_type;
  document.getElementById('servo-en').checked      = d.servo_en;
  document.getElementById('servo-open').value      = d.servo_open;
  document.getElementById('servo-close').value     = d.servo_close;
  document.getElementById('servo-min').value       = d.servo_min_us;
  document.getElementById('servo-max').value       = d.servo_max_us;
}
async function captureDry(){
  const r = await fetch('/api/cal/raw');
  const d = await r.json();
  document.getElementById('soil-dry').value = d.soil_raw;
  document.getElementById('soil-raw').textContent = d.soil_raw;
  alert('Kuru değer alındı: '+d.soil_raw);
}
async function captureWet(){
  const r = await fetch('/api/cal/raw');
  const d = await r.json();
  document.getElementById('soil-wet').value = d.soil_raw;
  alert('Islak değer alındı: '+d.soil_raw);
}
async function saveSoilCal(){
  await postJson('/api/cal/soil',{
    type:+document.getElementById('soil-type').value,
    dry:+document.getElementById('soil-dry').value,
    wet:+document.getElementById('soil-wet').value
  });
  alert('✅ Toprak sensörü kalibrasyonu kaydedildi');
}
function calcBatFactor(){
  const measured = parseFloat(document.getElementById('bat-measured').textContent);
  const real     = parseFloat(document.getElementById('bat-real').value);
  if(!real||!measured||measured===0){alert('Değer giriniz');return;}
  const factor = real/measured;
  document.getElementById('bat-factor').value = factor.toFixed(4);
}
async function saveBatCal(){
  await postJson('/api/cal/battery',{
    type:+document.getElementById('bat-type').value,
    factor:+document.getElementById('bat-factor').value
  });
  alert('✅ Batarya kalibrasyonu kaydedildi');
}
function applyServoPreset(){
  const v = document.getElementById('servo-preset').value;
  if(!v) return;
  const [mn,mx]=v.split(',');
  document.getElementById('servo-min').value=mn;
  document.getElementById('servo-max').value=mx;
}
async function saveServoEnabled(){
  await postJson('/api/cal/servo',{
    enabled:document.getElementById('servo-en').checked
  });
}
async function saveServoCal(){
  await postJson('/api/cal/servo',{
    enabled:document.getElementById('servo-en').checked,
    open:+document.getElementById('servo-open').value,
    close:+document.getElementById('servo-close').value,
    min_us:+document.getElementById('servo-min').value,
    max_us:+document.getElementById('servo-max').value
  });
  alert('✅ Servo ayarları kaydedildi');
}

// ─── Bildirimler ──────────────────────────────────────────────
async function fillNotifyForm(){
  const r = await fetch('/api/notify');
  const d = await r.json();
  document.getElementById('tg-en').checked     = d.tg_en;
  document.getElementById('tg-token').value    = d.tg_token;
  document.getElementById('tg-chat').value     = d.tg_chat;
  document.getElementById('tg-pump').checked   = d.tg_pump;
  document.getElementById('tg-alarm').checked  = d.tg_alarm;
  document.getElementById('tg-report').checked = d.tg_report;
  document.getElementById('wa-en').checked     = d.wa_en;
  document.getElementById('wa-phone').value    = d.wa_phone;
  document.getElementById('wa-key').value      = d.wa_key;
  document.getElementById('wa-pump').checked   = d.wa_pump;
  document.getElementById('wa-alarm').checked  = d.wa_alarm;
  document.getElementById('wa-report').checked = d.wa_report;
  document.getElementById('alarm-water').value = d.alarm_water;
  document.getElementById('alarm-bat').value   = d.alarm_bat;
}
async function saveNotifyConfig(){
  await postJson('/api/notify/telegram',{
    enabled:document.getElementById('tg-en').checked,
    token:document.getElementById('tg-token').value,
    chat:document.getElementById('tg-chat').value,
    on_pump:document.getElementById('tg-pump').checked,
    on_alarm:document.getElementById('tg-alarm').checked,
    on_report:document.getElementById('tg-report').checked
  });
  alert('✅ Telegram ayarları kaydedildi');
}
async function saveWaConfig(){
  await postJson('/api/notify/whatsapp',{
    enabled:document.getElementById('wa-en').checked,
    phone:document.getElementById('wa-phone').value,
    apikey:document.getElementById('wa-key').value,
    on_pump:document.getElementById('wa-pump').checked,
    on_alarm:document.getElementById('wa-alarm').checked,
    on_report:document.getElementById('wa-report').checked
  });
  alert('✅ WhatsApp ayarları kaydedildi');
}
async function saveAlarmConfig(){
  await postJson('/api/notify/alarm',{
    water:+document.getElementById('alarm-water').value,
    bat:+document.getElementById('alarm-bat').value
  });
  alert('✅ Alarm eşikleri kaydedildi');
}
async function testTelegram(){
  const r = await fetch('/api/notify/test?ch=tg');
  const d = await r.json();
  alert(d.ok ? '✅ Telegram test mesajı gönderildi' : '❌ Gönderilemedi');
}
async function testWhatsApp(){
  const r = await fetch('/api/notify/test?ch=wa');
  const d = await r.json();
  alert(d.ok ? '✅ WhatsApp test mesajı gönderildi' : '❌ Gönderilemedi');
}

// ─── Güç yönetimi ─────────────────────────────────────────────
let selectedMode = 0;
function fillSleepForm(){
  fetch('/api/sleep').then(r=>r.json()).then(d=>{
    selectMode(d.mode, false);
    document.getElementById('sleep-min').value   = d.sleep_min;
    document.getElementById('portal-sec').value  = d.portal_sec;
    document.getElementById('measure-sec').value = d.measure_sec;
    document.getElementById('dev-name').value    = d.device;
  });
}
function selectMode(m, updateServer){
  selectedMode = m;
  [0,1,2].forEach(i=>{
    document.getElementById('mode'+i).classList.toggle('sel', i===m);
  });
}
async function saveSleepConfig(){
  await postJson('/api/sleep',{
    mode:selectedMode,
    sleep_min:+document.getElementById('sleep-min').value,
    portal_sec:+document.getElementById('portal-sec').value,
    measure_sec:+document.getElementById('measure-sec').value
  });
  if(confirm('Ayarlar kaydedildi. Cihazı yeniden başlatmak ister misiniz?')){
    await fetch('/api/restart',{method:'POST'});
  }
}
async function saveDevName(){
  await postJson('/api/device',{name:document.getElementById('dev-name').value});
  alert('✅ Cihaz adı kaydedildi (MQTT yeniden bağlanacak)');
}
async function factoryReset(){
  await fetch('/api/reset',{method:'POST'});
  alert('Fabrika ayarlarına dönüldü. Cihaz yeniden başlıyor...');
}
async function wifiReset(){
  await fetch('/api/wifi/reset',{method:'POST'});
  alert('WiFi bilgileri silindi. FlowerPot-XXXX ağına bağlanın.');
}

// ─── Yardımcı ────────────────────────────────────────────────
async function postJson(url, body){
  return await fetch(url,{method:'POST',
    headers:{'Content-Type':'application/json'},
    body:JSON.stringify(body)});
}

// ─── Başlangıç ───────────────────────────────────────────────
fetchStatus();
setInterval(fetchStatus, 2000);
</script>
</body>
</html>)rawliteral";
    return html;
}

// ─── Route kurulumu ───────────────────────────────────────────
void WebManager::_setupRoutes() {

    // Ana sayfa
    _server->on("/", HTTP_GET, [](AsyncWebServerRequest* req){
        req->send(200,"text/html", WebManager::_buildIndexHtml());
    });

    // GET /api/status
    _server->on("/api/status", HTTP_GET, [](AsyncWebServerRequest* req){
        req->send(200,"application/json", WebManager::_buildStatusJson());
    });

    // GET /api/cal — kalibrasyon mevcut değerleri
    _server->on("/api/cal", HTTP_GET, [](AsyncWebServerRequest* req){
        Config& cfg = ConfigManager::cfg;
        JsonDocument doc;
        doc["soil_raw"]    = AnalogManager::readSoilRaw();
        doc["soil_dry"]    = cfg.soilDryValue;
        doc["soil_wet"]    = cfg.soilWetValue;
        doc["soil_type"]   = cfg.soilSensorType;
        doc["bat_v"]       = serialized(String(AnalogManager::getBatteryVoltage(),2));
        doc["bat_factor"]  = cfg.batteryCalibrationFactor;
        doc["bat_type"]    = cfg.batteryType;
        doc["servo_en"]    = cfg.servoEnabled;
        doc["servo_open"]  = cfg.servoOpenAngle;
        doc["servo_close"] = cfg.servoCloseAngle;
        doc["servo_min_us"]= cfg.servoMinUs;
        doc["servo_max_us"]= cfg.servoMaxUs;
        String out; serializeJson(doc, out);
        req->send(200,"application/json", out);
    });

    // GET /api/cal/raw — anlık ham ADC
    _server->on("/api/cal/raw", HTTP_GET, [](AsyncWebServerRequest* req){
        JsonDocument doc;
        doc["soil_raw"] = AnalogManager::readSoilRaw();
        doc["bat_raw"]  = AnalogManager::readBatteryRaw();
        String out; serializeJson(doc, out);
        req->send(200,"application/json", out);
    });

    // GET /api/notify
    _server->on("/api/notify", HTTP_GET, [](AsyncWebServerRequest* req){
        Config& cfg = ConfigManager::cfg;
        JsonDocument doc;
        doc["tg_en"]     = cfg.telegramEnabled;
        doc["tg_token"]  = cfg.telegramBotToken;
        doc["tg_chat"]   = cfg.telegramChatId;
        doc["tg_pump"]   = cfg.telegramOnPump;
        doc["tg_alarm"]  = cfg.telegramOnAlarm;
        doc["tg_report"] = cfg.telegramOnReport;
        doc["wa_en"]     = cfg.whatsappEnabled;
        doc["wa_phone"]  = cfg.whatsappPhone;
        doc["wa_key"]    = cfg.whatsappApiKey;
        doc["wa_pump"]   = cfg.whatsappOnPump;
        doc["wa_alarm"]  = cfg.whatsappOnAlarm;
        doc["wa_report"] = cfg.whatsappOnReport;
        doc["alarm_water"]= cfg.alarmWaterPct;
        doc["alarm_bat"]  = cfg.alarmBatPct;
        String out; serializeJson(doc, out);
        req->send(200,"application/json", out);
    });

    // GET /api/sleep
    _server->on("/api/sleep", HTTP_GET, [](AsyncWebServerRequest* req){
        Config& cfg = ConfigManager::cfg;
        JsonDocument doc;
        doc["mode"]        = cfg.operatingMode;
        doc["sleep_min"]   = cfg.deepSleepIntervalMin;
        doc["portal_sec"]  = cfg.webPortalDurationSec;
        doc["measure_sec"] = cfg.measureIntervalSec;
        doc["device"]      = cfg.deviceName;
        String out; serializeJson(doc, out);
        req->send(200,"application/json", out);
    });

    // ── POST handlers ─────────────────────────────────────────

    // POST /api/config
    _server->on("/api/config", HTTP_POST,
        [](AsyncWebServerRequest* req){},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
            JsonDocument doc;
            if (!deserializeJson(doc, data, len)) {
                Config& cfg = ConfigManager::cfg;
                if (doc["min"].is<int>())        cfg.minMoisture          = doc["min"];
                if (doc["max"].is<int>())        cfg.maxMoisture          = doc["max"];
                if (doc["duration"].is<int>())   cfg.wateringDurationSec  = doc["duration"];
                if (doc["maxduration"].is<int>())cfg.maxWateringDurationSec=doc["maxduration"];
                if (doc["minbat"].is<int>())     cfg.minBatteryPercent    = doc["minbat"];
                if (doc["minwater"].is<int>())   cfg.minWaterLevelPercent = doc["minwater"];
                ConfigManager::save();
            }
            req->send(200,"application/json","{\"ok\":true}");
        });

    // POST /api/water
    _server->on("/api/water", HTTP_POST,
        [](AsyncWebServerRequest* req){},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
            JsonDocument doc; deserializeJson(doc, data, len);
            bool on = doc["on"] | false;
            if (on) WateringController::startWatering(0);
            else    WateringController::stopWatering();
            req->send(200,"application/json","{\"ok\":true}");
        });

    // POST /api/auto
    _server->on("/api/auto", HTTP_POST,
        [](AsyncWebServerRequest* req){},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
            JsonDocument doc; deserializeJson(doc, data, len);
            ConfigManager::cfg.autoWateringEnabled = doc["enabled"] | true;
            ConfigManager::save();
            req->send(200,"application/json","{\"ok\":true}");
        });

    // POST /api/cal/soil
    _server->on("/api/cal/soil", HTTP_POST,
        [](AsyncWebServerRequest* req){},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
            JsonDocument doc; deserializeJson(doc, data, len);
            Config& cfg = ConfigManager::cfg;
            if (doc["type"].is<int>()) cfg.soilSensorType = doc["type"];
            if (doc["dry"].is<int>())  cfg.soilDryValue   = doc["dry"];
            if (doc["wet"].is<int>())  cfg.soilWetValue   = doc["wet"];
            ConfigManager::save();
            req->send(200,"application/json","{\"ok\":true}");
        });

    // POST /api/cal/battery
    _server->on("/api/cal/battery", HTTP_POST,
        [](AsyncWebServerRequest* req){},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
            JsonDocument doc; deserializeJson(doc, data, len);
            Config& cfg = ConfigManager::cfg;
            if (doc["type"].is<int>())     cfg.batteryType              = doc["type"];
            if (doc["factor"].is<float>()) cfg.batteryCalibrationFactor = doc["factor"];
            ConfigManager::save();
            req->send(200,"application/json","{\"ok\":true}");
        });

    // POST /api/cal/servo
    _server->on("/api/cal/servo", HTTP_POST,
        [](AsyncWebServerRequest* req){},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
            JsonDocument doc; deserializeJson(doc, data, len);
            Config& cfg = ConfigManager::cfg;
            if (doc["enabled"].is<bool>()) cfg.servoEnabled    = doc["enabled"];
            if (doc["open"].is<int>())     cfg.servoOpenAngle  = doc["open"];
            if (doc["close"].is<int>())    cfg.servoCloseAngle = doc["close"];
            if (doc["min_us"].is<int>())   cfg.servoMinUs      = doc["min_us"];
            if (doc["max_us"].is<int>())   cfg.servoMaxUs      = doc["max_us"];
            ConfigManager::save();
            req->send(200,"application/json","{\"ok\":true}");
        });

    // POST /api/notify/telegram
    _server->on("/api/notify/telegram", HTTP_POST,
        [](AsyncWebServerRequest* req){},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
            JsonDocument doc; deserializeJson(doc, data, len);
            Config& cfg = ConfigManager::cfg;
            cfg.telegramEnabled  = doc["enabled"] | false;
            if (doc["token"].is<const char*>())
                strncpy(cfg.telegramBotToken, doc["token"], sizeof(cfg.telegramBotToken));
            if (doc["chat"].is<const char*>())
                strncpy(cfg.telegramChatId, doc["chat"], sizeof(cfg.telegramChatId));
            cfg.telegramOnPump   = doc["on_pump"]   | true;
            cfg.telegramOnAlarm  = doc["on_alarm"]  | true;
            cfg.telegramOnReport = doc["on_report"] | true;
            ConfigManager::save();
            req->send(200,"application/json","{\"ok\":true}");
        });

    // POST /api/notify/whatsapp
    _server->on("/api/notify/whatsapp", HTTP_POST,
        [](AsyncWebServerRequest* req){},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
            JsonDocument doc; deserializeJson(doc, data, len);
            Config& cfg = ConfigManager::cfg;
            cfg.whatsappEnabled  = doc["enabled"] | false;
            if (doc["phone"].is<const char*>())
                strncpy(cfg.whatsappPhone, doc["phone"], sizeof(cfg.whatsappPhone));
            if (doc["apikey"].is<const char*>())
                strncpy(cfg.whatsappApiKey, doc["apikey"], sizeof(cfg.whatsappApiKey));
            cfg.whatsappOnPump   = doc["on_pump"]   | true;
            cfg.whatsappOnAlarm  = doc["on_alarm"]  | true;
            cfg.whatsappOnReport = doc["on_report"] | true;
            ConfigManager::save();
            req->send(200,"application/json","{\"ok\":true}");
        });

    // POST /api/notify/alarm
    _server->on("/api/notify/alarm", HTTP_POST,
        [](AsyncWebServerRequest* req){},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
            JsonDocument doc; deserializeJson(doc, data, len);
            Config& cfg = ConfigManager::cfg;
            if (doc["water"].is<int>()) cfg.alarmWaterPct = doc["water"];
            if (doc["bat"].is<int>())   cfg.alarmBatPct   = doc["bat"];
            ConfigManager::save();
            req->send(200,"application/json","{\"ok\":true}");
        });

    // GET /api/notify/test?ch=tg|wa
    _server->on("/api/notify/test", HTTP_GET, [](AsyncWebServerRequest* req){
        NotifyPayload p = {g_soilPct, g_waterPct, g_batV, g_batPct};
        String ch = req->hasParam("ch") ? req->getParam("ch")->value() : "";
        Config& cfg = ConfigManager::cfg;
        bool prevTg = cfg.telegramEnabled, prevWa = cfg.whatsappEnabled;
        if (ch == "tg") { cfg.telegramEnabled=true; cfg.whatsappEnabled=false; }
        if (ch == "wa") { cfg.whatsappEnabled=true; cfg.telegramEnabled=false; }
        NotifyManager::send(NotifyEvent::REPORT_12H, p);
        cfg.telegramEnabled = prevTg;
        cfg.whatsappEnabled = prevWa;
        req->send(200,"application/json","{\"ok\":true}");
    });

    // POST /api/sleep
    _server->on("/api/sleep", HTTP_POST,
        [](AsyncWebServerRequest* req){},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
            JsonDocument doc; deserializeJson(doc, data, len);
            Config& cfg = ConfigManager::cfg;
            if (doc["mode"].is<int>())       cfg.operatingMode        = doc["mode"];
            if (doc["sleep_min"].is<int>())  cfg.deepSleepIntervalMin = doc["sleep_min"];
            if (doc["portal_sec"].is<int>()) cfg.webPortalDurationSec = doc["portal_sec"];
            if (doc["measure_sec"].is<int>())cfg.measureIntervalSec   = doc["measure_sec"];
            ConfigManager::save();
            req->send(200,"application/json","{\"ok\":true}");
        });

    // POST /api/device
    _server->on("/api/device", HTTP_POST,
        [](AsyncWebServerRequest* req){},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
            JsonDocument doc; deserializeJson(doc, data, len);
            if (doc["name"].is<const char*>())
                strncpy(ConfigManager::cfg.deviceName, doc["name"], 32);
            ConfigManager::save();
            req->send(200,"application/json","{\"ok\":true}");
        });

    // POST /api/restart
    _server->on("/api/restart", HTTP_POST, [](AsyncWebServerRequest* req){
        req->send(200,"application/json","{\"ok\":true}");
        delay(500);
        ESP.restart();
    });

    // POST /api/reset  — fabrika sıfırlaması
    _server->on("/api/reset", HTTP_POST, [](AsyncWebServerRequest* req){
        req->send(200,"application/json","{\"ok\":true}");
        ConfigManager::reset();
        WiFiSetup::clearCredentials();
        delay(500);
        ESP.restart();
    });

    // POST /api/wifi/reset  — sadece WiFi bilgilerini sil, AP portalı aç
    _server->on("/api/wifi/reset", HTTP_POST, [](AsyncWebServerRequest* req){
        req->send(200,"application/json","{\"ok\":true}");
        WiFiSetup::clearCredentials();
        delay(500);
        ESP.restart();
    });

    _server->onNotFound([](AsyncWebServerRequest* req){
        req->send(404,"text/plain","Bulunamadi");
    });
}
