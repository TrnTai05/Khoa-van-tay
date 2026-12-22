#include "FingerprintManager.h"

FingerprintManager::FingerprintManager()
    : _serial(2), _finger(&_serial) {}

bool FingerprintManager::begin() {
    _prefs.begin("fp_users", false);

    if (FP_USE_TOUCH_PIN) {
        pinMode(PIN_FP_TOUCH, INPUT_PULLDOWN);
        Serial.printf("[R558S] Bat che do TOUCH_OUT tren GPIO %u\n", PIN_FP_TOUCH);
    }

    _finger.begin(FP_BAUD_RATE);
    // Dam bao UART2 dung dung chan RX=16, TX=17 tren ESP32
    _serial.begin(FP_BAUD_RATE, SERIAL_8N1, PIN_FP_RX, PIN_FP_TX);
    delay(100);

    if (_finger.verifyPassword()) {
        _ready = true;
        _finger.getParameters();
        refreshCountCache();
        Serial.printf("[R558S] Da ket noi cam bien van tay! Dung luong: %u, Da luu: %u\n",
                      _finger.capacity, _cachedCount);
        setRingColor(FINGERPRINT_LED_BREATHING, 120, FINGERPRINT_LED_BLUE);
    } else {
        _ready = false;
        refreshCountCache();
        Serial.println("[R558S] Khong tim thay cam bien van tay (che do du phong PIN/MQTT van hoat dong)");
    }
    return _ready;
}

bool FingerprintManager::isFingerTouched() const {
    if (!FP_USE_TOUCH_PIN) return true;
    return digitalRead(PIN_FP_TOUCH) == FP_TOUCH_ACTIVE_LEVEL;
}

void FingerprintManager::setRingColor(uint8_t control, uint8_t speed, uint8_t color, uint8_t count) {
    if (!_ready) return;
    _finger.LEDcontrol(control, speed, color, count);
}

String FingerprintManager::makeKey(uint16_t id) {
    return "u" + String(id);
}

void FingerprintManager::saveUserName(uint16_t id, const String& name) {
    String clean = name;
    clean.trim();
    if (clean.length() == 0) {
        clean = "User " + String(id);
    }
    if (clean.length() > 24) {
        clean = clean.substring(0, 24);
    }
    _prefs.putString(makeKey(id).c_str(), clean);
}

void FingerprintManager::removeUserName(uint16_t id) {
    String key = makeKey(id);
    if (_prefs.isKey(key.c_str())) {
        _prefs.remove(key.c_str());
    }
}

void FingerprintManager::clearAllUserNames() {
    _prefs.clear();
}

String FingerprintManager::getUserName(uint16_t id) {
    String key = makeKey(id);
    if (_prefs.isKey(key.c_str())) {
        return _prefs.getString(key.c_str(), "User " + String(id));
    }
    return "User " + String(id);
}

void FingerprintManager::refreshCountCache() {
    if (_ready) {
        if (_finger.getTemplateCount() == FINGERPRINT_OK) {
            _cachedCount = _finger.templateCount;
            return;
        }
    }
    uint16_t count = 0;
    for (uint16_t id = 1; id <= MAX_FINGER_ID; id++) {
        if (_prefs.isKey(makeKey(id).c_str())) count++;
    }
    _cachedCount = count;
}

void FingerprintManager::getUsersJson(JsonDocument& doc) {
    JsonArray arr = doc.to<JsonArray>();
    for (uint16_t id = 1; id <= MAX_FINGER_ID; id++) {
        String key = makeKey(id);
        if (_prefs.isKey(key.c_str())) {
            JsonObject obj = arr.add<JsonObject>();
            obj["id"] = id;
            obj["name"] = _prefs.getString(key.c_str(), "User " + String(id));
        }
    }
}

