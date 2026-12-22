# Danh sách linh kiện (BOM) & Sơ đồ đấu nối chi tiết

## 1. Danh sách linh kiện chính

| STT | Tên linh kiện | Thông số kỹ thuật | SL | Đơn giá tham khảo (VNĐ) | Ghi chú |
| :---: | :--- | :--- | :---: | :---: | :--- |
| 1 | **ESP32 DOIT DevKit V1** | Chip ESP-WROOM-32, USB-UART **CP2102**, 30 chân | 1 | 95.000 – 125.000 | Vi điều khiển trung tâm, có WiFi/Bluetooth |
| 2 | **Cảm biến vân tay điện dung R558S** | 3.3V TTL UART (57600 bps), vòng LED RGB, lưu ~127–500 mẫu | 1 | 190.000 – 260.000 | **BẮT BUỘC cấp nguồn 3.3V**, không cấp 5V |
| 3 | **Màn hình OLED 1.3 inch I2C** | 128×64 pixel, driver **SH1106**, địa chỉ `0x3C`, 4 chân | 1 | 65.000 – 90.000 | Giao tiếp I2C (`SDA=21, SCL=22`) |
| 4 | **Ma trận bàn phím 4×3** | Bàn phím màng 12 phím (`0-9`, `*`, `#`), cáp 7 chân | 1 | 15.000 – 25.000 | Nhập mã PIN & phím tắt khóa cửa (`0#`) |
| 5 | **Động cơ Servo SG90** | Micro servo 180°, 4.8V–6V, mô-men xoắn ~1.8 kg·cm | 1 | 22.000 – 35.000 | Mô phỏng chốt khóa (khuyến nghị MG90S nhông kim loại nếu chốt nặng) |
| 6 | **Cảm biến từ cửa MC38** | Công tắc từ thường đóng (NC), 2 dây | 1 | 15.000 – 25.000 | Phát hiện cửa Đóng/Mở & chống cạy cửa |
| 7 | **Còi Buzzer chủ động (Active)** | 3.3V–5V DC, 2 chân (đường kính 12mm) | 1 | 3.000 – 10.000 | Hoặc mua module buzzer 3 chân tích hợp transistor |
| 8 | **Đèn LED đơn 5mm** | 1 LED Xanh lá + 1 LED Đỏ | 2 | 2.000 – 5.000 | Xanh: Mở khóa / OK, Đỏ: Khóa / Cảnh báo |

## 2. Linh kiện phụ bắt buộc khi lắp mạch thực tế

| STT | Tên linh kiện | Thông số kỹ thuật | SL | Đơn giá tham khảo (VNĐ) | Vai trò |
| :---: | :--- | :--- | :---: | :---: | :--- |
| 9 | **Transistor NPN** | **S8050** hoặc **BC547** (hoặc 2N2222) | 1 | 1.000 – 2.000 | Kích còi buzzer an toàn, bảo vệ chân GPIO ESP32 |
| 10 | **Điện trở 1kΩ** | 1/4W | 1 | 500 | Hạn dòng chân Base (B) transistor điều khiển buzzer |
| 11 | **Điện trở 220Ω – 330Ω** | 1/4W | 2 | 1.000 | Hạn dòng cho LED Xanh và LED Đỏ |
| 12 | **Tụ hóa lọc nguồn 470µF** | 16V (hoặc 1000µF 10V) | 1 | 2.000 – 4.000 | Mắc song song nguồn 5V–GND gần Servo để chống sụt áp reset ESP32 |
| 13 | **Nguồn Adapter 5V – 2A** | Jack DC 5.5×2.1mm + đầu chuyển cái sang terminal | 1 | 45.000 – 70.000 | Cấp nguồn riêng ổn định cho Servo SG90 & mạch |
| 14 | **Breadboard 830 lỗ** | MB-102 (hoặc board đồng đục lỗ hàn cố định) | 1 | 25.000 – 40.000 | Lắp thử nghiệm mạch |
| 15 | **Dây cắm Dupont 20cm** | Bộ Đực–Cái (40 sợi) + Đực–Đực (20 sợi) | 1 bộ | 20.000 – 35.000 | Đấu nối giữa các module |
| 16 | **Cáp Micro-USB** | Loại có truyền dữ liệu (Data cable) | 1 | 20.000 – 35.000 | Nạp firmware từ VS Code / PlatformIO & xem Serial Monitor |
| 17 | **Mô hình chốt cửa / mica** | Tự chế từ mica/gỗ + chốt trượt | 1 | 30.000 – 80.000 | Gắn servo kéo chốt và cảm biến từ MC38 |

