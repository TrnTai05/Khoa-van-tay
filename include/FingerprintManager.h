#pragma once

#include <Arduino.h>
#include <HardwareSerial.h>
#include <Adafruit_Fingerprint.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include "config.h"

enum class FingerScanStatus : uint8_t {
    NO_FINGER,
    MATCH,
    NOT_FOUND,
    ERROR
};

struct FingerScanResult {
    FingerScanStatus status = FingerScanStatus::NO_FINGER;
    uint16_t id = 0;
    uint16_t confidence = 0;
    String name;
};

enum class EnrollState : uint8_t {
    IDLE,
    WAIT_FINGER_1,
    WAIT_REMOVE,
    WAIT_FINGER_2,
    DONE,
    FAILED
};

using EnrollCallback = void (*)(const char* step, uint16_t id, const char* name, const char* message);

class FingerprintManager {
public:
    FingerprintManager();
    bool begin();

    bool isReady() const { return _ready; }
    bool isEnrolling() const { return _enrollState != EnrollState::IDLE; }
    bool isFingerTouched() const;

    void setEnrollCallback(EnrollCallback cb) { _enrollCallback = cb; }

    // Quet van tay non-blocking (goi trong loop khi khong enroll)
    FingerScanResult pollScan();

    // Quan ly Enroll theo state machine non-blocking
    bool startEnroll(uint16_t id, const String& name);
    void cancelEnroll(const char* reason = "Da huy");
    void updateEnroll();

    // Quan ly du lieu van tay & NVS ten thanh vien
    bool deleteFinger(uint16_t id);
    bool emptyDatabase();
    uint16_t getCount() const { return _cachedCount; }
    void refreshCountCache();
    String getUserName(uint16_t id);
    void getUsersJson(JsonDocument& doc);

    // LED vong tren cam bien R558S
    void setRingColor(uint8_t control, uint8_t speed, uint8_t color, uint8_t count = 0);

private:
    HardwareSerial _serial;
    Adafruit_Fingerprint _finger;
    Preferences _prefs;
    bool _ready = false;

    uint16_t _cachedCount = 0;
    uint32_t _lastScanMs = 0;
    bool     _waitFingerRelease = false;
    uint32_t _lastResultMs = 0;

    // Enroll state machine
    EnrollState _enrollState = EnrollState::IDLE;
    uint16_t _enrollId = 0;
    String _enrollName;
    uint32_t _enrollStepStartMs = 0;
    EnrollCallback _enrollCallback = nullptr;

    void emitEnroll(const char* step, const char* message);
    void saveUserName(uint16_t id, const String& name);
    void removeUserName(uint16_t id);
    void clearAllUserNames();
    static String makeKey(uint16_t id);
};
