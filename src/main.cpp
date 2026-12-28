#include <Arduino.h>
#include <Keypad.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <esp_task_wdt.h>
#include <time.h>

#include "config.h"
#include "DisplayManager.h"
#include "DoorHardware.h"
#include "FingerprintManager.h"
#include "MqttManager.h"

char phim[KP_ROWS][KP_COLS] = {
    {'1', '2', '3'},
    {'4', '5', '6'},
    {'7', '8', '9'},
    {'*', '0', '#'}
};
byte chanHang[KP_ROWS] = {KP_R1, KP_R2, KP_R3, KP_R4};
byte chanCot[KP_COLS] = {KP_C1, KP_C2, KP_C3};
Keypad banPhim(makeKeymap(phim), chanHang, chanCot, KP_ROWS, KP_COLS);

enum CheDo {
    HOME,
    CHAO,
    MENU,
    NHAP_ID_THEM,
    CHO_THEM,
    NHAP_ID_XOA,
    XAC_NHAN_XOA_HET,
    DOI_PIN_1,
    DOI_PIN_2
};

enum LoaiBaoDong {
    BD_KHONG,
    BD_MO_LAU,
    BD_CAY_CUA
};

DisplayManager oled;
DoorHardware cua;
FingerprintManager vanTay;
MqttManager mqtt;
Preferences luuPin;

CheDo cheDo = HOME;
bool canVeMenu = false;
uint32_t lucBamMenu = 0;
uint32_t hetChao = 0;
String oNhapMenu;
String pinTam;
uint16_t idGoiY = 1;

bool veMenuSauThem = false;
const char* cachThem = "MQTT";

String pin;
String nhapPin;
uint32_t lastPhim = 0;

uint8_t soLanSai = 0;
bool tamKhoa = false;
uint32_t hetTamKhoa = 0;

bool choTuKhoa = false;
uint32_t lucTuKhoa = 0;
bool daMoSauLenh = false;

uint32_t lucMoCua = 0;
bool daBaoMoLau = false;
bool choKiemTraDong = false;
uint32_t lucKiemTraDong = 0;

LoaiBaoDong loaiBaoDong = BD_KHONG;
bool ntpOk = false;

uint32_t lastGui = 0;
uint32_t lastVe = 0;

bool pinHopLe(const String& p) {
    if (p.length() < PIN_MIN || p.length() > PIN_MAX) return false;
    for (size_t i = 0; i < p.length(); i++) {
        if (p[i] < '0' || p[i] > '9') return false;
    }
    return true;
}

void docPin() {
    luuPin.begin("door_cfg", false);
    pin = luuPin.getString("pin", DEFAULT_PIN);
    if (!pinHopLe(pin)) {
        pin = DEFAULT_PIN;
        luuPin.putString("pin", pin);
    }
}

void ghiPin(const String& p) {
    pin = p;
    luuPin.putString("pin", pin);
}

void guiTrangThai() {
    mqtt.guiTrangThai(cua.isLocked(), cua.isDoorOpen(), cua.isAlarm(), tamKhoa, vanTay.laySoLuong(), vanTay.isReady());
    lastGui = millis();
}

void guiDanhSach() {
    JsonDocument doc;
    vanTay.layDsJson(doc);
    mqtt.guiDsUser(doc);
}

void tatCanhBao(const char* lyDo) {
    if (cua.isAlarm() || loaiBaoDong != BD_KHONG) {
        cua.tatBaoDong();
        loaiBaoDong = BD_KHONG;
        oled.xoaManTam();
        mqtt.guiCanhBao("ALERT_CLEARED", "INFO", lyDo);
    }
    daBaoMoLau = false;
}

