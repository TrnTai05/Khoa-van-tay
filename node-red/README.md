# Hướng dẫn chạy Node-RED cho Khóa cửa vân tay

## 1. Yêu cầu
Đã cài **Node-RED**, **`node-red-dashboard`** và **`node-red-node-email`**:
```powershell
npm install --prefix $env:USERPROFILE\.node-red node-red-dashboard node-red-node-email
```

## 2. Chạy Node-RED
File flow đã được đồng bộ sẵn vào `C:\Users\Acer\.node-red\flows.json`. Chạy:
```powershell
node-red
```
- **Giao diện điều khiển**: http://localhost:1880/ui
- **Trình chỉnh sửa Flow (cấu hình Gmail)**: http://localhost:1880

## 3. Các khu vực trên giao diện (3 khung gọn, nền sáng)
1. **Điều khiển**: dòng tóm tắt trạng thái ESP32 / cửa / người mở gần nhất / số lần sai liên tiếp; 4 nút `Mở cửa`, `Đóng cửa`, `Tắt còi`, `Đồng bộ`; form `Đổi mã PIN`.
2. **Quản lý vân tay**: thêm vân tay theo ID + tên (có trạng thái quét), đổi tên theo ID, xóa theo ID hoặc bấm `Xóa` trên từng dòng, `Xóa tất cả` (có hộp thoại xác nhận).
3. **Nhật ký ra vào**: bảng lưu bền vững 200 sự kiện gần nhất vào `access_logs.json` và ghi nối dài hạn vào `access_logs.csv` (mở trực tiếp bằng Excel). Nút `Xóa bảng` chỉ xóa bảng hiển thị và file JSON, không xóa file CSV.

## 4. Cấu hình gửi Email qua Gmail SMTP
Hệ thống **chỉ gửi email** trong 4 trường hợp:
- **Thêm vân tay mới** (`ENROLL`)
- **Xóa vân tay** (`DELETE`)
- **Mở khóa không đúng** (`AUTH_FAIL`)
- **Mở sai nhiều lần liên tiếp / tạm khóa 30s** (`AUTH_LOCKOUT`)

Cách bật Gmail:
1. Mở tài khoản Google → **Bảo mật** → bật **Xác minh 2 bước** → vào **Mật khẩu ứng dụng (App Passwords)** → tạo mật khẩu 16 ký tự (chọn tên bất kỳ, ví dụ `Node-RED`).
2. Mở http://localhost:1880 → nhấp đúp vào node **`Gửi Email (nhấp đúp điền Gmail)`**:
   - **To**: email người nhận thông báo.
   - **Server**: `smtp.gmail.com`, **Port**: `465`, tick **Use secure connection**.
   - **Userid**: địa chỉ Gmail gửi.
   - **Password**: mật khẩu ứng dụng 16 ký tự (không phải mật khẩu Gmail thường).
3. Nhấn **Done** → **Deploy**.

## 5. Đổi MQTT Broker (tùy chọn)
Mặc định dùng `broker.emqx.io:1883` với prefix `trntai05/khoavantay`. Nếu đổi sang HiveMQ Cloud hoặc Mosquitto local, sửa cả `include/secrets.h` lẫn node `EMQX Broker` trong Node-RED.
