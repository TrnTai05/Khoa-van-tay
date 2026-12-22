#include "DisplayManager.h"

DisplayManager::DisplayManager()
    : _display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1) {}

bool DisplayManager::begin() {
    Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
    Wire.setClock(400000); // Fast-mode I2C 400kHz cho OLED muot hon
    if (!_display.begin(OLED_I2C_ADDR, true)) {
        _ready = false;
        Serial.println("[OLED] Khong tim thay man hinh SH1106 tai dia chi 0x3C");
        return false;
    }
    _ready = true;
    _forceRedraw = true;
    _display.clearDisplay();
    _display.setTextColor(SH110X_WHITE, SH110X_BLACK);
    _display.setTextWrap(false);
    _display.display();
    Serial.println("[OLED] Khoi tao SH1106 1.3 inch thanh cong (I2C 400kHz)");
    return true;
}

void DisplayManager::drawCenteredText(int16_t y, const char* text, uint8_t textSize) {
    _display.setTextSize(textSize);
    int16_t x1 = 0, y1 = 0;
    uint16_t w = 0, h = 0;
    _display.getTextBounds(text, 0, y, &x1, &y1, &w, &h);
    int16_t x = (OLED_WIDTH - static_cast<int16_t>(w)) / 2;
    if (x < 0) x = 0;
    _display.setCursor(x, y);
    _display.print(text);
}

void DisplayManager::drawHeader(bool wifiOk, bool mqttOk, bool fpReady, const char* timeStr) {
    _display.setTextSize(1);
    _display.setTextColor(SH110X_WHITE, SH110X_BLACK);

    char statusBuf[16];
    snprintf(statusBuf, sizeof(statusBuf), "W%d M%d F%d", wifiOk ? 1 : 0, mqttOk ? 1 : 0, fpReady ? 1 : 0);
    _display.setCursor(0, 2);
    _display.print(statusBuf);

    const char* clk = (timeStr && timeStr[0] != '\0') ? timeStr : "--:--:--";
    _display.setCursor(80, 2);
    _display.print(clk);

    _display.drawFastHLine(0, 12, OLED_WIDTH, SH110X_WHITE);
}

void DisplayManager::showBootScreen(const char* line1, const char* line2) {
    if (!_ready) return;
    _overlayActive = false;
    _forceRedraw = true;
    _display.clearDisplay();
    _display.setTextColor(SH110X_WHITE, SH110X_BLACK);
    drawCenteredText(6, "KHOA VAN TAY IOT", 1);
    _display.drawFastHLine(0, 18, OLED_WIDTH, SH110X_WHITE);
    drawCenteredText(28, line1, 1);
    drawCenteredText(44, line2, 1);
    _display.display();
}

void DisplayManager::showMessage(const char* title, const char* line1, const char* line2, uint32_t durationMs) {
    if (!_ready) return;
    _overlayActive = true;
    _overlayUntilMs = millis() + durationMs;

    _display.clearDisplay();
    _display.fillRect(0, 0, OLED_WIDTH, 14, SH110X_WHITE);
    _display.setTextColor(SH110X_BLACK, SH110X_WHITE);
    drawCenteredText(3, title, 1);

    _display.setTextColor(SH110X_WHITE, SH110X_BLACK);
    drawCenteredText(24, line1, 1);
    if (line2 && strlen(line2) > 0) {
        drawCenteredText(40, line2, 1);
    }
    _display.display();
}

void DisplayManager::showEnroll(const char* stepTitle, uint16_t id, const char* name, const char* hint) {
    if (!_ready) return;
    _overlayActive = true;
    _overlayUntilMs = millis() + ENROLL_TIMEOUT_MS + 2000;

    _display.clearDisplay();
    _display.fillRect(0, 0, OLED_WIDTH, 14, SH110X_WHITE);
    _display.setTextColor(SH110X_BLACK, SH110X_WHITE);
    drawCenteredText(3, "THEM VAN TAY", 1);

    _display.setTextColor(SH110X_WHITE, SH110X_BLACK);
    char idBuf[32];
    snprintf(idBuf, sizeof(idBuf), "ID:%u %s", id, name ? name : "");
    idBuf[21] = '\0';
    drawCenteredText(20, idBuf, 1);
    drawCenteredText(34, stepTitle, 1);
    drawCenteredText(49, hint, 1);
    _display.display();
}

