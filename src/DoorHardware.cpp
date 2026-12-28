#include "DoorHardware.h"

DoorHardware::DoorHardware() {}

void DoorHardware::begin() {
    pinMode(DOOR_PIN, INPUT_PULLUP);
    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(LED_XANH, OUTPUT);
    pinMode(LED_DO, OUTPUT);

    datCoi(false);

    rawCua = (digitalRead(DOOR_PIN) == CUA_MO_LEVEL);
    cuaMo = rawCua;
    lastDebounce = millis();

    dongCua();
}

void DoorHardware::quayServo(int goc) {
    if (!daGanServo) {
        servo.setPeriodHertz(50);
        int ch = servo.attach(SERVO_PIN, 500, 2400);
        daGanServo = true;
        Serial.printf("Servo attach chan %u (ch %d) -> %d\n", SERVO_PIN, ch, goc);
    } else {
        Serial.printf("Servo -> %d\n", goc);
    }
    servo.write(goc);
    uint32_t now = millis();
    lucThaoServo = now + SERVO_TIME_MS;
    hetXoay = now + SERVO_GRACE_MS;
}

bool DoorHardware::dangXoay() const {
    return (int32_t)(millis() - hetXoay) < 0;
}

void DoorHardware::dongCua() {
    khoa = true;
    quayServo(GOC_KHOA);
    capNhatLed();
}

void DoorHardware::moCua() {
    khoa = false;
    quayServo(GOC_MO);
    capNhatLed();
}

bool DoorHardware::docCamBienCua() {
    vuaMo = false;
    vuaDong = false;

    bool doc = (digitalRead(DOOR_PIN) == CUA_MO_LEVEL);
    if (doc != rawCua) {
        rawCua = doc;
        lastDebounce = millis();
    }

    if ((millis() - lastDebounce) >= DEBOUNCE_MS) {
        if (rawCua != cuaMo) {
            cuaMo = rawCua;
            if (cuaMo) {
                vuaMo = true;
            } else {
                vuaDong = true;
            }
            return true;
        }
    }
    return false;
}

void DoorHardware::capNhatLed() {
    if (dangBaoDong) return;
    digitalWrite(LED_XANH, khoa ? LOW : HIGH);
    digitalWrite(LED_DO, khoa ? HIGH : LOW);
}

void DoorHardware::datCoi(bool bat) {
    digitalWrite(BUZZER_PIN, bat ? HIGH : LOW);
}

void DoorHardware::chayChuoi(const BuocCoi* ds, uint8_t n) {
    if (n == 0 || n > 8) return;
    for (uint8_t i = 0; i < n; i++) {
        dsBuoc[i] = ds[i];
    }
    soBuoc = n;
    buocHienTai = 0;
    lucBatBuoc = millis();
    datCoi(dsBuoc[0].bat);
}

void DoorHardware::bip(KieuBip kieu) {
    static const BuocCoi phim[] = {{true, 50}};
    static const BuocCoi ok[] = {{true, 120}, {false, 70}, {true, 180}};
    static const BuocCoi loi[] = {{true, 160}, {false, 70}, {true, 160}, {false, 70}, {true, 220}};
    static const BuocCoi bao[] = {{true, 80}, {false, 60}, {true, 80}};

    if (kieu == BIP_PHIM) {
        if (!dangBaoDong) chayChuoi(phim, 1);
    } else if (kieu == BIP_OK) {
        chayChuoi(ok, 3);
    } else if (kieu == BIP_LOI) {
        chayChuoi(loi, 5);
    } else if (kieu == BIP_BAO) {
        if (!dangBaoDong) chayChuoi(bao, 3);
    }
}

void DoorHardware::batBaoDong(bool bat) {
    if (dangBaoDong == bat) return;
    dangBaoDong = bat;
    phaBaoDong = false;
    lastBaoDong = millis();
    if (!bat) {
        datCoi(false);
        capNhatLed();
    }
}

void DoorHardware::tatBaoDong() {
    batBaoDong(false);
    soBuoc = 0;
    datCoi(false);
    capNhatLed();
}

void DoorHardware::update() {
    uint32_t now = millis();

    if (daGanServo && (int32_t)(now - lucThaoServo) >= 0) {
        servo.detach();
        daGanServo = false;
    }

    if (soBuoc > 0) {
        if ((now - lucBatBuoc) >= dsBuoc[buocHienTai].ms) {
            buocHienTai++;
            if (buocHienTai >= soBuoc) {
                soBuoc = 0;
                if (!dangBaoDong) datCoi(false);
            } else {
                lucBatBuoc = now;
                datCoi(dsBuoc[buocHienTai].bat);
            }
        }
        return;
    }

    if (dangBaoDong && (now - lastBaoDong) >= 250) {
        lastBaoDong = now;
        phaBaoDong = !phaBaoDong;
        datCoi(phaBaoDong);
        digitalWrite(LED_DO, phaBaoDong ? HIGH : LOW);
        digitalWrite(LED_XANH, LOW);
    }
}
