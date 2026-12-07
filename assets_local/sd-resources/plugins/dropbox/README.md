# Dropbox Plugin for CrossPoint (reTerminal Sticky)

Duyệt thư mục và tải sách/tài liệu trực tiếp từ Dropbox về máy đọc sách qua Wi-Fi.  
Browse and download ebooks and documents directly from your Dropbox to your CrossPoint / Sticky e-reader.

## Tính năng / Features
- **Duyệt thư mục phân cấp:** Chạm vào thư mục để mở, nhấn Back để quay lại thư mục cha.
- **Lọc file sách thông minh:** Chỉ hiển thị thư mục và định dạng sách hỗ trợ (`.epub`, `.pdf`, `.txt`, `.mobi`, `.cbz`).
- **Phân trang mượt mà:** Hỗ trợ thư viện lớn với cursor pagination.
- **Tự động làm mới token:** Tự gia hạn phiên đăng nhập ngầm khi dùng `refresh_token`.
- **Tải thẳng vào thẻ nhớ:** Sách mặc định lưu tại `/books/Dropbox/`.

---

## Cài đặt plugin / Installation

### Cách 1: Qua Plugin Hub (Khuyên dùng)
1. Trên máy đọc sách, vào **Cài đặt (Settings) → Plugin (Plugins)** để bật hệ thống plugin (nếu chưa bật).
2. Từ màn hình chính, mở **Plugin → Plugin Hub**.
3. Tìm **Dropbox** trong danh sách và nhấn **Cài đặt (Install)**.

### Cách 2: Chép thủ công vào thẻ SD
Copy thư mục `dropbox.crosspoint-plugin` (đổi tên thành `dropbox` nếu cần) vào **một trong các đường dẫn** sau trên thẻ SD:
- `/plugins/dropbox/` *(khuyên dùng khi chép từ PC/Mac vì không phải thư mục ẩn)*
- `/.crosspoint/plugins/dropbox/`

---

## Hướng dẫn thiết lập (Setup)

> [!TIP]
> Token tạo nhanh bằng nút **Generate access token** trên Dropbox chỉ dùng được **4 giờ** rồi hết hạn. Để dùng **lâu dài không bao giờ phải nhập lại token**, hãy làm theo **Cách A** bên dưới (chỉ mất ~2 phút làm 1 lần duy nhất).

