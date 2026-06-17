#pragma once
#include <stdint.h>
#include <string.h>

// ─── EEPROM ────────────────────────────────────────────────────
#define CONFIG_MAGIC        0xFE03   // v3: deep sleep + notify eklendi
#define EEPROM_SIZE         512
#define EEPROM_ADDR         0

// ─── Sensör Tipleri ────────────────────────────────────────────
#define SOIL_TYPE_CAPACITIVE  0
#define SOIL_TYPE_RESISTIVE   1

// ─── Batarya Tipleri ───────────────────────────────────────────
#define BATTERY_2S_LIPO       0
#define BATTERY_3S_LIPO       1
#define BATTERY_2S_LIION      2
#define BATTERY_3S_LIION      3

// ─── Çalışma Modları ───────────────────────────────────────────
#define MODE_CONTINUOUS       0   // Sürekli açık
#define MODE_HYBRID           1   // Ölç→Portal→Uyu
#define MODE_DEEP_SLEEP       2   // Sadece ölç→uyu

// ─── Alarm eşikleri ────────────────────────────────────────────
#define DEFAULT_ALARM_WATER_PCT   15   // Su deposu kritik %
#define DEFAULT_ALARM_BAT_PCT     15   // Batarya kritik %

struct Config {
    uint16_t magic;

    // Cihaz
    char     deviceName[32];

    // Toprak nem sensörü
    uint8_t  soilSensorType;
    uint16_t soilDryValue;
    uint16_t soilWetValue;

    // Sulama eşikleri
    uint16_t minMoisture;
    uint16_t maxMoisture;
    uint16_t wateringDurationSec;

    // Güvenlik limitleri
    uint16_t maxWateringDurationSec;
    uint8_t  minBatteryPercent;
    uint8_t  minWaterLevelPercent;

    // Su seviye sensörü
    bool     waterSensorEnabled;

    // Sensör besleme kontrolü
    bool     sensorPowerControlEnabled;
    uint16_t soilPowerStabilizationMs;

    // Servo
    bool     servoEnabled;
    uint8_t  servoOpenAngle;
    uint8_t  servoCloseAngle;
    uint16_t servoMinUs;
    uint16_t servoMaxUs;

    // Batarya
    uint8_t  batteryType;
    float    batteryCalibrationFactor;

    // Ölçüm & çalışma
    uint16_t measureIntervalSec;
    bool     autoWateringEnabled;

    // ── Deep Sleep ─────────────────────────────────────────────
    uint8_t  operatingMode;            // MODE_*
    uint16_t deepSleepIntervalMin;     // Uyku süresi (dakika)
    uint16_t webPortalDurationSec;     // Hibrit modda portal süresi

    // ── Telegram ───────────────────────────────────────────────
    bool     telegramEnabled;
    char     telegramBotToken[64];
    char     telegramChatId[24];
    bool     telegramOnPump;           // Pompa başlayınca/durunca bildir
    bool     telegramOnAlarm;          // Kritik alarm
    bool     telegramOnReport;         // 12 saatlik rapor

    // ── WhatsApp (CallMeBot) ───────────────────────────────────
    bool     whatsappEnabled;
    char     whatsappPhone[20];        // +905xxxxxxxxx
    char     whatsappApiKey[32];
    bool     whatsappOnPump;
    bool     whatsappOnAlarm;
    bool     whatsappOnReport;         // 12 saatlik rapor

    // ── Alarm eşikleri ─────────────────────────────────────────
    uint8_t  alarmWaterPct;            // Bu altı = kritik su
    uint8_t  alarmBatPct;             // Bu altı = kritik batarya

    // Dolgu
    uint8_t  _reserved[16];
};

inline void setConfigDefaults(Config& cfg) {
    cfg.magic                     = CONFIG_MAGIC;
    strncpy(cfg.deviceName, "flowerpot1", sizeof(cfg.deviceName));
    cfg.soilSensorType            = SOIL_TYPE_CAPACITIVE;
    cfg.soilDryValue              = 3200;
    cfg.soilWetValue              = 1200;
    cfg.minMoisture               = 35;
    cfg.maxMoisture               = 55;
    cfg.wateringDurationSec       = 10;
    cfg.maxWateringDurationSec    = 30;
    cfg.minBatteryPercent         = 15;
    cfg.minWaterLevelPercent      = 10;
    cfg.waterSensorEnabled        = true;
    cfg.sensorPowerControlEnabled = true;
    cfg.soilPowerStabilizationMs  = 500;
    cfg.servoEnabled              = false;
    cfg.servoOpenAngle            = 90;
    cfg.servoCloseAngle           = 0;
    cfg.servoMinUs                = 500;
    cfg.servoMaxUs                = 2400;
    cfg.batteryType               = BATTERY_2S_LIPO;
    cfg.batteryCalibrationFactor  = 1.0f;
    cfg.measureIntervalSec        = 30;
    cfg.autoWateringEnabled       = true;

    cfg.operatingMode             = MODE_CONTINUOUS;
    cfg.deepSleepIntervalMin      = 5;
    cfg.webPortalDurationSec      = 30;

    cfg.telegramEnabled           = false;
    memset(cfg.telegramBotToken, 0, sizeof(cfg.telegramBotToken));
    memset(cfg.telegramChatId,   0, sizeof(cfg.telegramChatId));
    cfg.telegramOnPump            = true;
    cfg.telegramOnAlarm           = true;
    cfg.telegramOnReport          = true;

    cfg.whatsappEnabled           = false;
    memset(cfg.whatsappPhone,  0, sizeof(cfg.whatsappPhone));
    memset(cfg.whatsappApiKey, 0, sizeof(cfg.whatsappApiKey));
    cfg.whatsappOnPump            = true;
    cfg.whatsappOnAlarm           = true;
    cfg.whatsappOnReport          = true;

    cfg.alarmWaterPct             = DEFAULT_ALARM_WATER_PCT;
    cfg.alarmBatPct               = DEFAULT_ALARM_BAT_PCT;

    memset(cfg._reserved, 0, sizeof(cfg._reserved));
}
