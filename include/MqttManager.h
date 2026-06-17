#pragma once
#include <Arduino.h>
#include <PubSubClient.h>

#ifdef ESP8266
  #include <ESP8266WiFi.h>
#else
  #include <WiFi.h>
#endif

class MqttManager {
public:
    static void begin(const char* server, uint16_t port,
                      const char* user, const char* pass);
    static void loop();
    static bool connected();

    // Sensör değerlerini yayınla
    static void publishState(uint8_t soil, uint8_t water, float batV,
                             uint8_t batPct, int8_t rssi, bool pump);

    // Home Assistant MQTT Discovery
    static void publishDiscovery();

    // Config konusunu dinle
    static void subscribe();

private:
    static WiFiClient   _wifiClient;
    static PubSubClient _client;

    static char _mqttUser[32];
    static char _mqttPass[32];

    static void _callback(char* topic, byte* payload, unsigned int length);
    static void _reconnect();

    // Topic yardımcıları
    static String _stateTopic(const char* sub);
    static String _configTopic(const char* sub);
    static String _commandTopic(const char* sub);
    static String _discoveryTopic(const char* component,
                                  const char* objectId);
};