### Bước 1: Tạo ứng dụng trên Dropbox App Console
1. Truy cập [Dropbox App Console](https://www.dropbox.com/developers/apps) và đăng nhập tài khoản Dropbox của bạn.
2. Nhấn **Create app**:
   - **1. Choose an API:** Chọn **Scoped access**.
   - **2. Choose the type of access you need:**
     - **Full Dropbox:** Truy cập toàn bộ tài khoản Dropbox.
     - **App folder:** Chỉ truy cập 1 thư mục riêng (`/Apps/<Tên_App>`) — gọn và an toàn hơn nếu bạn chỉ muốn bỏ sách vào thư mục này.
   - **3. Name your app:** Đặt tên bất kỳ không trùng trên hệ thống (ví dụ: `StickyReader-TenCuaBan`).
   - Nhấn **Create app**.
3. Vào tab **Permissions** *(QUAN TRỌNG: làm bước này TRƯỚC khi lấy token)*:
   - Tích chọn `files.metadata.read` (để xem danh sách file/thư mục).
   - Tích chọn `files.content.read` (để tải sách về máy).
   - Kéo xuống cuối trang và nhấn **Submit** để lưu quyền.
4. Quay lại tab **Settings**:
   - Tìm mục **App key** (chính là `client_id`).
   - Nhấn **Show** ở mục **App secret** (chính là `client_secret`).

---

### Bước 2 & 3: Thiết lập nhanh trên Web UI (Khuyên dùng) hoặc Thủ công

#### Cách 1: Thiết lập trực tiếp trên Web UI của máy (Dễ nhất — không cần Terminal hay tháo thẻ nhớ)
1. Bật **File Transfer / Web UI** trên máy đọc sách.
2. Mở trình duyệt trên máy tính/điện thoại vào trang **Cài đặt → Dịch vụ & Plugin** (`http://crosspoint.local/settings#services` hoặc `http://crosspoint.local/plugins`, thay `crosspoint.local` bằng IP của máy nếu cần).
3. Tại thẻ **Dropbox**, bạn sẽ thấy sẵn **Hướng dẫn thiết lập** và form nhập:
   - Điền **App Key (`client_id`)** và **App Secret (`client_secret`)**.
   - Nhấn **1. Mở trang cấp quyền Dropbox** → chọn **Continue → Allow** để lấy mã xác thực.
   - Dán mã vào ô **Authorization Code** → nhấn **2. Đổi mã & Lưu cấu hình**.
   - Web UI sẽ tự động đổi sang `refresh_token` dùng lâu dài và ghi thẳng `config.json` + `token.json` lên thẻ SD!

#### Cách 2: Lấy Token thủ công qua Terminal / PowerShell (nếu không dùng Web UI)

#### Cách A: Dùng lâu dài, tự động gia hạn (Khuyên dùng)
1. Mở đường dẫn sau trên trình duyệt (thay `YOUR_APP_KEY` bằng **App key** của bạn):
   ```text
   https://www.dropbox.com/oauth2/authorize?client_id=YOUR_APP_KEY&response_type=code&token_access_type=offline
   ```
2. Nhấn **Continue** → **Allow**. Dropbox sẽ hiển thị một đoạn mã xác thực (**Authorization code**). Hãy copy mã này.
3. Mở **PowerShell** (Windows) hoặc **Terminal** (macOS/Linux) và chạy **1 lệnh duy nhất** sau để đổi lấy `refresh_token` (thay `YOUR_AUTH_CODE`, `YOUR_APP_KEY`, `YOUR_APP_SECRET`):

   **Windows (PowerShell):**
   ```powershell
   Invoke-RestMethod -Method Post -Uri "https://api.dropboxapi.com/oauth2/token" -Body @{ code = "YOUR_AUTH_CODE"; grant_type = "authorization_code"; client_id = "YOUR_APP_KEY"; client_secret = "YOUR_APP_SECRET" } | ConvertTo-Json
   ```

   **macOS / Linux (Terminal):**
   ```bash
   curl -X POST https://api.dropboxapi.com/oauth2/token \
     -d code=YOUR_AUTH_CODE \
     -d grant_type=authorization_code \
     -d client_id=YOUR_APP_KEY \
     -d client_secret=YOUR_APP_SECRET
   ```
4. Trong kết quả JSON trả về, bạn sẽ thấy `"refresh_token"` và `"access_token"`. Hãy lưu lại cả hai giá trị này.

#### Cách B: Dùng thử nhanh (Token hết hạn sau 4 giờ)
1. Ở tab **Settings** → kéo xuống mục **OAuth 2**.
2. Tại dòng **Generated access token**, nhấn **Generate**.
3. Copy chuỗi token hiện ra (chỉ dùng được trong 4 giờ; khi hết hạn bạn phải tạo lại).

---

### Bước 3: Chép `config.json` và `token.json` lên thẻ SD

Bạn cần cập nhật 2 file trong thư mục plugin (`/.crosspoint/plugins/dropbox/` nếu cài từ Plugin Hub, hoặc `/plugins/dropbox/` nếu cài thủ công):

**1. File `config.json`** *(bắt buộc với Cách A; có thể bỏ trống nếu dùng Cách B)*:
```json
{
  "client_id": "YOUR_APP_KEY",
  "client_secret": "YOUR_APP_SECRET"
}
```
*(Tuỳ chọn: thêm `"dest_dir": "/books/TenThuMuc"` nếu muốn đổi thư mục lưu sách mặc định `/books/Dropbox`).*

**2. File `token.json`** *(tạo mới file này trong cùng thư mục plugin)*:
```json
{
  "access_token": "YOUR_ACCESS_TOKEN",
  "refresh_token": "YOUR_REFRESH_TOKEN"
}
```
*(Nếu dùng Cách A, bạn thậm chí chỉ cần điền `"refresh_token"`, máy đọc sách sẽ tự xin `"access_token"` mới. Nếu dùng Cách B, chỉ cần điền `"access_token"`).*

#### Mẹo đưa file lên máy nhanh:
- **Qua Wi-Fi (không cần tháo thẻ nhớ):**
  1. Bật **File Transfer** (Chuyển file qua Wi-Fi) trên máy đọc sách.
  2. Trên máy tính, mở trình duyệt vào địa chỉ Web UI của máy kèm đường dẫn thư mục plugin, ví dụ:
     `http://crosspoint.local/files?path=/.crosspoint/plugins/dropbox`
     *(hoặc thay `crosspoint.local` bằng địa chỉ IP hiển thị trên màn hình máy đọc sách)*.
  3. Nhấn **Upload** để tải `config.json` và `token.json` lên ghi đè file cũ.
- **Qua thẻ SD trực tiếp:**
  - Trên Windows: bật **View → Show → Hidden items** để thấy thư mục ẩn `.crosspoint`.
  - Trên macOS: nhấn tổ hợp phím **`Cmd + Shift + .`** trong Finder để hiện thư mục ẩn `.crosspoint`.
  - Chú ý lưu file đúng tên `token.json` (không để bị dính đuôi `.txt` như `token.json.txt`).

---

## Hướng dẫn sử dụng trên máy
1. Bật **Wi-Fi** trên máy đọc sách.
2. Từ màn hình chính, vào **Plugin (Plugins)** → chọn **Dropbox**.
3. Chọn thư mục để duyệt sách, chạm vào tên sách để tải về `/books/Dropbox/` và mở đọc ngay trong Thư viện.

---

## Xử lý lỗi thường gặp (Troubleshooting)

| Lỗi gặp phải | Nguyên nhân & Cách khắc phục |
|---|---|
| **Chưa đăng nhập / Not signed in** | Chưa có file `token.json` trong thư mục plugin, file bị đặt sai tên (`token.json.txt`), hoặc sai cú pháp JSON (dư dấu phẩy cuối, thiếu ngoặc kép). |
| **Token hết hạn liên tục sau 4 giờ** | Bạn mới dùng nút **Generate** (Cách B). Hãy chuyển sang **Cách A** để lấy `refresh_token` và điền `client_id`, `client_secret` vào `config.json`. |
| **Lỗi 401 / 403 hoặc không tải được file** | Quên bật `files.metadata.read` và `files.content.read` rồi nhấn **Submit** ở tab **Permissions** trước khi lấy token. Hãy Submit lại quyền và tạo lại token mới. |
| **Không thấy thư mục `.crosspoint`** | Thư mục bắt đầu bằng dấu `.` bị ẩn mặc định trên Windows/macOS và Web File Manager. Hãy bật hiện file ẩn hoặc mở thẳng URL `?path=/.crosspoint/plugins/dropbox`. |
| **Không thấy file sách trong thư mục** | Plugin chỉ hiển thị thư mục và 5 định dạng: `.epub`, `.pdf`, `.txt`, `.mobi`, `.cbz`. |
