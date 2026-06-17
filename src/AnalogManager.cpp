#include "AnalogManager.h"
#include "ConfigManager.h"
#include <Arduino.h>

Config* AnalogManager::_cfg = &ConfigManager::cfg;

// ─── Begin ─────────────────────────────────────────────────────
void AnalogManager::begin() {
#ifdef ESP8266
    pinMode(MUX_S0, OUTPUT);
    pinMode(MUX_S1, OUTPUT);
    pinMode(MUX_S2, OUTPUT);
#endif
    if (_cfg->sensorPowerControlEnabled) {
        pinMode(SOIL_POWER_PIN, OUTPUT);
        digitalWrite(SOIL_POWER_PIN, LOW);
    }
    Serial.println(F("[Analog] Başlatıldı."));
}

// ─── Ortalama ADC okuma ─────────────────────────────────────────
uint16_t AnalogManager::_avgRead(uint8_t pin, uint8_t samples) {
    uint32_t sum = 0;
    for (uint8_t i = 0; i < samples; i++) {
        sum += analogRead(pin);
        delay(2);
    }
    return (uint16_t)(sum / samples);
}

// ─── ESP8266: CD4051 MUX ───────────────────────────────────────
#ifdef ESP8266
uint16_t AnalogManager::readMux(uint8_t channel) {
    digitalWrite(MUX_S0, (channel & 0x01));
    digitalWrite(MUX_S1, (channel >> 1) & 0x01);
    digitalWrite(MUX_S2, (channel >> 2) & 0x01);
    delay(5);  // MUX settling time
    return _avgRead(MUX_ADC_PIN);
}
#endif

// ─── Ham okumalar ──────────────────────────────────────────────
uint16_t AnalogManager::readSoilRaw() {
    if (_cfg->sensorPowerControlEnabled) {
        digitalWrite(SOIL_POWER_PIN, HIGH);
        delay(_cfg->soilPowerStabilizationMs);
    }

    uint16_t val;
#ifdef ESP8266
    val = readMux(MUX_CH_SOIL);
#else
    val = _avgRead(SOIL_ADC_PIN);
#endif

    if (_cfg->sensorPowerControlEnabled) {
        digitalWrite(SOIL_POWER_PIN, LOW);
    }
    return val;
}

uint16_t AnalogManager::readBatteryRaw() {
#ifdef ESP8266
    return readMux(MUX_CH_BAT);
#else
    return _avgRead(BAT_ADC_PIN);
#endif
}

uint16_t AnalogManager::readWaterRaw() {
    if (!_cfg->waterSensorEnabled) return 0;
#ifdef ESP8266
    return readMux(MUX_CH_WATER);
#else
    return _avgRead(WATER_ADC_PIN);
#endif
}

// ─── Hesaplanmış değerler ──────────────────────────────────────
uint8_t AnalogManager::getSoilPercent() {
    uint16_t raw = readSoilRaw();
    uint16_t dryVal = _cfg->soilDryValue;
    uint16_t wetVal = _cfg->soilWetValue;

    // Capacitive: kuru=yüksek, ıslak=düşük → ters çevir
    if (_cfg->soilSensorType == SOIL_TYPE_CAPACITIVE) {
        raw = constrain(raw, wetVal, dryVal);
        return (uint8_t)map(raw, dryVal, wetVal, 0, 100);
    } else {
        // Resistive: kuru=düşük, ıslak=yüksek
        raw = constrain(raw, dryVal, wetVal);
        return (uint8_t)map(raw, dryVal, wetVal, 0, 100);
    }
}

float AnalogManager::getBatteryVoltage() {
    uint16_t raw = readBatteryRaw();
    float vAdc = ((float)raw / ADC_MAX) * ADC_VREF;
    float vBat = vAdc * BAT_DIVIDER_RATIO * _cfg->batteryCalibrationFactor;
    return vBat;
}

uint8_t AnalogManager::getBatteryPercent() {
    float v = getBatteryVoltage();
    float vMin, vMax;

    switch (_cfg->batteryType) {
        case BATTERY_2S_LIPO:   vMin = BAT_2S_MIN_V;  vMax = BAT_2S_MAX_V;  break;
        case BATTERY_3S_LIPO:   vMin = BAT_3S_MIN_V;  vMax = BAT_3S_MAX_V;  break;
        case BATTERY_2S_LIION:  vMin = BAT_2S_ION_MIN; vMax = BAT_2S_ION_MAX; break;
        case BATTERY_3S_LIION:  vMin = BAT_3S_ION_MIN; vMax = BAT_3S_ION_MAX; break;
        default:                vMin = BAT_2S_MIN_V;  vMax = BAT_2S_MAX_V;
    }

    v = constrain(v, vMin, vMax);
    return (uint8_t)(((v - vMin) / (vMax - vMin)) * 100.0f);
}

uint8_t AnalogManager::getWaterPercent() {
    if (!_cfg->waterSensorEnabled) return 100; // sensör yoksa dolu say
    uint16_t raw = readWaterRaw();
    // ZP7510: boş=düşük ADC, dolu=yüksek ADC
    raw = constrain(raw, 0, ADC_MAX);
    return (uint8_t)map(raw, 0, ADC_MAX, 0, 100);
}
