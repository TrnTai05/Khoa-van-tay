#pragma once

#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"

enum class BeepPattern : uint8_t {
    NONE,
    KEY_PRESS,
    SUCCESS,
    ERROR_BEEP,
    INFO,
    ALARM_TICK
};

class DoorHardware {
public:
    DoorHardware();
    void begin();

    void lock();
    void unlock();
    bool isLocked() const { return _locked; }

    // Doc cam bien tu MC38 co debounce
    bool updateDoorSensor();
    bool isDoorOpen() const { return _doorOpen; }
    bool doorJustOpened() const { return _doorJustOpened; }
    bool doorJustClosed() const { return _doorJustClosed; }

    // Dieu khien LED & Buzzer non-blocking
    void playBeep(BeepPattern pattern);
    void setAlarmActive(bool active);
    void silenceAlarm();
    bool isAlarmActive() const { return _alarmActive; }

    void update();

private:
    Servo _servo;
    bool _servoAttached = false;
    uint32_t _servoDetachAtMs = 0;
    bool _locked = true;

    void moveServo(int angle);

    // Door sensor MC38 debounce
    bool _rawDoorState = false;
    bool _doorOpen = false;
    bool _doorJustOpened = false;
    bool _doorJustClosed = false;
    uint32_t _lastDebounceMs = 0;

    // Buzzer non-blocking state
    struct ToneStep {
        bool on;
        uint16_t durationMs;
    };
    static constexpr uint8_t MAX_STEPS = 8;
    ToneStep _steps[MAX_STEPS];
    uint8_t _stepCount = 0;
    uint8_t _stepIndex = 0;
    uint32_t _stepStartMs = 0;
    bool _buzzerOn = false;

    // Alarm state
    bool _alarmActive = false;
    uint32_t _lastAlarmToggleMs = 0;
    bool _alarmPhase = false;

    void applyLeds();
    void setBuzzerOutput(bool on);
    void startSequence(const ToneStep* steps, uint8_t count);
};
