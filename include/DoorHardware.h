#pragma once

#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"

enum KieuBip {
    BIP_NONE,
    BIP_PHIM,
    BIP_OK,
    BIP_LOI,
    BIP_BAO
};

class DoorHardware {
public:
    DoorHardware();
    void begin();

    void dongCua();
    void moCua();
    bool isLocked() const { return khoa; }
    bool dangXoay() const;

    bool docCamBienCua();
    bool isDoorOpen() const { return cuaMo; }
    bool vuaMoCua() const { return vuaMo; }
    bool vuaDongCua() const { return vuaDong; }

    void bip(KieuBip kieu);
    void batBaoDong(bool bat);
    void tatBaoDong();
    bool isAlarm() const { return dangBaoDong; }

    void update();

private:
    Servo servo;
    bool daGanServo = false;
    uint32_t lucThaoServo = 0;
    uint32_t hetXoay = 0;
    bool khoa = true;

    bool rawCua = false;
    bool cuaMo = false;
    bool vuaMo = false;
    bool vuaDong = false;
    uint32_t lastDebounce = 0;

    struct BuocCoi {
        bool bat;
        uint16_t ms;
    };
    BuocCoi dsBuoc[8];
    uint8_t soBuoc = 0;
    uint8_t buocHienTai = 0;
    uint32_t lucBatBuoc = 0;

    bool dangBaoDong = false;
    uint32_t lastBaoDong = 0;
    bool phaBaoDong = false;

    void quayServo(int goc);
    void capNhatLed();
    void datCoi(bool bat);
    void chayChuoi(const BuocCoi* ds, uint8_t n);
};
