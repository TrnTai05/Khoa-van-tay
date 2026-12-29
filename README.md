# Hệ thống khóa cửa thông minh xác thực sinh trắc học vân tay kết hợp giám sát IoT thời gian thực

[![Phần cứng: ESP32 CP2102](https://img.shields.io/badge/ESP32-DOIT%20DevKit%20V1-red.svg)](https://www.espressif.com/)
[![Framework: PlatformIO](https://img.shields.io/badge/Framework-PlatformIO%20%2F%20Arduino-orange.svg)](https://platformio.org/)
[![Cảm biến: AS608 Optical](https://img.shields.io/badge/Biometric-AS608%20Optical-0ea5e9.svg)](docs/BOM_va_So_do_noi_day.md)
[![Giao thức: MQTT](https://img.shields.io/badge/Protocol-MQTT%20v3.1.1-16a34a.svg)](docs/MQTT_Protocol.md)
[![Dashboard: Node-RED](https://img.shields.io/badge/Dashboard-Node--RED-8f0000.svg)](node-red/README.md)
[![Giấy phép: MIT](https://img.shields.io/badge/License-MIT-2563eb.svg)](LICENSE)

**Học phần:** PHY3640 – IoT Apps Dev (Phát triển ứng dụng IoT)  
**Đơn vị:** Khoa Vật lý – Trường Đại học Khoa học Tự nhiên – ĐHQGHN  
**Sinh viên thực hiện:** Trần Trí Tài (MSV: `23001625`)  
**Mã nguồn:** [github.com/TrnTai05/Khoa-van-tay](https://github.com/TrnTai05/Khoa-van-tay)

---

## Tóm tắt

Báo cáo này trình bày việc thiết kế, chế tạo và đánh giá một hệ thống khóa cửa thông minh kiểm soát ra vào tích hợp xác thực sinh trắc học vân tay, mã PIN dự phòng và giám sát từ xa theo kiến trúc IoT. Nút xử lý biên được xây dựng trên vi điều khiển ESP32 DOIT DevKit V1 (CP2102), tích hợp cảm biến vân tay quang học AS608 (UART2 `57600 bps`), bàn phím ma trận 4×3, màn hình OLED 1.3 inch SH1106 (I2C `400 kHz`), động cơ servo SG90 gắn trực tiếp cánh cửa, cảm biến từ cửa MC38 cùng hệ thống còi – LED cảnh báo tại chỗ. Firmware được tổ chức theo mô hình máy trạng thái hữu hạn phi chặn (*non-blocking FSM*), trang bị bộ định thời giám sát `esp_task_wdt` (`15 s`), cơ chế đồng bộ giờ thực NTP (UTC+7), lưu trữ cấu hình bền vững trong bộ nhớ Flash NVS và hoạt động độc lập ngay cả khi mất kết nối mạng. Nhằm nâng cao độ tin cậy chống báo động giả và chống dò khóa, hệ thống triển khai lọc chống dội cảm biến từ (`80 ms`), cửa sổ che nhiễu cơ học khi servo chuyển động (`1500 ms`), bước hậu kiểm trạng thái khép kín (`1700 ms`), khóa tạm `30 s` sau `5` lần xác thực sai liên tiếp và cơ chế giới hạn tần suất email (`15 s`) trên máy chủ Node-RED. Kết quả thử nghiệm thực tế trên mô hình phần cứng cho thấy firmware biên dịch gọn (`14.3%` RAM, `65.3%` Flash), AS608 nhận đủ dung lượng `300` mẫu, đồng bộ hai chiều ổn định qua MQTT và hoàn thành `8/8` kịch bản vận hành chính (thêm, đổi ID trực tiếp trên cảm biến, xóa, xóa toàn bộ vân tay, đổi PIN và đóng/mở từ xa) kèm lưu trữ nhật ký bền vững CSV/JSON và cảnh báo Email Gmail chọn lọc.

---

## 1. Đặt vấn đề và yêu cầu thiết kế

Các hệ thống kiểm soát ra vào dân dụng hiện nay thường rơi vào hai nhóm hạn chế:
1. **Khóa cơ truyền thống:** phụ thuộc vật mang vật lý nên dễ thất lạc, dễ sao chép chìa và không có khả năng ghi nhận lịch sử ra vào hay phát hiện xâm nhập trái phép.
2. **Khóa điện tử độc lập giá thấp:** dù hỗ trợ vân tay hoặc mật khẩu tại chỗ nhưng thiếu kết nối mạng, không hỗ trợ quản trị vòng đời người dùng từ xa (thêm, đổi ID, thu hồi quyền tức thì) và không gửi cảnh báo thời gian thực khi xảy ra bất thường.

Từ yêu cầu thực tế đó, hệ thống được thiết kế theo 4 mục tiêu kỹ thuật cốt lõi:
- **Xác thực đa phương thức và khả năng vận hành ngoại tuyến (*offline-first*):** cho phép mở cửa tại chỗ bằng vân tay AS608 hoặc mã PIN bàn phím ngay cả khi mất Wi-Fi/MQTT, đồng thời đồng bộ tự động khi mạng khôi phục.
- **Quản trị người dùng linh hoạt cả tại chỗ lẫn từ xa:** hỗ trợ thêm, xóa, xóa toàn bộ, đổi mã PIN trên cả menu OLED lẫn Web Dashboard, bổ sung cơ chế **di chuyển ID mẫu vân tay trực tiếp trên bộ nhớ Flash cảm biến** không cần quét lại ngón tay.
- **Giám sát trạng thái vật lý cánh cửa và chống báo động giả:** phân biệt rõ cửa mở hợp lệ, quên đóng cửa quá `20 s`, cửa chưa khép kín sau khi khóa và hành vi cạy cửa trái phép.
- **Truy vết lịch sử bền vững và cảnh báo chọn lọc:** lưu lâu dài định dạng CSV/JSON không phụ thuộc đường dẫn máy tính cố định và chỉ gửi email cho các sự kiện thay đổi người dùng hoặc xác thực bất thường nhằm tránh nhiễu thông tin.

---

## 2. Tham số vận hành, chính sách an ninh và hướng dẫn thao tác

### 2.1. Bảng tham số thời gian và ngưỡng bảo vệ hệ thống

| Nhóm | Tham số trong `include/config.h` | Giá trị | Vai trò kỹ thuật |
| :--- | :--- | :---: | :--- |
| **Xác thực vân tay** | `FP_SCAN_MS` / `FP_COOLDOWN_MS` | `150 ms` / `1200 ms` | Chu kỳ quét AS608 và thời gian chờ nhấc tay chống quét lặp |
| | `ENROLL_CHO_MS` | `30.000 ms` (`30 s`) | Thời gian chờ tối đa cho mỗi bước đăng ký vân tay |
| | `MAX_ID` | `127` | Dải ID thành viên quản lý trong firmware & NVS (`1..127`) |
| **Chống dò khóa** | `MAX_SAI` / `LOCKOUT_MS` | `5 lần` / `30.000 ms` | Sai 5 lần liên tiếp (vân tay hoặc PIN) → tạm khóa bàn phím & AS608 `30 s` |
| | `PIN_MIN` – `PIN_MAX` | `4 – 8 chữ số` | Độ dài hợp lệ của mã PIN lưu trong NVS |
| **Cơ cấu cửa & MC38** | `GOC_KHOA` / `GOC_MO` | `90°` / `0°` | Góc đóng và mở của servo SG90 gắn trực tiếp cánh cửa |
| | `SERVO_TIME_MS` / `SERVO_GRACE_MS` | `1000 ms` / `1500 ms` | Thời gian ngắt PWM sau xoay / cửa sổ che nhiễu MC38 |
| | `DEBOUNCE_MS` | `80 ms` | Lọc chống dội cơ học cho công tắc từ MC38 |
| | `AUTO_LOCK_MS` / `AUTO_LOCK_DONG_MS` | `8000 ms` / `2000 ms` | Tự đóng sau `8 s` (mở từ xa) / tự chốt sau `2 s` (khép tay) |
| | `MO_QUA_LAU_MS` | `20.000 ms` (`20 s`) | Thời gian mở cửa liên tục tối đa trước khi bật báo động `DOOR_LEFT_OPEN` |
| **Giao diện & mạng** | `CHAO_MS` / `MENU_CHO_MS` | `2200 ms` / `15.000 ms` | Thời gian hiển thị tên người vào / tự đóng cửa khi không thao tác menu |
| | `WDT_SEC` / `GUI_STATUS_MS` | `15 s` / `15 s` | Ngưỡng tự khởi động lại Watchdog / chu kỳ gửi trạng thái MQTT |
| **Cảnh báo Email** | Cooldown `AUTH_FAIL` (Node-RED) | `15.000 ms` (`15 s`) | Hạn chế gửi dồn nhiều email khi quét sai liên tục; `AUTH_LOCKOUT` gửi ngay |

### 2.2. Quy trình thao tác tại chỗ (Bàn phím 4×3 & Menu OLED)
1. **Mở cửa thông thường:** Đặt ngón tay đã đăng ký lên mặt kính AS608 (giữ phẳng, phủ đều cửa sổ quang học) **hoặc** nhập mã PIN (mặc định `123456`) rồi nhấn `#`. Màn hình OLED hiển thị lời chào kèm tên thành viên trong `2.2 s` và servo xoay mở cửa.
2. **Menu quản trị trên OLED:** Sau màn hình chào, hệ thống chuyển sang `MENU` gồm 5 chức năng (`1. Them van tay`, `2. Xoa van tay`, `3. Xoa tat ca VT`, `4. Doi ma PIN`, `5. Dong cua (*Thoat)`). Nhấn `*` để xóa ô nhập hoặc quay lại; nếu không bấm phím quá `15 s`, cửa tự động đóng lại.
3. **Phím tắt khóa nhanh:** Tại màn hình chính khi cửa đang mở, nhập `0#` để đóng và khóa ngay.
4. **Hủy thao tác thêm vân tay:** Trong lúc AS608 đang chờ quét (`CHO_THEM`), nhấn `*` trên bàn phím để hủy tức thì.

---

## 3. Kiến trúc hệ thống và thiết kế phần cứng

### 3.1. Sơ đồ kiến trúc tổng thể và máy trạng thái

```mermaid
graph TB
    subgraph "Khối cảm biến và nhập liệu tại chỗ"
        FP["Cảm biến vân tay AS608<br/>UART2 57600 bps (GPIO 16/17)"]
        MC["Cảm biến từ cửa MC38<br/>NC Reed Switch (GPIO 19)"]
        KP["Bàn phím ma trận 4x3<br/>Rows 13,14,27,26 | Cols 25,33,32"]
    end

    subgraph "Khối xử lý biên (ESP32 DOIT DevKit V1)"
        FSM["Non-blocking FSM (main.cpp)<br/>9 trạng thái + Lockout 30s + MC38 Logic"]
        NVS["Bộ nhớ Flash NVS<br/>Mã PIN & tên thành viên"]
        WDT["Task Watchdog (15s)<br/>& Đồng hồ NTP (UTC+7)"]
        FSM <--> NVS
        FSM --- WDT
    end

    subgraph "Khối chấp hành và hiển thị"
        OLED["OLED 1.3 inch SH1106<br/>I2C 400kHz (0x3C, GPIO 21/22)"]
        SRV["Servo SG90 (GPIO 18)<br/>90 deg Khóa / 0 deg Mở"]
        ALM["Buzzer (GPIO 23) + LED Xanh/Đỏ<br/>(GPIO 4 / GPIO 2)"]
    end

    subgraph "Tầng truyền thông & ứng dụng IoT"
        MQ(("MQTT Broker<br/>broker.emqx.io:1883"))
        NR["Node-RED Server<br/>Quản lý 4 tab + Cooldown Mail 15s<br/>Lưu bền vững CSV / JSON"]
        WEB["Web Dashboard (/ui)<br/>Máy tính & Điện thoại LAN"]
        MAIL["Cảnh báo Gmail SMTP<br/>ENROLL / DELETE / AUTH_FAIL / LOCKOUT"]
    end

    FP --> FSM
    MC --> FSM
    KP --> FSM
    FSM --> OLED
    FSM --> SRV
    FSM --> ALM

    FSM <==>|"Wi-Fi 2.4GHz / MQTT JSON + LWT"| MQ
    MQ <==>|"Pub / Sub QoS 1"| NR
    NR <--> WEB
    NR -->|"Lọc 4 sự kiện"| MAIL
```

```mermaid
stateDiagram-v2
    [*] --> HOME
    HOME --> CHAO: Vân tay hoặc PIN hợp lệ (Mở cửa)
    HOME --> LOCKOUT: Sai 5 lần liên tiếp (Khóa 30s)
    LOCKOUT --> HOME: Hết 30s
    HOME --> CHO_THEM: Lệnh MQTT enroll
    CHAO --> MENU: Sau 2.2s (hoặc bấm phím)
    MENU --> NHAP_ID_THEM: Phím 1
    NHAP_ID_THEM --> CHO_THEM: Phím # (Quét 2 lần)
    CHO_THEM --> MENU: Xong / Lỗi (từ bàn phím)
    CHO_THEM --> HOME: Xong / Lỗi (từ MQTT)
    MENU --> NHAP_ID_XOA: Phím 2
    NHAP_ID_XOA --> MENU: Phím # (Xóa ID) / *
    MENU --> XAC_NHAN_XOA_HET: Phím 3
    XAC_NHAN_XOA_HET --> MENU: Phím # (Xóa hết) / *
    MENU --> DOI_PIN_1: Phím 4
    DOI_PIN_1 --> DOI_PIN_2: PIN 4-8 số (#)
    DOI_PIN_2 --> MENU: Khớp -> Lưu NVS (#)
    MENU --> HOME: Phím 5 / * / Timeout 15s (Đóng cửa)
```

<p align="center">
  <img src="assets/So_do_khoi.png" width="520" alt="Sơ đồ khối tổng quan hệ thống"/>
</p>

### 3.2. Danh mục linh kiện (BOM) và phân bổ chân GPIO

Chi tiết thông số và các lưu ý lắp ráp xem tại [docs/BOM_va_So_do_noi_day.md](docs/BOM_va_So_do_noi_day.md).

| Thiết bị | Linh kiện / Thông số | Chân thiết bị | Chân ESP32 | Lưu ý kỹ thuật |
| :--- | :--- | :--- | :--- | :--- |
| Vi điều khiển | ESP32 DOIT DevKit V1 (CP2102, 30 chân) | — | — | Dual-Core `240 MHz`, `320 KB` RAM, `4 MB` Flash |
| Màn hình hiển thị | OLED 1.3" I2C **SH1106** (`128×64`, `0x3C`) | `SDA` / `SCL` | **GPIO 21** / **GPIO 22** | Nguồn `3.3V`, bus I2C `400 kHz` |
| Cảm biến vân tay | Quang học **AS608** bản 8 chân (`57600 bps`) | `1:V+`, `2:TX`, `3:RX`, `4:GND` | `3V3`, **GPIO 16**, **GPIO 17**, `GND` | Đấu chéo UART2; chân `5–8` bỏ trống (`DUNG_CHAN_TOUCH = false`) |
| Bàn phím ma trận | Bàn phím màng **4×3** (7 chân) | `R1–R4` / `C1–C3` | **13, 14, 27, 26** / **25, 33, 32** | Tránh `GPIO 12` (strapping pin MTDI) |
| Cơ cấu chấp hành | Động cơ **Servo SG90** (PWM `50 Hz`) | Signal / `VCC` / `GND` | **GPIO 18** / `5V` / `GND` | Mắc tụ `470 µF / 16 V` gần chân nguồn, chung `GND` |
| Cảm biến cửa | Công tắc từ **MC38** (NC, 2 dây) | 2 dây | **GPIO 19** / `GND` | `INPUT_PULLUP`: `LOW` = Đóng, `HIGH` = Mở |
| Còi báo động | Active Buzzer 3.3V–5V | Cực `(+)` qua R `150–220 Ω` | **GPIO 23** | Nối qua điện trở hạn dòng về `GND` (không dùng NPN) |
| Đèn trạng thái | LED 5mm Xanh lá + Đỏ | Anode `(+)` qua R `220–330 Ω` | **GPIO 4** / **GPIO 2** | Xanh: mở khóa; Đỏ: khóa / nháy cảnh báo |

### 3.3. Sơ đồ nối dây và hình ảnh linh kiện

<p align="center">
  <img src="assets/So_do_noi_day.png" width="780" alt="Sơ đồ nối dây chi tiết ESP32 và các module"/>
</p>

<details>
<summary>Danh mục hình ảnh các module phần cứng rời</summary>

<table>
  <tr>
    <td align="center"><img src="assets/Cảm biến quang học AS608.png" width="180"/><br/><b>Cảm biến quang học AS608</b></td>
    <td align="center"><img src="assets/Màn hình oled 1.3 inch.png" width="180"/><br/><b>Màn hình OLED 1.3 inch</b></td>
    <td align="center"><img src="assets/Ma trận bàn phím 3x4.png" width="180"/><br/><b>Ma trận bàn phím 4×3</b></td>
  </tr>
  <tr>
    <td align="center"><img src="assets/Động cơ servo SG90.png" width="180"/><br/><b>Động cơ Servo SG90</b></td>
    <td align="center"><img src="assets/Cảm biến từ MC38.png" width="180"/><br/><b>Cảm biến từ MC38</b></td>
    <td align="center"><img src="assets/Còi buzzer.png" width="180"/><br/><b>Còi Buzzer</b></td>
  </tr>
</table>

</details>

---

## 4. Thiết kế phần mềm, giao thức MQTT và Node-RED Dashboard

### 4.1. Tổ chức mã nguồn theo mô-đun
Mã nguồn firmware phát triển trên PlatformIO (`platform = espressif32 @ 6.9.0`, Arduino Core `2.0.17`) được chia thành 5 mô-đun theo trách nhiệm:

```text
├── platformio.ini                 # Cấu hình biên dịch & thư viện phụ thuộc (espressif32 @ 6.9.0)
├── include/
│   ├── config.h                   # Phân bổ chân GPIO, góc servo, hằng số thời gian & MQTT topics
│   ├── secrets.example.h          # Mẫu cấu hình Wi-Fi / MQTT / PIN (copy thành secrets.h)
│   ├── DisplayManager.h           # Giao diện quản lý OLED SH1106 & chuyển mã tiếng Việt không dấu
│   ├── DoorHardware.h             # Điều khiển servo SG90, debounce MC38, LED & còi non-blocking
│   ├── FingerprintManager.h       # Giao tiếp AS608 (quét, thêm, xóa, đổi tên, đổi ID) & NVS
│   └── MqttManager.h              # Kết nối Wi-Fi/MQTT tự hồi phục, LWT & đóng gói JSON
├── src/
│   ├── DisplayManager.cpp         # Dirty-flag OLED, boDau(), màn chào, menu 5 mục, đếm ngược 20s
│   ├── DoorHardware.cpp           # Tự ngắt PWM servo 1000ms, vùng đệm 1500ms, chuỗi bíp không chặn
│   ├── FingerprintManager.cpp     # State-machine enroll non-blocking & doiId() trên AS608
│   ├── MqttManager.cpp            # Pub/Sub MQTT (buffer 2048 B, TCP timeout 2s)
│   └── main.cpp                   # FSM trung tâm, bàn phím 4x3, logic MC38, Watchdog 15s & NTP
├── node-red/
│   ├── flows.json                 # Luồng xử lý MQTT, Dashboard 3 khung, CSV/JSON động & Gmail
│   └── README.md                  # Hướng dẫn cài đặt, cấu hình Gmail SMTP & bảo mật httpNodeAuth
├── docs/
│   ├── BOM_va_So_do_noi_day.md    # Bảng linh kiện chi tiết & lưu ý đấu nối AS608 8 chân
│   └── MQTT_Protocol.md           # Đặc tả đầy đủ 6 topic và payload JSON
└── assets/
    ├── So_do_khoi.png             # Sơ đồ khối hệ thống
    ├── So_do_noi_day.png          # Sơ đồ nối dây tổng thể
    ├── nodered_flow.png           # Ảnh chụp luồng xử lý Node-RED
    ├── gmail_*.png                # Ảnh chụp email cảnh báo thực tế trên Gmail
    └── videos/                    # 8 video kiểm thử thực tế cùng ảnh thumbnail
```

### 4.2. Đặc tả giao thức MQTT
Hệ thống trao đổi gói tin JSON qua broker `broker.emqx.io:1883` với tiền tố `trntai05/khoavantay` (chi tiết xem tại [docs/MQTT_Protocol.md](docs/MQTT_Protocol.md)):

| Topic | Chiều | Retain | Mục đích & Ví dụ Payload JSON |
| :--- | :---: | :---: | :--- |
| `.../status` | ESP32 → Server | Có | Trạng thái thiết bị (`15 s`/lần & khi đổi) + LWT `{"online":false}`:<br/>`{"online":true,"locked":true,"door_open":false,"alarm":false,"lockout":false,"wifi_rssi":-55,"finger_count":2,"fp_ready":true}` |
| `.../events` | ESP32 → Server | Không | Nhật ký sự kiện (`UNLOCK`, `LOCK`, `AUTH_FAIL`, `ENROLL`, `CHANGE_ID`, `RENAME`, `DELETE`, `PIN_CHANGED`):<br/>`{"event":"UNLOCK","method":"FINGERPRINT","user_id":1,"user_name":"Tai","message":"Xin chao Tai (ID#1)"}` |
| `.../alert` | ESP32 → Server | Không | Cảnh báo an ninh (`FORCED_ENTRY`, `DOOR_LEFT_OPEN`, `DOOR_NOT_CLOSED`, `AUTH_LOCKOUT`, `ALERT_CLEARED`) |
| `.../enroll_status` | ESP32 → Server | Không | Tiến trình thêm vân tay thời gian thực (`PLACE_1`, `REMOVE`, `PLACE_2`, `SUCCESS`, `ERROR`, `TIMEOUT`) |
| `.../users` | ESP32 → Server | Có | Danh sách thành viên đồng bộ từ NVS: `[{"id":1,"name":"Tai"},{"id":12,"name":"Hai"}]` |
| `.../command` | Server → ESP32 | Không | Lệnh điều khiển: `unlock`, `lock`, `enroll`, `change_id`, `rename`, `delete`, `empty`, `set_pin`, `silence`, `sync` |

### 4.3. Luồng Node-RED, lưu trữ bền vững và quy tắc cảnh báo Email
Luồng trong [node-red/flows.json](node-red/flows.json) tổ chức giao diện Web Dashboard gồm 3 nhóm gọn (`Dieu khien`, `Quan ly van tay` với thanh menu 4 tab `Them | Doi ID | Xoa | Xoa het` + `Danh sach`, và `Nhat ky ra vao`):
- **Lưu nhật ký bền vững đa nền tảng:** đường dẫn tệp được suy diễn tự động từ biến môi trường `USERPROFILE` / `HOME` (`~/.node-red/khoa-van-tay-logs/`), ghi đồng thời `access_logs.json` (`200` bản ghi gần nhất để khôi phục bảng khi khởi động lại) và ghi nối dài hạn `access_logs.csv` (UTF-8 BOM mở trực tiếp trên Excel).
- **Lọc cảnh báo Email Gmail chọn lọc:** chỉ gửi thư cho `4` loại sự kiện quan trọng — `ENROLL` (thêm người), `DELETE` (xóa người/xóa hết), `AUTH_FAIL` (mở sai, áp dụng cooldown `15 s` chống gửi dồn khi quét sai liên tục) và `AUTH_LOCKOUT` (sai 5 lần tạm khóa `30 s`, gửi ngay). Các sự kiện vận hành thường nhật (`UNLOCK`, `LOCK`, `CHANGE_ID`, `PIN_CHANGED`, cảnh báo MC38 tại chỗ) chỉ ghi nhật ký mà không làm nhiễu hộp thư.

<p align="center">
  <img src="assets/nodered_flow.png" width="860" alt="Luồng xử lý Node-RED kết nối MQTT, lưu CSV/JSON và gửi Email Gmail"/>
</p>

| Thông báo thêm vân tay (`ENROLL`) | Thông báo xóa vân tay (`DELETE`) | Cảnh báo mở khóa sai (`AUTH_FAIL`) |
| :---: | :---: | :---: |
| <img src="assets/gmail_them_vt.png" width="270" alt="Email cảnh báo thêm vân tay trên Gmail"/> | <img src="assets/gmail_xoa_vt.png" width="270" alt="Email cảnh báo xóa vân tay trên Gmail"/> | <img src="assets/gmail_mo_sai.png" width="270" alt="Email cảnh báo mở khóa sai trên Gmail"/> |

---

## 5. Kết quả thực nghiệm và đánh giá hệ thống

### 5.1. Kịch bản kiểm thử thực tế (Video minh chứng)
Nhấn vào ảnh xem trước hoặc liên kết **Xem video** để theo dõi từng kịch bản kiểm thử trên mô hình hoàn chỉnh. Các kịch bản được sắp xếp theo trình tự từ quản trị từ xa qua **Web (Node-RED)** đến vận hành cục bộ trên **bàn phím 4×3 & OLED**.

#### A. Điều khiển và quản lý từ xa qua Web (Node-RED)

| Mã TC | Xem trước | Kịch bản kiểm thử & Kết quả quan sát | Thời lượng |
| :---: | :---: | :--- | :---: |
| `TC-01` | [![Thêm vân tay trên web](assets/videos/thumbs/01_them_van_tay_web.jpg)](assets/videos/01_them_van_tay_web.mp4) | **Thêm vân tay trên web & mở cửa bằng vân tay vừa thêm**<br/>Nhập `ID 1`, tên `Tai` trên web; AS608 quét 2 lần lưu thành công; đặt lại ngón tay mới → OLED chào `Tai (ID #1)`, servo mở cửa, đóng lại từ menu.<br/>[Xem video](assets/videos/01_them_van_tay_web.mp4) | `24.8s` |
| `TC-02` | [![Mở đóng cửa từ xa trên web](assets/videos/thumbs/02_mo_dong_cua_tu_xa_web.jpg)](assets/videos/02_mo_dong_cua_tu_xa_web.mp4) | **Điều khiển mở / đóng cửa từ xa qua MQTT**<br/>Bấm `Mo cua` → servo mở cánh cửa và tự động đóng chốt sau `8 s`; mở lần 2 và bấm `Dong cua` để khóa tức thì.<br/>[Xem video](assets/videos/02_mo_dong_cua_tu_xa_web.mp4) | `19.4s` |
| `TC-03` | [![Đổi mã PIN trên web](assets/videos/thumbs/03_doi_pin_web.jpg)](assets/videos/03_doi_pin_web.mp4) | **Đổi mã PIN từ xa & xác thực trên bàn phím**<br/>Gửi lệnh `set_pin` từ giao diện web → ESP32 lưu NVS; nhập mã PIN mới trên bàn phím 4×3 mở khóa thành công.<br/>[Xem video](assets/videos/03_doi_pin_web.mp4) | `28.5s` |
| `TC-04` | [![Đổi ID vân tay trên web](assets/videos/thumbs/04_doi_id_van_tay_web.jpg)](assets/videos/04_doi_id_van_tay_web.mp4) | **Đổi ID & tên vân tay trực tiếp trên AS608**<br/>Chuyển mẫu `ID 1 (Tuan)` sang `ID 12 (Hai)` qua lệnh `change_id`; OLED xác nhận và bảng thành viên cập nhật tức thì.<br/>[Xem video](assets/videos/04_doi_id_van_tay_web.mp4) | `28.3s` |
| `TC-05` | [![Xóa vân tay trên web](assets/videos/thumbs/05_xoa_van_tay_web.jpg)](assets/videos/05_xoa_van_tay_web.mp4) | **Thu hồi quyền truy cập (xóa vân tay) trên web**<br/>Xác nhận `ID 1 (Tai)` mở được cửa → bấm xóa trên web → quét lại ngón tay cũ bị từ chối (`Van tay khong dung`).<br/>[Xem video](assets/videos/05_xoa_van_tay_web.mp4) | `26.3s` |

#### B. Quản trị và xác thực cục bộ trên bàn phím 4×3 & OLED

| Mã TC | Xem trước | Kịch bản kiểm thử & Kết quả quan sát | Thời lượng |
| :---: | :---: | :--- | :---: |
| `TC-06` | [![Thêm vân tay bằng bàn phím](assets/videos/thumbs/06_them_van_tay_ban_phim.jpg)](assets/videos/06_them_van_tay_ban_phim.mp4) | **Đăng ký vân tay trực tiếp trên menu OLED**<br/>Chọn mục `1. Them van tay`, nhập `ID 2`, quét 2 lần lưu `User 2`; đóng cửa và kiểm chứng từ chối ngón tay chưa đăng ký.<br/>[Xem video](assets/videos/06_them_van_tay_ban_phim.mp4) | `26.7s` |
| `TC-07` | [![Xóa vân tay bằng bàn phím](assets/videos/thumbs/07_xoa_van_tay_ban_phim.jpg)](assets/videos/07_xoa_van_tay_ban_phim.mp4) | **Xóa vân tay đơn lẻ trên menu OLED**<br/>Chọn mục `2. Xoa van tay`, xóa `ID 2`; kiểm chứng `ID 2` bị từ chối trong khi `ID 1 (Tai)` vẫn mở bình thường.<br/>[Xem video](assets/videos/07_xoa_van_tay_ban_phim.mp4) | `40.6s` |
| `TC-08` | [![Xóa tất cả vân tay và đổi PIN bằng bàn phím](assets/videos/thumbs/08_xoa_tat_ca_va_doi_pin.jpg)](assets/videos/08_xoa_tat_ca_va_doi_pin.mp4) | **Xóa sạch bộ nhớ vân tay & đổi mã PIN tại chỗ**<br/>Chọn mục `3. Xoa tat ca VT` (quét lại đều bị từ chối), mở khóa bằng PIN cũ, vào mục `4. Doi ma PIN` cập nhật PIN mới và kiểm chứng mở/đóng cửa.<br/>[Xem video](assets/videos/08_xoa_tat_ca_va_doi_pin.mp4) | `52.4s` |

#### C. Kịch bản an ninh bổ sung đã tích hợp trong hệ thống

| Mã TC | Kịch bản kiểm thử | Cơ chế cài đặt | Trạng thái minh chứng |
| :---: | :--- | :--- | :---: |
| `TC-09` | Cửa mở quá `20 s` (`DOOR_LEFT_OPEN`) | OLED đếm ngược `Cua MO (bao sau Xs)` → đủ `20 s` bật còi/LED đỏ; tự tắt khi khép cửa | Đã cài đặt & chạy thực tế *(bổ sung video)* |
| `TC-10` | Cạy cửa (`FORCED_ENTRY`) & chưa đóng kín (`DOOR_NOT_CLOSED`) | Kích hoạt báo động ngay khi MC38 mở ngoài vùng đệm `1.5 s` lúc khóa; hậu kiểm sau `1.7 s` | Đã cài đặt & chạy thực tế *(bổ sung video)* |
| `TC-11` | Cảnh báo Email Gmail & chống dò khóa (`AUTH_LOCKOUT`) | Gửi Gmail chọn lọc 4 sự kiện (cooldown `15 s` cho `AUTH_FAIL`), sai 5 lần khóa `30 s` | Đạt — đã kiểm chứng Email thực tế (Mục 4.3) |

### 5.2. Thông số kỹ thuật đo đạc thực tế

| Thông số | Giá trị đo đạc / Cấu hình thực tế | Ghi chú |
| :--- | :--- | :--- |
| Vi điều khiển & nền tảng | ESP32-D0WD-V3 (Dual-Core `240 MHz`), `espressif32 @ 6.9.0` | Arduino Core `2.0.17` trên PlatformIO |
| Mức chiếm dụng RAM | `14.3%` (`46.760` / `327.680` byte) | Còn dư rộng bộ nhớ cho mở rộng TLS/OTA |
| Mức chiếm dụng Flash | `65.3%` (`856.497` / `1.310.720` byte) | Gồm SH110X, GFX, Adafruit Fingerprint, ESP32Servo, PubSubClient, ArduinoJson |
| Cảm biến vân tay AS608 | UART2 `57600 bps`, dung lượng phần cứng `300` mẫu | Quản trị `127` ID trong firmware kèm tên NVS |
| Bus I2C màn hình OLED | `400 kHz` (`GPIO 21/22`, địa chỉ `0x3C`, `128×64`) | Dirty-flag giảm tải ghi khung thừa |
| Cơ cấu servo & chống nhiễu cửa | PWM `50 Hz` (`500–2400 µs`), ngắt sau `1000 ms` | Debounce MC38 `80 ms`, vùng đệm `1500 ms`, hậu kiểm `1700 ms` |
| Độ tin cậy & giám sát mạng | Watchdog `15 s`, TCP timeout `2 s`, MQTT buffer `2048 B` | Hỗ trợ LWT `{"online":false}` và đồng bộ giờ NTP UTC+7 |
| Lưu trữ & cảnh báo máy chủ | Node-RED `43` node, CSV/JSON động, cooldown mail `15 s` | Lưu tối đa `200` dòng hiển thị JSON và nối dài hạn CSV |

---

## 6. Thảo luận, hạn chế hiện tại và lộ trình phát triển sản phẩm

Kết quả kiểm thử trên mô hình thực tế cho thấy kiến trúc FSM phi chặn kết hợp cơ chế tự ngắt PWM servo, lọc chống dội MC38 và giao tiếp MQTT giúp thiết bị vận hành ổn định, duy trì đầy đủ chức năng mở khóa cục bộ khi mất Internet và đồng bộ tức thì danh sách thành viên cũng như nhật ký khi có mạng. Tuy vậy, từ góc nhìn nghiên cứu chuyên sâu và định hướng hoàn thiện sản phẩm thực tế, nguyên mẫu hiện tại còn một số giới hạn cần giải quyết ở các phiên bản tiếp theo:

1. **Bảo mật tầng truyền tải và xác thực lệnh điều khiển:**
   - *Hạn chế:* Cấu hình mặc định sử dụng broker công cộng `broker.emqx.io:1883` không mã hóa TLS và chưa có mã xác thực lệnh (`token`/HMAC) trong gói JSON; giao diện Node-RED `/ui` chưa bật đăng nhập mặc định; mã PIN trong NVS đang lưu dạng văn bản thuần.
   - *Hướng phát triển:* Chuyển sang **MQTT over TLS (cổng `8883`)** trên HiveMQ Cloud/EMQX Cloud có xác thực tài khoản và chứng chỉ Root CA; ký xác thực gói lệnh bằng `CMD_TOKEN` hoặc HMAC-SHA256 kèm *nonce* chống phát lại (*replay attack*); băm mã PIN bằng **SHA-256 + salt** (`mbedtls`) trong NVS; bật `httpNodeAuth` cho Node-RED Dashboard.
2. **Nâng cao năng lực sinh trắc học và kiểm soát truy cập:**
   - *Hạn chế:* Cảm biến quang học AS608 dễ bị ảnh hưởng khi tay quá ướt/khô và chưa có cơ chế phát hiện vân tay sống (*liveness detection*).
   - *Hướng phát triển:* Hỗ trợ chế độ **xác thực hai lớp (2FA = Vân tay + PIN)** theo khung giờ ban đêm, phân quyền vai trò (Admin / Thành viên / Mã PIN khách dùng một lần – OTP), và nghiên cứu nâng cấp sang cảm biến điện dung bán dẫn có phát hiện điện dung mô sống.
3. **Kiến trúc phần mềm biên đa lõi và cấu hình không dây động:**
   - *Hạn chế:* Hiện vòng lặp chính và kết nối Wi-Fi/MQTT chạy tuần tự trên một lõi; thông tin Wi-Fi cần sửa trong `include/secrets.h` trước khi nạp.
   - *Hướng phát triển:* Tách tác vụ mạng sang **Core 0 (FreeRTOS)** với đồng bộ `portMUX` nhằm cách ly hoàn toàn trễ mạng khỏi quét vân tay/bàn phím; tích hợp **`WiFiManager` Captive Portal** để cấu hình Wi-Fi qua điện thoại mà không cần nạp lại firmware; bổ sung cập nhật phần mềm từ xa **HTTPS FOTA** có kiểm tra chữ ký SHA-256.
4. **Hoàn thiện phần cứng theo hướng sản phẩm thương mại:**
   - *Hạn chế:* Mô hình thử nghiệm lấy nguồn từ cổng Micro-USB `5V–2A` và dùng servo SG90 cho cánh cửa mô hình; chưa có bộ kiểm thử đơn vị (*unit test*) tự động.
   - *Hướng phát triển:* Thiết kế **mạch in PCB** tích hợp nguồn dự phòng pin Li-ion `18650` (mạch sạc bảo vệ TP4056, đo dòng/áp INA219, tăng áp 5V MT3608) để tự động chuyển nguồn khi mất điện lưới; thay servo SG90 bằng chốt từ **Solenoid 12V** điều khiển qua relay/MOSFET; bổ sung unit test cho FSM trên PlatformIO Native và hoàn thiện video minh chứng cho các kịch bản MC38 và khóa tạm `30 s`.
