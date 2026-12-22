#pragma once

// =============================================================================
// CAU HINH WIFI & MQTT (CHINH SUA TRUOC KHI NAP VAO ESP32)
// =============================================================================

// 1. Thong tin mang WiFi 2.4GHz
#define WIFI_SSID           "YOUR_WIFI_SSID"
#define WIFI_PASSWORD       "YOUR_WIFI_PASSWORD"

// 2. Thong tin MQTT Broker
// Mac dinh dung broker cong cong mien phi EMQX de test ngay (khong can tai khoan).
// Khi dung Mosquitto local hoac HiveMQ Cloud, hay cap nhat server/port/user/pass.
#define MQTT_SERVER         "broker.emqx.io"
#define MQTT_PORT           1883
#define MQTT_USER           ""
#define MQTT_PASS           ""

// Tien to MQTT topic (dong bo voi Node-RED flows.json)
#define MQTT_TOPIC_PREFIX   "trntai05/khoavantay"

// 3. Mat khau PIN mac dinh (chi dung lan dau khi NVS chua luu PIN moi)
#define DEFAULT_PIN         "123456"
