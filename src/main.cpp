#include <Arduino.h>
#include <Keypad.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <esp_task_wdt.h>
#include <time.h>

#include "config.h"
#include "DisplayManager.h"
#include "DoorHardware.h"
#include "FingerprintManager.h"
#include "MqttManager.h"

// =============================================================================
// CAU HINH BAN PHIM MA TRAN 4x3
// =============================================================================
static char keypadKeys[KEYPAD_ROWS][KEYPAD_COLS] = {
    {'1', '2', '3'},
    {'4', '5', '6'},
    {'7', '8', '9'},
    {'*', '0', '#'}
};
static byte rowPins[KEYPAD_ROWS] = {PIN_KP_R1, PIN_KP_R2, PIN_KP_R3, PIN_KP_R4};
static byte colPins[KEYPAD_COLS] = {PIN_KP_C1, PIN_KP_C2, PIN_KP_C3};
static Keypad keypad(makeKeymap(keypadKeys), rowPins, colPins, KEYPAD_ROWS, KEYPAD_COLS);

// =============================================================================
// DOI TUONG MODULE & BIEN TRANG THAI
// =============================================================================
static DisplayManager     display;
static DoorHardware       hardware;
static FingerprintManager fp;
static MqttManager        mqtt;
static Preferences        cfgPrefs;

static String   currentPin;
static String   pinInputBuffer;
static uint32_t lastKeyTimeMs       = 0;

static uint8_t  failedAttempts      = 0;
static bool     lockoutActive       = false;
static uint32_t lockoutUntilMs      = 0;

static bool     autoLockPending     = false;
static uint32_t autoLockAtMs        = 0;
static bool     doorOpenedSinceUnlock = false;

static uint32_t doorOpenedAtMs      = 0;
static bool     doorLeftOpenAlerted = false;

enum class AlarmType : uint8_t {
    NONE,
    DOOR_LEFT_OPEN,
    FORCED_ENTRY
};
static AlarmType activeAlarm        = AlarmType::NONE;
static bool      ntpStarted         = false;

static uint32_t lastStatusPubMs     = 0;
static uint32_t lastDisplayMs       = 0;

// =============================================================================
// HAM HO TRO
// =============================================================================
static bool isValidPinFormat(const String& pin) {
    if (pin.length() < PIN_MIN_LENGTH || pin.length() > PIN_MAX_LENGTH) return false;
    for (size_t i = 0; i < pin.length(); i++) {
        if (pin[i] < '0' || pin[i] > '9') return false;
    }
    return true;
}

static void loadPin() {
    cfgPrefs.begin("door_cfg", false);
    currentPin = cfgPrefs.getString("pin", DEFAULT_PIN);
    if (!isValidPinFormat(currentPin)) {
        currentPin = DEFAULT_PIN;
        cfgPrefs.putString("pin", currentPin);
    }
}

static void savePin(const String& newPin) {
    currentPin = newPin;
    cfgPrefs.putString("pin", currentPin);
}

static void publishCurrentStatus() {
    mqtt.publishStatus(
        hardware.isLocked(),
        hardware.isDoorOpen(),
        hardware.isAlarmActive(),
        lockoutActive,
        fp.getCount(),
        fp.isReady()
    );
    lastStatusPubMs = millis();
}

static void publishUserList() {
    JsonDocument doc;
    fp.getUsersJson(doc);
    mqtt.publishUsers(doc);
}

static void clearAlarm(const char* sourceMsg) {
    if (hardware.isAlarmActive() || activeAlarm != AlarmType::NONE) {
        hardware.silenceAlarm();
        activeAlarm = AlarmType::NONE;
        mqtt.publishAlert("ALERT_CLEARED", "INFO", sourceMsg);
    }
    doorLeftOpenAlerted = false;
}

