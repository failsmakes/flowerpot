#include "NotifyManager.h"
#include "ConfigManager.h"

#ifdef ESP8266
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <WiFiClientSecureBearSSL.h>
#else
  #include <WiFi.h>
  #include <HTTPClient.h>
  #include <WiFiClientSecure.h>
#endif

unsigned long NotifyManager::_lastReport = 0;

// ─── Begin ─────────────────────────────────────────────────────
void NotifyManager::begin() {
    // 12h rapor için başlangıç zamanını şimdiye al
    // (boot'ta rapor göndermemek için)
    _lastReport = millis();
    Serial.println(F("[Notify] Başlatıldı."));
}

// ─── Loop: 12h rapor ──────────────────────────────────────────
void NotifyManager::loop() {
    // Sadece continuous modda 12h rapor — deep sleep modunda
    // her uyanışta zaten ölçüm yapılıyor, rapor mantığı main'de
    unsigned long now = millis();
    unsigned long interval = 12UL * 3600UL * 1000UL; // 12 saat ms

    if (_lastReport == 0) {
        _lastReport = now;
        return;
    }

    if (now - _lastReport >= interval) {
        _lastReport = now;
        // main.cpp'den veri inject edilecek, burada placeholder
        // Gerçek veri send(REPORT_12H, payload) ile gelir
        Serial.println(F("[Notify] 12h rapor tetiklendi (loop)."));
    }
}

// ─── Mesaj oluştur ─────────────────────────────────────────────
String NotifyManager::_buildMessage(NotifyEvent event, const NotifyPayload& d) {
    Config& cfg = ConfigManager::cfg;
    String  dev = String(cfg.deviceName);
    String  sensor = "\n\n🌱 Nem: " + String(d.soilPct) + "%" +
                     "\n💧 Su Deposu: " + String(d.waterPct) + "%" +
                     "\n🔋 Batarya: " + String(d.batPct) + "% (" +
                     String(d.batV, 2) + "V)";

    switch (event) {
        case NotifyEvent::PUMP_ON:
            return "✅ [" + dev + "] Sulama BAŞLADI" + sensor;

        case NotifyEvent::PUMP_OFF:
            return "⏹ [" + dev + "] Sulama BİTTİ" + sensor;

        case NotifyEvent::ALARM_SOIL_LOW:
            return "🚨 ALARM [" + dev + "] Toprak nemi çok DÜŞÜK!\n"
                   "Eşik: %" + String(cfg.minMoisture) + sensor;

        case NotifyEvent::ALARM_SOIL_HIGH:
            return "🚨 ALARM [" + dev + "] Toprak nemi çok YÜKSEK!\n"
                   "Eşik: %" + String(cfg.maxMoisture) + sensor;

        case NotifyEvent::ALARM_WATER:
            return "🚨 ALARM [" + dev + "] Su deposu KRİTİK SEVİYEDE!\n"
                   "Eşik: %" + String(cfg.alarmWaterPct) + sensor;

        case NotifyEvent::ALARM_BATTERY:
            return "🚨 ALARM [" + dev + "] Batarya KRİTİK SEVİYEDE!\n"
                   "Eşik: %" + String(cfg.alarmBatPct) + sensor;

        case NotifyEvent::REPORT_12H:
            return "📊 [" + dev + "] 12 Saatlik Rapor" + sensor;

        default:
            return "[" + dev + "] Bildirim";
    }
}

