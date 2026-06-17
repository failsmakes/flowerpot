#pragma once
// ─── Minimal WiFi Setup ────────────────────────────────────────
// WiFiManager kütüphanesini KULLANMAZ.
// ESP8266WebServer.h'yi include etmez → enum çakışması yok.
// ESPAsyncWebServer üzerinde kendi AP portalını kurar.
// EEPROM'daki Config.deviceName, ve ayrıca NVS/EEPROM'a
// kaydettiğimiz WiFi kimlik bilgilerini okur.
// Bağlanamazsa AsyncWebServer AP portalı açar.
#include <Arduino.h>

struct WiFiCredentials {
    char ssid    [64];
    char password[64];
    char mqttHost[32];
    char mqttPort[6];
    char mqttUser[32];
    char mqttPass[32];
    char deviceName[32];
    uint16_t magic;   // 0xAB01 = geçerli
};

class WiFiSetup {
public:
    // WiFi kimlik bilgilerini döndür (EEPROM'dan veya AP portalından)
    static bool begin(WiFiCredentials& out);

    // Sadece EEPROM'a kaydet (portal form submit'i için)
    static void saveCredentials(const WiFiCredentials& creds);

    // Kayıtlı bilgileri sil
    static void clearCredentials();

private:
    static bool _loadCredentials(WiFiCredentials& creds);
    static bool _tryConnect(const WiFiCredentials& creds, uint8_t retries = 20);
    static bool _runCaptivePortal(WiFiCredentials& out);
};
