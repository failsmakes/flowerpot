#pragma once
#include <stdint.h>

// ─── EEPROM Magic ──────────────────────────────────────────────
#define CONFIG_MAGIC        0xFE01   // Versiyon değişince güncelle
#define EEPROM_SIZE         256
#define EEPROM_ADDR         0

// ─── Sensör Tipleri ────────────────────────────────────────────
#define SOIL_TYPE_CAPACITIVE  0
#define SOIL_TYPE_RESISTIVE   1

// ─── Batarya Tipleri ───────────────────────────────────────────
#define BATTERY_2S_LIPO       0
#define BATTERY_3S_LIPO       1
#define BATTERY_2S_LIION      2
#define BATTERY_3S_LIION      3

// ─── Config Struct ─────────────────────────────────────────────
struct Config {
    uint16_t magic;

    // WiFi & MQTT  (WiFiManager aracılığıyla ayarlanır - yapıda saklanmaz)
    char     deviceName[32];          // "flowerpot1"

    // Toprak nem sensörü
    uint8_t  soilSensorType;          // SOIL_TYPE_*
    uint16_t soilDryValue;            // Ham ADC değeri (kuru = yüksek)
    uint16_t soilWetValue;            // Ham ADC değeri (ıslak = düşük)

    // Sulama eşikleri
    uint16_t minMoisture;             // % - altına düşünce sulama başlar
    uint16_t maxMoisture;             // % - üstüne çıkınca sulama durur

    // Sulama süresi (sabit süreli mod)
    uint16_t wateringDurationSec;     // saniye

    // Güvenlik limitleri
    uint16_t maxWateringDurationSec;  // Maks pompa çalışma süresi
    uint8_t  minBatteryPercent;       // Bu altında sulama yok
    uint8_t  minWaterLevelPercent;    // Bu altında sulama yok

    // Su seviye sensörü
    bool     waterSensorEnabled;

    // Sensör besleme kontrolü
    bool     sensorPowerControlEnabled;
    uint16_t soilPowerStabilizationMs; // Sensör güç sonrası bekleme

    // Servo
    bool     servoEnabled;
    uint8_t  servoOpenAngle;
    uint8_t  servoCloseAngle;
    uint16_t servoMinUs;
    uint16_t servoMaxUs;

    // Batarya
    uint8_t  batteryType;             // BATTERY_*S_*
    float    batteryCalibrationFactor;

    // Ölçüm aralığı
    uint16_t measureIntervalSec;      // Sensör okuma periyodu

    // Otomatik sulama
    bool     autoWateringEnabled;

    // Dolgu (EEPROM boyutu için)
    uint8_t  _reserved[20];
};

// ─── Varsayılan değerler ───────────────────────────────────────
inline void setConfigDefaults(Config& cfg) {
    cfg.magic                    = CONFIG_MAGIC;
    strncpy(cfg.deviceName, "flowerpot1", sizeof(cfg.deviceName));
    cfg.soilSensorType           = SOIL_TYPE_CAPACITIVE;
    cfg.soilDryValue             = 3200;   // ESP ADC ham (kuru)
    cfg.soilWetValue             = 1200;   // ESP ADC ham (ıslak)
    cfg.minMoisture              = 35;
    cfg.maxMoisture              = 55;
    cfg.wateringDurationSec      = 10;
    cfg.maxWateringDurationSec   = 30;
    cfg.minBatteryPercent        = 15;
    cfg.minWaterLevelPercent     = 10;
    cfg.waterSensorEnabled       = true;
    cfg.sensorPowerControlEnabled= true;
    cfg.soilPowerStabilizationMs = 500;
    cfg.servoEnabled             = false;
    cfg.servoOpenAngle           = 90;
    cfg.servoCloseAngle          = 0;
    cfg.servoMinUs               = 500;
    cfg.servoMaxUs               = 2400;
    cfg.batteryType              = BATTERY_2S_LIPO;
    cfg.batteryCalibrationFactor = 1.0f;
    cfg.measureIntervalSec       = 30;
    cfg.autoWateringEnabled      = true;
    memset(cfg._reserved, 0, sizeof(cfg._reserved));
}
