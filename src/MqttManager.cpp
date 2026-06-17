#include "MqttManager.h"
#include "ConfigManager.h"
#include "WateringController.h"
#include <ArduinoJson.h>

// ─── Statik üyeler ─────────────────────────────────────────────
WiFiClient   MqttManager::_wifiClient;
PubSubClient MqttManager::_client(_wifiClient);
char         MqttManager::_mqttUser[32] = "";
char         MqttManager::_mqttPass[32] = "";

// ─── Yardımcı topic üreticileri ────────────────────────────────
String MqttManager::_stateTopic(const char* sub) {
    return String(ConfigManager::cfg.deviceName) + "/state/" + sub;
}
String MqttManager::_configTopic(const char* sub) {
    return String(ConfigManager::cfg.deviceName) + "/config/" + sub;
}
String MqttManager::_commandTopic(const char* sub) {
    return String(ConfigManager::cfg.deviceName) + "/command/" + sub;
}
String MqttManager::_discoveryTopic(const char* component, const char* objectId) {
    return String("homeassistant/") + component + "/" +
           ConfigManager::cfg.deviceName + "/" + objectId + "/config";
}

// ─── Begin ─────────────────────────────────────────────────────
void MqttManager::begin(const char* server, uint16_t port,
                         const char* user, const char* pass) {
    strncpy(_mqttUser, user, sizeof(_mqttUser));
    strncpy(_mqttPass, pass, sizeof(_mqttPass));
    _client.setServer(server, port);
    _client.setCallback(_callback);
    _client.setKeepAlive(60);
    _client.setBufferSize(1024);
    Serial.printf("[MQTT] Sunucu: %s:%u\n", server, port);
}

// ─── Loop ──────────────────────────────────────────────────────
void MqttManager::loop() {
    if (!_client.connected()) {
        _reconnect();
    }
    _client.loop();
}

bool MqttManager::connected() {
    return _client.connected();
}

// ─── Yeniden bağlan ────────────────────────────────────────────
void MqttManager::_reconnect() {
    static unsigned long lastAttempt = 0;
    if (millis() - lastAttempt < 5000) return;
    lastAttempt = millis();

    Serial.print(F("[MQTT] Bağlanıyor... "));
    String clientId = String(ConfigManager::cfg.deviceName) + "-" +
                      String(random(0xFFFF), HEX);

    // LWT (Last Will Testament)
    String lwtTopic = _stateTopic("online");
    bool ok = _client.connect(clientId.c_str(),
                              _mqttUser, _mqttPass,
                              lwtTopic.c_str(), 0, true, "false");
    if (ok) {
        Serial.println(F("bağlandı."));
        _client.publish(lwtTopic.c_str(), "true", true);
        subscribe();
        publishDiscovery();
    } else {
        Serial.printf("hata: %d\n", _client.state());
    }
}

// ─── Subscribe ─────────────────────────────────────────────────
void MqttManager::subscribe() {
    _client.subscribe(_configTopic("min").c_str());
    _client.subscribe(_configTopic("max").c_str());
    _client.subscribe(_configTopic("duration").c_str());
    _client.subscribe(_commandTopic("water").c_str());
    _client.subscribe(_commandTopic("restart").c_str());
    _client.subscribe(_commandTopic("auto").c_str());
    Serial.println(F("[MQTT] Topic'ler subscribe edildi."));
}

// ─── Callback ──────────────────────────────────────────────────
void MqttManager::_callback(char* topic, byte* payload, unsigned int length) {
    payload[length] = '\0';
    String topicStr(topic);
    String value((char*)payload);
    Config& cfg = ConfigManager::cfg;

    Serial.printf("[MQTT] Gelen: %s = %s\n", topic, value.c_str());

    if (topicStr == _configTopic("min")) {
        cfg.minMoisture = (uint16_t)value.toInt();
        ConfigManager::save();
    } else if (topicStr == _configTopic("max")) {
        cfg.maxMoisture = (uint16_t)value.toInt();
        ConfigManager::save();
    } else if (topicStr == _configTopic("duration")) {
        cfg.wateringDurationSec = (uint16_t)value.toInt();
        ConfigManager::save();
    } else if (topicStr == _commandTopic("water")) {
        if (value == "ON" || value == "1" || value == "true") {
            WateringController::startWatering(0);
        } else {
            WateringController::stopWatering();
        }
    } else if (topicStr == _commandTopic("auto")) {
        cfg.autoWateringEnabled = (value == "ON" || value == "1" || value == "true");
        ConfigManager::save();
    } else if (topicStr == _commandTopic("restart")) {
        Serial.println(F("[MQTT] Yeniden başlatma komutu alındı."));
        delay(500);
        ESP.restart();
    }
}

