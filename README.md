# Hệ thống khóa cửa thông minh xác thực vân tay
| Họ và tên | Mã sinh viên |
| :--- | :---: |
| Trần Trí Tài| `23001625` |
  
  Hệ thống giám sát ra vào tự động sử dụng cảm biến vân tay kết hợp vi điều khiển ESP32. Có thể mở khóa từ xa trên điện thoại và đồng thời có thể thêm và loại bỏ vân tay của các thành viên.

## 1. Tổng quan dự án
- Hệ thống khóa cửa thông minh xác thực vân tay là một giải pháp an ninh kiểm soát ra vào tích hợp công nghệ IoT.
- Hệ thống cho phép người dùng mở cửa bằng vân tay sinh trắc học, quản lý người dùng và mở cửa từ xa thông qua ứng dụng di động hoặc Web Dashboard.
- Mọi dữ liệu ra vào, trạng thái cảnh báo an ninh được đồng bộ theo thời gian thực đồng thời được gửi lên Server Cloud, giúp chủ nhà dễ dàng giám sát an ninh ngôi nhà mọi lúc, mọi nơi.
## 2. Đặt bài toán
Trong cuộc sống hiện đại, các giải pháp quản lý ra vào truyền thống đang bộc lộ nhiều hạn chế lớn:
-  Chìa khóa cơ truyền thống: Dễ bị thất lạc, quên chìa, kẻ gian có thể đánh tráo hoặc sao chép dễ dàng.
-  Khóa điện tử thông thường: Đa số hoạt động độc lập, giá thành đắt đỏ nhưng thiếu khả năng giám sát từ xa.

Dự án được tạo ra nhằm loại bỏ những bất tiện của các loại khóa cơ truyền thống cũng như cải thiện khả năng quản lý của khóa điện tử thông thường. Hệ thống giúp việc ra vào trở nên nhanh chóng, tự động chốt an toàn khi khép cửa và dễ dàng quản lý.
 
## 3. Phần cứng dự kiến.

1. ESP32 CP2102.
2. Cảm biến vân tay quang học AS608.
3. Cảm biến từ MC38.
4. Ma trận bàn phím 4x3.
5. Còi báo Buzzer.
6. Màn hình OLED 1.3 inch.
7. Động cơ servo SG90.
8. Đèn LED.

## 4. Hình ảnh phần cứng dự kiến.

<table>
  <tr>
    <td align="center">
      <img src="assets/Cảm biến quang học AS608.png" width="200"/><br/>
      <b>Cảm biến quang học AS608</b>
    </td>
    <td align="center">
      <img src="assets/Màn hình oled 1.3 inch.png" width="200"/><br/>
      <b>Màn hình OLED 1.3 inch</b>
    </td>
    <td align="center">
      <img src="assets/Ma trận bàn phím 3x4.png" width="200"/><br/>
      <b>Ma trận bàn phím 3x4</b>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="assets/Động cơ servo SG90.png" width="200"/><br/>
      <b>Động cơ Servo SG90</b>
    </td>
    <td align="center">
      <img src="assets/Cảm biến từ MC38.png" width="200"/><br/>
      <b>Cảm biến từ MC38</b>
    </td>
    <td align="center">
      <img src="assets/Còi buzzer.png" width="200"/><br/>
      <b>Còi Buzzer</b>
    </td>
  </tr>
</table>

## 5. Sơ đồ khối dự kiến.

<td align="center">
      <img src="assets/So_do_khoi.png" width="400"/><br/>
 </td>

---

## 6. Danh sách linh kiện (BOM) đầy đủ

Xem bảng chi tiết (kèm thông số, đơn giá, cảnh báo lắp mạch) tại [docs/BOM_va_So_do_noi_day.md](docs/BOM_va_So_do_noi_day.md).