static void getFormattedClock(char* timeBuf, size_t tLen, char* dateBuf, size_t dLen) {
    struct tm timeinfo;
    // timeout = 0ms de KHONG BAO GIO block loop() hoac kich hoat Watchdog
    if (getLocalTime(&timeinfo, 0) && (timeinfo.tm_year + 1900) >= 2024) {
        snprintf(timeBuf, tLen, "%02d:%02d:%02d",
                 timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
        snprintf(dateBuf, dLen, "%02d/%02d/%04d",
                 timeinfo.tm_mday, timeinfo.tm_mon + 1, timeinfo.tm_year + 1900);
    } else {
        snprintf(timeBuf, tLen, "--:--:--");
        if (dLen > 0) dateBuf[0] = '\0';
    }
}

static void performUnlock(const char* method, int32_t userId, const char* userName, const char* oledMsg) {
    failedAttempts = 0;
    lockoutActive = false;
    clearAlarm("Da xac thuc hop le, tat canh bao");

    hardware.unlock();
    hardware.playBeep(BeepPattern::SUCCESS);
    fp.setRingColor(FINGERPRINT_LED_FLASHING, 40, FINGERPRINT_LED_BLUE, 2);

    doorOpenedSinceUnlock = hardware.isDoorOpen();
    autoLockPending = !hardware.isDoorOpen();
    autoLockAtMs = millis() + AUTO_LOCK_AFTER_UNLOCK_MS;

    display.showMessage("MO KHOA OK", oledMsg, "Tu khoa sau 8s", 2200);
    mqtt.publishEvent("UNLOCK", method, userId, userName, oledMsg);
    publishCurrentStatus();
}

static void performLock(const char* method, const char* reason) {
    autoLockPending = false;
    doorOpenedSinceUnlock = false;
    hardware.lock();
    hardware.playBeep(BeepPattern::INFO);
    fp.setRingColor(FINGERPRINT_LED_BREATHING, 120, FINGERPRINT_LED_BLUE);

    display.showMessage("DA KHOA CUA", reason, "", 1800);
    mqtt.publishEvent("LOCK", method, -1, "", reason);
    publishCurrentStatus();
}

static void registerAuthFailure(const char* method, const char* message) {
    failedAttempts++;
    hardware.playBeep(BeepPattern::ERROR_BEEP);
    fp.setRingColor(FINGERPRINT_LED_FLASHING, 40, FINGERPRINT_LED_RED, 2);

    char sub[32];
    snprintf(sub, sizeof(sub), "Sai %u/%u lan", failedAttempts, MAX_FAILED_ATTEMPTS);
    display.showMessage("TU CHOI!", message, sub, 2000);
    mqtt.publishEvent("AUTH_FAIL", method, -1, "", message);

    if (failedAttempts >= MAX_FAILED_ATTEMPTS) {
        lockoutActive = true;
        lockoutUntilMs = millis() + LOCKOUT_DURATION_MS;
        failedAttempts = 0;
        mqtt.publishAlert("AUTH_LOCKOUT", "HIGH", "Sai xac thuc 5 lan lien tiep! Tam khoa 30s");
        publishCurrentStatus();
    }
}

// =============================================================================
// CALLBACKS
// =============================================================================
static void onEnrollProgress(const char* step, uint16_t id, const char* name, const char* message) {
    mqtt.publishEnrollStatus(step, id, name, message);

    if (strcmp(step, "PLACE_1") == 0) {
        display.showEnroll("Dat ngon tay lan 1", id, name, "Giu yen tren cam bien");
    } else if (strcmp(step, "REMOVE") == 0) {
        hardware.playBeep(BeepPattern::INFO);
        display.showEnroll("Nhac ngon tay ra", id, name, "Cho buoc tiep theo");
    } else if (strcmp(step, "PLACE_2") == 0) {
        display.showEnroll("Dat ngon tay lan 2", id, name, "Dung cung ngon tay");
    } else if (strcmp(step, "SUCCESS") == 0) {
        hardware.playBeep(BeepPattern::SUCCESS);
        display.showMessage("THANH CONG", "Da luu van tay", name, 2500);
        mqtt.publishEvent("ENROLL", "MQTT", id, name, "Them van tay thanh cong");
        publishUserList();
        publishCurrentStatus();
    } else {
        hardware.playBeep(BeepPattern::ERROR_BEEP);
        display.showMessage("ENROLL LOI", message, "", 2500);
    }
}

static void onMqttCommand(const JsonDocument& doc) {
    const char* cmd = doc["cmd"] | "";

    if (strcmp(cmd, "unlock") == 0) {
        performUnlock("MQTT", 0, "Remote", "Mo khoa tu xa");
    } else if (strcmp(cmd, "lock") == 0) {
        performLock("MQTT", "Khoa tu xa");
    } else if (strcmp(cmd, "enroll") == 0) {
        uint16_t id = doc["id"] | 0;
        const char* name = doc["name"] | "";
        fp.startEnroll(id, String(name));
    } else if (strcmp(cmd, "delete") == 0) {
        uint16_t id = doc["id"] | 0;
        String name = fp.getUserName(id);
        if (fp.deleteFinger(id)) {
            hardware.playBeep(BeepPattern::SUCCESS);
            char msg[40];
            snprintf(msg, sizeof(msg), "Da xoa ID #%u", id);
            display.showMessage("XOA VAN TAY", msg, name.c_str(), 2000);
            mqtt.publishEvent("DELETE", "MQTT", id, name.c_str(), msg);
            publishUserList();
            publishCurrentStatus();
        } else {
            hardware.playBeep(BeepPattern::ERROR_BEEP);
            mqtt.publishEvent("DELETE", "MQTT", id, name.c_str(), "Xoa van tay that bai");
        }
    } else if (strcmp(cmd, "empty") == 0) {
        if (fp.emptyDatabase()) {
            hardware.playBeep(BeepPattern::SUCCESS);
            display.showMessage("XOA TAT CA", "Da xoa bo nho FP", "", 2200);
            mqtt.publishEvent("DELETE", "MQTT", -1, "ALL", "Da xoa toan bo van tay");
            publishUserList();
            publishCurrentStatus();
        } else {
            hardware.playBeep(BeepPattern::ERROR_BEEP);
            mqtt.publishEvent("DELETE", "MQTT", -1, "ALL", "Xoa toan bo that bai");
        }
    } else if (strcmp(cmd, "set_pin") == 0) {
        String newPin = doc["pin"] | "";
        if (isValidPinFormat(newPin)) {
            savePin(newPin);
            hardware.playBeep(BeepPattern::SUCCESS);
            display.showMessage("DOI MAT KHAU", "PIN da cap nhat", "", 2000);
            mqtt.publishEvent("PIN_CHANGED", "MQTT", -1, "Admin", "Da doi mat khau PIN");
        } else {
            hardware.playBeep(BeepPattern::ERROR_BEEP);
            mqtt.publishEvent("PIN_CHANGED", "MQTT", -1, "Admin", "PIN moi khong hop le (4-8 so)");
        }
    } else if (strcmp(cmd, "silence") == 0) {
        clearAlarm("Da tat coi bao dong tu xa");
        display.showMessage("BAO DONG", "Da tat coi", "", 1500);
        publishCurrentStatus();
    } else if (strcmp(cmd, "sync") == 0) {
        publishCurrentStatus();
        publishUserList();
    } else {
        Serial.printf("[CMD] Lenh khong xac dinh: %s\n", cmd);
    }
}

// =============================================================================
// XU LY BAN PHIM 4x3
// =============================================================================
static void handleKeypad() {
    char key = keypad.getKey();
    if (!key) return;

    lastKeyTimeMs = millis();

    if (fp.isEnrolling()) {
        if (key == '*') {
            fp.cancelEnroll("Da huy bang ban phim");
        }
        return;
    }

    if (lockoutActive) {
        hardware.playBeep(BeepPattern::ERROR_BEEP);
        return;
    }

    hardware.playBeep(BeepPattern::KEY_PRESS);

    if (key == '*') {
        // Nhan '*' xoa ky tu hoac xoa trang buffer
        if (pinInputBuffer.length() > 0) {
            pinInputBuffer = "";
        }
        return;
    }

    if (key == '#') {
        if (pinInputBuffer.length() == 0) {
            return;
        }
        // Phim tat "0#" khi dang mo khoa se khoa cua ngay
        if (pinInputBuffer == "0" && !hardware.isLocked()) {
            pinInputBuffer = "";
            performLock("KEYPAD", "Khoa bang ban phim");
            return;
        }

        if (pinInputBuffer == currentPin) {
            pinInputBuffer = "";
            performUnlock("PIN", -1, "PIN", "Mat khau dung");
        } else {
            pinInputBuffer = "";
            registerAuthFailure("PIN", "Sai mat khau PIN");
        }
        return;
    }

    if (pinInputBuffer.length() < PIN_MAX_LENGTH) {
        pinInputBuffer += key;
    }
}

// =============================================================================
// XU LY CAM BIEN CUA MC38 & AUTO-LOCK
// =============================================================================
static void handleDoorLogic() {
    bool changed = hardware.updateDoorSensor();
    uint32_t now = millis();

    if (changed) {
        if (hardware.doorJustOpened()) {
            doorOpenedAtMs = now;
            doorLeftOpenAlerted = false;

            if (hardware.isLocked()) {
                // Cua bi cay/mo khi dang o trang thai KHOA!
                activeAlarm = AlarmType::FORCED_ENTRY;
                hardware.setAlarmActive(true);
                display.showAlarm("CUA BI MO TRAI PHEP", "Kiem tra ngay!");
                mqtt.publishAlert("FORCED_ENTRY", "HIGH", "Phat hien cua bi mo khi dang khoa!");
            } else {
                doorOpenedSinceUnlock = true;
                autoLockPending = false; // Cho dong cua lai moi auto-lock
            }
        } else if (hardware.doorJustClosed()) {
            doorLeftOpenAlerted = false;
            if (activeAlarm == AlarmType::DOOR_LEFT_OPEN) {
                // Tu tat bao dong khi nguoi dung da dong cua lai
                clearAlarm("Cua da duoc dong lai");
            }
            // Neu la FORCED_ENTRY thi van giu bao dong cho den khi xac thuc hoac tat tu xa
            if (!hardware.isLocked() && doorOpenedSinceUnlock) {
                autoLockPending = true;
                autoLockAtMs = now + AUTO_LOCK_AFTER_CLOSE_MS;
            }
        }
        publishCurrentStatus();
    }

    // Canh bao cua mo qua lau (30s)
    if (hardware.isDoorOpen() && !doorLeftOpenAlerted && activeAlarm == AlarmType::NONE) {
        if ((now - doorOpenedAtMs) >= DOOR_OPEN_ALARM_MS) {
            doorLeftOpenAlerted = true;
            activeAlarm = AlarmType::DOOR_LEFT_OPEN;
            hardware.setAlarmActive(true);
            display.showAlarm("CUA MO QUA LAU", "Vui long dong cua!");
            mqtt.publishAlert("DOOR_LEFT_OPEN", "MEDIUM", "Cua mo lien tuc qua 30 giay!");
            publishCurrentStatus();
        }
    }

    // Tu dong chot cua
    if (autoLockPending && !hardware.isLocked() && !hardware.isDoorOpen()) {
        if (static_cast<int32_t>(now - autoLockAtMs) >= 0) {
            performLock("AUTO_LOCK", "Tu dong chot cua");
        }
    }
}

// =============================================================================
// SETUP & LOOP
// =============================================================================
void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("\n==========================================");
    Serial.println(" HE THONG KHOA CUA THONG MINH VAN TAY IOT ");
    Serial.println("==========================================");

    loadPin();
    display.begin();
    display.showBootScreen("Dang khoi tao...", "Vui long cho");

    hardware.begin();

    fp.setEnrollCallback(onEnrollProgress);
    fp.begin();

    mqtt.setCommandCallback(onMqttCommand);
    mqtt.begin();

    display.showBootScreen("San sang!", "ESP32 + MQTT + WDT");
    delay(600);
    lastStatusPubMs = millis();

    // Kich hoat Task Watchdog (tu reset neu loop bi treo qua 15 giay)
    esp_task_wdt_init(WDT_TIMEOUT_SEC, true);
    esp_task_wdt_add(NULL);
    Serial.printf("[WDT] Da kich hoat Task Watchdog (%lus)\n", static_cast<unsigned long>(WDT_TIMEOUT_SEC));
}

