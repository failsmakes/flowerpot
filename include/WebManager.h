#pragma once
#include <Arduino.h>

#ifdef ESP8266
  #include <ESPAsyncWebServer.h>
#else
  #include <ESPAsyncWebServer.h>
#endif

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
    static AsyncWebServer _server;
    static SensorData     _data;

    static void _setupRoutes();
    static String _buildStatusJson();
    static String _buildIndexHtml();
};