| STT | Linh kiện | Thông số chính | SL |
| :---: | :--- | :--- | :---: |
| 1 | ESP32 DOIT DevKit V1 | ESP-WROOM-32, CP2102, 30 chân | 1 |
| 2 | Cảm biến vân tay AS608 | Quang học, **3.3V** TTL UART (57600 bps) | 1 |
| 3 | Màn hình OLED 1.3 inch I2C | 128×64, driver **SH1106**, `0x3C` | 1 |
| 4 | Ma trận bàn phím 4×3 | Phím `0-9`, `*`, `#`, 7 chân | 1 |
| 5 | Động cơ Servo SG90 | PWM 50Hz, nguồn **5V riêng** | 1 |
| 6 | Cảm biến từ cửa MC38 | Công tắc từ NC, 2 dây | 1 |
| 7 | Còi báo Buzzer (Active) | 3.3V–5V DC (kích qua transistor NPN) | 1 |
| 8 | Đèn LED 5mm (Xanh + Đỏ) | Báo trạng thái mở / khóa / cảnh báo | 2 |
| 9 | Linh kiện phụ | Transistor NPN S8050/BC547, R 1kΩ (×1), R 220–330Ω (×2), tụ 470µF 16V (×1), Adapter 5V-2A, breadboard, dây Dupont, cáp Micro-USB dữ liệu | 1 bộ |

> **Chi phí tham khảo:** ~480.000 – 760.000 VNĐ.

## 7. Sơ đồ nối chân ESP32

| Thiết bị | Chân thiết bị | Chân ESP32 | Lưu ý |
| :--- | :--- | :--- | :--- |
| OLED 1.3" SH1106 | SDA / SCL | **GPIO 21** / **GPIO 22** | Nguồn `3.3V`, địa chỉ `0x3C` |
| Vân tay AS608 | TX / RX *(WAK tùy chọn)* | **GPIO 16** / **GPIO 17** *(GPIO 5)* | Nguồn **`3.3V`**, 4 dây chuẩn (`FP_USE_TOUCH_PIN = false`) |
| Bàn phím 4×3 (Rows) | R1, R2, R3, R4 | **GPIO 13, 14, 27, 26** | Bỏ qua GPIO 12 |
| Bàn phím 4×3 (Cols) | C1, C2, C3 | **GPIO 25, 33, 32** | `INPUT_PULLUP` |
| Servo SG90 | Signal | **GPIO 18** | Nguồn `5V` ngoài + chung GND |
| Cảm biến từ MC38 | 2 dây | **GPIO 19** / `GND` | `INPUT_PULLUP`: LOW=Đóng, HIGH=Mở |
| Còi Buzzer | Điều khiển | **GPIO 23** | Qua R 1kΩ + NPN S8050/BC547 |
| LED Xanh / LED Đỏ | Anode (+) | **GPIO 4** / **GPIO 2** | Nối tiếp R 220–330Ω về GND |

## 8. Kiến trúc Firmware & Tính năng (PlatformIO)

- `include/secrets.h`: Cấu hình WiFi, MQTT Broker, mật khẩu PIN mặc định (`123456`).
- `include/config.h`: Định nghĩa chân GPIO, góc Servo, hằng số thời gian & bảo mật, MQTT topics.
- `DisplayManager`: Điều khiển OLED 1.3" **SH1106** (I2C 400kHz, **dirty-flag** chống vẽ thừa, hiển thị **đồng hồ thực NTP UTC+7**, trạng thái WiFi/MQTT/FP, KHÓA/MỞ, Cửa Đóng/Mở, nhập PIN ẩn `*`, tiến trình thêm vân tay, cảnh báo/lockout).
- `DoorHardware`: Servo SG90 (tự ngắt PWM sau `1000ms` chống rè/nóng), debounce cảm biến MC38 (`80ms`), LED & Buzzer non-blocking.
- `FingerprintManager`: Giao tiếp **AS608** (UART2 57600 bps, bỏ lệnh `LEDcontrol` của dòng R503/R558S), chống quét lặp khi giữ ngón tay, tùy chọn chân `WAK/TCH` (`GPIO 5`, mặc định tắt cho mạch 4 dây), **state-machine Enroll** qua MQTT, cache số lượng mẫu, lưu tên thành viên trong `Preferences` (NVS).
- `MqttManager`: Tự động kết nối lại WiFi/MQTT (`_wifiClient.setTimeout(2)`, vẫn mở khóa offline bình thường), `setBufferSize(2048)`, LWT `{"online":false}`.
- **Độ ổn định & bảo vệ**: Task Watchdog (`esp_task_wdt`, 15s) tự khởi động lại nếu treo; tách riêng báo động `DOOR_LEFT_OPEN` (tự tắt khi đóng cửa) và `FORCED_ENTRY` (giữ báo động cho đến khi xác thực/tắt từ xa).
- **Tính năng an ninh**:
  - Tự động chốt cửa sau `2s` khi đóng cửa (hoặc `8s` nếu mở khóa mà không mở cửa).
  - Phím tắt `0#` trên bàn phím khi cửa đang mở để khóa ngay.
  - Báo động `FORCED_ENTRY` khi cửa bị mở lúc đang ở trạng thái KHÓA.
  - Cảnh báo `DOOR_LEFT_OPEN` khi cửa mở liên tục quá `20s`.
  - Tạm khóa `30s` (`AUTH_LOCKOUT`) khi xác thực sai `5` lần liên tiếp.

