// WiFiSetup.cpp — Kendi minimal AP portal'ımız
// ESPAsyncWebServer kullanır. WiFiManager / ESP8266WebServer yok.

#include <ESPAsyncWebServer.h>   // İLK — enum çakışması önlenir
#include "WiFiSetup.h"
#include <EEPROM.h>
#include <Arduino.h>

#ifdef ESP8266
  #include <ESP8266WiFi.h>
#else
  #include <WiFi.h>
#endif

// WiFi credentials EEPROM adresi — ConfigManager'ın kullandığı 0..255'in dışında
#define WIFI_CRED_ADDR   300
#define WIFI_CRED_MAGIC  0xAB01

// ─── EEPROM ─────────────────────────────────────────────────────
bool WiFiSetup::_loadCredentials(WiFiCredentials& creds) {
    EEPROM.begin(512);
    EEPROM.get(WIFI_CRED_ADDR, creds);
    EEPROM.end();
    return creds.magic == WIFI_CRED_MAGIC &&
           strlen(creds.ssid) > 0;
}

void WiFiSetup::saveCredentials(const WiFiCredentials& creds) {
    WiFiCredentials c = creds;
    c.magic = WIFI_CRED_MAGIC;
    EEPROM.begin(512);
    EEPROM.put(WIFI_CRED_ADDR, c);
    EEPROM.commit();
    EEPROM.end();
    Serial.println(F("[WiFiSetup] Bilgiler kaydedildi."));
}

void WiFiSetup::clearCredentials() {
    WiFiCredentials empty{};
    empty.magic = 0;
    EEPROM.begin(512);
    EEPROM.put(WIFI_CRED_ADDR, empty);
    EEPROM.commit();
    EEPROM.end();
}

// ─── Bağlan ─────────────────────────────────────────────────────
bool WiFiSetup::_tryConnect(const WiFiCredentials& creds, uint8_t retries) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(creds.ssid, creds.password);
    Serial.printf("[WiFiSetup] Bağlanıyor: %s", creds.ssid);
    for (uint8_t i = 0; i < retries; i++) {
        if (WiFi.status() == WL_CONNECTED) {
            Serial.printf("\n[WiFiSetup] Bağlandı! IP: %s\n",
                          WiFi.localIP().toString().c_str());
            return true;
        }
        delay(500);
        Serial.print('.');
    }
    Serial.println(F("\n[WiFiSetup] Bağlantı başarısız."));
    return false;
}

// ─── Captive Portal ─────────────────────────────────────────────
static bool    _portalDone    = false;
static bool    _portalSuccess = false;
static WiFiCredentials _portalResult{};

