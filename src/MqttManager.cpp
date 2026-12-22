#include "MqttManager.h"

MqttManager* MqttManager::s_instance = nullptr;

MqttManager::MqttManager()
    : _mqtt(_wifiClient) {
    s_instance = this;
}

void MqttManager::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    _wifiClient.setTimeout(2); // 2 giay (API ESP32 WiFiClient tinh bang giay)
    _mqtt.setServer(MQTT_SERVER, MQTT_PORT);
    _mqtt.setBufferSize(2048);
    _mqtt.setCallback(mqttCallbackTrampoline);

    if (strcmp(WIFI_SSID, "YOUR_WIFI_SSID") == 0) {
        Serial.println("[WIFI] Luu y: Ban chua cau hinh WIFI_SSID trong include/secrets.h (chay che do offline)");
    } else {
        ensureWifi();
    }
}

void MqttManager::ensureWifi() {
    if (strcmp(WIFI_SSID, "YOUR_WIFI_SSID") == 0) return;
    if (WiFi.status() == WL_CONNECTED) return;

    uint32_t now = millis();
    if (_lastWifiAttemptMs == 0 || (now - _lastWifiAttemptMs) >= WIFI_RETRY_INTERVAL_MS) {
        _lastWifiAttemptMs = now;
        Serial.printf("[WIFI] Dang ket noi toi %s...\n", WIFI_SSID);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
}

void MqttManager::ensureMqtt() {
    if (WiFi.status() != WL_CONNECTED) return;
    if (_mqtt.connected()) return;

    uint32_t now = millis();
    if (_lastMqttAttemptMs == 0 || (now - _lastMqttAttemptMs) >= MQTT_RETRY_INTERVAL_MS) {
        _lastMqttAttemptMs = now;

        String clientId = "ESP32-KhoaVanTay-" + String(static_cast<uint32_t>(ESP.getEfuseMac()), HEX);
        const char* user = (strlen(MQTT_USER) > 0) ? MQTT_USER : nullptr;
        const char* pass = (strlen(MQTT_PASS) > 0) ? MQTT_PASS : nullptr;
        const char* lwtPayload = "{\"online\":false}";

        Serial.printf("[MQTT] Dang ket noi %s:%u (clientId=%s)...\n",
                      MQTT_SERVER, MQTT_PORT, clientId.c_str());

        if (_mqtt.connect(clientId.c_str(), user, pass, TOPIC_STATUS, 1, true, lwtPayload)) {
            Serial.println("[MQTT] Ket noi thanh cong!");
            _mqtt.subscribe(TOPIC_COMMAND);
            _justConnected = true;
        } else {
            Serial.printf("[MQTT] Ket noi that bai, rc=%d\n", _mqtt.state());
        }
    }
}

void MqttManager::loop() {
    ensureWifi();
    if (WiFi.status() == WL_CONNECTED) {
        if (!_mqtt.connected()) {
            ensureMqtt();
        } else {
            _mqtt.loop();
        }
    }

    // Khi vua ket noi lai MQTT, yeu cau dong bo trang thai & danh sach user
    if (_justConnected) {
        _justConnected = false;
        if (_commandCallback) {
            JsonDocument syncDoc;
            syncDoc["cmd"] = "sync";
            _commandCallback(syncDoc);
        }
    }
}

void MqttManager::mqttCallbackTrampoline(char* topic, byte* payload, unsigned int length) {
    if (s_instance) {
        s_instance->handleMessage(topic, payload, length);
    }
}

void MqttManager::handleMessage(char* topic, byte* payload, unsigned int length) {
    if (strcmp(topic, TOPIC_COMMAND) != 0) return;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload, length);
    if (err) {
        Serial.printf("[MQTT] Loi parse JSON command: %s\n", err.c_str());
        return;
    }

    Serial.printf("[MQTT] Nhan lenh tren %s\n", topic);
    if (_commandCallback) {
        _commandCallback(doc);
    }
}

bool MqttManager::publishJson(const char* topic, const JsonDocument& doc, bool retained) {
    if (!_mqtt.connected()) return false;
    String out;
    serializeJson(doc, out);
    return _mqtt.publish(topic, out.c_str(), retained);
}

bool MqttManager::publishStatus(bool locked, bool doorOpen, bool alarm, bool lockout,
                                uint16_t fingerCount, bool fpReady) {
    JsonDocument doc;
    doc["online"] = true;
    doc["locked"] = locked;
    doc["door_open"] = doorOpen;
    doc["alarm"] = alarm;
    doc["lockout"] = lockout;
    doc["wifi_rssi"] = getRssi();
    doc["finger_count"] = fingerCount;
    doc["fp_ready"] = fpReady;
    return publishJson(TOPIC_STATUS, doc, true);
}

bool MqttManager::publishEvent(const char* eventType, const char* method,
                               int32_t userId, const char* userName, const char* message) {
    JsonDocument doc;
    doc["event"] = eventType;
    doc["method"] = method;
    doc["user_id"] = userId;
    doc["user_name"] = userName ? userName : "";
    doc["message"] = message ? message : "";
    return publishJson(TOPIC_EVENTS, doc, false);
}

bool MqttManager::publishAlert(const char* alertType, const char* severity, const char* message) {
    JsonDocument doc;
    doc["type"] = alertType;
    doc["severity"] = severity;
    doc["message"] = message ? message : "";
    return publishJson(TOPIC_ALERT, doc, false);
}

bool MqttManager::publishEnrollStatus(const char* step, uint16_t id, const char* name, const char* message) {
    JsonDocument doc;
    doc["step"] = step;
    doc["id"] = id;
    doc["name"] = name ? name : "";
    doc["message"] = message ? message : "";
    return publishJson(TOPIC_ENROLL_STATUS, doc, false);
}

bool MqttManager::publishUsers(const JsonDocument& usersDoc) {
    return publishJson(TOPIC_USERS, usersDoc, true);
}
