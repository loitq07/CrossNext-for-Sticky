Browse your Dropbox folders and download books (EPUB, PDF, TXT, MOBI, CBZ) directly to /books/Dropbox/ on your SD card, with automatic token refresh.

HƯỚNG DẪN SETUP NHANH (TIẾNG VIỆT)

1. Tạo App trên Dropbox (làm 1 lần):
- Truy cập: https://www.dropbox.com/developers/apps
- Nhấn Create app -> chọn Scoped access -> chọn Full Dropbox (hoặc App folder nếu chỉ dùng 1 thư mục riêng) -> đặt tên app -> Create app.
- Vào tab Permissions -> tích chọn:
  * files.metadata.read
  * files.content.read
  Sau đó nhấn nút Submit ở cuối trang (bắt buộc làm trước khi lấy token).
- Vào tab Settings để lấy App key (client_id) và nhấn Show để lấy App secret (client_secret).

2. Thiết lập nhanh trên Web UI (Khuyên dùng - không cần tháo thẻ nhớ):
- Bật File Transfer trên máy đọc sách, mở trình duyệt vào:
  http://crosspoint.local/settings#services (hoặc /plugins)
- Tại thẻ Dropbox: điền App key & App secret -> nhấn "1. Mở trang cấp quyền Dropbox" -> copy mã xác thực dán vào rồi nhấn "2. Đổi mã & Lưu cấu hình". Web UI sẽ tự đổi sang refresh_token dùng lâu dài và lưu config.json + token.json lên thẻ SD!

(Hoặc làm thủ công nếu không dùng Web UI):
- Mở link sau trên trình duyệt (thay YOUR_APP_KEY bằng App key của bạn):
  https://www.dropbox.com/oauth2/authorize?client_id=YOUR_APP_KEY&response_type=code&token_access_type=offline
- Nhấn Continue -> Allow, copy mã code hiển thị trên màn hình.
- Chạy lệnh đổi code lấy refresh_token trên máy tính:
  * Windows (PowerShell):
    Invoke-RestMethod -Method Post -Uri "https://api.dropboxapi.com/oauth2/token" -Body @{ code="YOUR_AUTH_CODE"; grant_type="authorization_code"; client_id="YOUR_APP_KEY"; client_secret="YOUR_APP_SECRET" } | ConvertTo-Json
  * macOS / Linux (Terminal):
    curl -X POST https://api.dropboxapi.com/oauth2/token -d code=YOUR_AUTH_CODE -d grant_type=authorization_code -d client_id=YOUR_APP_KEY -d client_secret=YOUR_APP_SECRET
- Copy "refresh_token" (và "access_token") trong kết quả trả về.
(Nếu chỉ muốn test nhanh trong 4 giờ: vào tab Settings -> OAuth 2 -> nhấn Generate access token).

3. Chép cấu hình vào thư mục plugin (/.crosspoint/plugins/dropbox/ hoặc /plugins/dropbox/):
- File config.json:
  {
    "client_id": "YOUR_APP_KEY",
    "client_secret": "YOUR_APP_SECRET"
  }
- File token.json:
  {
    "access_token": "YOUR_ACCESS_TOKEN",
    "refresh_token": "YOUR_REFRESH_TOKEN"
  }
Mẹo: Có thể bật File Transfer trên máy đọc sách rồi mở http://crosspoint.local/files?path=/.crosspoint/plugins/dropbox (hoặc thay bằng IP của máy) trên trình duyệt để upload 2 file này qua Wi-Fi mà không cần tháo thẻ nhớ.

---

QUICK SETUP (ENGLISH)

1. At https://www.dropbox.com/developers/apps create a Scoped access app (Full Dropbox or App folder).
2. In Permissions, enable files.metadata.read and files.content.read, then click Submit.
3. From Settings, copy App key (client_id) and App secret (client_secret).
4. Authorize offline access at:
   https://www.dropbox.com/oauth2/authorize?client_id=YOUR_APP_KEY&response_type=code&token_access_type=offline
   Exchange the code via POST https://api.dropboxapi.com/oauth2/token to get refresh_token.
5. Put config.json and token.json in /.crosspoint/plugins/dropbox/ (or /plugins/dropbox/) on the SD card, turn on Wi-Fi, and open Plugins -> Dropbox.
