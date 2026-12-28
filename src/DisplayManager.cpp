#include "DisplayManager.h"

DisplayManager::DisplayManager()
    : oled(OLED_W, OLED_H, &Wire, -1) {}

bool DisplayManager::begin() {
    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(400000);
    if (!oled.begin(OLED_ADDR, true)) {
        ok = false;
        Serial.println("Khong thay OLED 0x3C");
        return false;
    }
    ok = true;
    canVeLai = true;
    oled.clearDisplay();
    oled.setTextColor(SH110X_WHITE, SH110X_BLACK);
    oled.setTextWrap(false);
    oled.display();
    Serial.println("OLED ok");
    return true;
}

void DisplayManager::veGiua(int16_t y, const char* chu, uint8_t co) {
    oled.setTextSize(co);
    int16_t x1 = 0, y1 = 0;
    uint16_t w = 0, h = 0;
    oled.getTextBounds(chu, 0, y, &x1, &y1, &w, &h);
    int16_t x = (OLED_W - (int16_t)w) / 2;
    if (x < 0) x = 0;
    oled.setCursor(x, y);
    oled.print(chu);
}

void DisplayManager::veHeader(bool wifiOk, bool mqttOk, bool fpOk, const char* gio) {
    oled.setTextSize(1);
    oled.setTextColor(SH110X_WHITE, SH110X_BLACK);

    char tt[16];
    snprintf(tt, sizeof(tt), "W%d M%d F%d", wifiOk ? 1 : 0, mqttOk ? 1 : 0, fpOk ? 1 : 0);
    oled.setCursor(0, 2);
    oled.print(tt);

    const char* g = (gio && gio[0] != '\0') ? gio : "--:--:--";
    oled.setCursor(80, 2);
    oled.print(g);

    oled.drawFastHLine(0, 12, OLED_W, SH110X_WHITE);
}

void DisplayManager::hienKhoiDong(const char* d1, const char* d2) {
    if (!ok) return;
    hienTam = false;
    canVeLai = true;
    oled.clearDisplay();
    oled.setTextColor(SH110X_WHITE, SH110X_BLACK);
    veGiua(6, "KHOA VAN TAY", 1);
    oled.drawFastHLine(0, 18, OLED_W, SH110X_WHITE);
    veGiua(28, d1, 1);
    veGiua(44, d2, 1);
    oled.display();
}

static char doiKyTu(uint32_t cp) {
    if (cp == 0x0110) return 'D';
    if (cp == 0x0111) return 'd';
    if (cp >= 0x1EA0 && cp <= 0x1EB7) return (cp % 2 == 0) ? 'A' : 'a';
    if (cp >= 0x1EB8 && cp <= 0x1EC7) return (cp % 2 == 0) ? 'E' : 'e';
    if (cp >= 0x1EC8 && cp <= 0x1ECB) return (cp % 2 == 0) ? 'I' : 'i';
    if (cp >= 0x1ECC && cp <= 0x1EE3) return (cp % 2 == 0) ? 'O' : 'o';
    if (cp >= 0x1EE4 && cp <= 0x1EF1) return (cp % 2 == 0) ? 'U' : 'u';
    if (cp >= 0x1EF2 && cp <= 0x1EF9) return (cp % 2 == 0) ? 'Y' : 'y';
    if ((cp >= 0x00C0 && cp <= 0x00C3) || cp == 0x0102) return 'A';
    if ((cp >= 0x00E0 && cp <= 0x00E3) || cp == 0x0103) return 'a';
    if (cp >= 0x00C8 && cp <= 0x00CA) return 'E';
    if (cp >= 0x00E8 && cp <= 0x00EA) return 'e';
    if (cp == 0x00CC || cp == 0x00CD || cp == 0x0128) return 'I';
    if (cp == 0x00EC || cp == 0x00ED || cp == 0x0129) return 'i';
    if ((cp >= 0x00D2 && cp <= 0x00D5) || cp == 0x01A0) return 'O';
    if ((cp >= 0x00F2 && cp <= 0x00F5) || cp == 0x01A1) return 'o';
    if (cp == 0x00D9 || cp == 0x00DA || cp == 0x0168 || cp == 0x01AF) return 'U';
    if (cp == 0x00F9 || cp == 0x00FA || cp == 0x0169 || cp == 0x01B0) return 'u';
    if (cp == 0x00DD) return 'Y';
    if (cp == 0x00FD) return 'y';
    return '\0';
}