void layGio(char* gioBuf, size_t gioLen, char* ngayBuf, size_t ngayLen) {
    struct tm t;
    if (getLocalTime(&t, 0) && (t.tm_year + 1900) >= 2024) {
        snprintf(gioBuf, gioLen, "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
        snprintf(ngayBuf, ngayLen, "%02d/%02d/%04d", t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
    } else {
        snprintf(gioBuf, gioLen, "--:--:--");
        if (ngayLen > 0) ngayBuf[0] = '\0';
    }
}

void vaoMenu() {
    cheDo = MENU;
    oNhapMenu = "";
    pinTam = "";
    lucBamMenu = millis();
    canVeMenu = true;
}

void veHome() {
    cheDo = HOME;
    oNhapMenu = "";
    pinTam = "";
    canVeMenu = false;
    nhapPin = "";
}

void veManMenu() {
    canVeMenu = false;
    if (cheDo == MENU) {
        oled.hienMenu();
    } else if (cheDo == NHAP_ID_THEM) {
        char d1[28];
        if (idGoiY > 0) snprintf(d1, sizeof(d1), "Goi y ID:%u (#=chon)", idGoiY);
        else snprintf(d1, sizeof(d1), "Bo nho da day");
        oled.hienNhap("THEM VAN TAY", d1, oNhapMenu.c_str(), "#:OK  *:Quay lai", false);
    } else if (cheDo == NHAP_ID_XOA) {
        String tom = vanTay.tomTatId(21);
        oled.hienNhap("XOA VAN TAY", tom.c_str(), oNhapMenu.c_str(), "#:Xoa  *:Quay lai", false);
    } else if (cheDo == XAC_NHAN_XOA_HET) {
        char d1[28];
        snprintf(d1, sizeof(d1), "Da luu: %u mau", vanTay.laySoLuong());
        oled.hienXacNhan("XOA TAT CA?", d1, "Khong the hoan tac");
    } else if (cheDo == DOI_PIN_1) {
        oled.hienNhap("DOI PIN (1/2)", "Nhap PIN moi (4-8)", oNhapMenu.c_str(), "#:Tiep  *:Quay lai", true);
    } else if (cheDo == DOI_PIN_2) {
        oled.hienNhap("DOI PIN (2/2)", "Nhap lai PIN moi", oNhapMenu.c_str(), "#:Luu  *:Quay lai", true);
    }
}

void moKhoa(const char* cach, int32_t id, const char* ten, const char* tb, bool moMenu) {
    soLanSai = 0;
    tamKhoa = false;
    tatCanhBao("Xac thuc dung, tat bao dong");

    cua.moCua();
    cua.bip(BIP_OK);
    daMoSauLenh = true;

    uint32_t now = millis();
    if (moMenu) {
        choTuKhoa = false;
        cheDo = CHAO;
        oNhapMenu = "";
        lucBamMenu = now;
        hetChao = now + CHAO_MS;

        bool laVt = (strcmp(cach, "FINGERPRINT") == 0);
        if (laVt) {
            Serial.printf("Mo cua: %s (#%ld)\n", ten ? ten : "", (long)id);
            oled.hienChao((uint16_t)(id > 0 ? id : 0), ten, true, "Cua mo | Cho menu", CHAO_MS);
        } else {
            Serial.println("Mo cua: PIN");
            oled.hienChao(0, "ADMIN", false, "Cua mo | Cho menu", CHAO_MS);
        }
    } else {
        veHome();
        choTuKhoa = true;
        lucTuKhoa = now + AUTO_LOCK_MS;
        oled.hienThongBao("MO KHOA TU XA", tb, "Tu dong sau 8s", 2200);
    }

    mqtt.guiSuKien("UNLOCK", cach, id, ten, tb);
    guiTrangThai();
}

void khoaCua(const char* cach, const char* lyDo) {
    choTuKhoa = false;
    daMoSauLenh = false;
    bool dangMo = cua.isDoorOpen();
    veHome();

    cua.dongCua();
    cua.bip(BIP_BAO);

    choKiemTraDong = dangMo;
    lucKiemTraDong = millis() + SERVO_GRACE_MS + 200;

    oled.hienThongBao("DA DONG CUA", lyDo, "", 1800);
    mqtt.guiSuKien("LOCK", cach, -1, "", lyDo);
    guiTrangThai();
}

void baoSai(const char* cach, const char* tb) {
    soLanSai++;
    cua.bip(BIP_LOI);

    char sub[32];
    snprintf(sub, sizeof(sub), "Sai %u/%u lan", soLanSai, MAX_SAI);
    char full[64];
    snprintf(full, sizeof(full), "%s (%u/%u)", tb, soLanSai, MAX_SAI);
    oled.hienThongBao("TU CHOI", tb, sub, 2000);
    mqtt.guiSuKien("AUTH_FAIL", cach, -1, "", full);

    if (soLanSai >= MAX_SAI) {
        tamKhoa = true;
        hetTamKhoa = millis() + LOCKOUT_MS;
        soLanSai = 0;
        mqtt.guiCanhBao("AUTH_LOCKOUT", "HIGH", "Sai 5 lan lien tiep, tam khoa 30s");
        guiTrangThai();
    }
}

void themVtBanPhim(uint16_t id) {
    if (id < 1 || id > MAX_ID) {
        cua.bip(BIP_LOI);
        oled.hienThongBao("ID SAI", "Chon tu 1 den 127", "", 1800);
        oNhapMenu = "";
        lucBamMenu = millis() + 1800;
        canVeMenu = true;
        return;
    }

    String ten = "User " + String(id);
    veMenuSauThem = true;
    cachThem = "KEYPAD";
    cheDo = CHO_THEM;
    oNhapMenu = "";
    lucBamMenu = millis();
    vanTay.batDauThem(id, ten);
}

void khiTienTrinhThem(const char* buoc, uint16_t id, const char* ten, const char* tb) {
    mqtt.guiTrangThaiThem(buoc, id, ten, tb);
    lucBamMenu = millis();

    if (strcmp(buoc, "PLACE_1") == 0) {
        cua.bip(BIP_PHIM);
        oled.hienThemVT("Dat ngon tay lan 1", id, ten, "*: Huy");
    } else if (strcmp(buoc, "REMOVE") == 0) {
        cua.bip(BIP_BAO);
        oled.hienThemVT("Nhac ngon tay ra", id, ten, "Cho buoc tiep");
    } else if (strcmp(buoc, "PLACE_2") == 0) {
        cua.bip(BIP_PHIM);
        oled.hienThemVT("Dat ngon tay lan 2", id, ten, "Cung ngon tay");
    } else if (strcmp(buoc, "SUCCESS") == 0) {
        cua.bip(BIP_OK);
        oled.hienThongBao("THANH CONG", "Da luu van tay", ten, 2200);
        mqtt.guiSuKien("ENROLL", cachThem, id, ten, "Them van tay thanh cong");
        guiDanhSach();
        guiTrangThai();
        if (veMenuSauThem) {
            cheDo = MENU;
            lucBamMenu = millis() + 2200;
            canVeMenu = true;
        } else {
            veHome();
        }
    } else {
        cua.bip(BIP_LOI);
        oled.hienThongBao("THEM LOI", tb, "", 2200);
        if (veMenuSauThem) {
            cheDo = MENU;
            lucBamMenu = millis() + 2200;
            canVeMenu = true;
        } else {
            veHome();
        }
    }
}

void khiNhanLenh(const JsonDocument& doc) {
    const char* cmd = doc["cmd"] | "";
    Serial.printf("Lenh: %s\n", cmd);

    if (strcmp(cmd, "unlock") == 0) {
        if (vanTay.dangThem()) {
            veMenuSauThem = false;
            vanTay.huyThem("Huy do mo cua");
        }
        moKhoa("MQTT", 0, "Remote", "Mo cua tu xa", false);
    } else if (strcmp(cmd, "lock") == 0) {
        if (vanTay.dangThem()) {
            veMenuSauThem = false;
            vanTay.huyThem("Huy do dong cua");
        }
        khoaCua("MQTT", "Dong cua tu xa");
    } else if (strcmp(cmd, "enroll") == 0) {
        uint16_t id = doc["id"] | 0;
        const char* ten = doc["name"] | "";
        veMenuSauThem = false;
        cachThem = "MQTT";
        cheDo = CHO_THEM;
        vanTay.batDauThem(id, String(ten));
    } else if (strcmp(cmd, "delete") == 0) {
        uint16_t id = doc["id"] | 0;
        String ten = vanTay.layTen(id);
        if (vanTay.xoa(id)) {
            cua.bip(BIP_OK);
            char tb[40];
            snprintf(tb, sizeof(tb), "Da xoa ID #%u", id);
            oled.hienThongBao("XOA VAN TAY", tb, ten.c_str(), 2000);
            mqtt.guiSuKien("DELETE", "MQTT", id, ten.c_str(), tb);
            guiDanhSach();
            guiTrangThai();
        } else {
            cua.bip(BIP_LOI);
            mqtt.guiSuKien("DELETE", "MQTT", id, ten.c_str(), "Xoa that bai");
        }
    } else if (strcmp(cmd, "rename") == 0) {
        uint16_t id = doc["id"] | 0;
        const char* ten = doc["name"] | "";
        if (vanTay.doiTen(id, String(ten))) {
            cua.bip(BIP_BAO);
            char tb[44];
            snprintf(tb, sizeof(tb), "Doi ten ID #%u", id);
            oled.hienThongBao("DOI TEN OK", tb, ten, 2000);
            mqtt.guiSuKien("RENAME", "MQTT", id, ten, tb);
            guiDanhSach();
        } else {
            cua.bip(BIP_LOI);
            mqtt.guiSuKien("RENAME", "MQTT", id, ten, "Doi ten that bai");
        }
    } else if (strcmp(cmd, "change_id") == 0) {
        uint16_t idCu = doc["old_id"] | 0;
        uint16_t idMoi = doc["new_id"] | 0;
        const char* ten = doc["name"] | "";
        String loi;
        if (vanTay.doiId(idCu, idMoi, String(ten), loi)) {
            cua.bip(BIP_OK);
            String tenMoi = vanTay.layTen(idMoi);
            char tb[48];
            if (idCu == idMoi) {
                snprintf(tb, sizeof(tb), "Doi ten ID #%u", idMoi);
                oled.hienThongBao("DOI TEN OK", tb, tenMoi.c_str(), 2000);
                mqtt.guiSuKien("RENAME", "MQTT", idMoi, tenMoi.c_str(), tb);
            } else {
                snprintf(tb, sizeof(tb), "Doi ID #%u -> #%u", idCu, idMoi);
                oled.hienThongBao("DOI ID OK", tb, tenMoi.c_str(), 2000);
                mqtt.guiSuKien("CHANGE_ID", "MQTT", idMoi, tenMoi.c_str(), tb);
            }
            guiDanhSach();
            guiTrangThai();
        } else {
            cua.bip(BIP_LOI);
            oled.hienThongBao("DOI ID LOI", loi.c_str(), "", 2200);
            mqtt.guiSuKien("CHANGE_ID", "MQTT", idCu, ten, loi.c_str());
            guiDanhSach();
            guiTrangThai();
        }
    } else if (strcmp(cmd, "empty") == 0) {
        if (vanTay.xoaTatCa()) {
            cua.bip(BIP_OK);
            oled.hienThongBao("XOA TAT CA", "Da xoa sach VT", "", 2200);
            mqtt.guiSuKien("DELETE", "MQTT", -1, "ALL", "Da xoa toan bo van tay");
            guiDanhSach();
            guiTrangThai();
        } else {
            cua.bip(BIP_LOI);
            mqtt.guiSuKien("DELETE", "MQTT", -1, "ALL", "Xoa tat ca that bai");
        }
    } else if (strcmp(cmd, "set_pin") == 0) {
        String p = doc["pin"] | "";
        if (pinHopLe(p)) {
            ghiPin(p);
            cua.bip(BIP_OK);
            oled.hienThongBao("DOI PIN", "Da luu PIN moi", "", 2000);
            mqtt.guiSuKien("PIN_CHANGED", "MQTT", -1, "Admin", "Da doi mat khau PIN");
        } else {
            cua.bip(BIP_LOI);
            mqtt.guiSuKien("PIN_CHANGED", "MQTT", -1, "Admin", "PIN phai 4-8 so");
        }
    } else if (strcmp(cmd, "silence") == 0) {
        tatCanhBao("Tat coi tu xa");
        oled.hienThongBao("BAO DONG", "Da tat coi", "", 1500);
        guiTrangThai();
    } else if (strcmp(cmd, "sync") == 0) {
        guiTrangThai();
        guiDanhSach();
    }
}

void xuLyPhimMenu(char k) {
    lucBamMenu = millis();

    if (cheDo == CHAO) {
        oled.xoaManTam();
        vaoMenu();
        if (k == '*') {
            khoaCua("KEYPAD", "Dong cua tu menu");
            return;
        }
    }

    if (cheDo == MENU) {
        if (k == '1') {
            idGoiY = vanTay.timIdTrong();
            oNhapMenu = "";
            cheDo = NHAP_ID_THEM;
            canVeMenu = true;
        } else if (k == '2') {
            oNhapMenu = "";
            cheDo = NHAP_ID_XOA;
            canVeMenu = true;
        } else if (k == '3') {
            cheDo = XAC_NHAN_XOA_HET;
            canVeMenu = true;
        } else if (k == '4') {
            oNhapMenu = "";
            pinTam = "";
            cheDo = DOI_PIN_1;
            canVeMenu = true;
        } else if (k == '5' || k == '*') {
            khoaCua("KEYPAD", "Dong cua tu menu");
        }
    } else if (cheDo == NHAP_ID_THEM) {
        if (k == '*') {
            if (oNhapMenu.length() > 0) {
                oNhapMenu = "";
                canVeMenu = true;
            } else {
                vaoMenu();
            }
        } else if (k == '#') {
            uint16_t id = (oNhapMenu.length() == 0) ? idGoiY : (uint16_t)oNhapMenu.toInt();
            themVtBanPhim(id);
        } else if (k >= '0' && k <= '9' && oNhapMenu.length() < 3) {
            oNhapMenu += k;
            canVeMenu = true;
        }
    } else if (cheDo == NHAP_ID_XOA) {
        if (k == '*') {
            if (oNhapMenu.length() > 0) {
                oNhapMenu = "";
                canVeMenu = true;
            } else {
                vaoMenu();
            }
        } else if (k == '#') {
            if (oNhapMenu.length() == 0) return;
            uint16_t id = (uint16_t)oNhapMenu.toInt();
            oNhapMenu = "";
            if (id < 1 || id > MAX_ID) {
                cua.bip(BIP_LOI);
                oled.hienThongBao("ID SAI", "Chon tu 1 den 127", "", 1800);
            } else {
                String ten = vanTay.layTen(id);
                if (vanTay.xoa(id)) {
                    cua.bip(BIP_OK);
                    char tb[32];
                    snprintf(tb, sizeof(tb), "Da xoa ID #%u", id);
                    oled.hienThongBao("DA XOA", tb, ten.c_str(), 2000);
                    mqtt.guiSuKien("DELETE", "KEYPAD", id, ten.c_str(), tb);
                    guiDanhSach();
                    guiTrangThai();
                } else {
                    cua.bip(BIP_LOI);
                    char tb[32];
                    snprintf(tb, sizeof(tb), "Khong thay ID #%u", id);
                    oled.hienThongBao("XOA LOI", tb, "", 2000);
                }
            }
            cheDo = MENU;
            lucBamMenu = millis() + 2000;
            canVeMenu = true;
        } else if (k >= '0' && k <= '9' && oNhapMenu.length() < 3) {
            oNhapMenu += k;
            canVeMenu = true;
        }
    } else if (cheDo == XAC_NHAN_XOA_HET) {
        if (k == '#') {
            if (vanTay.xoaTatCa()) {
                cua.bip(BIP_OK);
                oled.hienThongBao("DA XOA HET", "Bo nho trong", "", 2200);
                mqtt.guiSuKien("DELETE", "KEYPAD", -1, "ALL", "Da xoa toan bo van tay");
                guiDanhSach();
                guiTrangThai();
            } else {
                cua.bip(BIP_LOI);
                oled.hienThongBao("XOA LOI", "Kiem tra cam bien", "", 2000);
            }
            cheDo = MENU;
            lucBamMenu = millis() + 2200;
            canVeMenu = true;
        } else if (k == '*') {
            vaoMenu();
        }
    } else if (cheDo == DOI_PIN_1) {
        if (k == '*') {
            if (oNhapMenu.length() > 0) {
                oNhapMenu = "";
                canVeMenu = true;
            } else {
                vaoMenu();
            }
        } else if (k == '#') {
            if (pinHopLe(oNhapMenu)) {
                pinTam = oNhapMenu;
                oNhapMenu = "";
                cheDo = DOI_PIN_2;
                canVeMenu = true;
            } else {
                cua.bip(BIP_LOI);
                oNhapMenu = "";
                oled.hienThongBao("PIN SAI", "Can 4 den 8 so", "", 1800);
                lucBamMenu = millis() + 1800;
                canVeMenu = true;
            }
        } else if (k >= '0' && k <= '9' && oNhapMenu.length() < PIN_MAX) {
            oNhapMenu += k;
            canVeMenu = true;
        }
    } else if (cheDo == DOI_PIN_2) {
        if (k == '*') {
            if (oNhapMenu.length() > 0) {
                oNhapMenu = "";
                canVeMenu = true;
            } else {
                vaoMenu();
            }
        } else if (k == '#') {
            if (oNhapMenu == pinTam && pinHopLe(pinTam)) {
                ghiPin(pinTam);
                cua.bip(BIP_OK);
                oled.hienThongBao("DOI PIN OK", "Da luu PIN moi", "", 2000);
                mqtt.guiSuKien("PIN_CHANGED", "KEYPAD", -1, "Admin", "Da doi mat khau PIN");
            } else {
                cua.bip(BIP_LOI);
                oled.hienThongBao("DOI PIN LOI", "2 lan khong khop", "", 2000);
            }
            pinTam = "";
            oNhapMenu = "";
            cheDo = MENU;
            lucBamMenu = millis() + 2000;
            canVeMenu = true;
        } else if (k >= '0' && k <= '9' && oNhapMenu.length() < PIN_MAX) {
            oNhapMenu += k;
            canVeMenu = true;
        }
    }
}

void xuLyBanPhim() {
    char k = banPhim.getKey();
    if (!k) return;

    lastPhim = millis();
    Serial.printf("Phim: %c\n", k);

    if (vanTay.dangThem()) {
        if (k == '*') vanTay.huyThem("Huy bang phim");
        return;
    }

    if (tamKhoa) {
        cua.bip(BIP_LOI);
        return;
    }

    cua.bip(BIP_PHIM);

    if (cheDo != HOME) {
        xuLyPhimMenu(k);
        return;
    }

    if (k == '*') {
        nhapPin = "";
        return;
    }

    if (k == '#') {
        if (nhapPin.length() == 0) return;
        if (nhapPin == "0" && !cua.isLocked()) {
            nhapPin = "";
            khoaCua("KEYPAD", "Dong cua bang phim");
            return;
        }
        if (nhapPin == pin) {
            nhapPin = "";
            moKhoa("PIN", -1, "Admin", "Mat khau dung", true);
        } else {
            nhapPin = "";
            baoSai("PIN", "Sai mat khau PIN");
        }
        return;
    }

    if (nhapPin.length() < PIN_MAX) nhapPin += k;
}

void xuLyCua() {
    bool doi = cua.docCamBienCua();
    uint32_t now = millis();

    if (doi) {
        if (cua.vuaMoCua()) {
            lucMoCua = now;
            daBaoMoLau = false;
            choKiemTraDong = false;
            Serial.println("MC38: mo");

            if (cua.isLocked()) {
                if (!cua.dangXoay()) {
                    loaiBaoDong = BD_CAY_CUA;
                    cua.batBaoDong(true);
                    oled.hienCanhBao("CUA MO TRAI PHEP", "Kiem tra ngay");
                    mqtt.guiCanhBao("FORCED_ENTRY", "HIGH", "Cua bi mo khi dang khoa");
                }
            } else {
                daMoSauLenh = true;
                if (!cua.dangXoay()) cua.bip(BIP_PHIM);
                if (!SERVO_GAN_CUA) choTuKhoa = false;
            }
        } else if (cua.vuaDongCua()) {
            daBaoMoLau = false;
            choKiemTraDong = false;
            Serial.println("MC38: dong");

            if (loaiBaoDong == BD_MO_LAU) {
                tatCanhBao("Cua da dong");
                cua.bip(BIP_OK);
                oled.hienThongBao("DA DONG CUA", "Da tat coi", "", 1500);
            } else if (!cua.dangXoay() && cheDo == HOME) {
                cua.bip(BIP_PHIM);
                oled.hienThongBao("DA DONG CUA", "MC38: kin", "", 1200);
            }

            if (!cua.isLocked() && cheDo == HOME && !cua.dangXoay()) {
                choTuKhoa = true;
                lucTuKhoa = now + AUTO_LOCK_DONG_MS;
            }
        }
        guiTrangThai();
    }

    if (choKiemTraDong && (int32_t)(now - lucKiemTraDong) >= 0) {
        choKiemTraDong = false;
        if (cua.isDoorOpen()) {
            Serial.println("MC38: chua dong kin");
            cua.bip(BIP_LOI);
            oled.hienThongBao("CHUA DONG KIN", "Kiem tra cua", "Bao dong sau 20s", 2500);
            mqtt.guiCanhBao("DOOR_NOT_CLOSED", "LOW", "Da khoa nhung cua chua dong kin");
        }
    }

    if (cua.isDoorOpen() && !daBaoMoLau && loaiBaoDong == BD_KHONG) {
        if ((now - lucMoCua) >= MO_QUA_LAU_MS) {
            daBaoMoLau = true;
            loaiBaoDong = BD_MO_LAU;
            cua.batBaoDong(true);
            oled.hienCanhBao("CUA MO QUA 20S", "Dong cua lai");
            mqtt.guiCanhBao("DOOR_LEFT_OPEN", "MEDIUM", "Cua mo qua 20 giay");
            guiTrangThai();
        }
    }

    if (choTuKhoa && !cua.isLocked()) {
        if (SERVO_GAN_CUA || !cua.isDoorOpen()) {
            if ((int32_t)(now - lucTuKhoa) >= 0) {
                khoaCua("AUTO_LOCK", "Tu dong dong cua");
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("Khoi dong...");

    docPin();
    oled.begin();
    oled.hienKhoiDong("Dang khoi tao", "Cho mot chut");

    cua.begin();

    vanTay.datCallback(khiTienTrinhThem);
    vanTay.begin();

    mqtt.datCallback(khiNhanLenh);
    mqtt.begin();

    oled.hienKhoiDong("San sang", "");
    delay(600);
    lastGui = millis();

    esp_task_wdt_init(WDT_SEC, true);
    esp_task_wdt_add(NULL);
}

void loop() {
    esp_task_wdt_reset();
    uint32_t now = millis();

    mqtt.loop();
    if (mqtt.wifiOk() && !ntpOk) {
        configTime(NTP_OFFSET, NTP_DST, NTP_1, NTP_2, NTP_3);
        ntpOk = true;
    }

    cua.update();
    oled.update();

    if (tamKhoa && (int32_t)(now - hetTamKhoa) >= 0) {
        tamKhoa = false;
        soLanSai = 0;
        oled.hienThongBao("SAN SANG", "Het tam khoa", "", 1800);
        guiTrangThai();
    }

    if (cheDo == CHAO && (int32_t)(now - hetChao) >= 0) {
        vaoMenu();
    }

    if (cheDo != HOME && cheDo != CHAO && cheDo != CHO_THEM && !vanTay.dangThem()) {
        if ((int32_t)(now - lucBamMenu) >= (int32_t)MENU_CHO_MS) {
            khoaCua("AUTO_LOCK", "Het gio menu");
        }
    }

    if (cheDo == HOME && nhapPin.length() > 0 && (now - lastPhim) > 10000) {
        nhapPin = "";
    }

    xuLyCua();
    xuLyBanPhim();

    if (vanTay.dangThem()) {
        vanTay.capNhatThem();
    } else if (cheDo == HOME && !tamKhoa) {
        KetQuaQuet kq = vanTay.quet();
        if (kq.tt == VT_DUNG) {
            char tb[44];
            snprintf(tb, sizeof(tb), "Xin chao %s (ID#%u)", kq.ten.c_str(), kq.id);
            moKhoa("FINGERPRINT", kq.id, kq.ten.c_str(), tb, true);
        } else if (kq.tt == VT_SAI) {
            baoSai("FINGERPRINT", "Van tay khong dung");
        } else if (kq.tt == VT_LOI) {
            cua.bip(BIP_LOI);
            oled.hienThongBao("LOI VAN TAY", "Thu lai", "", 1200);
        }
    }

    if ((now - lastGui) >= GUI_STATUS_MS) {
        guiTrangThai();
    }

    if (tamKhoa) {
        if ((now - lastVe) >= 200) {
            lastVe = now;
            uint32_t con = (hetTamKhoa > now) ? ((hetTamKhoa - now + 999) / 1000) : 0;
            oled.hienTamKhoa(con);
        }
    } else if (loaiBaoDong != BD_KHONG && cheDo == HOME && nhapPin.length() == 0 && !vanTay.dangThem()) {
        if ((now - lastVe) >= 500) {
            lastVe = now;
            if (loaiBaoDong == BD_MO_LAU) oled.hienCanhBao("CUA MO QUA 20S", "Dong cua lai");
            else oled.hienCanhBao("CUA MO TRAI PHEP", "Kiem tra ngay");
        }
    } else if (cheDo == HOME) {
        if ((now - lastVe) >= 200) {
            lastVe = now;
            if (!oled.dangHienTam()) {
                char gio[12], ngay[16];
                layGio(gio, sizeof(gio), ngay, sizeof(ngay));
                int16_t dem = -1;
                if (cua.isDoorOpen() && !daBaoMoLau) {
                    uint32_t da = now - lucMoCua;
                    dem = (da < MO_QUA_LAU_MS) ? (int16_t)((MO_QUA_LAU_MS - da + 999) / 1000) : 0;
                }
                oled.veManChinh(mqtt.wifiOk(), mqtt.mqttOk(), cua.isLocked(), cua.isDoorOpen(),
                                vanTay.isReady(), nhapPin, cua.isAlarm(), gio, ngay, dem);
            }
        }
    } else if (cheDo != CHAO && cheDo != CHO_THEM) {
        if (canVeMenu && !oled.dangHienTam()) veManMenu();
    }
}
