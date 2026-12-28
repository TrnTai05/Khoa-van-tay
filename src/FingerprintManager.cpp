#include "FingerprintManager.h"

FingerprintManager::FingerprintManager()
    : fpSerial(2), finger(&fpSerial) {}

bool FingerprintManager::begin() {
    prefs.begin("fp_users", false);

    if (DUNG_CHAN_TOUCH) {
        pinMode(FP_TOUCH_PIN, INPUT_PULLDOWN);
    }

    finger.begin(FP_BAUD);
    fpSerial.begin(FP_BAUD, SERIAL_8N1, FP_RX, FP_TX);
    delay(100);

    if (finger.verifyPassword()) {
        ok = true;
        finger.getParameters();
        demLai();
        Serial.printf("AS608 ok, dung luong %u, da luu %u\n", finger.capacity, soLuong);
    } else {
        ok = false;
        demLai();
        Serial.println("Khong tim thay AS608");
    }
    return ok;
}

bool FingerprintManager::coCham() const {
    if (!DUNG_CHAN_TOUCH) return true;
    return digitalRead(FP_TOUCH_PIN) == TOUCH_ACTIVE;
}

String FingerprintManager::taoKey(uint16_t id) {
    return "u" + String(id);
}

void FingerprintManager::luuTen(uint16_t id, const String& ten) {
    String sach = ten;
    sach.trim();
    if (sach.length() == 0) sach = "User " + String(id);
    if (sach.length() > 24) sach = sach.substring(0, 24);
    prefs.putString(taoKey(id).c_str(), sach);
}

void FingerprintManager::xoaTen(uint16_t id) {
    String key = taoKey(id);
    if (prefs.isKey(key.c_str())) prefs.remove(key.c_str());
}

void FingerprintManager::xoaHetTen() {
    prefs.clear();
}

String FingerprintManager::layTen(uint16_t id) {
    String key = taoKey(id);
    if (prefs.isKey(key.c_str())) {
        return prefs.getString(key.c_str(), "User " + String(id));
    }
    return "User " + String(id);
}

bool FingerprintManager::coId(uint16_t id) {
    if (id < 1 || id > MAX_ID) return false;
    return prefs.isKey(taoKey(id).c_str());
}

uint16_t FingerprintManager::timIdTrong() {
    for (uint16_t id = 1; id <= MAX_ID; id++) {
        if (!prefs.isKey(taoKey(id).c_str())) return id;
    }
    return 0;
}

String FingerprintManager::tomTatId(size_t maxLen) {
    String out = "ID:";
    bool co = false;
    for (uint16_t id = 1; id <= MAX_ID; id++) {
        if (prefs.isKey(taoKey(id).c_str())) {
            String them = co ? ("," + String(id)) : (" " + String(id));
            if (out.length() + them.length() > maxLen) {
                if (out.length() + 2 <= maxLen) out += "..";
                break;
            }
            out += them;
            co = true;
        }
    }
    if (!co) return "ID: (trong)";
    return out;
}

void FingerprintManager::demLai() {
    if (ok && finger.getTemplateCount() == FINGERPRINT_OK) {
        soLuong = finger.templateCount;
        return;
    }
    uint16_t dem = 0;
    for (uint16_t id = 1; id <= MAX_ID; id++) {
        if (prefs.isKey(taoKey(id).c_str())) dem++;
    }
    soLuong = dem;
}

void FingerprintManager::layDsJson(JsonDocument& doc) {
    JsonArray arr = doc.to<JsonArray>();
    for (uint16_t id = 1; id <= MAX_ID; id++) {
        String key = taoKey(id);
        if (prefs.isKey(key.c_str())) {
            JsonObject obj = arr.add<JsonObject>();
            obj["id"] = id;
            obj["name"] = prefs.getString(key.c_str(), "User " + String(id));
        }
    }
}

