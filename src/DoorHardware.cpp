#include "DoorHardware.h"

DoorHardware::DoorHardware() {}

void DoorHardware::begin() {
    pinMode(PIN_DOOR_SENSOR, INPUT_PULLUP);
    pinMode(PIN_BUZZER, OUTPUT);
    pinMode(PIN_LED_GREEN, OUTPUT);
    pinMode(PIN_LED_RED, OUTPUT);

    setBuzzerOutput(false);

    // Doc trang thai ban dau cua cam bien tu MC38
    _rawDoorState = (digitalRead(PIN_DOOR_SENSOR) == HIGH);
    _doorOpen = _rawDoorState;
    _lastDebounceMs = millis();

    lock();
}

void DoorHardware::moveServo(int angle) {
    if (!_servoAttached) {
        _servo.setPeriodHertz(50);
        _servo.attach(PIN_SERVO, 500, 2400);
        _servoAttached = true;
    }
    _servo.write(angle);
    _servoDetachAtMs = millis() + SERVO_MOVE_TIME_MS;
}

void DoorHardware::lock() {
    _locked = true;
    moveServo(SERVO_LOCK_ANGLE);
    applyLeds();
}

void DoorHardware::unlock() {
    _locked = false;
    moveServo(SERVO_UNLOCK_ANGLE);
    applyLeds();
}

bool DoorHardware::updateDoorSensor() {
    _doorJustOpened = false;
    _doorJustClosed = false;

    bool reading = (digitalRead(PIN_DOOR_SENSOR) == HIGH);
    if (reading != _rawDoorState) {
        _rawDoorState = reading;
        _lastDebounceMs = millis();
    }

    if ((millis() - _lastDebounceMs) >= DOOR_DEBOUNCE_MS) {
        if (_rawDoorState != _doorOpen) {
            _doorOpen = _rawDoorState;
            if (_doorOpen) {
                _doorJustOpened = true;
            } else {
                _doorJustClosed = true;
            }
            return true;
        }
    }
    return false;
}

void DoorHardware::applyLeds() {
    if (_alarmActive) {
        return; // Nhay LED do trong update()
    }
    digitalWrite(PIN_LED_GREEN, _locked ? LOW : HIGH);
    digitalWrite(PIN_LED_RED, _locked ? HIGH : LOW);
}

void DoorHardware::setBuzzerOutput(bool on) {
    _buzzerOn = on;
    digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
}

void DoorHardware::startSequence(const ToneStep* steps, uint8_t count) {
    if (count == 0 || count > MAX_STEPS) return;
    for (uint8_t i = 0; i < count; i++) {
        _steps[i] = steps[i];
    }
    _stepCount = count;
    _stepIndex = 0;
    _stepStartMs = millis();
    setBuzzerOutput(_steps[0].on);
}

void DoorHardware::playBeep(BeepPattern pattern) {
    static const ToneStep KEY_SEQ[]   = { {true, 45} };
    static const ToneStep OK_SEQ[]    = { {true, 90}, {false, 60}, {true, 130} };
    static const ToneStep ERR_SEQ[]   = { {true, 160}, {false, 70}, {true, 160}, {false, 70}, {true, 220} };
    static const ToneStep INFO_SEQ[]  = { {true, 70}, {false, 50}, {true, 70} };

    switch (pattern) {
        case BeepPattern::KEY_PRESS:
            if (!_alarmActive) startSequence(KEY_SEQ, 1);
            break;
        case BeepPattern::SUCCESS:
            startSequence(OK_SEQ, 3);
            break;
        case BeepPattern::ERROR_BEEP:
            startSequence(ERR_SEQ, 5);
            break;
        case BeepPattern::INFO:
            if (!_alarmActive) startSequence(INFO_SEQ, 3);
            break;
        default:
            break;
    }
}

void DoorHardware::setAlarmActive(bool active) {
    if (_alarmActive == active) return;
    _alarmActive = active;
    _alarmPhase = false;
    _lastAlarmToggleMs = millis();
    if (!active) {
        setBuzzerOutput(false);
        applyLeds();
    }
}

void DoorHardware::silenceAlarm() {
    setAlarmActive(false);
    _stepCount = 0;
    setBuzzerOutput(false);
    applyLeds();
}

void DoorHardware::update() {
    uint32_t now = millis();

    // Tu ngat PWM servo SG90 sau khi xoay xong de tranh re/nong/hao dong
    if (_servoAttached && static_cast<int32_t>(now - _servoDetachAtMs) >= 0) {
        _servo.detach();
        _servoAttached = false;
    }

    // Xu ly chuoi beep ngan/thanh cong/loi
    if (_stepCount > 0) {
        if ((now - _stepStartMs) >= _steps[_stepIndex].durationMs) {
            _stepIndex++;
            if (_stepIndex >= _stepCount) {
                _stepCount = 0;
                if (!_alarmActive) {
                    setBuzzerOutput(false);
                }
            } else {
                _stepStartMs = now;
                setBuzzerOutput(_steps[_stepIndex].on);
            }
        }
        return;
    }

    // Xu ly bao dong nhay LED do + coi lien hoi
    if (_alarmActive) {
        if ((now - _lastAlarmToggleMs) >= 250) {
            _lastAlarmToggleMs = now;
            _alarmPhase = !_alarmPhase;
            setBuzzerOutput(_alarmPhase);
            digitalWrite(PIN_LED_RED, _alarmPhase ? HIGH : LOW);
            digitalWrite(PIN_LED_GREEN, LOW);
        }
    }
}