void DisplayManager::boDau(const char* src, char* dst, size_t maxLen) {
    if (!dst || maxLen == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }

    size_t i = 0;
    size_t o = 0;
    while (src[i] != '\0' && o + 1 < maxLen) {
        uint8_t c = (uint8_t)src[i];
        if (c < 0x80) {
            dst[o++] = (char)c;
            i++;
        } else if ((c & 0xE0) == 0xC0 && src[i + 1] != '\0') {
            uint32_t cp = ((c & 0x1F) << 6) | ((uint8_t)src[i + 1] & 0x3F);
            char m = doiKyTu(cp);
            if (m != '\0') dst[o++] = m;
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && src[i + 1] != '\0' && src[i + 2] != '\0') {
            uint32_t cp = ((c & 0x0F) << 12) | (((uint8_t)src[i + 1] & 0x3F) << 6) | ((uint8_t)src[i + 2] & 0x3F);
            char m = doiKyTu(cp);
            if (m != '\0') dst[o++] = m;
            i += 3;
        } else if ((c & 0xF8) == 0xF0 && src[i + 1] != '\0' && src[i + 2] != '\0' && src[i + 3] != '\0') {
            i += 4;
        } else {
            i++;
        }
    }
    dst[o] = '\0';
}

void DisplayManager::hienThongBao(const char* tieuDe, const char* d1, const char* d2, uint32_t ms) {
    if (!ok) return;
    hienTam = true;
    hetTam = millis() + ms;

    char td[24], s1[28], s2[28];
    boDau(tieuDe, td, sizeof(td));
    boDau(d1, s1, sizeof(s1));
    boDau(d2, s2, sizeof(s2));

    oled.clearDisplay();
    oled.fillRect(0, 0, OLED_W, 14, SH110X_WHITE);
    oled.setTextColor(SH110X_BLACK, SH110X_WHITE);
    veGiua(3, td, 1);

    oled.setTextColor(SH110X_WHITE, SH110X_BLACK);
    veGiua(24, s1, 1);
    if (s2[0] != '\0') veGiua(40, s2, 1);
    oled.display();
}

void DisplayManager::hienChao(uint16_t id, const char* ten, bool laVanTay, const char* phu, uint32_t ms) {
    if (!ok) return;
    hienTam = true;
    hetTam = millis() + ms;

    char tenSach[28];
    boDau(ten ? ten : "", tenSach, sizeof(tenSach));
    if (tenSach[0] == '\0') {
        snprintf(tenSach, sizeof(tenSach), laVanTay ? "User %u" : "Admin", id);
    }

    oled.clearDisplay();
    oled.fillRect(0, 0, OLED_W, 14, SH110X_WHITE);
    oled.setTextColor(SH110X_BLACK, SH110X_WHITE);
    veGiua(3, laVanTay ? "XIN CHAO" : "DANG NHAP OK", 1);

    oled.setTextColor(SH110X_WHITE, SH110X_BLACK);
    if (strlen(tenSach) <= 10) {
        veGiua(19, tenSach, 2);
    } else {
        tenSach[21] = '\0';
        veGiua(22, tenSach, 1);
    }

    char info[28];
    if (laVanTay) snprintf(info, sizeof(info), "Van tay ID #%u", id);
    else snprintf(info, sizeof(info), "Mat khau PIN dung");
    veGiua(40, info, 1);

    oled.drawFastHLine(0, 50, OLED_W, SH110X_WHITE);
    veGiua(54, (phu && phu[0] != '\0') ? phu : "Dang mo cua...", 1);
    oled.display();
}