KetQuaQuet FingerprintManager::quet() {
    KetQuaQuet kq;
    if (!ok || dangThem()) return kq;

    uint32_t now = millis();

    if (choNhaTay) {
        if (DUNG_CHAN_TOUCH) {
            if (!coCham() && (now - lastKetQua) >= FP_COOLDOWN_MS) choNhaTay = false;
            return kq;
        } else {
            if ((now - lastKetQua) < FP_COOLDOWN_MS) return kq;
            if ((now - lastScan) < FP_SCAN_MS) return kq;
            lastScan = now;
            if (finger.getImage() == FINGERPRINT_NOFINGER) choNhaTay = false;
            return kq;
        }
    }

    if (DUNG_CHAN_TOUCH && !coCham()) return kq;
    if ((now - lastScan) < FP_SCAN_MS) return kq;
    lastScan = now;

    uint8_t p = finger.getImage();
    if (p == FINGERPRINT_NOFINGER) return kq;
    if (p != FINGERPRINT_OK) {
        kq.tt = VT_LOI;
        choNhaTay = true;
        lastKetQua = now;
        return kq;
    }

    p = finger.image2Tz();
    if (p != FINGERPRINT_OK) {
        kq.tt = VT_SAI;
        choNhaTay = true;
        lastKetQua = now;
        return kq;
    }

    p = finger.fingerSearch();
    if (p == FINGERPRINT_OK) {
        kq.tt = VT_DUNG;
        kq.id = finger.fingerID;
        kq.diem = finger.confidence;
        kq.ten = layTen(kq.id);
        choNhaTay = true;
        lastKetQua = now;
        return kq;
    }

    if (p == FINGERPRINT_NOTFOUND) {
        kq.tt = VT_SAI;
        choNhaTay = true;
        lastKetQua = now;
        return kq;
    }

    kq.tt = VT_LOI;
    choNhaTay = true;
    lastKetQua = now;
    return kq;
}

void FingerprintManager::baoBuoc(const char* tenBuoc, const char* tb) {
    Serial.printf("Them VT: %s id=%u %s\n", tenBuoc, idThem, tb);
    if (cbThem) cbThem(tenBuoc, idThem, tenThem.c_str(), tb);
}

bool FingerprintManager::batDauThem(uint16_t id, const String& ten) {
    if (!ok) {
        idThem = id;
        tenThem = ten;
        baoBuoc("ERROR", "AS608 chua san sang");
        return false;
    }
    if (id < 1 || id > MAX_ID) {
        idThem = id;
        tenThem = ten;
        baoBuoc("ERROR", "ID khong hop le (1-127)");
        return false;
    }
    if (dangThem()) {
        baoBuoc("ERROR", "Dang them van tay khac");
        return false;
    }

    idThem = id;
    tenThem = ten;
    tenThem.trim();
    if (tenThem.length() == 0) tenThem = "User " + String(id);
    buoc = THEM_LAN_1;
    lucBatBuoc = millis();

    baoBuoc("PLACE_1", "Dat ngon tay lan 1");
    return true;
}

void FingerprintManager::huyThem(const char* lyDo) {
    if (buoc == THEM_NGHI) return;
    buoc = THEM_NGHI;
    baoBuoc("ERROR", lyDo);
}

