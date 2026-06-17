// ============================================================
//  FlowerPot - Otomatik Bitki Sulama Sistemi  v2.0
//  ESP8266 / ESP32 Dual Platform
//  MQTT + HA Discovery + AsyncWeb + Deep Sleep
//  Telegram + WhatsApp (CallMeBot) Bildirimleri
// ============================================================

#include <Arduino.h>
#include <WiFiManager.h>

#ifdef ESP8266
  #include <ESP8266WiFi.h>
#else
  #include <WiFi.h>
  #include <esp_task_wdt.h>
#endif

#include "ConfigManager.h"
#include "AnalogManager.h"
#include "WateringController.h"
#include "MqttManager.h"
#include "WebManager.h"
#include "NotifyManager.h"
#include "SleepManager.h"

// ─── WiFiManager ek parametreler ──────────────────────────────
WiFiManagerParameter p_deviceName("device",  "Cihaz Adı",     "flowerpot1",   32);
WiFiManagerParameter p_mqttServer("mqttHost","MQTT Sunucu",    "192.168.1.10", 32);
WiFiManagerParameter p_mqttPort  ("mqttPort","MQTT Port",      "1883",          6);
WiFiManagerParameter p_mqttUser  ("mqttUser","MQTT Kullanıcı", "",             32);
WiFiManagerParameter p_mqttPass  ("mqttPass","MQTT Şifre",     "",             32);

// ─── Global sensör değişkenleri (WebManager test endpoint için extern) ─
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

// 12h rapor zamanlayıcısı
static unsigned long _lastReport12h = 0;

#define WDT_TIMEOUT_S  10

// ─── Ölçüm yap ─────────────────────────────────────────────────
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

    // Toprak nemi düşük
    if (g_soilPct < cfg.minMoisture) {
        if (!_alarmSoilLowSent) {
            NotifyManager::send(NotifyEvent::ALARM_SOIL_LOW, p);
            _alarmSoilLowSent = true;
        }
    } else {
        _alarmSoilLowSent = false;
    }

    // Toprak nemi yüksek (örn. sensör su içinde kaldı)
    if (g_soilPct > cfg.maxMoisture + 5) {
        if (!_alarmSoilHighSent) {
            NotifyManager::send(NotifyEvent::ALARM_SOIL_HIGH, p);
            _alarmSoilHighSent = true;
        }
    } else {
        _alarmSoilHighSent = false;
    }

    // Su deposu kritik
    if (cfg.waterSensorEnabled && g_waterPct < cfg.alarmWaterPct) {
        if (!_alarmWaterSent) {
            NotifyManager::send(NotifyEvent::ALARM_WATER, p);
            _alarmWaterSent = true;
        }
    } else {
        _alarmWaterSent = false;
    }

    // Batarya kritik
    if (g_batPct < cfg.alarmBatPct) {
        if (!_alarmBatSent) {
            NotifyManager::send(NotifyEvent::ALARM_BATTERY, p);
            _alarmBatSent = true;
        }
    } else {
        _alarmBatSent = false;
    }
}

// ─── 12h Rapor ─────────────────────────────────────────────────
void check12hReport() {
    unsigned long now = millis();
    unsigned long interval = 12UL * 3600UL * 1000UL;

    // İlk çalıştırmada timer'ı başlat, rapor gönderme
    if (_lastReport12h == 0) {
        _lastReport12h = now;
        return;
    }

    if (now - _lastReport12h >= interval) {
        _lastReport12h = now;
        NotifyPayload p = {g_soilPct, g_waterPct, g_batV, g_batPct};
        NotifyManager::send(NotifyEvent::REPORT_12H, p);
    }
}

