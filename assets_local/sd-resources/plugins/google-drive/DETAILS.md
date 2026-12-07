Browse your Google Drive folders and download books (EPUB, PDF, TXT, MOBI, CBZ) directly to /books/GoogleDrive/ using QR code login (OAuth 2.0 Device Code).

HƯỚNG DẪN SETUP NHANH (TIẾNG VIỆT - LÀM 1 LẦN)

1. Tạo OAuth Client trên Google Cloud (Miễn phí):
- Truy cập: https://console.cloud.google.com/
- Tạo New Project (ví dụ: CrossPoint Reader) và chọn Project đó.
- Vào APIs & Services -> Library -> tìm Google Drive API -> nhấn Enable.
- Vào Google Auth Platform / OAuth consent screen:
  * Chọn External (giữ nguyên chế độ Testing, không cần Publish).
  * Mục Audience / Test users (QUAN TRỌNG): nhấn + Add users và thêm đúng địa chỉ Gmail của bạn (nếu thiếu sẽ bị lỗi 403 access_denied).
  * Mục Data Access / Scopes: thêm quyền https://www.googleapis.com/auth/drive.readonly.
- Vào Clients / Credentials -> Create Credentials -> OAuth client ID:
  * Application type: BẮT BUỘC chọn "TVs and Limited Input devices".
  * Đặt tên -> Create -> copy Client ID và Client Secret.

2. Nhập Client ID & Secret lên máy đọc sách:
- Cách dễ nhất (qua Web UI, không cần tháo thẻ nhớ): Bật File Transfer trên máy -> mở http://crosspoint.local/settings#services (hoặc /plugins) -> tại thẻ Google Drive điền Client ID & Client Secret rồi bấm Lưu cấu hình.
- Hoặc sửa trực tiếp file /.crosspoint/plugins/google-drive/config.json (hoặc /plugins/google-drive/config.json):
  {
    "client_id": "YOUR_CLIENT_ID.apps.googleusercontent.com",
    "client_secret": "YOUR_CLIENT_SECRET"
  }
Không cần tạo token.json thủ công.

3. Đăng nhập bằng mã QR trên máy đọc sách:
- Bật Wi-Fi -> vào Plugins -> chọn Google Drive -> nhấn Sign in / Đăng nhập.
- Dùng điện thoại quét mã QR (hoặc mở google.com/device), nhập mã hiện trên màn hình.
- Đăng nhập đúng Gmail đã thêm vào Test users -> nhấn Continue nếu thấy cảnh báo app chưa xác minh -> nhấn Allow.
- Máy tự lưu token.json và tải danh sách sách. Các lần sau không cần quét QR lại!

---

QUICK SETUP (ENGLISH)

1. At https://console.cloud.google.com/ create a project and enable Google Drive API.
2. In OAuth consent screen: choose External, keep Testing mode, add your Gmail under Test users (required), and add scope https://www.googleapis.com/auth/drive.readonly.
3. In Credentials -> Create Credentials -> OAuth client ID: choose "TVs and Limited Input devices", then copy Client ID and Client Secret.
4. Put them in /.crosspoint/plugins/google-drive/config.json (or /plugins/google-drive/config.json) on the SD card.
5. Turn on Wi-Fi, open Plugins -> Google Drive, tap Sign in, and scan the QR code with your phone.