// ─── Ana send fonksiyonu ───────────────────────────────────────
void NotifyManager::send(NotifyEvent event, const NotifyPayload& data) {
    Config& cfg = ConfigManager::cfg;
    String  msg = _buildMessage(event, data);

    // Hangi event, hangi kanallar?
    bool doTelegram  = false;
    bool doWhatsApp  = false;

    switch (event) {
        case NotifyEvent::PUMP_ON:
        case NotifyEvent::PUMP_OFF:
            doTelegram  = cfg.telegramEnabled  && cfg.telegramOnPump;
            doWhatsApp  = cfg.whatsappEnabled  && cfg.whatsappOnPump;
            break;
        case NotifyEvent::ALARM_SOIL_LOW:
        case NotifyEvent::ALARM_SOIL_HIGH:
        case NotifyEvent::ALARM_WATER:
        case NotifyEvent::ALARM_BATTERY:
            doTelegram  = cfg.telegramEnabled  && cfg.telegramOnAlarm;
            doWhatsApp  = cfg.whatsappEnabled  && cfg.whatsappOnAlarm;
            break;
        case NotifyEvent::REPORT_12H:
            doTelegram  = cfg.telegramEnabled  && cfg.telegramOnReport;
            doWhatsApp  = cfg.whatsappEnabled  && cfg.whatsappOnReport;
            break;
    }

    if (doTelegram)  _sendTelegram(msg);
    if (doWhatsApp)  _sendWhatsApp(msg);
}

// ─── HTTPS GET yardımcısı ──────────────────────────────────────
bool NotifyManager::_httpGet(const String& url) {
    bool ok = false;
#ifdef ESP8266
    BearSSL::WiFiClientSecure client;
    client.setInsecure();          // Sertifika doğrulamasını atla
    HTTPClient http;
    http.begin(client, url);
#else
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.begin(client, url);
#endif
    http.setTimeout(8000);
    int code = http.GET();
    if (code > 0) {
        Serial.printf("[Notify] HTTP %d\n", code);
        ok = (code == 200);
    } else {
        Serial.printf("[Notify] HTTP hata: %s\n", http.errorToString(code).c_str());
    }
    http.end();
    return ok;
}

// ─── Telegram ──────────────────────────────────────────────────
void NotifyManager::_sendTelegram(const String& msg) {
    Config& cfg = ConfigManager::cfg;
    if (strlen(cfg.telegramBotToken) < 10 || strlen(cfg.telegramChatId) < 3) {
        Serial.println(F("[Notify] Telegram: token/chatId eksik."));
        return;
    }

    // Mesajı URL encode et (basit)
    String encoded = msg;
    encoded.replace(" ", "%20");
    encoded.replace("\n", "%0A");
    encoded.replace("!", "%21");
    encoded.replace("#", "%23");
    encoded.replace("&", "%26");
    encoded.replace(":", "%3A");
    encoded.replace("/", "%2F");

    String url = "https://api.telegram.org/bot" +
                 String(cfg.telegramBotToken) +
                 "/sendMessage?chat_id=" +
                 String(cfg.telegramChatId) +
                 "&text=" + encoded +
                 "&parse_mode=HTML";

    Serial.print(F("[Notify] Telegram gönderiliyor... "));
    _httpGet(url) ? Serial.println(F("OK")) : Serial.println(F("HATA"));
}

// ─── WhatsApp (CallMeBot) ──────────────────────────────────────
void NotifyManager::_sendWhatsApp(const String& msg) {
    Config& cfg = ConfigManager::cfg;
    if (strlen(cfg.whatsappPhone) < 8 || strlen(cfg.whatsappApiKey) < 4) {
        Serial.println(F("[Notify] WhatsApp: telefon/apikey eksik."));
        return;
    }

    // Mesajı URL encode et
    String encoded = msg;
    encoded.replace(" ", "%20");
    encoded.replace("\n", "%0A");
    encoded.replace("+", "%2B");
    encoded.replace("!", "%21");
    encoded.replace("#", "%23");
    encoded.replace("&", "%26");
    encoded.replace(":", "%3A");
    encoded.replace("/", "%2F");
    encoded.replace("🌱", "");
    encoded.replace("💧", "");
    encoded.replace("🔋", "");
    encoded.replace("🚨", "");
    encoded.replace("✅", "");
    encoded.replace("⏹", "");
    encoded.replace("📊", "");

    String url = "https://api.callmebot.com/whatsapp.php?phone=" +
                 String(cfg.whatsappPhone) +
                 "&text=" + encoded +
                 "&apikey=" + String(cfg.whatsappApiKey);

    Serial.print(F("[Notify] WhatsApp gönderiliyor... "));
    _httpGet(url) ? Serial.println(F("OK")) : Serial.println(F("HATA"));
}
