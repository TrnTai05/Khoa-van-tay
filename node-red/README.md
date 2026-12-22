# Hướng dẫn chạy Node-RED Dashboard cho Khóa Vân Tay IoT

## 1. Yêu cầu
- Đã cài **Node-RED** và package **`node-red-dashboard`** (`~3.6.6`).
- Nếu chưa cài `node-red-dashboard`:
  ```powershell
  cd $env:USERPROFILE\.node-red
  npm install node-red-dashboard
  ```

## 2. Khởi chạy Node-RED
File flow đã được sao chép sẵn vào `C:\Users\Acer\.node-red\flows.json`. Bạn chỉ cần chạy:
```powershell
node-red
```
Sau đó mở trình duyệt:
- **Trình thiết kế Flow**: http://localhost:1880
- **Giao diện Dashboard điều khiển**: http://localhost:1880/ui

*(Nếu muốn Import thủ công vào máy khác: mở http://localhost:1880 → Menu `☰` → `Import` → chọn file `node-red/flows.json` → nhấn `Deploy`.)*

## 3. Các chức năng trên Dashboard
1. **Trạng thái hệ thống**: ESP32 Online/Offline (LWT), trạng thái khóa (ĐÃ KHÓA / ĐÃ MỞ), cảm biến từ MC38, cảnh báo an ninh, tín hiệu WiFi RSSI, số mẫu vân tay đã lưu.
2. **Điều khiển từ xa**: Mở khóa, Khóa ngay, Tắt còi báo động, Đồng bộ trạng thái, Đổi mật khẩu PIN (4–8 chữ số).
3. **Quản lý vân tay**: Thêm vân tay mới theo ID (1–127) + Tên thành viên (hiển thị tiến trình realtime `PLACE_1 → REMOVE → PLACE_2 → SUCCESS`), xóa vân tay theo ID, xóa tất cả, xem bảng danh sách thành viên.
4. **Cảnh báo Telegram & File Log**: Nhập `Bot Token` và `Chat ID` ngay trên Dashboard, gửi tin nhắn thử nghiệm. Tự động gửi cảnh báo về điện thoại khi có `FORCED_ENTRY` (cạy cửa), `AUTH_LOCKOUT` (sai 5 lần), hoặc `DOOR_LEFT_OPEN` (cửa mở quá 30s).
5. **Lịch sử ra vào & Cảnh báo**: Bảng hiển thị 50 sự kiện gần nhất theo giờ Việt Nam (`Asia/Ho_Chi_Minh`) + popup Toast góc trên phải.

## 4. Lưu lịch sử ra vào bền vững (CSV & JSON)
Node-RED tự động tạo thư mục `C:\Users\Acer\.node-red\khoa-van-tay-logs\` và lưu:
- **`access_logs.json`**: tối đa 200 sự kiện gần nhất — **tự động khôi phục lại bảng Dashboard** mỗi khi khởi động/Deploy lại Node-RED.
- **`access_logs.csv`**: ghi nối dài hạn có **UTF-8 BOM** để mở trực tiếp bằng Microsoft Excel không lỗi tiếng Việt. Nút *Xóa lịch sử hiển thị* chỉ làm trống bảng và file JSON, **không xóa file CSV**.
- **`telegram_config.json`**: lưu cục bộ `Bot Token` và `Chat ID` (nằm ngoài repo Git nên không bao giờ bị lộ khi push GitHub).

## 5. Hướng dẫn cấu hình Telegram Bot
1. Mở Telegram → tìm **`@BotFather`** → gửi `/newbot` → đặt tên bot → nhận **`Bot Token`**.
2. Mở cuộc trò chuyện với bot vừa tạo và bấm **Start** (hoặc gửi `/start`).
3. Tìm **`@userinfobot`** trên Telegram → gửi `/start` → copy số **`Id`** (`Chat ID`).
4. Mở Dashboard `http://localhost:1880/ui` → mục **Cảnh báo Telegram & File Log** → dán `Bot Token` và `Chat ID` → nhấn **Lưu cấu hình** → nhấn **Gửi tin nhắn thử Telegram**.

## 6. Đổi MQTT Broker (tùy chọn)
Mặc định flow và firmware cùng dùng broker công cộng miễn phí `broker.emqx.io:1883` với tiền tố topic `trntai05/khoavantay`.
Nếu chuyển sang **HiveMQ Cloud** hoặc **Mosquitto local**:
1. Sửa `MQTT_SERVER`, `MQTT_PORT`, `MQTT_USER`, `MQTT_PASS` trong `include/secrets.h` của ESP32.
2. Nhấp đúp node `EMQX Public Broker` trong Node-RED để cập nhật Server / Port / TLS / Username / Password → nhấn **Deploy**.