void FingerprintManager::capNhatThem() {
    if (buoc == THEM_NGHI) return;

    uint32_t now = millis();
    if ((now - lucBatBuoc) >= ENROLL_CHO_MS) {
        buoc = THEM_NGHI;
        baoBuoc("TIMEOUT", "Het gio cho, thu lai");
        return;
    }

    if ((now - lastScan) < 100) return;
    lastScan = now;

    if (buoc == THEM_LAN_1) {
        if (finger.getImage() != FINGERPRINT_OK) return;
        if (finger.image2Tz(1) != FINGERPRINT_OK) {
            baoBuoc("PLACE_1", "Anh mo, dat lai ngon tay");
            return;
        }
        buoc = THEM_NHA_TAY;
        lucBatBuoc = now;
        baoBuoc("REMOVE", "Nhac ngon tay ra");
    } else if (buoc == THEM_NHA_TAY) {
        if (finger.getImage() == FINGERPRINT_NOFINGER) {
            buoc = THEM_LAN_2;
            lucBatBuoc = now;
            baoBuoc("PLACE_2", "Dat lai ngon tay lan 2");
        }
    } else if (buoc == THEM_LAN_2) {
        if (finger.getImage() != FINGERPRINT_OK) return;
        if (finger.image2Tz(2) != FINGERPRINT_OK) {
            baoBuoc("PLACE_2", "Anh mo, dat lai lan 2");
            return;
        }
        if (finger.createModel() != FINGERPRINT_OK) {
            buoc = THEM_NGHI;
            baoBuoc("ERROR", "2 lan quet khong khop");
            return;
        }
        if (finger.storeModel(idThem) != FINGERPRINT_OK) {
            buoc = THEM_NGHI;
            baoBuoc("ERROR", "Loi luu vao AS608");
            return;
        }

        luuTen(idThem, tenThem);
        demLai();
        buoc = THEM_NGHI;
        choNhaTay = true;
        lastKetQua = now;
        baoBuoc("SUCCESS", "Them thanh cong");
    }
}

bool FingerprintManager::xoa(uint16_t id) {
    if (id < 1 || id > MAX_ID) return false;
    bool done = true;
    if (ok) done = (finger.deleteModel(id) == FINGERPRINT_OK);
    if (done) {
        xoaTen(id);
        demLai();
    }
    return done;
}

bool FingerprintManager::doiTen(uint16_t id, const String& tenMoi) {
    if (id < 1 || id > MAX_ID) return false;
    String sach = tenMoi;
    sach.trim();
    if (sach.length() == 0) return false;
    luuTen(id, sach);
    return true;
}

bool FingerprintManager::doiId(uint16_t idCu, uint16_t idMoi, const String& tenMoi, String& loi) {
    if (!ok) {
        loi = "AS608 chua san sang";
        return false;
    }
    if (idCu < 1 || idCu > MAX_ID || idMoi < 1 || idMoi > MAX_ID) {
        loi = "ID khong hop le (1-127)";
        return false;
    }

    String sach = tenMoi;
    sach.trim();

    if (idCu == idMoi) {
        if (sach.length() > 0) {
            luuTen(idCu, sach);
            return true;
        }
        loi = "ID moi phai khac ID cu";
        return false;
    }

    if (finger.loadModel(idMoi) == FINGERPRINT_OK) {
        loi = "ID moi da ton tai";
        return false;
    }

    if (finger.loadModel(idCu) != FINGERPRINT_OK) {
        loi = "Khong tim thay ID cu";
        return false;
    }

    if (finger.storeModel(idMoi) != FINGERPRINT_OK) {
        loi = "Khong luu sang ID moi duoc";
        return false;
    }

    String tenCuoi = sach;
    if (tenCuoi.length() == 0) {
        String cu = layTen(idCu);
        tenCuoi = (cu == ("User " + String(idCu))) ? ("User " + String(idMoi)) : cu;
    }

    uint8_t kqXoa = finger.deleteModel(idCu);
    if (kqXoa != FINGERPRINT_OK) kqXoa = finger.deleteModel(idCu);

    luuTen(idMoi, tenCuoi);
    if (kqXoa == FINGERPRINT_OK) {
        xoaTen(idCu);
        demLai();
        return true;
    }

    demLai();
    loi = "Da doi nhung chua xoa duoc ID cu";
    return false;
}

bool FingerprintManager::xoaTatCa() {
    bool done = true;
    if (ok) done = (finger.emptyDatabase() == FINGERPRINT_OK);
    if (done) {
        xoaHetTen();
        soLuong = 0;
    }
    return done;
}
