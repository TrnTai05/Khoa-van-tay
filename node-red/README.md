# Hướng dẫn chạy Node-RED cho Khóa cửa vân tay

## 1. Yêu cầu
Cài **Node-RED**, **`node-red-dashboard`** và **`node-red-node-email`**:
```powershell
npm install --prefix $env:USERPROFILE\.node-red node-red-dashboard node-red-node-email
```

## 2. Import và chạy Node-RED
1. Khởi động Node-RED:
   ```powershell
   node-red
   ```
2. Mở http://localhost:1880 → menu góc phải → **Import** → chọn file `node-red/flows.json` → **Deploy**.
3. Mở giao diện điều khiển: http://localhost:1880/ui *(trên điện thoại cùng WiFi: `http://<IP_MAY_TINH>:1880/ui`)*.

Flow tự động lưu nhật ký vào thư mục `~/.node-red/khoa-van-tay-logs/` (tự lấy theo biến môi trường `USERPROFILE` trên Windows hoặc `HOME` trên Linux/macOS — không phụ thuộc đường dẫn cố định của một máy).

## 3. Các khu vực trên giao diện (3 khung)
1. **Dieu khien**: trạng thái ESP32 (`Online`/`Offline`), cửa (`Mo`/`Dong`), số mẫu vân tay (`VT`), người mở gần nhất, số lần sai liên tiếp; 4 nút `Mo cua`, `Dong cua`, `Tat coi`, `Dong bo`; form `Doi ma PIN (4-8 so)`.
2. **Quan ly van tay**: thanh menu 4 tab **`Them` | `Doi ID` | `Xoa` | `Xoa het`** (tab `Doi ID` hỗ trợ đổi ID trực tiếp trên AS608 hoặc chỉ đổi tên nếu giữ nguyên ID; tab `Xoa het` có xác nhận 2 bước ngay trong khung) và bảng `Danh sach` có nút `Xoa` từng dòng.
3. **Nhat ky ra vao**: bảng lưu 200 sự kiện gần nhất trong `access_logs.json` và ghi nối dài hạn vào `access_logs.csv` (mở trực tiếp bằng Excel). Nút `Xoa bang` chỉ xóa bảng hiển thị và file JSON, giữ nguyên file CSV.

## 4. Cấu hình gửi Email qua Gmail SMTP
Hệ thống **chỉ gửi email** trong 4 trường hợp:
- **Thêm vân tay mới** (`ENROLL`)
- **Xóa vân tay** (`DELETE`)
- **Mở khóa không đúng** (`AUTH_FAIL`) — có **cooldown 15s** giữa các email mở sai liên tiếp để tránh gửi dồn nhiều mail khi quét sai liên tục
- **Mở sai 5 lần liên tiếp / tạm khóa 30s** (`AUTH_LOCKOUT`) — luôn gửi ngay

Cách bật Gmail:
1. Dùng Gmail cá nhân (`@gmail.com`) → **Bảo mật** → bật **Xác minh 2 bước** → **Mật khẩu ứng dụng (App passwords)** → tạo mã **16 ký tự**.
2. Mở http://localhost:1880 → nhấp đúp node **`Gui mail (23001625@hus.edu.vn)`**:
   - **To**: đổi sang email nhận thông báo của bạn.
   - **Server**: `smtp.gmail.com`, **Port**: `465`, tick **Use secure connection**.
   - **Userid**: địa chỉ Gmail gửi.
   - **Password**: mã App Password 16 ký tự (bỏ khoảng trắng).
3. Nhấn **Done** → **Deploy**.

## 5. Bảo mật cơ bản & đổi MQTT Broker
- **Đặt mật khẩu cho trang `/ui` khi mở qua LAN:** mở `~/.node-red/settings.js`, bật mục `httpNodeAuth` với tài khoản và mật khẩu băm (`node-red admin hash-pw`).
- **Đổi MQTT Broker:** mặc định dùng `broker.emqx.io:1883` với prefix `trntai05/khoavantay`. Khi triển khai thật, nên đổi sang HiveMQ Cloud (TLS, user/pass) hoặc Mosquitto local có xác thực — sửa đồng bộ ở cả `include/secrets.h` lẫn node `EMQX` trong Node-RED.