void loop() {
    esp_task_wdt_reset();
    uint32_t now = millis();

    // 1. Cap nhat mang & MQTT + khoi dong NTP khi co WiFi
    mqtt.loop();
    if (mqtt.isWifiConnected() && !ntpStarted) {
        configTime(NTP_GMT_OFFSET_SEC, NTP_DAYLIGHT_OFFSET_SEC, NTP_SERVER_1, NTP_SERVER_2, NTP_SERVER_3);
        ntpStarted = true;
        Serial.println("[NTP] Da khoi dong dong bo gio thuc UTC+7");
    }

    // 2. Cap nhat còi/LED & overlay man hinh
    hardware.update();
    display.update();

    // 3. Kiem tra het han tam khoa (Lockout)
    if (lockoutActive) {
        if (static_cast<int32_t>(now - lockoutUntilMs) >= 0) {
            lockoutActive = false;
            failedAttempts = 0;
            display.showMessage("SAN SANG", "Het thoi gian khoa", "Co the thu lai", 1800);
            publishCurrentStatus();
        }
    }

    // 4. Xoa buffer PIN neu khong bam phim sau 10s
    if (pinInputBuffer.length() > 0 && (now - lastKeyTimeMs) > 10000) {
        pinInputBuffer = "";
    }

    // 5. Xu ly cam bien tu cua & auto-lock
    handleDoorLogic();

    // 6. Xu ly ban phim 4x3
    handleKeypad();

    // 7. Xu ly van tay R558S
    if (fp.isEnrolling()) {
        fp.updateEnroll();
    } else if (!lockoutActive) {
        FingerScanResult res = fp.pollScan();
        if (res.status == FingerScanStatus::MATCH) {
            char msg[40];
            snprintf(msg, sizeof(msg), "ID #%u: %s", res.id, res.name.c_str());
            performUnlock("FINGERPRINT", res.id, res.name.c_str(), msg);
        } else if (res.status == FingerScanStatus::NOT_FOUND) {
            registerAuthFailure("FINGERPRINT", "Van tay khong dung");
        }
    }

    // 8. Cap nhat trang thai dinh ky len MQTT
    if ((now - lastStatusPubMs) >= STATUS_PUBLISH_INTERVAL_MS) {
        publishCurrentStatus();
    }

    // 9. Cap nhat man hinh OLED (5 Hz, co dirty-flag + dong ho NTP)
    if ((now - lastDisplayMs) >= 200) {
        lastDisplayMs = now;
        if (lockoutActive) {
            uint32_t rem = (lockoutUntilMs > now) ? ((lockoutUntilMs - now + 999) / 1000) : 0;
            display.showLockout(rem);
        } else if (!display.isOverlayActive()) {
            char timeStr[12];
            char dateStr[16];
            getFormattedClock(timeStr, sizeof(timeStr), dateStr, sizeof(dateStr));
            display.renderHome(
                mqtt.isWifiConnected(),
                mqtt.isMqttConnected(),
                hardware.isLocked(),
                hardware.isDoorOpen(),
                fp.isReady(),
                pinInputBuffer,
                hardware.isAlarmActive(),
                timeStr,
                dateStr
            );
        }
    }
}
