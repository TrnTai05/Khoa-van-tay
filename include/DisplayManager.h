#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "config.h"

class DisplayManager {
public:
    DisplayManager();
    bool begin();

    void showBootScreen(const char* line1, const char* line2);
    void showMessage(const char* title, const char* line1, const char* line2 = "", uint32_t durationMs = 2500);
    void showEnroll(const char* stepTitle, uint16_t id, const char* name, const char* hint);
    void showLockout(uint32_t remainingSec);
    void showAlarm(const char* title, const char* detail);

    void renderHome(bool wifiOk, bool mqttOk, bool locked, bool doorOpen,
                    bool fpReady, const String& pinBuffer, bool alarmActive,
                    const char* timeStr, const char* dateStr);
    void update();

    bool isOverlayActive() const;
    bool isReady() const { return _ready; }

private:
    Adafruit_SH1106G _display;
    bool _ready = false;
    bool _overlayActive = false;
    uint32_t _overlayUntilMs = 0;

    // Dirty-flag snapshot de tranh ve lai OLED khong can thiet
    bool   _forceRedraw     = true;
    bool   _lastWifiOk      = false;
    bool   _lastMqttOk      = false;
    bool   _lastLocked      = false;
    bool   _lastDoorOpen    = false;
    bool   _lastFpReady     = false;
    bool   _lastAlarmActive = false;
    String _lastPinBuffer;
    String _lastTimeStr;
    String _lastDateStr;

    void drawHeader(bool wifiOk, bool mqttOk, bool fpReady, const char* timeStr);
    void drawCenteredText(int16_t y, const char* text, uint8_t textSize);
};
