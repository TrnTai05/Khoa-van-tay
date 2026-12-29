# Danh sách linh kiện (BOM) & Sơ đồ đấu nối chi tiết

## 1. Danh sách linh kiện chính

| STT | Tên linh kiện | Thông số kỹ thuật | SL | Đơn giá tham khảo (VNĐ) | Ghi chú |
| :---: | :--- | :--- | :---: | :---: | :--- |
| 1 | **ESP32 DOIT DevKit V1** | Chip ESP-WROOM-32, USB-UART **CP2102**, 30 chân | 1 | 95.000 – 125.000 | Vi điều khiển trung tâm, có WiFi/Bluetooth |
| 2 | **Cảm biến vân tay quang học AS608** | 3.3V TTL UART (57600 bps), lưu ~162–300 mẫu | 1 | 120.000 – 180.000 | Dùng nguồn **3.3V** an toàn, cùng mức logic ESP32 |
| 3 | **Màn hình OLED 1.3 inch I2C** | 128×64 pixel, driver **SH1106**, địa chỉ `0x3C`, 4 chân | 1 | 65.000 – 90.000 | Giao tiếp I2C (`SDA=21, SCL=22`) |
| 4 | **Ma trận bàn phím 4×3** | Bàn phím màng 12 phím (`0-9`, `*`, `#`), cáp 7 chân | 1 | 15.000 – 25.000 | Nhập mã PIN & phím tắt khóa cửa (`0#`) |
| 5 | **Động cơ Servo SG90** | Micro servo 180°, 4.8V–6V, mô-men xoắn ~1.8 kg·cm | 1 | 22.000 – 35.000 | Mô phỏng chốt khóa (khuyến nghị MG90S nhông kim loại nếu chốt nặng) |
| 6 | **Cảm biến từ cửa MC38** | Công tắc từ thường đóng (NC), 2 dây | 1 | 15.000 – 25.000 | Phát hiện cửa Đóng/Mở & chống cạy cửa |
| 7 | **Còi Buzzer chủ động (Active)** | 3.3V–5V DC, 2 chân (đường kính 12mm) | 1 | 3.000 – 10.000 | Nối qua điện trở `150–220Ω` (không dùng NPN), hoặc dùng module buzzer 3 chân |
| 8 | **Đèn LED đơn 5mm** | 1 LED Xanh lá + 1 LED Đỏ | 2 | 2.000 – 5.000 | Xanh: Mở khóa / OK, Đỏ: Khóa / Cảnh báo |

## 2. Linh kiện phụ bắt buộc khi lắp mạch thực tế

| STT | Tên linh kiện | Thông số kỹ thuật | SL | Đơn giá tham khảo (VNĐ) | Vai trò |
| :---: | :--- | :--- | :---: | :---: | :--- |
| 9 | **Điện trở 150Ω – 220Ω** | 1/4W | 1 | 500 | Hạn dòng bảo vệ chân GPIO 23 nối trực tiếp còi buzzer (bỏ transistor NPN) |
| 10 | **Transistor NPN + R 1kΩ** *(tùy chọn)* | S8050 / BC547 + 1kΩ 1/4W | 1 | 1.500 – 2.500 | Không bắt buộc; chỉ lắp nếu muốn còi kêu to hơn bằng nguồn 5V |
| 11 | **Điện trở 220Ω – 330Ω** | 1/4W | 2 | 1.000 | Hạn dòng cho LED Xanh và LED Đỏ |
| 12 | **Tụ hóa lọc nguồn 470µF** | 16V (hoặc 1000µF 10V) | 1 | 2.000 – 4.000 | Mắc song song nguồn 5V–GND gần Servo để chống sụt áp reset ESP32 |
| 13 | **Nguồn 5V – 2A** | Sạc/Adapter Micro-USB 5V–2A (mô hình) hoặc Adapter jack DC 5.5×2.1mm (lắp thực tế) | 1 | 45.000 – 70.000 | Mô hình thử nghiệm lấy nguồn từ cổng Micro-USB → `VIN`; bản cố định nên cấp riêng cho Servo |
| 14 | **Breadboard 830 lỗ** | MB-102 (hoặc board đồng đục lỗ hàn cố định) | 1 | 25.000 – 40.000 | Lắp thử nghiệm mạch |
| 15 | **Dây cắm Dupont 20cm** | Bộ Đực–Cái (40 sợi) + Đực–Đực (20 sợi) | 1 bộ | 20.000 – 35.000 | Đấu nối giữa các module |
| 16 | **Cáp Micro-USB** | Loại có truyền dữ liệu (Data cable) | 1 | 20.000 – 35.000 | Nạp firmware từ VS Code / PlatformIO & xem Serial Monitor |
| 17 | **Mô hình chốt cửa / mica** | Tự chế từ mica/gỗ + chốt trượt | 1 | 30.000 – 80.000 | Gắn servo kéo chốt và cảm biến từ MC38 |

