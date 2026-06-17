#pragma once
// ESPAsyncWebServer.h BURAYA include edilmiyor — enum çakışması yaratır.
// Sadece WebManager.cpp içinde include edilir.
#include <Arduino.h>
#include "NotifyManager.h"

// Forward declaration — tam tip .cpp'de bilinir
class AsyncWebServer;

struct SensorData {
    uint8_t soilPercent;
    uint8_t waterPercent;
    float   batteryVoltage;
    uint8_t batteryPercent;
    int8_t  rssi;
    bool    pumpActive;
    bool    autoWatering;
};

class WebManager {
public:
    static void begin();
    static void updateSensorData(const SensorData& data);

private:
    // Pointer kullanıyoruz — tam tip .cpp'de
    static AsyncWebServer* _server;
    static SensorData      _data;

    static void   _setupRoutes();
    static String _buildStatusJson();
    static String _buildIndexHtml();
};
