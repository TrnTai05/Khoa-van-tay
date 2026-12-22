#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "config.h"

using CommandCallback = void (*)(const JsonDocument& doc);

class MqttManager {
public:
    MqttManager();
    void begin();
    void loop();

    void setCommandCallback(CommandCallback cb) { _commandCallback = cb; }

    bool isWifiConnected() const { return WiFi.status() == WL_CONNECTED; }
    bool isMqttConnected() { return _mqtt.connected(); }
    int32_t getRssi() const { return WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0; }

    bool publishStatus(bool locked, bool doorOpen, bool alarm, bool lockout,
                       uint16_t fingerCount, bool fpReady);
    bool publishEvent(const char* eventType, const char* method,
                      int32_t userId, const char* userName, const char* message);
    bool publishAlert(const char* alertType, const char* severity, const char* message);
    bool publishEnrollStatus(const char* step, uint16_t id, const char* name, const char* message);
    bool publishUsers(const JsonDocument& usersDoc);

private:
    WiFiClient _wifiClient;
    PubSubClient _mqtt;
    CommandCallback _commandCallback = nullptr;

    uint32_t _lastWifiAttemptMs = 0;
    uint32_t _lastMqttAttemptMs = 0;
    bool _justConnected = false;

    static MqttManager* s_instance;
    static void mqttCallbackTrampoline(char* topic, byte* payload, unsigned int length);
    void handleMessage(char* topic, byte* payload, unsigned int length);

    void ensureWifi();
    void ensureMqtt();
    bool publishJson(const char* topic, const JsonDocument& doc, bool retained = false);
};
