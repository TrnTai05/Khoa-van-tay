#pragma once

#include <Arduino.h>
#include "secrets.h"

// =============================================================================
// PHAN BO CHAN ESP32 DOIT DEVKIT V1 (30-PIN) - KHONG XUNG DOT
// =============================================================================

// OLED 1.3" SH1106 (I2C, 3.3V)
constexpr uint8_t PIN_OLED_SDA       = 21;
constexpr uint8_t PIN_OLED_SCL       = 22;
constexpr uint8_t OLED_I2C_ADDR      = 0x3C;
constexpr uint8_t OLED_WIDTH         = 128;
constexpr uint8_t OLED_HEIGHT        = 64;

// Cam bien van tay quang hoc AS608 (UART2, 3.3V TTL, 57600 bps)
constexpr uint8_t  PIN_FP_RX                 = 16;     // Noi voi chan TX cua AS608
constexpr uint8_t  PIN_FP_TX                 = 17;     // Noi voi chan RX cua AS608
constexpr uint8_t  PIN_FP_TOUCH              = 5;      // Tuy chon: noi voi chan WAK/TCH neu co
constexpr bool     FP_USE_TOUCH_PIN          = false;  // Mac dinh tat (AS608 thuong dau 4 day UART)
constexpr uint8_t  FP_TOUCH_ACTIVE_LEVEL     = HIGH;   // Muc tin hieu khi co ngon tay cham
constexpr uint32_t FP_BAUD_RATE              = 57600;
constexpr uint16_t MAX_FINGER_ID             = 127;
constexpr uint32_t FP_POST_SCAN_COOLDOWN_MS  = 1200;   // Chong lap sau khi MATCH / NOT_FOUND

// Ban phim ma tran 4x3 (Tranh GPIO 12 strapping pin)
constexpr byte KEYPAD_ROWS           = 4;
constexpr byte KEYPAD_COLS           = 3;
constexpr uint8_t PIN_KP_R1          = 13;
constexpr uint8_t PIN_KP_R2          = 14;
constexpr uint8_t PIN_KP_R3          = 27;
constexpr uint8_t PIN_KP_R4          = 26;
constexpr uint8_t PIN_KP_C1          = 25;
constexpr uint8_t PIN_KP_C2          = 33;
constexpr uint8_t PIN_KP_C3          = 32;

// Dong co Servo SG90 (PWM, nguon 5V rieng + chung GND voi ESP32)
constexpr uint8_t  PIN_SERVO          = 18;
constexpr int      SERVO_LOCK_ANGLE   = 0;
constexpr int      SERVO_UNLOCK_ANGLE = 90;
constexpr uint32_t SERVO_MOVE_TIME_MS = 700;  // Tu ngat PWM sau 700ms de tranh re/nong

// Cam bien tu cua MC38 (INPUT_PULLUP: LOW = Cua dong, HIGH = Cua mo)
constexpr uint8_t PIN_DOOR_SENSOR    = 19;
constexpr uint32_t DOOR_DEBOUNCE_MS  = 80;

// Coi Buzzer (qua transistor NPN S8050/BC547 + dien tro 1k hoac module active buzzer)
constexpr uint8_t PIN_BUZZER         = 23;

// Den LED trang thai (noi tiep dien tro 220-330 ohm ve GND)
constexpr uint8_t PIN_LED_GREEN      = 4;   // Mo khoa / Hop le
constexpr uint8_t PIN_LED_RED        = 2;   // Khoa / Canh bao (trung LED onboard ESP32)

// =============================================================================
// HANG SO THOI GIAN, BAO MAT, WATCHDOG & NTP
// =============================================================================
constexpr uint32_t AUTO_LOCK_AFTER_UNLOCK_MS  = 8000;   // Tu khoa sau 8s neu khong mo cua
constexpr uint32_t AUTO_LOCK_AFTER_CLOSE_MS   = 2000;   // Tu khoa sau 2s ke tu khi dong cua
constexpr uint32_t DOOR_OPEN_ALARM_MS         = 30000;  // Canh bao neu cua mo qua 30s
constexpr uint32_t LOCKOUT_DURATION_MS        = 30000;  // Khoa tam 30s khi sai qua nhieu
constexpr uint8_t  MAX_FAILED_ATTEMPTS        = 5;      // So lan thu sai toi da
constexpr uint32_t ENROLL_TIMEOUT_MS          = 30000;  // Timeout moi buoc enroll
constexpr uint32_t STATUS_PUBLISH_INTERVAL_MS = 15000;  // Gui trang thai dinh ky 15s
constexpr uint32_t WIFI_RETRY_INTERVAL_MS     = 10000;
constexpr uint32_t MQTT_RETRY_INTERVAL_MS     = 5000;
constexpr uint32_t FP_SCAN_INTERVAL_MS        = 150;    // Chu ky quet phu hop LED quang hoc AS608
constexpr uint8_t  PIN_MIN_LENGTH             = 4;
constexpr uint8_t  PIN_MAX_LENGTH             = 8;

// Watchdog (tu reset neu treo)
constexpr uint32_t WDT_TIMEOUT_SEC            = 15;

// Dong ho thuc NTP (mui gio Viet Nam UTC+7)
constexpr long     NTP_GMT_OFFSET_SEC         = 7 * 3600;
constexpr int      NTP_DAYLIGHT_OFFSET_SEC    = 0;
#define NTP_SERVER_1  "pool.ntp.org"
#define NTP_SERVER_2  "time.nist.gov"
#define NTP_SERVER_3  "time.google.com"

// =============================================================================
// MQTT TOPICS (GHEP TU MQTT_TOPIC_PREFIX)
// =============================================================================
#define TOPIC_STATUS         MQTT_TOPIC_PREFIX "/status"
#define TOPIC_EVENTS         MQTT_TOPIC_PREFIX "/events"
#define TOPIC_ALERT          MQTT_TOPIC_PREFIX "/alert"
#define TOPIC_ENROLL_STATUS  MQTT_TOPIC_PREFIX "/enroll_status"
#define TOPIC_USERS          MQTT_TOPIC_PREFIX "/users"
#define TOPIC_COMMAND        MQTT_TOPIC_PREFIX "/command"
