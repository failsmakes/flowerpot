#pragma once
#include <Arduino.h>

// Bildirim tipleri
enum class NotifyEvent {
    PUMP_ON,          // Sulama başladı
    PUMP_OFF,         // Sulama bitti
    ALARM_SOIL_LOW,   // Nem kritik düşük
    ALARM_SOIL_HIGH,  // Nem kritik yüksek
    ALARM_WATER,      // Su deposu kritik
    ALARM_BATTERY,    // Batarya kritik
    REPORT_12H        // 12 saatlik rapor
};

struct NotifyPayload {
    uint8_t soilPct;
    uint8_t waterPct;
    float   batV;
    uint8_t batPct;
};

class NotifyManager {
public:
    static void begin();
    static void loop();   // 12h rapor zamanlayıcısı için

    static void send(NotifyEvent event, const NotifyPayload& data);

private:
    static unsigned long _lastReport;

    static String _buildMessage(NotifyEvent event, const NotifyPayload& data);

    static void _sendTelegram(const String& msg);
    static void _sendWhatsApp(const String& msg);

    // HTTP GET yardımcısı
    static bool _httpGet(const String& url);
};