> **Tổng chi phí tham khảo toàn bộ dự án:** khoảng **550.000 – 850.000 VNĐ** (tùy cửa hàng và loại mô hình).

---

## 3. Sơ đồ nối dây ESP32 DOIT DevKit V1 (30-pin)

| Module | Chân module | Chân ESP32 | Nguồn cấp | Ghi chú |
| :--- | :--- | :--- | :---: | :--- |
| **OLED 1.3" SH1106** | `SDA` | **GPIO 21** | `3.3V` | Địa chỉ I2C `0x3C` |
| | `SCL` | **GPIO 22** | | |
| | `VCC` / `GND` | `3V3` / `GND` | | |
| **Vân tay R558S** | `TXD` | **GPIO 16 (RX2)** | **`3.3V`** | **Không cắm 5V!** |
| | `RXD` | **GPIO 17 (TX2)** | | Kiểm tra thứ tự dây theo nhãn PCB |
| | `TOUCH_OUT` | **GPIO 5** | | Chỉ quét khi có tay chạm (`INPUT_PULLDOWN`) |
| | `VCC_WAKEUP` | `3V3` | | Cấp nguồn mạch nhận diện chạm |
| | `VCC` / `GND` | `3V3` / `GND` | | Nếu chỉ đấu 4 dây, đổi `FP_USE_TOUCH_PIN = false` |
| **Bàn phím 4×3** | Hàng `R1, R2, R3, R4` | **GPIO 13, 14, 27, 26** | Không cần | Bỏ qua GPIO 12 (strapping pin) |
| | Cột `C1, C2, C3` | **GPIO 25, 33, 32** | | Dùng nội trở `INPUT_PULLUP` |
| **Servo SG90** | Dây tín hiệu (Cam/Vàng) | **GPIO 18** | **`5V` ngoài** | **Chung GND** với ESP32 + tụ 470µF |
| | Dây nguồn (Đỏ) / Đất (Nâu) | `+5V` / `GND` | | |
| **Cảm biến từ MC38** | Dây 1 / Dây 2 | **GPIO 19** / `GND` | Không cần | `INPUT_PULLUP`: LOW=Đóng, HIGH=Mở |
| **Còi Buzzer** | Qua R 1kΩ → Base NPN (S8050) | **GPIO 23** | `3.3V` hoặc `5V` | Cực E→GND, C→âm buzzer, dương buzzer→+V |
| **LED Xanh (Mở/OK)** | Anode (+) qua R 220–330Ω | **GPIO 4** | Từ GPIO | Cathode (−) nối GND |
| **LED Đỏ (Khóa/Lỗi)** | Anode (+) qua R 220–330Ω | **GPIO 2** | Từ GPIO | Cathode (−) nối GND (trùng LED onboard) |

### Lưu ý thứ tự dây R558S (kiểm tra trước khi cấp nguồn!)
Dòng cảm biến điện dung **GROW R558 / R558S** thường có 6 dây với thứ tự trên giắc phổ biến:
1. `VCC` (**3.3V**) — thường dây Trắng hoặc Đỏ tùy lô sản xuất
2. `GND` — thường dây Đỏ hoặc Đen tùy lô sản xuất
3. `TXD` — nối vào **GPIO 16 (RX2)**
4. `RXD` — nối vào **GPIO 17 (TX2)**
5. `VCC_WAKEUP` — nối vào **3.3V** để cấp nguồn mạch phát hiện chạm
6. `TOUCH_OUT` — nối vào **GPIO 5** (bật/tắt qua `FP_USE_TOUCH_PIN` trong `include/config.h`)

> ⚠️ **Cảnh báo kỹ thuật quan trọng:**
> 1. **R558S bắt buộc dùng 3.3V** (tuyệt đối không cắm 5V). Luôn kiểm tra kỹ ký hiệu chân trên mạch cảm biến hoặc datasheet của shop bán vì màu dây khác nhau giữa các lô hàng.
> 2. **Không rút/cắm nóng (hot-plug)** cáp cảm biến vân tay R558S khi đang có điện để tránh cháy IC.
> 3. **Servo SG90** khi khởi động/kéo tải có dòng đỉnh lớn (~500–800mA). Nên cấp bằng **adapter 5V–2A riêng**, gắn thêm **tụ 470µF 16V** gần chân nguồn servo, và **bắt buộc nối chung GND** với ESP32.
> 4. **Không sử dụng GPIO 12** vì đây là strapping pin (MTDI) quyết định điện áp flash SPI lúc khởi động; kéo lên mức HIGH khi boot sẽ khiến ESP32 không khởi động được.
