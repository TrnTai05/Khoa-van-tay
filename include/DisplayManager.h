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

    void hienKhoiDong(const char* d1, const char* d2);
    void hienThongBao(const char* tieuDe, const char* d1, const char* d2 = "", uint32_t ms = 2500);
    void hienChao(uint16_t id, const char* ten, bool laVanTay, const char* phu, uint32_t ms);
    void hienMenu();
    void hienNhap(const char* tieuDe, const char* d1, const char* chu, const char* goiY, bool che = false);
    void hienXacNhan(const char* tieuDe, const char* d1, const char* d2);
    void hienThemVT(const char* buoc, uint16_t id, const char* ten, const char* goiY);
    void hienTamKhoa(uint32_t giay);
    void hienCanhBao(const char* tieuDe, const char* chiTiet);
    void xoaManTam();

    void veManChinh(bool wifiOk, bool mqttOk, bool khoa, bool cuaMo,
                    bool fpOk, const String& nhapPin, bool baoDong,
                    const char* gio, const char* ngay, int16_t demNguoc = -1);
    void update();

    bool dangHienTam() const { return hienTam; }
    bool isReady() const { return ok; }

    static void boDau(const char* src, char* dst, size_t maxLen);

private:
    Adafruit_SH1106G oled;
    bool ok = false;
    bool hienTam = false;
    uint32_t hetTam = 0;

    bool canVeLai = true;
    bool cuWifi = false;
    bool cuMqtt = false;
    bool cuKhoa = false;
    bool cuCua = false;
    bool cuFp = false;
    bool cuBaoDong = false;
    String cuPin;
    String cuGio;
    String cuNgay;
    int16_t cuDem = -1;

    void veHeader(bool wifiOk, bool mqttOk, bool fpOk, const char* gio);
    void veGiua(int16_t y, const char* chu, uint8_t co);
};
