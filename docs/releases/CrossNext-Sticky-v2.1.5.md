# CrossNext for Seeed reTerminal Sticky v2.1.5 (Beta)

Phiên bản thử nghiệm **v2.1.5 (beta)** bổ sung hướng dẫn thiết lập **Dropbox** & **Google Drive** trực tiếp ngay trên giao diện: nút **Hướng dẫn** trên màn hình E-ink khi chưa cấu hình/chưa đăng nhập, tự động phát hiện thiếu `config.json` trước khi quét QR, và kích hoạt thẻ cấu hình plugin ngay trong tab **Dịch vụ & Plugin** của Web Settings (`/settings#services`).

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ toàn bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules and the Vietnamese pack for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Điểm mới ở v2.1.5 (Beta):
- **Hướng dẫn thiết lập plugin ngay trên màn hình E-ink**:
  - Khi mở plugin chưa cấu hình, chưa đăng nhập hoặc gặp lỗi, màn hình hiển thị gợi ý đường dẫn Web UI kèm nút **Hướng dẫn** để mở trực tiếp `README.md` của plugin trên máy đọc sách.
- **Phát hiện thiếu `config.json` trước khi quét QR**:
  - Các plugin dùng `device_code` (như Google Drive) kiểm tra trước các trường `{cfg.*}` bắt buộc trong `config.json`, thông báo rõ *"Chưa cấu hình plugin"* thay vì gửi request rỗng và báo *"Đăng nhập thất bại"*.
- **Kích hoạt thẻ plugin trong Web Settings (`/settings#services`)**:
  - Tab **Dịch vụ & Plugin** tự động tải `plugin.js` của các plugin đã cài (như bộ hướng dẫn & nhập key/lấy token của **Dropbox v1.1.0** và **Google Drive v1.1.0**).
- **Kế thừa toàn bộ tính năng từ v2.1.4 (Beta)**:
  - Tuỳ chọn Làm tươi sạch giao diện, thanh chuyển hồ sơ Quick Settings thoáng chữ, trang Cài đặt chính gọn 1 trang, Power Menu kiểu Netflix, chú thích EPUB và đa hồ sơ.

---

## English

### Highlights in v2.1.5 (Beta):
- **On-Device Plugin Setup Guide**:
  - Unconfigured, signed-out, and error screens on catalog plugins now display Web UI setup hints and a **Guide** button to read the plugin's `README.md` directly on the E-ink screen.
- **Pre-Auth `config.json` Validation**:
  - Device-code plugins (such as Google Drive) check required `{cfg.*}` fields before initiating auth, showing a clear *"Plugin not configured"* prompt instead of failing with *"Sign-in failed"*.
- **Web Settings Plugin Loading (`/settings#services`)**:
  - The **Services & Plugins** tab now calls `loadPlugins('settings')`, rendering interactive setup wizards (such as **Dropbox v1.1.0** and **Google Drive v1.1.0**) right inside Web Settings.
- **Includes All v2.1.4 (Beta) Features**:
  - Optional Clean UI refresh setting, taller Quick Settings profile bar, single-page Settings Home, Netflix-style Power Menu, EPUB footnote popup, and multi-user profiles.