## 9. Giao thức MQTT & Node-RED Dashboard

- Tài liệu chi tiết topic & JSON payload: [docs/MQTT_Protocol.md](docs/MQTT_Protocol.md)
- Node-RED flow & hướng dẫn: [node-red/flows.json](node-red/flows.json) và [node-red/README.md](node-red/README.md) (tích hợp **gửi Email Gmail** khi thêm/xóa vân tay hoặc mở sai, và **lưu lịch sử bền vững CSV/JSON** không mất khi tắt/mở máy).
- Broker mặc định: `broker.emqx.io:1883` với tiền tố topic `trntai05/khoavantay`.

## 10. Video demo các chức năng

Nhấn vào ảnh xem trước (hoặc link **Xem video**) để mở từng clip demo. Các video được sắp xếp theo thứ tự từ thao tác trên **Web (Node-RED)** đến thao tác trực tiếp trên **bàn phím & OLED**.

### A. Điều khiển & quản lý trên Web (Node-RED)

| STT | Xem trước | Chức năng & Mô tả | Thời lượng |
| :---: | :---: | :--- | :---: |
| 1 | [![Thêm vân tay trên web](assets/videos/thumbs/01_them_van_tay_web.jpg)](assets/videos/01_them_van_tay_web.mp4) | **Thêm vân tay trên web & mở cửa**<br/>Nhập `ID 1`, tên `Tai` trên giao diện web, quét ngón tay 2 lần trên AS608 để lưu. Sau đó đặt lại ngón tay vừa thêm để mở cửa và đóng từ menu bàn phím.<br/>[Xem video](assets/videos/01_them_van_tay_web.mp4) | `24.8s` |
| 2 | [![Mở đóng cửa từ xa trên web](assets/videos/thumbs/02_mo_dong_cua_tu_xa_web.jpg)](assets/videos/02_mo_dong_cua_tu_xa_web.mp4) | **Mở / đóng cửa từ xa trên web**<br/>Bấm `Mo cua` để xoay servo mở cửa từ xa (hết `8s` cửa tự động đóng lại), mở lần 2 và bấm `Dong cua` để khóa ngay.<br/>[Xem video](assets/videos/02_mo_dong_cua_tu_xa_web.mp4) | `19.4s` |
| 3 | [![Đổi mã PIN trên web](assets/videos/thumbs/03_doi_pin_web.jpg)](assets/videos/03_doi_pin_web.mp4) | **Đổi mã PIN trên web**<br/>Cập nhật mã PIN mới qua giao diện Node-RED (gửi lệnh MQTT xuống ESP32), sau đó nhập lại PIN mới trên bàn phím 4×3 để mở cửa.<br/>[Xem video](assets/videos/03_doi_pin_web.mp4) | `28.5s` |
| 4 | [![Đổi ID vân tay trên web](assets/videos/thumbs/04_doi_id_van_tay_web.jpg)](assets/videos/04_doi_id_van_tay_web.mp4) | **Đổi ID & tên vân tay trên web**<br/>Di chuyển mẫu vân tay từ `ID 1 (Tuan)` sang `ID 12`, đổi tên thành `Hai` trực tiếp trên AS608 và cập nhật lại bảng danh sách trên web.<br/>[Xem video](assets/videos/04_doi_id_van_tay_web.mp4) | `28.3s` |
| 5 | [![Xóa vân tay trên web](assets/videos/thumbs/05_xoa_van_tay_web.jpg)](assets/videos/05_xoa_van_tay_web.mp4) | **Xóa vân tay trên web**<br/>Kiểm tra `ID 1 (Tai)` mở cửa bình thường, bấm xóa `ID 1` trên web rồi quét lại ngón tay cũ — hệ thống từ chối mở cửa.<br/>[Xem video](assets/videos/05_xoa_van_tay_web.mp4) | `26.3s` |