void DisplayManager::hienMenu() {
    if (!ok) return;
    hienTam = false;

    oled.clearDisplay();
    oled.fillRect(0, 0, OLED_W, 13, SH110X_WHITE);
    oled.setTextColor(SH110X_BLACK, SH110X_WHITE);
    veGiua(2, "MENU", 1);

    oled.setTextColor(SH110X_WHITE, SH110X_BLACK);
    oled.setTextSize(1);
    oled.setCursor(2, 15);
    oled.print("1. Them van tay");
    oled.setCursor(2, 25);
    oled.print("2. Xoa van tay");
    oled.setCursor(2, 35);
    oled.print("3. Xoa tat ca VT");
    oled.setCursor(2, 45);
    oled.print("4. Doi ma PIN");
    oled.setCursor(2, 55);
    oled.print("5. Dong cua (*Thoat)");
    oled.display();
}

void DisplayManager::hienNhap(const char* tieuDe, const char* d1, const char* chu, const char* goiY, bool che) {
    if (!ok) return;
    hienTam = false;

    char td[24], s1[24], gy[24];
    boDau(tieuDe, td, sizeof(td));
    boDau(d1, s1, sizeof(s1));
    boDau(goiY, gy, sizeof(gy));

    oled.clearDisplay();
    oled.fillRect(0, 0, OLED_W, 14, SH110X_WHITE);
    oled.setTextColor(SH110X_BLACK, SH110X_WHITE);
    veGiua(3, td, 1);

    oled.setTextColor(SH110X_WHITE, SH110X_BLACK);
    veGiua(18, s1, 1);

    oled.drawRect(14, 30, 100, 17, SH110X_WHITE);
    char hien[20];
    size_t len = chu ? strlen(chu) : 0;
    if (len == 0) {
        snprintf(hien, sizeof(hien), "_");
    } else if (che) {
        size_t n = (len > 12) ? 12 : len;
        for (size_t i = 0; i < n; i++) hien[i] = '*';
        hien[n] = '\0';
    } else {
        snprintf(hien, sizeof(hien), "%s", chu);
    }
    veGiua(35, hien, 1);
    veGiua(53, gy, 1);
    oled.display();
}

void DisplayManager::hienXacNhan(const char* tieuDe, const char* d1, const char* d2) {
    if (!ok) return;
    hienTam = false;

    char td[24], s1[24], s2[24];
    boDau(tieuDe, td, sizeof(td));
    boDau(d1, s1, sizeof(s1));
    boDau(d2, s2, sizeof(s2));

    oled.clearDisplay();
    oled.fillRect(0, 0, OLED_W, 14, SH110X_WHITE);
    oled.setTextColor(SH110X_BLACK, SH110X_WHITE);
    veGiua(3, td, 1);

    oled.setTextColor(SH110X_WHITE, SH110X_BLACK);
    veGiua(24, s1, 1);
    veGiua(37, s2, 1);
    oled.drawFastHLine(0, 50, OLED_W, SH110X_WHITE);
    veGiua(54, "#:Dong y   *:Huy", 1);
    oled.display();
}

void DisplayManager::xoaManTam() {
    hienTam = false;
    canVeLai = true;
}

void DisplayManager::hienThemVT(const char* buoc, uint16_t id, const char* ten, const char* goiY) {
    if (!ok) return;
    hienTam = true;
    hetTam = millis() + ENROLL_CHO_MS + 2000;

    oled.clearDisplay();
    oled.fillRect(0, 0, OLED_W, 14, SH110X_WHITE);
    oled.setTextColor(SH110X_BLACK, SH110X_WHITE);
    veGiua(3, "THEM VAN TAY", 1);

    oled.setTextColor(SH110X_WHITE, SH110X_BLACK);
    char tenSach[24];
    boDau(ten ? ten : "", tenSach, sizeof(tenSach));
    char buf[32];
    snprintf(buf, sizeof(buf), "ID:%u %s", id, tenSach);
    buf[21] = '\0';
    veGiua(20, buf, 1);
    veGiua(34, buoc, 1);
    veGiua(49, goiY, 1);
    oled.display();
}

