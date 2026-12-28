#include "MqttManager.h"

MqttManager* MqttManager::inst = nullptr;

MqttManager::MqttManager()
    : client(net) {
    inst = this;
}

void MqttManager::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    net.setTimeout(2);
    client.setServer(MQTT_SERVER, MQTT_PORT);
    client.setBufferSize(2048);
    client.setCallback(onMsg);

    if (strcmp(WIFI_SSID, "YOUR_WIFI_SSID") == 0 || strlen(WIFI_SSID) == 0) {
        Serial.println("Chua cau hinh WiFi trong secrets.h");
    } else {
        ketNoiWifi();
    }
}

void MqttManager::ketNoiWifi() {
    if (strcmp(WIFI_SSID, "YOUR_WIFI_SSID") == 0 || strlen(WIFI_SSID) == 0) return;
    if (WiFi.status() == WL_CONNECTED) return;

    uint32_t now = millis();
    if (lastWifi == 0 || (now - lastWifi) >= WIFI_RETRY_MS) {
        lastWifi = now;
        Serial.printf("Ket noi WiFi %s\n", WIFI_SSID);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
}

void MqttManager::ketNoiMqtt() {
    if (WiFi.status() != WL_CONNECTED || client.connected()) return;

    uint32_t now = millis();
    if (lastMqtt == 0 || (now - lastMqtt) >= MQTT_RETRY_MS) {
        lastMqtt = now;

        String cid = "esp32-khoa-" + String((uint32_t)ESP.getEfuseMac(), HEX);
        const char* user = (strlen(MQTT_USER) > 0) ? MQTT_USER : nullptr;
        const char* pass = (strlen(MQTT_PASS) > 0) ? MQTT_PASS : nullptr;

        Serial.printf("Ket noi MQTT %s:%u\n", MQTT_SERVER, MQTT_PORT);
        if (client.connect(cid.c_str(), user, pass, TOPIC_STATUS, 1, true, "{\"online\":false}")) {
            Serial.println("MQTT ok");
            client.subscribe(TOPIC_COMMAND);
            vuaKetNoi = true;
        } else {
            Serial.printf("MQTT loi rc=%d\n", client.state());
        }
    }
}

void MqttManager::loop() {
    ketNoiWifi();
    if (WiFi.status() == WL_CONNECTED) {
        if (!client.connected()) ketNoiMqtt();
        else client.loop();
    }

    if (vuaKetNoi) {
        vuaKetNoi = false;
        if (cbLenh) {
            JsonDocument doc;
            doc["cmd"] = "sync";
            cbLenh(doc);
        }
    }
}

void MqttManager::onMsg(char* topic, byte* payload, unsigned int len) {
    if (inst) inst->xuLyTin(topic, payload, len);
}

void MqttManager::xuLyTin(char* topic, byte* payload, unsigned int len) {
    if (strcmp(topic, TOPIC_COMMAND) != 0) return;

    JsonDocument doc;
    if (deserializeJson(doc, payload, len)) {
        Serial.println("Loi JSON command");
        return;
    }

    if (cbLenh) cbLenh(doc);
}

bool MqttManager::guiJson(const char* topic, const JsonDocument& doc, bool retain) {
    if (!client.connected()) return false;
    String out;
    serializeJson(doc, out);
    return client.publish(topic, out.c_str(), retain);
}

bool MqttManager::guiTrangThai(bool khoa, bool cuaMo, bool baoDong, bool tamKhoa, uint16_t soVt, bool fpOk) {
    JsonDocument doc;
    doc["online"] = true;
    doc["locked"] = khoa;
    doc["door_open"] = cuaMo;
    doc["alarm"] = baoDong;
    doc["lockout"] = tamKhoa;
    doc["wifi_rssi"] = layRssi();
    doc["finger_count"] = soVt;
    doc["fp_ready"] = fpOk;
    return guiJson(TOPIC_STATUS, doc, true);
}

bool MqttManager::guiSuKien(const char* loai, const char* cach, int32_t id, const char* ten, const char* tb) {
    JsonDocument doc;
    doc["event"] = loai;
    doc["method"] = cach;
    doc["user_id"] = id;
    doc["user_name"] = ten ? ten : "";
    doc["message"] = tb ? tb : "";
    return guiJson(TOPIC_EVENTS, doc, false);
}

bool MqttManager::guiCanhBao(const char* loai, const char* muc, const char* tb) {
    JsonDocument doc;
    doc["type"] = loai;
    doc["severity"] = muc;
    doc["message"] = tb ? tb : "";
    return guiJson(TOPIC_ALERT, doc, false);
}

bool MqttManager::guiTrangThaiThem(const char* buoc, uint16_t id, const char* ten, const char* tb) {
    JsonDocument doc;
    doc["step"] = buoc;
    doc["id"] = id;
    doc["name"] = ten ? ten : "";
    doc["message"] = tb ? tb : "";
    return guiJson(TOPIC_ENROLL_STATUS, doc, false);
}

bool MqttManager::guiDsUser(const JsonDocument& doc) {
    return guiJson(TOPIC_USERS, doc, true);
}