void DisplayManager::showLockout(uint32_t remainingSec) {
    if (!_ready) return;
    _overlayActive = true;
    _overlayUntilMs = millis() + 1000;

    _display.clearDisplay();
    _display.fillRect(0, 0, OLED_WIDTH, 14, SH110X_WHITE);
    _display.setTextColor(SH110X_BLACK, SH110X_WHITE);
    drawCenteredText(3, "TAM KHOA!", 1);

    _display.setTextColor(SH110X_WHITE, SH110X_BLACK);
    drawCenteredText(22, "Sai qua 5 lan", 1);
    char buf[24];
    snprintf(buf, sizeof(buf), "Cho %lus...", static_cast<unsigned long>(remainingSec));
    drawCenteredText(40, buf, 2);
    _display.display();
}

void DisplayManager::showAlarm(const char* title, const char* detail) {
    if (!_ready) return;
    _overlayActive = true;
    _overlayUntilMs = millis() + 1500;

    _display.clearDisplay();
    _display.drawRect(0, 0, OLED_WIDTH, OLED_HEIGHT, SH110X_WHITE);
    _display.drawRect(2, 2, OLED_WIDTH - 4, OLED_HEIGHT - 4, SH110X_WHITE);
    _display.setTextColor(SH110X_WHITE, SH110X_BLACK);
    drawCenteredText(12, "! CANH BAO !", 1);
    drawCenteredText(28, title, 1);
    drawCenteredText(44, detail, 1);
    _display.display();
}

void DisplayManager::renderHome(bool wifiOk, bool mqttOk, bool locked, bool doorOpen,
                                bool fpReady, const String& pinBuffer, bool alarmActive,
                                const char* timeStr, const char* dateStr) {
    if (!_ready || _overlayActive) return;

    const char* safeTime = (timeStr && timeStr[0] != '\0') ? timeStr : "--:--:--";
    const char* safeDate = dateStr ? dateStr : "";

    // Dirty flag: chi ve lai OLED khi co thay doi trang thai hoac giay dong ho
    if (!_forceRedraw &&
        wifiOk == _lastWifiOk &&
        mqttOk == _lastMqttOk &&
        locked == _lastLocked &&
        doorOpen == _lastDoorOpen &&
        fpReady == _lastFpReady &&
        alarmActive == _lastAlarmActive &&
        pinBuffer == _lastPinBuffer &&
        _lastTimeStr == safeTime &&
        _lastDateStr == safeDate) {
        return;
    }

    _forceRedraw     = false;
    _lastWifiOk      = wifiOk;
    _lastMqttOk      = mqttOk;
    _lastLocked      = locked;
    _lastDoorOpen    = doorOpen;
    _lastFpReady     = fpReady;
    _lastAlarmActive = alarmActive;
    _lastPinBuffer   = pinBuffer;
    _lastTimeStr     = safeTime;
    _lastDateStr     = safeDate;

    _display.clearDisplay();
    drawHeader(wifiOk, mqttOk, fpReady, safeTime);

    _display.setTextColor(SH110X_WHITE, SH110X_BLACK);
    if (alarmActive) {
        drawCenteredText(17, "CANH BAO!", 2);
    } else {
        drawCenteredText(17, locked ? "DA KHOA" : "DA MO", 2);
    }

    _display.setTextSize(1);
    if (safeDate[0] != '\0') {
        char infoBuf[28];
        snprintf(infoBuf, sizeof(infoBuf), "Cua:%s %s", doorOpen ? "MO  " : "DONG", safeDate);
        drawCenteredText(37, infoBuf, 1);
    } else {
        drawCenteredText(37, doorOpen ? "Cua: DANG MO" : "Cua: DANG DONG", 1);
    }

    _display.drawFastHLine(0, 49, OLED_WIDTH, SH110X_WHITE);
    if (pinBuffer.length() > 0) {
        String masked = "PIN: ";
        for (size_t i = 0; i < pinBuffer.length(); i++) {
            masked += '*';
        }
        drawCenteredText(53, masked.c_str(), 1);
    } else {
        drawCenteredText(53, "Van tay / Nhap PIN+#", 1);
    }

    _display.display();
}

void DisplayManager::update() {
    if (_overlayActive && static_cast<int32_t>(millis() - _overlayUntilMs) >= 0) {
        _overlayActive = false;
        _forceRedraw = true;
    }
}

bool DisplayManager::isOverlayActive() const {
    return _overlayActive;
}
