// ============================================================
//  FlowerPot - Otomatik Bitki Sulama Sistemi  v2.0
//  ESP8266 / ESP32 Dual Platform
// ============================================================

// ESPAsyncWebServer'ı EN ÖNCE include et.
// WiFiManager / ESP8266WebServer.h bu projede KULLANILMIYOR.
// Kendi minimal WiFiSetup modülümüz var → enum çakışması yok.
#include <ESPAsyncWebServer.h>
#include <Arduino.h>

#ifdef ESP8266
  #include <ESP8266WiFi.h>
#else
  #include <WiFi.h>
  #include <esp_task_wdt.h>
#endif

#include "ConfigManager.h"
#include "WiFiSetup.h"
#include "AnalogManager.h"
#include "WateringController.h"
#include "MqttManager.h"
#include "WebManager.h"
#include "NotifyManager.h"
#include "SleepManager.h"

// ─── Global sensör değişkenleri ────────────────────────────────
uint8_t g_soilPct  = 0;
uint8_t g_waterPct = 0;
float   g_batV     = 0.0f;
uint8_t g_batPct   = 0;
int8_t  g_rssi     = 0;

// ─── Alarm takip ───────────────────────────────────────────────
static bool _alarmSoilLowSent  = false;
static bool _alarmSoilHighSent = false;
static bool _alarmWaterSent    = false;
static bool _alarmBatSent      = false;
static unsigned long _lastReport12h = 0;

#define WDT_TIMEOUT_S  10

// ─── Ölçüm ─────────────────────────────────────────────────────
void doMeasure() {
    g_soilPct  = AnalogManager::getSoilPercent();
    g_waterPct = AnalogManager::getWaterPercent();
    g_batV     = AnalogManager::getBatteryVoltage();
    g_batPct   = AnalogManager::getBatteryPercent();
    g_rssi     = (int8_t)WiFi.RSSI();

    WateringController::setSensorValues(g_soilPct, g_waterPct, g_batPct, g_batV);

    SensorData sd;
    sd.soilPercent    = g_soilPct;
    sd.waterPercent   = g_waterPct;
    sd.batteryVoltage = g_batV;
    sd.batteryPercent = g_batPct;
    sd.rssi           = g_rssi;
    sd.pumpActive     = WateringController::isPumping();
    sd.autoWatering   = ConfigManager::cfg.autoWateringEnabled;
    WebManager::updateSensorData(sd);

    if (MqttManager::connected()) {
        MqttManager::publishState(g_soilPct, g_waterPct, g_batV,
                                  g_batPct, g_rssi,
                                  WateringController::isPumping());
    }

    Serial.printf("[Ölçüm] Nem:%u%% Su:%u%% Bat:%.2fV(%u%%) RSSI:%ddBm\n",
                  g_soilPct, g_waterPct, g_batV, g_batPct, g_rssi);
}

// ─── Alarm kontrolü ────────────────────────────────────────────
void checkAlarms() {
    Config& cfg = ConfigManager::cfg;
    NotifyPayload p = {g_soilPct, g_waterPct, g_batV, g_batPct};

    if (g_soilPct < cfg.minMoisture) {
        if (!_alarmSoilLowSent) { NotifyManager::send(NotifyEvent::ALARM_SOIL_LOW, p); _alarmSoilLowSent = true; }
    } else { _alarmSoilLowSent = false; }

    if (g_soilPct > (uint8_t)(cfg.maxMoisture + 5)) {
        if (!_alarmSoilHighSent) { NotifyManager::send(NotifyEvent::ALARM_SOIL_HIGH, p); _alarmSoilHighSent = true; }
    } else { _alarmSoilHighSent = false; }

    if (cfg.waterSensorEnabled && g_waterPct < cfg.alarmWaterPct) {
        if (!_alarmWaterSent) { NotifyManager::send(NotifyEvent::ALARM_WATER, p); _alarmWaterSent = true; }
    } else { _alarmWaterSent = false; }

    if (g_batPct < cfg.alarmBatPct) {
        if (!_alarmBatSent) { NotifyManager::send(NotifyEvent::ALARM_BATTERY, p); _alarmBatSent = true; }
    } else { _alarmBatSent = false; }
}

