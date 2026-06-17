#pragma once
#include <Arduino.h>
#include "ConfigStruct.h"

// ─── Pin Tanımları ─────────────────────────────────────────────
#ifdef ESP8266
  // CD4051 kontrol pinleri
  #define MUX_S0        D5
  #define MUX_S1        D6
  #define MUX_S2        D7
  #define MUX_ADC_PIN   A0
  // CD4051 kanal eşlemeleri
  #define MUX_CH_SOIL   0
  #define MUX_CH_BAT    1
  #define MUX_CH_WATER  2
  // Sensör güç pini
  #define SOIL_POWER_PIN D3
  // Pompa
  #define PUMP_PIN       D1
  // Servo
  #define SERVO_PIN      D2
  // ADC Tam ölçek (10-bit)
  #define ADC_MAX       1023
#endif

#ifdef ESP32
  // Doğrudan ADC pinleri
  #define SOIL_ADC_PIN   34
  #define BAT_ADC_PIN    35
  #define WATER_ADC_PIN  32
  // Sensör güç pini
  #define SOIL_POWER_PIN 25
  // Pompa
  #define PUMP_PIN       26
  // Servo
  #define SERVO_PIN      27
  // ADC Tam ölçek (12-bit)
  #define ADC_MAX       4095
#endif

// ─── Batarya voltaj limitleri ──────────────────────────────────
// 2S LiPo: 6.4V (0%) .. 8.4V (100%)
#define BAT_2S_MIN_V    6.4f
#define BAT_2S_MAX_V    8.4f
// 3S LiPo: 9.6V (0%) .. 12.6V (100%)
#define BAT_3S_MIN_V    9.6f
#define BAT_3S_MAX_V   12.6f
// 2S Li-Ion: 6.0V .. 8.4V
#define BAT_2S_ION_MIN  6.0f
#define BAT_2S_ION_MAX  8.4f
// 3S Li-Ion: 9.0V .. 12.6V
#define BAT_3S_ION_MIN  9.0f
#define BAT_3S_ION_MAX 12.6f

// ADC voltaj bölücü oranı (R1=100k, R2=10k → oran=11)
#define BAT_DIVIDER_RATIO  11.0f
// ESP8266 ADC referans voltajı (3.3V → 1.0V max)
#ifdef ESP8266
  #define ADC_VREF  1.0f
#else
  #define ADC_VREF  3.3f
#endif

class AnalogManager {
public:
    static void begin();

    // Ham ADC okumaları
    static uint16_t readSoilRaw();
    static uint16_t readBatteryRaw();
    static uint16_t readWaterRaw();

    // Hesaplanmış değerler
    static uint8_t  getSoilPercent();
    static float    getBatteryVoltage();
    static uint8_t  getBatteryPercent();
    static uint8_t  getWaterPercent();

private:
#ifdef ESP8266
    static uint16_t readMux(uint8_t channel);
#endif
    static uint16_t _avgRead(uint8_t pin, uint8_t samples = 10);

    static Config* _cfg;
};