// ─── Durum yayınla ─────────────────────────────────────────────
void MqttManager::publishState(uint8_t soil, uint8_t water, float batV,
                                uint8_t batPct, int8_t rssi, bool pump) {
    if (!_client.connected()) return;

    _client.publish(_stateTopic("soil").c_str(),    String(soil).c_str(),   true);
    _client.publish(_stateTopic("water").c_str(),   String(water).c_str(),  true);
    _client.publish(_stateTopic("battery_v").c_str(),String(batV, 2).c_str(), true);
    _client.publish(_stateTopic("battery_pct").c_str(), String(batPct).c_str(), true);
    _client.publish(_stateTopic("rssi").c_str(),    String(rssi).c_str(),   true);
    _client.publish(_stateTopic("pump").c_str(),    pump ? "ON" : "OFF",    true);
    _client.publish(_stateTopic("auto").c_str(),
                    ConfigManager::cfg.autoWateringEnabled ? "ON" : "OFF", true);
}

// ─── HA Discovery ──────────────────────────────────────────────
void MqttManager::publishDiscovery() {
    const char* name = ConfigManager::cfg.deviceName;
    JsonDocument doc;

    // Cihaz bilgisi (ortak)
    auto makeDevice = [&](JsonDocument& d) {
        JsonObject dev = d["device"].to<JsonObject>();
        dev["identifiers"][0] = name;
        dev["name"]           = name;
        dev["manufacturer"]   = "FlowerPot DIY";
        dev["model"]          = "v1.0";
#ifdef ESP8266
        dev["hw_version"]     = "ESP8266";
#else
        dev["hw_version"]     = "ESP32";
#endif
    };

    // Helper: sensör yayınla
    auto publishSensor = [&](const char* objId, const char* friendlyName,
                              const char* unit, const char* devClass,
                              const char* stateTopic) {
        doc.clear();
        doc["name"]              = friendlyName;
        doc["unique_id"]         = String(name) + "_" + objId;
        doc["state_topic"]       = stateTopic;
        if (unit)     doc["unit_of_measurement"] = unit;
        if (devClass) doc["device_class"]         = devClass;
        doc["expire_after"]      = 300;
        makeDevice(doc);

        String payload;
        serializeJson(doc, payload);
        String topic = _discoveryTopic("sensor", objId);
        _client.publish(topic.c_str(), payload.c_str(), true);
    };

    // ── Sensörler ──────────────────────────────────────────────
    publishSensor("soil_moisture",   "Toprak Nemi",        "%",  "moisture",
                  _stateTopic("soil").c_str());
    publishSensor("water_level",     "Su Deposu",          "%",  nullptr,
                  _stateTopic("water").c_str());
    publishSensor("battery_voltage", "Batarya Voltajı",    "V",  "voltage",
                  _stateTopic("battery_v").c_str());
    publishSensor("battery_percent", "Batarya",            "%",  "battery",
                  _stateTopic("battery_pct").c_str());
    publishSensor("wifi_rssi",       "WiFi RSSI",          "dBm","signal_strength",
                  _stateTopic("rssi").c_str());

    // ── Switch: Otomatik sulama ────────────────────────────────
    {
        doc.clear();
        doc["name"]             = "Otomatik Sulama";
        doc["unique_id"]        = String(name) + "_auto_watering";
        doc["state_topic"]      = _stateTopic("auto");
        doc["command_topic"]    = _commandTopic("auto");
        doc["payload_on"]       = "ON";
        doc["payload_off"]      = "OFF";
        makeDevice(doc);
        String payload; serializeJson(doc, payload);
        _client.publish(_discoveryTopic("switch","auto_watering").c_str(),
                        payload.c_str(), true);
    }

    // ── Switch: Pompa durumu ───────────────────────────────────
    {
        doc.clear();
        doc["name"]             = "Pompa";
        doc["unique_id"]        = String(name) + "_pump";
        doc["state_topic"]      = _stateTopic("pump");
        doc["command_topic"]    = _commandTopic("water");
        doc["payload_on"]       = "ON";
        doc["payload_off"]      = "OFF";
        doc["device_class"]     = "switch";
        makeDevice(doc);
        String payload; serializeJson(doc, payload);
        _client.publish(_discoveryTopic("switch","pump").c_str(),
                        payload.c_str(), true);
    }

    // ── Button: Manuel sulama ──────────────────────────────────
    {
        doc.clear();
        doc["name"]             = "Manuel Sulama";
        doc["unique_id"]        = String(name) + "_water_now";
        doc["command_topic"]    = _commandTopic("water");
        doc["payload_press"]    = "ON";
        doc["device_class"]     = "update";
        makeDevice(doc);
        String payload; serializeJson(doc, payload);
        _client.publish(_discoveryTopic("button","water_now").c_str(),
                        payload.c_str(), true);
    }

    // ── Button: Yeniden başlat ─────────────────────────────────
    {
        doc.clear();
        doc["name"]             = "Yeniden Başlat";
        doc["unique_id"]        = String(name) + "_restart";
        doc["command_topic"]    = _commandTopic("restart");
        doc["payload_press"]    = "RESTART";
        doc["device_class"]     = "restart";
        makeDevice(doc);
        String payload; serializeJson(doc, payload);
        _client.publish(_discoveryTopic("button","restart").c_str(),
                        payload.c_str(), true);
    }

    // ── Number: Nem alt limiti ─────────────────────────────────
    {
        doc.clear();
        doc["name"]             = "Nem Alt Limiti";
        doc["unique_id"]        = String(name) + "_min_moisture";
        doc["command_topic"]    = _configTopic("min");
        doc["state_topic"]      = _configTopic("min");
        doc["min"]              = 0;
        doc["max"]              = 100;
        doc["step"]             = 1;
        doc["unit_of_measurement"] = "%";
        makeDevice(doc);
        String payload; serializeJson(doc, payload);
        _client.publish(_discoveryTopic("number","min_moisture").c_str(),
                        payload.c_str(), true);
        // Mevcut değeri yayınla
        _client.publish(_configTopic("min").c_str(),
                        String(ConfigManager::cfg.minMoisture).c_str(), true);
    }

    // ── Number: Nem üst limiti ─────────────────────────────────
    {
        doc.clear();
        doc["name"]             = "Nem Üst Limiti";
        doc["unique_id"]        = String(name) + "_max_moisture";
        doc["command_topic"]    = _configTopic("max");
        doc["state_topic"]      = _configTopic("max");
        doc["min"]              = 0;
        doc["max"]              = 100;
        doc["step"]             = 1;
        doc["unit_of_measurement"] = "%";
        makeDevice(doc);
        String payload; serializeJson(doc, payload);
        _client.publish(_discoveryTopic("number","max_moisture").c_str(),
                        payload.c_str(), true);
        _client.publish(_configTopic("max").c_str(),
                        String(ConfigManager::cfg.maxMoisture).c_str(), true);
    }

    // ── Number: Sulama süresi ──────────────────────────────────
    {
        doc.clear();
        doc["name"]             = "Sulama Süresi";
        doc["unique_id"]        = String(name) + "_watering_duration";
        doc["command_topic"]    = _configTopic("duration");
        doc["state_topic"]      = _configTopic("duration");
        doc["min"]              = 1;
        doc["max"]              = 60;
        doc["step"]             = 1;
        doc["unit_of_measurement"] = "s";
        makeDevice(doc);
        String payload; serializeJson(doc, payload);
        _client.publish(_discoveryTopic("number","watering_duration").c_str(),
                        payload.c_str(), true);
        _client.publish(_configTopic("duration").c_str(),
                        String(ConfigManager::cfg.wateringDurationSec).c_str(), true);
    }

    Serial.println(F("[MQTT] HA Discovery yayınlandı."));
}
