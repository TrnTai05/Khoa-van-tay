#pragma once

#include <Arduino.h>
#include "secrets.h"

#define SDA_PIN 21
#define SCL_PIN 22
#define OLED_ADDR 0x3C
#define OLED_W 128
#define OLED_H 64

#define FP_RX 16
#define FP_TX 17
#define FP_TOUCH_PIN 5
#define DUNG_CHAN_TOUCH false
#define TOUCH_ACTIVE HIGH
#define FP_BAUD 57600
#define MAX_ID 127
#define FP_COOLDOWN_MS 1200
#define FP_SCAN_MS 150

#define KP_ROWS 4
#define KP_COLS 3
#define KP_R1 13
#define KP_R2 14
#define KP_R3 27
#define KP_R4 26
#define KP_C1 25
#define KP_C2 33
#define KP_C3 32

#define SERVO_PIN 18
#define SERVO_GAN_CUA true
#define GOC_KHOA 90
#define GOC_MO 0
#define SERVO_TIME_MS 1000
#define SERVO_GRACE_MS 1500

#define DOOR_PIN 19
#define CUA_MO_LEVEL HIGH
#define DEBOUNCE_MS 80

#define BUZZER_PIN 23
#define LED_XANH 4
#define LED_DO 2

#define AUTO_LOCK_MS 8000
#define AUTO_LOCK_DONG_MS 2000
#define CHAO_MS 2200
#define MENU_CHO_MS 15000
#define MO_QUA_LAU_MS 20000
#define LOCKOUT_MS 30000
#define MAX_SAI 5
#define ENROLL_CHO_MS 30000
#define GUI_STATUS_MS 15000
#define WIFI_RETRY_MS 10000
#define MQTT_RETRY_MS 5000

#define PIN_MIN 4
#define PIN_MAX 8
#define WDT_SEC 15

#define NTP_OFFSET (7 * 3600)
#define NTP_DST 0
#define NTP_1 "pool.ntp.org"
#define NTP_2 "time.nist.gov"
#define NTP_3 "time.google.com"

#define TOPIC_STATUS MQTT_TOPIC_PREFIX "/status"
#define TOPIC_EVENTS MQTT_TOPIC_PREFIX "/events"
#define TOPIC_ALERT MQTT_TOPIC_PREFIX "/alert"
#define TOPIC_ENROLL_STATUS MQTT_TOPIC_PREFIX "/enroll_status"
#define TOPIC_USERS MQTT_TOPIC_PREFIX "/users"
#define TOPIC_COMMAND MQTT_TOPIC_PREFIX "/command"