### B. Thao tác trực tiếp trên bàn phím 4×3 & OLED

| STT | Xem trước | Chức năng & Mô tả | Thời lượng |
| :---: | :---: | :--- | :---: |
| 6 | [![Thêm vân tay bằng bàn phím](assets/videos/thumbs/06_them_van_tay_ban_phim.jpg)](assets/videos/06_them_van_tay_ban_phim.mp4) | **Thêm vân tay bằng bàn phím**<br/>Vào menu trên OLED, chọn mục `1. Them van tay`, nhập `ID 2` và quét 2 lần để lưu (`User 2`). Đóng cửa rồi thử quét ngón tay chưa lưu để kiểm tra từ chối.<br/>[Xem video](assets/videos/06_them_van_tay_ban_phim.mp4) | `26.7s` |
| 7 | [![Xóa vân tay bằng bàn phím](assets/videos/thumbs/07_xoa_van_tay_ban_phim.jpg)](assets/videos/07_xoa_van_tay_ban_phim.mp4) | **Xóa vân tay bằng bàn phím**<br/>Thêm `ID 2 (User 2)`, sau đó mở lại menu chọn mục `2. Xoa van tay` để xóa `ID 2`. Quét lại `ID 2` bị từ chối trong khi `ID 1 (Tai)` vẫn mở bình thường.<br/>[Xem video](assets/videos/07_xoa_van_tay_ban_phim.mp4) | `40.6s` |
| 8 | [![Xóa tất cả vân tay và đổi PIN bằng bàn phím](assets/videos/thumbs/08_xoa_tat_ca_va_doi_pin.jpg)](assets/videos/08_xoa_tat_ca_va_doi_pin.mp4) | **Xóa tất cả vân tay & đổi mã PIN trên bàn phím**<br/>Chọn mục `3. Xoa tat ca VT` xóa sạch bộ nhớ (quét lại đều bị từ chối), nhập PIN cũ để mở cửa, vào mục `4. Doi ma PIN` đổi sang PIN mới rồi mở và đóng lại cửa.<br/>[Xem video](assets/videos/08_xoa_tat_ca_va_doi_pin.mp4) | `52.4s` |

> Các bản gốc chưa chỉnh sửa được giữ ngoài repo tại `D:\Downloads\board`. Bản đã chỉnh sửa được sao chép vào [assets/videos](assets/videos).

## 11. Hướng dẫn build, nạp code & chạy Dashboard

### A. Build & nạp ESP32 bằng PlatformIO (VS Code)
1. Mở thư mục dự án trong VS Code (đã cài extension **PlatformIO IDE**).
2. Sao chép [include/secrets.example.h](include/secrets.example.h) thành `include/secrets.h`, sau đó sửa `WIFI_SSID` và `WIFI_PASSWORD` (file `include/secrets.h` đã được thêm vào `.gitignore` để không lộ mật khẩu WiFi khi đẩy lên GitHub).
3. Kết nối ESP32 qua cáp Micro-USB có truyền dữ liệu.
4. Nhấn nút **Build (✓)** để biên dịch, **Upload (→)** để nạp code, và **Serial Monitor (🔌)** ở tốc độ `115200` baud để xem log.

### B. Chạy Node-RED Dashboard
1. Cài `node-red-dashboard` (nếu chưa có): `cd $env:USERPROFILE\.node-red; npm install node-red-dashboard`.
2. Import file [node-red/flows.json](node-red/flows.json) vào Node-RED (`http://localhost:1880`) rồi nhấn **Deploy**.
3. Chạy `node-red` và mở Dashboard tại `http://localhost:1880/ui`.