FingerScanResult FingerprintManager::pollScan() {
    FingerScanResult result;
    if (!_ready || isEnrolling()) return result;

    uint32_t now = millis();

    // Cho nguoi dung nhac ngon tay ra + het cooldown truoc khi cho phep quet lai
    if (_waitFingerRelease) {
        if (FP_USE_TOUCH_PIN) {
            if (!isFingerTouched() && (now - _lastResultMs) >= FP_POST_SCAN_COOLDOWN_MS) {
                _waitFingerRelease = false;
            }
            return result;
        } else {
            if ((now - _lastResultMs) < FP_POST_SCAN_COOLDOWN_MS) return result;
            if ((now - _lastScanMs) < FP_SCAN_INTERVAL_MS) return result;
            _lastScanMs = now;
            if (_finger.getImage() == FINGERPRINT_NOFINGER) {
                _waitFingerRelease = false;
            }
            return result;
        }
    }

    // Neu dung chan TOUCH_OUT thi chi goi UART khi co ngon tay cham vao cam bien
    if (FP_USE_TOUCH_PIN && !isFingerTouched()) {
        return result;
    }

    if ((now - _lastScanMs) < FP_SCAN_INTERVAL_MS) return result;
    _lastScanMs = now;

    uint8_t p = _finger.getImage();
    if (p == FINGERPRINT_NOFINGER) {
        return result;
    }
    if (p != FINGERPRINT_OK) {
        result.status = FingerScanStatus::ERROR;
        return result;
    }

    p = _finger.image2Tz();
    if (p != FINGERPRINT_OK) {
        result.status = FingerScanStatus::NOT_FOUND;
        _waitFingerRelease = true;
        _lastResultMs = now;
        return result;
    }

    p = _finger.fingerSearch();
    if (p == FINGERPRINT_OK) {
        result.status = FingerScanStatus::MATCH;
        result.id = _finger.fingerID;
        result.confidence = _finger.confidence;
        result.name = getUserName(result.id);
        _waitFingerRelease = true;
        _lastResultMs = now;
        return result;
    }

    if (p == FINGERPRINT_NOTFOUND) {
        result.status = FingerScanStatus::NOT_FOUND;
        _waitFingerRelease = true;
        _lastResultMs = now;
        return result;
    }

    result.status = FingerScanStatus::ERROR;
    return result;
}

void FingerprintManager::emitEnroll(const char* step, const char* message) {
    Serial.printf("[ENROLL] step=%s id=%u name=%s msg=%s\n",
                  step, _enrollId, _enrollName.c_str(), message);
    if (_enrollCallback) {
        _enrollCallback(step, _enrollId, _enrollName.c_str(), message);
    }
}

bool FingerprintManager::startEnroll(uint16_t id, const String& name) {
    if (!_ready) {
        _enrollId = id;
        _enrollName = name;
        emitEnroll("ERROR", "Cam bien R558S chua san sang");
        return false;
    }
    if (id < 1 || id > MAX_FINGER_ID) {
        _enrollId = id;
        _enrollName = name;
        emitEnroll("ERROR", "ID khong hop le (1-127)");
        return false;
    }
    if (isEnrolling()) {
        emitEnroll("ERROR", "Dang trong qua trinh them van tay khac");
        return false;
    }

    _enrollId = id;
    _enrollName = name;
    _enrollName.trim();
    if (_enrollName.length() == 0) {
        _enrollName = "User " + String(id);
    }
    _enrollState = EnrollState::WAIT_FINGER_1;
    _enrollStepStartMs = millis();

    setRingColor(FINGERPRINT_LED_BREATHING, 80, FINGERPRINT_LED_PURPLE);
    emitEnroll("PLACE_1", "Dat ngon tay lan 1 len cam bien");
    return true;
}

void FingerprintManager::cancelEnroll(const char* reason) {
    if (_enrollState == EnrollState::IDLE) return;
    _enrollState = EnrollState::IDLE;
    setRingColor(FINGERPRINT_LED_BREATHING, 120, FINGERPRINT_LED_BLUE);
    emitEnroll("ERROR", reason);
}

