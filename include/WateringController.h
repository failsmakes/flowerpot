#pragma once
#include <Arduino.h>
#include "ConfigStruct.h"

#ifdef ESP32
  #include <ESP32Servo.h>
#else
  #include <Servo.h>
#endif

enum class WateringState {
    IDLE,
    WATERING,
    COOLDOWN
};

class WateringController {
public:
    static void begin();
    static void loop();

    // Manuel sulama başlat (saniye, 0 = config değeri)
    static void startWatering(uint16_t durationSec = 0);
    static void stopWatering();

    static bool      isPumping();
    static WateringState getState();

    // Dışarıdan sensör değerlerini besle
    static void      setSensorValues(uint8_t soilPct, uint8_t waterPct, uint8_t batPct);

private:
    static Servo         _servo;
    static WateringState _state;
    static unsigned long _wateringStart;
    static unsigned long _wateringDurationMs;
    static unsigned long _cooldownEnd;
    static bool          _pumpActive;

    static uint8_t _soil;
    static uint8_t _water;
    static uint8_t _battery;

    static void _pumpOn();
    static void _pumpOff();
    static void _servoOpen();
    static void _servoClose();
};
