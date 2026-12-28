# Giao thức MQTT — Hệ thống Khóa Vân Tay IoT

## 1. Cấu hình Broker mặc định
- **Broker Online:** `broker.emqx.io`
- **Port:** `1883` (TCP, không TLS)
- **Username / Password:** Để trống *(khuyến nghị chuyển sang HiveMQ Cloud TLS hoặc Mosquitto local có xác thực khi triển khai thực tế)*
- **Topic Prefix:** `trntai05/khoavantay`
- **Last Will & Testament (LWT):**
  - Topic: `trntai05/khoavantay/status`
  - Payload: `{"online":false}`
  - QoS: `1`, Retain: `true`

---

## 2. Danh sách Topics

### A. ESP32 → Node-RED (Publish)

| Topic | Retain | Mô tả & Mẫu Payload JSON |
| :--- | :---: | :--- |
| `trntai05/khoavantay/status` | Có | Trạng thái thiết bị (gửi mỗi 15s & mỗi khi thay đổi):<br>`{"online":true,"locked":true,"door_open":false,"alarm":false,"lockout":false,"wifi_rssi":-55,"finger_count":2,"fp_ready":true}` |
| `trntai05/khoavantay/events` | Không | Sự kiện ra vào & thao tác quản trị:<br>`{"event":"UNLOCK","method":"FINGERPRINT","user_id":1,"user_name":"Tai","message":"Xin chao Tai (ID#1)"}`<br>`event`: `UNLOCK`, `LOCK`, `AUTH_FAIL`, `ENROLL`, `CHANGE_ID`, `RENAME`, `DELETE`, `PIN_CHANGED`<br>`method`: `FINGERPRINT`, `PIN`, `MQTT`, `AUTO_LOCK`, `KEYPAD` |
| `trntai05/khoavantay/alert` | Không | Cảnh báo an ninh:<br>`{"type":"FORCED_ENTRY","severity":"HIGH","message":"Phat hien cua bi mo khi dang khoa!"}`<br>`type`: `FORCED_ENTRY`, `DOOR_LEFT_OPEN` (20s), `DOOR_NOT_CLOSED`, `AUTH_LOCKOUT`, `ALERT_CLEARED` |
| `trntai05/khoavantay/enroll_status` | Không | Tiến trình thêm vân tay realtime:<br>`{"step":"PLACE_1","id":1,"name":"Tai","message":"Dat ngon tay lan 1 len cam bien"}`<br>`step`: `PLACE_1`, `REMOVE`, `PLACE_2`, `SUCCESS`, `ERROR`, `TIMEOUT` |
| `trntai05/khoavantay/users` | Có | Danh sách thành viên lưu trong NVS:<br>`[{"id":1,"name":"Tai"},{"id":2,"name":"Admin"}]` |

### B. Node-RED → ESP32 (Subscribe: `trntai05/khoavantay/command`)

| Lệnh | Payload JSON | Mô tả |
| :--- | :--- | :--- |
| Mở khóa | `{"cmd":"unlock"}` | Mở chốt servo, bật đèn xanh, tự khóa sau 8s nếu không mở cửa |
| Khóa ngay | `{"cmd":"lock"}` | Đóng chốt servo ngay lập tức |
| Thêm vân tay | `{"cmd":"enroll","id":1,"name":"Tai"}` | Bắt đầu state-machine đăng ký vân tay ID `1..127` |
| Đổi ID vân tay | `{"cmd":"change_id","old_id":1,"new_id":2,"name":"Tai"}` | Di chuyển mẫu vân tay sang ID mới trên AS608 (`loadModel` → `storeModel` → `deleteModel`) và cập nhật tên trong NVS (`name` tùy chọn) |
| Đổi tên vân tay | `{"cmd":"rename","id":1,"name":"Tai"}` | Đổi tên hiển thị của thành viên theo ID trong NVS (không cần quét lại vân tay) |
| Xóa vân tay | `{"cmd":"delete","id":1}` | Xóa mẫu vân tay trên AS608 và tên trong NVS |
| Xóa tất cả | `{"cmd":"empty"}` | Xóa sạch bộ nhớ vân tay trên AS608 và NVS |
| Đổi mã PIN | `{"cmd":"set_pin","pin":"654321"}` | Đổi mật khẩu PIN (4–8 chữ số), lưu vào NVS |
| Tắt báo động | `{"cmd":"silence"}` | Tắt còi buzzer và nháy LED cảnh báo |
| Đồng bộ | `{"cmd":"sync"}` | Yêu cầu ESP32 gửi lại `status` và `users` |
