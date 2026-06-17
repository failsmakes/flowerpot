#include "SleepManager.h"
#include "ConfigManager.h"
#include <Arduino.h>

#ifdef ESP32
  #include "esp_sleep.h"
#endif

unsigned long SleepManager::_portalStart = 0;

void SleepManager::begin() {
    printWakeReason();
    _portalStart = millis();
    Serial.printf("[Sleep] Mod: %u\n", ConfigManager::cfg.operatingMode);
}

void SleepManager::resetPortalTimer() {
    _portalStart = millis();
}

bool SleepManager::portalExpired() {
    uint32_t dur = (uint32_t)ConfigManager::cfg.webPortalDurationSec * 1000UL;
    return (millis() - _portalStart) >= dur;
}

void SleepManager::enterSleep() {
    Config& cfg = ConfigManager::cfg;
    uint64_t sleepUs = (uint64_t)cfg.deepSleepIntervalMin * 60ULL * 1000000ULL;

    Serial.printf("[Sleep] %u dakika uyuya gidiliyor...\n",
                  cfg.deepSleepIntervalMin);
    Serial.flush();
    delay(100);

#ifdef ESP8266
    // ESP8266: D0 (GPIO16) → RST bağlantısı gereklidir
    ESP.deepSleep(sleepUs);
#else
    // ESP32
    esp_sleep_enable_timer_wakeup(sleepUs);
    esp_deep_sleep_start();
#endif
}

void SleepManager::printWakeReason() {
#ifdef ESP32
    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    switch (cause) {
        case ESP_SLEEP_WAKEUP_TIMER:
            Serial.println(F("[Sleep] Uyanma: Timer"));
            break;
        case ESP_SLEEP_WAKEUP_EXT0:
        case ESP_SLEEP_WAKEUP_EXT1:
            Serial.println(F("[Sleep] Uyanma: Harici pin"));
            break;
        default:
            Serial.println(F("[Sleep] Uyanma: İlk açılış / reset"));
            break;
    }
#else
    // ESP8266 wake reason kütüphanede detaylı değil
    Serial.println(F("[Sleep] ESP8266 uyanma (deep sleep veya reset)"));
#endif
}