bool WiFiSetup::_runCaptivePortal(WiFiCredentials& out) {
    // AP aç
#ifdef ESP8266
    String apName = "FlowerPot-" + String(ESP.getChipId(), HEX);
#else
    String apName = "FlowerPot-" + String((uint32_t)(ESP.getEfuseMac() & 0xFFFFFF), HEX);
#endif
    WiFi.mode(WIFI_AP);
    WiFi.softAP(apName.c_str(), "12345678");
    Serial.printf("[WiFiSetup] AP açıldı: %s  192.168.4.1\n", apName.c_str());

    AsyncWebServer portal(80);

    // Form sayfası
    portal.on("/", HTTP_GET, [](AsyncWebServerRequest* req){
        String html = R"(<!DOCTYPE html><html lang="tr"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>FlowerPot Kurulum</title>
<style>
*{box-sizing:border-box;margin:0;padding:0;}
body{background:#0d1117;color:#c9d1d9;font-family:'Segoe UI',sans-serif;
     display:flex;align-items:center;justify-content:center;min-height:100vh;padding:16px;}
.box{background:#161b22;border:1px solid #30363d;border-radius:12px;padding:24px;width:100%;max-width:400px;}
h1{color:#4caf50;text-align:center;margin-bottom:20px;font-size:1.3em;}
label{display:block;font-size:.8em;color:#8b949e;margin-bottom:4px;}
input{width:100%;padding:9px;border-radius:7px;border:1px solid #30363d;
      background:#0d1117;color:#c9d1d9;font-size:.95em;margin-bottom:14px;}
.btn{width:100%;padding:12px;background:#4caf50;color:#fff;border:none;
     border-radius:8px;font-size:1em;cursor:pointer;font-weight:600;}
hr{border-color:#30363d;margin:14px 0;}
</style></head><body><div class="box">
<h1>🌱 FlowerPot Kurulum</h1>
<form method="POST" action="/save">
<label>WiFi Ağ Adı (SSID)</label><input name="ssid" required>
<label>WiFi Şifre</label><input name="pass" type="password">
<hr>
<label>Cihaz Adı (MQTT prefix)</label><input name="device" value="flowerpot1">
<label>MQTT Sunucu</label><input name="mqttHost" value="192.168.1.10">
<label>MQTT Port</label><input name="mqttPort" value="1883">
<label>MQTT Kullanıcı</label><input name="mqttUser">
<label>MQTT Şifre</label><input name="mqttPass" type="password">
<button class="btn" type="submit">💾 Kaydet ve Bağlan</button>
</form></div></body></html>)";
        req->send(200, "text/html", html);
    });

    // Form gönderildi
    portal.on("/save", HTTP_POST, [](AsyncWebServerRequest* req) {
        _portalResult = {};
        if (req->hasParam("ssid",   true)) strncpy(_portalResult.ssid,     req->getParam("ssid",   true)->value().c_str(), 64);
        if (req->hasParam("pass",   true)) strncpy(_portalResult.password, req->getParam("pass",   true)->value().c_str(), 64);
        if (req->hasParam("device", true)) strncpy(_portalResult.deviceName,req->getParam("device",true)->value().c_str(), 32);
        if (req->hasParam("mqttHost",true))strncpy(_portalResult.mqttHost, req->getParam("mqttHost",true)->value().c_str(),32);
        if (req->hasParam("mqttPort",true))strncpy(_portalResult.mqttPort, req->getParam("mqttPort",true)->value().c_str(), 6);
        if (req->hasParam("mqttUser",true))strncpy(_portalResult.mqttUser, req->getParam("mqttUser",true)->value().c_str(),32);
        if (req->hasParam("mqttPass",true))strncpy(_portalResult.mqttPass, req->getParam("mqttPass",true)->value().c_str(),32);

        req->send(200,"text/html",
            "<html><body style='background:#0d1117;color:#4caf50;font-family:sans-serif;"
            "display:flex;align-items:center;justify-content:center;height:100vh;'>"
            "<h2>✅ Kaydedildi! Cihaz yeniden başlıyor...</h2></body></html>");
        _portalSuccess = true;
        _portalDone    = true;
    });

    portal.begin();

    // 180 saniye portal bekle
    unsigned long start = millis();
    while (!_portalDone && millis() - start < 180000UL) {
        delay(100);
    }

    portal.end();
    WiFi.softAPdisconnect(true);

    if (_portalSuccess) {
        out = _portalResult;
        return true;
    }
    return false;
}

// ─── Ana giriş noktası ──────────────────────────────────────────
bool WiFiSetup::begin(WiFiCredentials& out) {
    WiFiCredentials stored{};

    if (_loadCredentials(stored)) {
        if (_tryConnect(stored, 20)) {
            out = stored;
            return true;
        }
        Serial.println(F("[WiFiSetup] Kayıtlı bilgilerle bağlanılamadı, portal açılıyor."));
    } else {
        Serial.println(F("[WiFiSetup] Kayıtlı bilgi yok, portal açılıyor."));
    }

    // Portal
    if (_runCaptivePortal(out)) {
        saveCredentials(out);
        delay(500);
        // Yeniden başlat — bu sefer EEPROM'dan bağlanacak
        ESP.restart();
    }
    return false;  // Portal timeout — yeniden başlatılacak
}
