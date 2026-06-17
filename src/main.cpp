// ============================================================
//  FlowerPot - Otomatik Bitki Sulama Sistemi
//  ESP8266 / ESP32 Dual Platform
//  MQTT + Home Assistant Discovery + AsyncWeb UI
// ============================================================

#include <Arduino.h>
#include <WiFiManager.h>

#ifdef ESP8266
  #include <ESP8266WiFi.h>
  #include <Ticker.h>
#else
  #include <WiFi.h>
  #include <esp_task_wdt.h>
#endif

#include "ConfigManager.h"
#include "AnalogManager.h"
#include "WateringController.h"
#include "MqttManager.h"
#include "WebManager.h"

// ─── WiFiManager ek parametreler ──────────────────────────────
WiFiManagerParameter p_deviceName ("device",   "Cihaz Adı",       "flowerpot1", 32);
WiFiManagerParameter p_mqttServer ("mqttHost",  "MQTT Sunucu",     "192.168.1.10",32);
WiFiManagerParameter p_mqttPort   ("mqttPort",  "MQTT Port",       "1883", 6);
WiFiManagerParameter p_mqttUser   ("mqttUser",  "MQTT Kullanıcı",  "", 32);
WiFiManagerParameter p_mqttPass   ("mqttPass",  "MQTT Şifre",      "", 32);

// ─── Zamanlayıcılar ────────────────────────────────────────────
unsigned long lastMeasure = 0;
unsigned long lastMqtt    = 0;

// Watchdog reset aralığı (ms)
#define WDT_TIMEOUT_S   10

// ─── Sensör verisi ─────────────────────────────────────────────
uint8_t  g_soilPct   = 0;
uint8_t  g_waterPct  = 0;
float    g_batV      = 0.0f;
uint8_t  g_batPct    = 0;
int8_t   g_rssi      = 0;

// ─── WiFi bağlantı callback ───────────────────────────────────
void onWiFiConnected(WiFiManager* mgr) {
    Serial.println(F("[WiFi] Bağlandı!"));
}

// ─── Setup ────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println(F("\n\n=== FlowerPot Başlatılıyor ==="));

    // Config yükle
    ConfigManager::begin();

    // WiFiManager
    WiFiManager wm;
    wm.addParameter(&p_deviceName);
    wm.addParameter(&p_mqttServer);
    wm.addParameter(&p_mqttPort);
    wm.addParameter(&p_mqttUser);
    wm.addParameter(&p_mqttPass);
    wm.setSaveParamsCallback([&]() {
        // Cihaz adını config'e kaydet
        strncpy(ConfigManager::cfg.deviceName,
                p_deviceName.getValue(), 32);
        ConfigManager::save();
    });
    wm.setAPName(("FlowerPot-" + String((uint32_t)ESP.getChipId(),HEX)).c_str());
    wm.setConfigPortalTimeout(180);
    wm.setSaveConnect(true);

    if (!wm.autoConnect()) {
        Serial.println(F("[WiFi] Bağlantı kurulamadı, yeniden başlatılıyor..."));
        delay(1000);
        ESP.restart();
    }

    Serial.print(F("[WiFi] IP: "));
    Serial.println(WiFi.localIP());

    // Analog sensörler
    AnalogManager::begin();

    // Sulama kontrolcüsü
    WateringController::begin();

    // MQTT
    MqttManager::begin(
        p_mqttServer.getValue(),
        (uint16_t)String(p_mqttPort.getValue()).toInt(),
        p_mqttUser.getValue(),
        p_mqttPass.getValue()
    );

    // Web sunucusu
    WebManager::begin();

    // Watchdog
#ifdef ESP8266
    ESP.wdtEnable(WDT_TIMEOUT_S * 1000);
#else
    esp_task_wdt_init(WDT_TIMEOUT_S, true);
    esp_task_wdt_add(NULL);
#endif

    Serial.println(F("=== Başlatma Tamamlandı ===\n"));
}

// ─── Loop ─────────────────────────────────────────────────────
void loop() {
    unsigned long now = millis();

    // Watchdog besleme
#ifdef ESP8266
    ESP.wdtFeed();
#else
    esp_task_wdt_reset();
#endif

    // MQTT döngüsü
    MqttManager::loop();

    // Sulama döngüsü
    WateringController::loop();

    // ── Periyodik ölçüm ──────────────────────────────────────
    uint32_t interval = (uint32_t)ConfigManager::cfg.measureIntervalSec * 1000UL;
    if (now - lastMeasure >= interval || lastMeasure == 0) {
        lastMeasure = now;

        g_soilPct  = AnalogManager::getSoilPercent();
        g_waterPct = AnalogManager::getWaterPercent();
        g_batV     = AnalogManager::getBatteryVoltage();
        g_batPct   = AnalogManager::getBatteryPercent();
        g_rssi     = (int8_t)WiFi.RSSI();

        // Sulama kontrolcüsüne ilet
        WateringController::setSensorValues(g_soilPct, g_waterPct, g_batPct);

        // Web arayüzünü güncelle
        SensorData sd;
        sd.soilPercent    = g_soilPct;
        sd.waterPercent   = g_waterPct;
        sd.batteryVoltage = g_batV;
        sd.batteryPercent = g_batPct;
        sd.rssi           = g_rssi;
        sd.pumpActive     = WateringController::isPumping();
        sd.autoWatering   = ConfigManager::cfg.autoWateringEnabled;
        WebManager::updateSensorData(sd);

        // MQTT yayını
        if (MqttManager::connected()) {
            MqttManager::publishState(
                g_soilPct, g_waterPct, g_batV,
                g_batPct, g_rssi,
                WateringController::isPumping()
            );
        }

        Serial.printf("[Ölçüm] Nem:%u%% Su:%u%% Bat:%.2fV(%u%%) RSSI:%ddBm Pompa:%s\n",
            g_soilPct, g_waterPct, g_batV, g_batPct, g_rssi,
            WateringController::isPumping() ? "AÇIK" : "KAPALI");
    }

    delay(10);
}