// ─── WiFi bağlan ───────────────────────────────────────────────
bool connectWiFi() {
    WiFiManager wm;
    wm.setConnectTimeout(20);
    wm.addParameter(&p_deviceName);
    wm.addParameter(&p_mqttServer);
    wm.addParameter(&p_mqttPort);
    wm.addParameter(&p_mqttUser);
    wm.addParameter(&p_mqttPass);
    wm.setSaveParamsCallback([&]() {
        strncpy(ConfigManager::cfg.deviceName, p_deviceName.getValue(), 32);
        ConfigManager::save();
    });

#ifdef ESP8266
    wm.setAPName(("FlowerPot-" + String(ESP.getChipId(), HEX)).c_str());
#else
    uint64_t mac = ESP.getEfuseMac();
    wm.setAPName(("FlowerPot-" + String((uint32_t)mac, HEX)).c_str());
#endif
    wm.setConfigPortalTimeout(180);
    wm.setSaveConnect(true);

    if (!wm.autoConnect()) {
        Serial.println(F("[WiFi] Bağlantı kurulamadı!"));
        return false;
    }
    Serial.print(F("[WiFi] IP: "));
    Serial.println(WiFi.localIP());
    return true;
}

// ─── SETUP ────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println(F("\n\n=== FlowerPot v2.0 Başlatılıyor ==="));

    ConfigManager::begin();
    SleepManager::begin();   // wake reason log

    if (!connectWiFi()) {
        // WiFi kurulamazsa kısa uyku, tekrar dene
        Serial.println(F("[Main] WiFi yok → 1 dakika uyku"));
        delay(1000);
#ifdef ESP8266
        ESP.deepSleep(60e6);
#else
        esp_sleep_enable_timer_wakeup(60ULL * 1000000ULL);
        esp_deep_sleep_start();
#endif
    }

    AnalogManager::begin();
    WateringController::begin();
    NotifyManager::begin();

    MqttManager::begin(
        p_mqttServer.getValue(),
        (uint16_t)String(p_mqttPort.getValue()).toInt(),
        p_mqttUser.getValue(),
        p_mqttPass.getValue()
    );

    Config& cfg = ConfigManager::cfg;

    // ── Deep Sleep ve Hybrid modları ──────────────────────────
    if (cfg.operatingMode == MODE_DEEP_SLEEP ||
        cfg.operatingMode == MODE_HYBRID) {

        // MQTT bağlantısını bekle (max 5sn)
        unsigned long mqttWait = millis();
        while (!MqttManager::connected() && millis() - mqttWait < 5000) {
            MqttManager::loop();
            delay(50);
        }

        // Ölç
        doMeasure();

        // Sulama gerekiyorsa bekle (pompanın bitmesini)
        WateringController::loop();
        if (WateringController::isPumping()) {
            unsigned long pumpStart = millis();
            uint32_t maxMs = (uint32_t)cfg.maxWateringDurationSec * 1000UL + 2000UL;
            while (WateringController::isPumping() && millis() - pumpStart < maxMs) {
                WateringController::loop();
                MqttManager::loop();
                delay(100);
            }
            WateringController::stopWatering();
        }

        // Alarm kontrol
        checkAlarms();

        // 12h rapor (deep sleep modunda boot sayacıyla hesapla)
        // Her uyanışta check yapılır; NotifyManager zamanlayıcısı
        // deep sleep'te sıfırlanır, bu yüzden RTC memory ile takip
        // gerekir — şimdilik hybrid modda loop'ta yapılır.

        if (cfg.operatingMode == MODE_DEEP_SLEEP) {
            // Son MQTT mesajı gitsin
            delay(200);
            MqttManager::loop();
            delay(200);
            SleepManager::enterSleep();
            return;  // Buraya ulaşmaz
        }

        // MODE_HYBRID: portal penceresi aç
        WebManager::begin();
        SleepManager::resetPortalTimer();
        Serial.printf("[Main] Hibrit portal: %u sn açık\n", cfg.webPortalDurationSec);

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
        Serial.println(F("[Main] Portal süresi doldu → uyku"));
        SleepManager::enterSleep();
        return;
    }

    // ── MODE_CONTINUOUS ────────────────────────────────────────
    WebManager::begin();

#ifdef ESP8266
    ESP.wdtEnable(WDT_TIMEOUT_S * 1000);
#else
    esp_task_wdt_init(WDT_TIMEOUT_S, true);
    esp_task_wdt_add(NULL);
#endif

    Serial.println(F("=== Başlatma Tamamlandı (Sürekli Mod) ===\n"));
}

// ─── LOOP (sadece MODE_CONTINUOUS çalışır) ────────────────────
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
