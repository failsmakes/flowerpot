#pragma once
#include <Arduino.h>
#include "ConfigStruct.h"

class SleepManager {
public:
    static void begin();

    // Sürekli modda çağrılmaz; hibrit/deep sleep modlarında
    // ölçüm + gönderim + sulama tamamlandıktan sonra çağrılır
    static void enterSleep();

    // Uyanma sebebini logla (ESP32: wakeup reason)
    static void printWakeReason();

    // Hibrit modda portal penceresi bitti mi?
    static bool portalExpired();

    static void resetPortalTimer();

private:
    static unsigned long _portalStart;
};