> **Tổng chi phí tham khảo toàn bộ dự án:** khoảng **480.000 – 760.000 VNĐ** (tùy cửa hàng và loại mô hình).

---

## 3. Sơ đồ nối dây ESP32 DOIT DevKit V1 (30-pin)

| Module | Chân module | Chân ESP32 | Nguồn cấp | Ghi chú |
| :--- | :--- | :--- | :---: | :--- |
| **OLED 1.3" SH1106** | `SDA` | **GPIO 21** | `3.3V` | Địa chỉ I2C `0x3C` |
| | `SCL` | **GPIO 22** | | |
| | `VCC` / `GND` | `3V3` / `GND` | | |
| **Vân tay AS608** | `TX` | **GPIO 16 (RX2)** | **`3.3V`** | Đấu chéo `TX → RX2`, `RX ← TX2` |
| | `RX` | **GPIO 17 (TX2)** | | Baudrate mặc định `57600 bps` |
| | `V+` / `GND` | `3V3` / `GND` | | Dùng 3.3V để đồng bộ mức logic ESP32 |
| | `WAK` / `TCH` | **GPIO 5** *(tùy chọn)* | | Mặc định tắt (`FP_USE_TOUCH_PIN = false`) |
| **Bàn phím 4×3** | Hàng `R1, R2, R3, R4` | **GPIO 13, 14, 27, 26** | Không cần | Bỏ qua GPIO 12 (strapping pin) |
| | Cột `C1, C2, C3` | **GPIO 25, 33, 32** | | Dùng nội trở `INPUT_PULLUP` |
| **Servo SG90** | Dây tín hiệu (Cam/Vàng) | **GPIO 18** | **`5V` ngoài** | **Chung GND** với ESP32 + tụ 470µF |
| | Dây nguồn (Đỏ) / Đất (Nâu) | `+5V` / `GND` | | |
| **Cảm biến từ MC38** | Dây 1 / Dây 2 | **GPIO 19** / `GND` | Không cần | `INPUT_PULLUP`: LOW=Đóng, HIGH=Mở |
| **Còi Buzzer** | Cực (+) qua **R 150–220Ω** *(bỏ NPN)* | **GPIO 23** | Từ GPIO | Cực (−) nối `GND` *(module 3 chân: `VCC→3V3, GND→GND, I/O→GPIO 23`)* |
| **LED Xanh (Mở/OK)** | Anode (+) qua R 220–330Ω | **GPIO 4** | Từ GPIO | Cathode (−) nối GND |
| **LED Đỏ (Khóa/Lỗi)** | Anode (+) qua R 220–330Ω | **GPIO 2** | Từ GPIO | Cathode (−) nối GND (trùng LED onboard) |

### Lưu ý thứ tự dây AS608 bản 8 chân (kiểm tra chữ in sát giắc trắng trên PCB!)
Cảm biến vân tay quang học **AS608 bản 8 chân** chỉ cần đấu **4 chân đầu (1–4)** là hoạt động, các chân **5–8 bỏ trống & bọc băng keo cách điện**:
1. `V+` (`VCC`) — nối vào **`3V3`** (3.3V đồng bộ mức logic ESP32)
2. `TX` — nối vào **`GPIO 16 (RX2)`** của ESP32 *(đấu chéo)*
3. `RX` — nối vào **`GPIO 17 (TX2)`** của ESP32 *(đấu chéo)*
4. `GND` — nối vào **`GND`** chung với ESP32
5. `WAK` / `TCH` — **bỏ trống** *(tùy chọn nối `GPIO 5` nếu bật `FP_USE_TOUCH_PIN = true` trong `include/config.h`)*
6. `VA` — **bỏ trống** *(nguồn USB 5V nội bộ)*
7. `D+` — **bỏ trống** *(USB Data +)*
8. `D−` — **bỏ trống** *(USB Data −)*

> ⚠️ **Cảnh báo kỹ thuật quan trọng:**
> 1. **Nên cấp nguồn 3.3V cho AS608** để an toàn cho mọi phiên bản module và tương thích trực tiếp mức logic UART 3.3V của ESP32.
> 2. **Không rút/cắm nóng (hot-plug)** cáp cảm biến vân tay AS608 khi đang có điện để tránh lỗi hoặc hỏng module.
> 3. **Servo SG90** khi khởi động/kéo tải có dòng đỉnh lớn (~500–800mA). Nên cấp bằng **adapter 5V–2A riêng**, gắn thêm **tụ 470µF 16V** gần chân nguồn servo, và **bắt buộc nối chung GND** với ESP32.
> 4. **Không sử dụng GPIO 12** vì đây là strapping pin (MTDI) quyết định điện áp flash SPI lúc khởi động; kéo lên mức HIGH khi boot sẽ khiến ESP32 không khởi động được.