// ─── 12h Rapor ─────────────────────────────────────────────────
void check12hReport() {
    if (_lastReport12h == 0) { _lastReport12h = millis(); return; }
    if (millis() - _lastReport12h >= 12UL * 3600UL * 1000UL) {
        _lastReport12h = millis();
        NotifyPayload p = {g_soilPct, g_waterPct, g_batV, g_batPct};
        NotifyManager::send(NotifyEvent::REPORT_12H, p);
    }
}

// ─── SETUP ────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println(F("\n=== FlowerPot v2.0 ==="));

    ConfigManager::begin();
    SleepManager::begin();

    // WiFi bağlantısı (kendi minimal portalımız)
    WiFiCredentials wifiCreds{};
    if (!WiFiSetup::begin(wifiCreds)) {
        // Portal timeout veya başarısız — yeniden başlat
        Serial.println(F("[Main] WiFi kurulamadı, yeniden başlatılıyor..."));
        delay(2000);
        ESP.restart();
    }

    // MQTT için WiFiSetup'tan gelen bilgileri Config'e yaz
    // (cihaz adı ayrıca EEPROM'da saklanır)
    strncpy(ConfigManager::cfg.deviceName, wifiCreds.deviceName, 32);
    ConfigManager::save();

    AnalogManager::begin();
    WateringController::begin();
    NotifyManager::begin();

    MqttManager::begin(
        wifiCreds.mqttHost,
        (uint16_t)String(wifiCreds.mqttPort).toInt(),
        wifiCreds.mqttUser,
        wifiCreds.mqttPass
    );

    Config& cfg = ConfigManager::cfg;

    // ── Deep Sleep / Hybrid ──────────────────────────────────
    if (cfg.operatingMode == MODE_DEEP_SLEEP ||
        cfg.operatingMode == MODE_HYBRID) {

        // MQTT bağlantısını bekle
        unsigned long mqttWait = millis();
        while (!MqttManager::connected() && millis() - mqttWait < 5000) {
            MqttManager::loop();
            delay(50);
        }

        doMeasure();

        // Sulama gerekiyorsa bitir
        WateringController::loop();
        if (WateringController::isPumping()) {
            unsigned long pStart = millis();
            uint32_t maxMs = (uint32_t)cfg.maxWateringDurationSec * 1000UL + 2000UL;
            while (WateringController::isPumping() && millis() - pStart < maxMs) {
                WateringController::loop();
                MqttManager::loop();
                delay(100);
            }
            WateringController::stopWatering();
        }

        checkAlarms();

        if (cfg.operatingMode == MODE_DEEP_SLEEP) {
            delay(300);
            MqttManager::loop();
            delay(200);
            SleepManager::enterSleep();
            return;
        }

        // MODE_HYBRID: portal penceresi
        WebManager::begin();
        SleepManager::resetPortalTimer();
        Serial.printf("[Main] Hibrit portal: %u sn\n", cfg.webPortalDurationSec);
        while (!SleepManager::portalExpired()) {
#ifdef ESP8266
            ESP.wdtFeed();
#else
            esp_task_wdt_reset();
#endif
            MqttManager::loop();
            WateringController::loop();
            delay(50);
        }
        SleepManager::enterSleep();
        return;
    }

    // ── MODE_CONTINUOUS ───────────────────────────────────────
    WebManager::begin();

#ifdef ESP8266
    ESP.wdtEnable(WDT_TIMEOUT_S * 1000);
#else
    esp_task_wdt_init(WDT_TIMEOUT_S, true);
    esp_task_wdt_add(NULL);
#endif

    Serial.println(F("=== Hazır (Sürekli Mod) ===\n"));
}

// ─── LOOP ─────────────────────────────────────────────────────
static unsigned long lastMeasure = 0;

void loop() {
    if (ConfigManager::cfg.operatingMode != MODE_CONTINUOUS) return;

    unsigned long now = millis();

#ifdef ESP8266
    ESP.wdtFeed();
#else
    esp_task_wdt_reset();
#endif

    MqttManager::loop();
    WateringController::loop();

    uint32_t interval = (uint32_t)ConfigManager::cfg.measureIntervalSec * 1000UL;
    if (now - lastMeasure >= interval || lastMeasure == 0) {
        lastMeasure = now;
        doMeasure();
        checkAlarms();
        check12hReport();
    }

    delay(10);
}
