#include "WateringController.h"
#include "ConfigManager.h"
#include <Arduino.h>

#ifdef ESP32
  #include <ESP32Servo.h>
#else
  #include <Servo.h>
#endif

// ─── Statik üyeler ─────────────────────────────────────────────
Servo          WateringController::_servo;
WateringState  WateringController::_state          = WateringState::IDLE;
unsigned long  WateringController::_wateringStart  = 0;
unsigned long  WateringController::_wateringDurationMs = 0;
unsigned long  WateringController::_cooldownEnd    = 0;
bool           WateringController::_pumpActive     = false;
uint8_t        WateringController::_soil    = 50;
uint8_t        WateringController::_water   = 100;
uint8_t        WateringController::_battery = 100;

#define COOLDOWN_MS  60000UL   // Sulama sonrası 60sn bekleme

// ─── Begin ─────────────────────────────────────────────────────
void WateringController::begin() {
    pinMode(PUMP_PIN, OUTPUT);
    digitalWrite(PUMP_PIN, LOW);

    if (ConfigManager::cfg.servoEnabled) {
        _servo.attach(SERVO_PIN,
                      ConfigManager::cfg.servoMinUs,
                      ConfigManager::cfg.servoMaxUs);
        _servoClose();
    }
    Serial.println(F("[Watering] Başlatıldı."));
}

// ─── Loop ──────────────────────────────────────────────────────
void WateringController::loop() {
    Config& cfg = ConfigManager::cfg;
    unsigned long now = millis();

    switch (_state) {
        case WateringState::IDLE:
            // Otomatik sulama kontrolü
            if (!cfg.autoWateringEnabled) break;
            if (_soil < cfg.minMoisture) {
                // Güvenlik kontrolleri
                if (_battery < cfg.minBatteryPercent) {
                    Serial.println(F("[Watering] Batarya düşük, sulama engellendi."));
                    break;
                }
                if (cfg.waterSensorEnabled && _water < cfg.minWaterLevelPercent) {
                    Serial.println(F("[Watering] Depoda su yok, sulama engellendi."));
                    break;
                }
                startWatering(0);
            }
            break;

        case WateringState::WATERING:
            // Süre doldu mu?
            if (now - _wateringStart >= _wateringDurationMs) {
                stopWatering();
            }
            // Maksimum güvenlik süresi
            if (now - _wateringStart >= (unsigned long)cfg.maxWateringDurationSec * 1000UL) {
                Serial.println(F("[Watering] Maks süre aşıldı, zorla durduruluyor!"));
                stopWatering();
            }
            break;

        case WateringState::COOLDOWN:
            if (now >= _cooldownEnd) {
                _state = WateringState::IDLE;
                Serial.println(F("[Watering] Bekleme bitti, IDLE."));
            }
            break;
    }
}

// ─── Sulama başlat ─────────────────────────────────────────────
void WateringController::startWatering(uint16_t durationSec) {
    if (_state == WateringState::WATERING) return;

    Config& cfg = ConfigManager::cfg;
    uint16_t dur = (durationSec > 0) ? durationSec : cfg.wateringDurationSec;
    dur = min(dur, cfg.maxWateringDurationSec);

    _wateringDurationMs = (unsigned long)dur * 1000UL;
    _wateringStart = millis();
    _state = WateringState::WATERING;

    _pumpOn();
    if (cfg.servoEnabled) _servoOpen();

    Serial.printf("[Watering] Sulama başladı, süre: %u sn\n", dur);
}

// ─── Sulama durdur ─────────────────────────────────────────────
void WateringController::stopWatering() {
    Config& cfg = ConfigManager::cfg;

    _pumpOff();
    if (cfg.servoEnabled) _servoClose();

    _cooldownEnd = millis() + COOLDOWN_MS;
    _state = WateringState::COOLDOWN;
    Serial.println(F("[Watering] Sulama bitti, bekleme başladı."));
}

// ─── Yardımcı ──────────────────────────────────────────────────
bool WateringController::isPumping() {
    return _pumpActive;
}

WateringState WateringController::getState() {
    return _state;
}

void WateringController::setSensorValues(uint8_t soilPct, uint8_t waterPct, uint8_t batPct) {
    _soil    = soilPct;
    _water   = waterPct;
    _battery = batPct;
}

void WateringController::_pumpOn() {
    digitalWrite(PUMP_PIN, HIGH);
    _pumpActive = true;
}

void WateringController::_pumpOff() {
    digitalWrite(PUMP_PIN, LOW);
    _pumpActive = false;
}

void WateringController::_servoOpen() {
    _servo.write(ConfigManager::cfg.servoOpenAngle);
    delay(300);
}

void WateringController::_servoClose() {
    _servo.write(ConfigManager::cfg.servoCloseAngle);
    delay(300);
}
