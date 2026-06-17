#include "ConfigManager.h"
#include <EEPROM.h>
#include <Arduino.h>

Config ConfigManager::cfg;

void ConfigManager::begin() {
    EEPROM.begin(EEPROM_SIZE);
    load();
}

void ConfigManager::load() {
    EEPROM.get(EEPROM_ADDR, cfg);
    if (!isValid()) {
        Serial.println(F("[Config] EEPROM geçersiz, varsayılanlar yükleniyor..."));
        setConfigDefaults(cfg);
        save();
    } else {
        Serial.println(F("[Config] EEPROM'dan yüklendi."));
    }
}

void ConfigManager::save() {
    cfg.magic = CONFIG_MAGIC;
    EEPROM.put(EEPROM_ADDR, cfg);
    EEPROM.commit();
    Serial.println(F("[Config] EEPROM'a kaydedildi."));
}

void ConfigManager::reset() {
    setConfigDefaults(cfg);
    save();
    Serial.println(F("[Config] Fabrika ayarlarına döndürüldü."));
}

bool ConfigManager::isValid() {
    return cfg.magic == CONFIG_MAGIC;
}
