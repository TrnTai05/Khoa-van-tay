#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "config.h"

typedef void (*LenhCallback)(const JsonDocument& doc);

class MqttManager {
public:
    MqttManager();
    void begin();
    void loop();

    void datCallback(LenhCallback cb) { cbLenh = cb; }

    bool wifiOk() const { return WiFi.status() == WL_CONNECTED; }
    bool mqttOk() { return client.connected(); }
    int32_t layRssi() const { return WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0; }

    bool guiTrangThai(bool khoa, bool cuaMo, bool baoDong, bool tamKhoa, uint16_t soVt, bool fpOk);
    bool guiSuKien(const char* loai, const char* cach, int32_t id, const char* ten, const char* tb);
    bool guiCanhBao(const char* loai, const char* muc, const char* tb);
    bool guiTrangThaiThem(const char* buoc, uint16_t id, const char* ten, const char* tb);
    bool guiDsUser(const JsonDocument& doc);

private:
    WiFiClient net;
    PubSubClient client;
    LenhCallback cbLenh = nullptr;

    uint32_t lastWifi = 0;
    uint32_t lastMqtt = 0;
    bool vuaKetNoi = false;

    static MqttManager* inst;
    static void onMsg(char* topic, byte* payload, unsigned int len);
    void xuLyTin(char* topic, byte* payload, unsigned int len);

    void ketNoiWifi();
    void ketNoiMqtt();
    bool guiJson(const char* topic, const JsonDocument& doc, bool retain = false);
};