void DisplayManager::hienTamKhoa(uint32_t giay) {
    if (!ok) return;
    hienTam = true;
    hetTam = millis() + 1000;

    oled.clearDisplay();
    oled.fillRect(0, 0, OLED_W, 14, SH110X_WHITE);
    oled.setTextColor(SH110X_BLACK, SH110X_WHITE);
    veGiua(3, "TAM KHOA", 1);

    oled.setTextColor(SH110X_WHITE, SH110X_BLACK);
    veGiua(22, "Sai qua 5 lan", 1);
    char buf[24];
    snprintf(buf, sizeof(buf), "Cho %lus", (unsigned long)giay);
    veGiua(40, buf, 2);
    oled.display();
}

void DisplayManager::hienCanhBao(const char* tieuDe, const char* chiTiet) {
    if (!ok) return;
    hienTam = true;
    hetTam = millis() + 1500;

    oled.clearDisplay();
    oled.drawRect(0, 0, OLED_W, OLED_H, SH110X_WHITE);
    oled.drawRect(2, 2, OLED_W - 4, OLED_H - 4, SH110X_WHITE);
    oled.setTextColor(SH110X_WHITE, SH110X_BLACK);
    veGiua(12, "CANH BAO", 1);
    veGiua(28, tieuDe, 1);
    veGiua(44, chiTiet, 1);
    oled.display();
}

void DisplayManager::veManChinh(bool wifiOk, bool mqttOk, bool khoa, bool cuaMo,
                                bool fpOk, const String& nhapPin, bool baoDong,
                                const char* gio, const char* ngay, int16_t demNguoc) {
    if (!ok || hienTam) return;

    const char* g = (gio && gio[0] != '\0') ? gio : "--:--:--";
    const char* ng = ngay ? ngay : "";

    if (!canVeLai && wifiOk == cuWifi && mqttOk == cuMqtt && khoa == cuKhoa &&
        cuaMo == cuCua && fpOk == cuFp && baoDong == cuBaoDong && nhapPin == cuPin &&
        cuGio == g && cuNgay == ng && demNguoc == cuDem) {
        return;
    }

    canVeLai = false;
    cuWifi = wifiOk;
    cuMqtt = mqttOk;
    cuKhoa = khoa;
    cuCua = cuaMo;
    cuFp = fpOk;
    cuBaoDong = baoDong;
    cuPin = nhapPin;
    cuGio = g;
    cuNgay = ng;
    cuDem = demNguoc;

    oled.clearDisplay();
    veHeader(wifiOk, mqttOk, fpOk, g);

    oled.setTextColor(SH110X_WHITE, SH110X_BLACK);
    if (baoDong) veGiua(17, "CANH BAO", 2);
    else veGiua(17, khoa ? "DA KHOA" : "DA MO", 2);

    oled.setTextSize(1);
    if (cuaMo && demNguoc >= 0) {
        char buf[28];
        snprintf(buf, sizeof(buf), "Cua MO (bao sau %ds)", demNguoc);
        veGiua(37, buf, 1);
    } else if (ng[0] != '\0') {
        char buf[28];
        snprintf(buf, sizeof(buf), "Cua:%s %s", cuaMo ? "MO  " : "DONG", ng);
        veGiua(37, buf, 1);
    } else {
        veGiua(37, cuaMo ? "Cua: DANG MO" : "Cua: DANG DONG", 1);
    }

    oled.drawFastHLine(0, 49, OLED_W, SH110X_WHITE);
    if (nhapPin.length() > 0) {
        String che = "PIN: ";
        for (size_t i = 0; i < nhapPin.length(); i++) che += '*';
        veGiua(53, che.c_str(), 1);
    } else {
        veGiua(53, "Van tay / Nhap PIN+#", 1);
    }

    oled.display();
}

void DisplayManager::update() {
    if (hienTam && (int32_t)(millis() - hetTam) >= 0) {
        hienTam = false;
        canVeLai = true;
    }
}