void FingerprintManager::updateEnroll() {
    if (_enrollState == EnrollState::IDLE) return;

    uint32_t now = millis();
    if ((now - _enrollStepStartMs) >= ENROLL_TIMEOUT_MS) {
        _enrollState = EnrollState::IDLE;
        setRingColor(FINGERPRINT_LED_FLASHING, 40, FINGERPRINT_LED_RED, 3);
        emitEnroll("TIMEOUT", "Het thoi gian cho, hay thu lai");
        return;
    }

    // Giam tai UART
    if ((now - _lastScanMs) < 100) return;
    _lastScanMs = now;

    switch (_enrollState) {
        case EnrollState::WAIT_FINGER_1: {
            uint8_t p = _finger.getImage();
            if (p != FINGERPRINT_OK) return;

            p = _finger.image2Tz(1);
            if (p != FINGERPRINT_OK) {
                emitEnroll("PLACE_1", "Anh mo, vui long dat lai ngon tay");
                return;
            }
            _enrollState = EnrollState::WAIT_REMOVE;
            _enrollStepStartMs = now;
            setRingColor(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_BLUE);
            emitEnroll("REMOVE", "Da nhan lan 1. Hay nhac ngon tay ra");
            break;
        }

        case EnrollState::WAIT_REMOVE: {
            uint8_t p = _finger.getImage();
            if (p == FINGERPRINT_NOFINGER) {
                _enrollState = EnrollState::WAIT_FINGER_2;
                _enrollStepStartMs = now;
                setRingColor(FINGERPRINT_LED_BREATHING, 80, FINGERPRINT_LED_PURPLE);
                emitEnroll("PLACE_2", "Dat lai cung ngon tay lan 2");
            }
            break;
        }

        case EnrollState::WAIT_FINGER_2: {
            uint8_t p = _finger.getImage();
            if (p != FINGERPRINT_OK) return;

            p = _finger.image2Tz(2);
            if (p != FINGERPRINT_OK) {
                emitEnroll("PLACE_2", "Anh mo, vui long dat lai lan 2");
                return;
            }

            p = _finger.createModel();
            if (p != FINGERPRINT_OK) {
                _enrollState = EnrollState::IDLE;
                setRingColor(FINGERPRINT_LED_FLASHING, 40, FINGERPRINT_LED_RED, 3);
                emitEnroll("ERROR", "Hai lan quet khong khop nhau");
                return;
            }

            p = _finger.storeModel(_enrollId);
            if (p != FINGERPRINT_OK) {
                _enrollState = EnrollState::IDLE;
                setRingColor(FINGERPRINT_LED_FLASHING, 40, FINGERPRINT_LED_RED, 3);
                emitEnroll("ERROR", "Khong luu duoc mau van tay vao R558S");
                return;
            }

            saveUserName(_enrollId, _enrollName);
            refreshCountCache();
            _enrollState = EnrollState::IDLE;
            _waitFingerRelease = true;
            _lastResultMs = now;
            setRingColor(FINGERPRINT_LED_FLASHING, 50, FINGERPRINT_LED_BLUE, 2);
            emitEnroll("SUCCESS", "Them van tay thanh cong!");
            break;
        }

        default:
            _enrollState = EnrollState::IDLE;
            break;
    }
}

bool FingerprintManager::deleteFinger(uint16_t id) {
    if (id < 1 || id > MAX_FINGER_ID) return false;
    bool ok = true;
    if (_ready) {
        uint8_t p = _finger.deleteModel(id);
        ok = (p == FINGERPRINT_OK);
    }
    if (ok) {
        removeUserName(id);
        refreshCountCache();
    }
    return ok;
}

bool FingerprintManager::emptyDatabase() {
    bool ok = true;
    if (_ready) {
        ok = (_finger.emptyDatabase() == FINGERPRINT_OK);
    }
    if (ok) {
        clearAllUserNames();
        _cachedCount = 0;
    }
    return ok;
}
