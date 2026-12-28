#pragma once

#include <Arduino.h>
#include <HardwareSerial.h>
#include <Adafruit_Fingerprint.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include "config.h"

enum TrangThaiQuet {
    VT_KHONG,
    VT_DUNG,
    VT_SAI,
    VT_LOI
};

struct KetQuaQuet {
    TrangThaiQuet tt = VT_KHONG;
    uint16_t id = 0;
    uint16_t diem = 0;
    String ten;
};

enum BuocThem {
    THEM_NGHI,
    THEM_LAN_1,
    THEM_NHA_TAY,
    THEM_LAN_2
};

typedef void (*ThemCallback)(const char* buoc, uint16_t id, const char* ten, const char* tb);

class FingerprintManager {
public:
    FingerprintManager();
    bool begin();

    bool isReady() const { return ok; }
    bool dangThem() const { return buoc != THEM_NGHI; }
    bool coCham() const;

    void datCallback(ThemCallback cb) { cbThem = cb; }

    KetQuaQuet quet();

    bool batDauThem(uint16_t id, const String& ten);
    void huyThem(const char* lyDo = "Da huy");
    void capNhatThem();

    bool xoa(uint16_t id);
    bool doiTen(uint16_t id, const String& tenMoi);
    bool doiId(uint16_t idCu, uint16_t idMoi, const String& tenMoi, String& loi);
    bool xoaTatCa();

    uint16_t laySoLuong() const { return soLuong; }
    void demLai();
    String layTen(uint16_t id);
    bool coId(uint16_t id);
    uint16_t timIdTrong();
    String tomTatId(size_t maxLen = 21);
    void layDsJson(JsonDocument& doc);

private:
    HardwareSerial fpSerial;
    Adafruit_Fingerprint finger;
    Preferences prefs;
    bool ok = false;

    uint16_t soLuong = 0;
    uint32_t lastScan = 0;
    bool choNhaTay = false;
    uint32_t lastKetQua = 0;

    BuocThem buoc = THEM_NGHI;
    uint16_t idThem = 0;
    String tenThem;
    uint32_t lucBatBuoc = 0;
    ThemCallback cbThem = nullptr;

    void baoBuoc(const char* tenBuoc, const char* tb);
    void luuTen(uint16_t id, const String& ten);
    void xoaTen(uint16_t id);
    void xoaHetTen();
    static String taoKey(uint16_t id);
};
