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
4. **Lịch sử ra vào & Cảnh báo**: Bảng log 30 sự kiện/cảnh báo gần nhất theo giờ Việt Nam (`Asia/Ho_Chi_Minh`) + popup Toast góc trên phải.

## 4. Đổi MQTT Broker (tùy chọn)
Mặc định flow và firmware cùng dùng broker công cộng miễn phí `broker.emqx.io:1883` với tiền tố topic `trntai05/khoavantay`.
Nếu chuyển sang **HiveMQ Cloud** hoặc **Mosquitto local**:
1. Sửa `MQTT_SERVER`, `MQTT_PORT`, `MQTT_USER`, `MQTT_PASS` trong `include/secrets.h` của ESP32.
2. Nhấp đúp node `EMQX Public Broker` trong Node-RED để cập nhật Server / Port / TLS / Username / Password → nhấn **Deploy**.
