# Google Drive Plugin for CrossPoint (reTerminal Sticky)

Duyệt thư mục và tải sách/tài liệu trực tiếp từ Google Drive về máy đọc sách bằng đăng nhập mã QR (OAuth 2.0 Device Code).  
Browse and download ebooks and documents directly from your Google Drive to your CrossPoint / Sticky e-reader using QR code login.

## Tính năng / Features
- **Đăng nhập bằng mã QR (OAuth 2.0 Device Code):** Quét mã QR trên màn hình E-ink bằng điện thoại để cấp quyền nhanh chóng.
- **Tự động làm mới phiên đăng nhập:** Tự động gia hạn token ngầm khi hết hạn, không cần quét QR lại.
- **Duyệt thư mục phân cấp:** Chạm vào thư mục để mở, nhấn Back để quay lại thư mục cha.
- **Lọc file sách thông minh:** Chỉ hiển thị thư mục và định dạng sách hỗ trợ (`.epub`, `.pdf`, `.txt`, `.mobi`, `.cbz`).
- **Tải thẳng vào thẻ nhớ:** Sách mặc định lưu tại `/books/GoogleDrive/`.

---

## Cài đặt plugin / Installation

### Cách 1: Qua Plugin Hub (Khuyên dùng)
1. Trên máy đọc sách, vào **Cài đặt (Settings) → Plugin (Plugins)** để bật hệ thống plugin (nếu chưa bật).
2. Từ màn hình chính, mở **Plugin → Plugin Hub**.
3. Tìm **Google Drive** trong danh sách và nhấn **Cài đặt (Install)**.

### Cách 2: Chép thủ công vào thẻ SD
Copy thư mục `google-drive.crosspoint-plugin` (đổi tên thành `google-drive` nếu cần) vào **một trong các đường dẫn** sau trên thẻ SD:
- `/plugins/google-drive/` *(khuyên dùng khi chép từ PC/Mac vì không phải thư mục ẩn)*
- `/.crosspoint/plugins/google-drive/`

---

## Hướng dẫn thiết lập (Setup — Làm 1 lần duy nhất)

> [!IMPORTANT]
> Khi tạo cấu hình trên Google Cloud, có **2 điểm rất dễ bị lỗi** nếu bỏ sót:
> 1. **Phải thêm địa chỉ Gmail của bạn vào mục Test users** (nếu không sẽ bị lỗi `403: access_denied` khi quét QR).
> 2. **Application type phải chọn đúng `TVs and Limited Input devices`** (không chọn Web application hay Desktop app).

### Bước 1: Tạo Project & Bật Google Drive API
1. Truy cập [Google Cloud Console](https://console.cloud.google.com/) và đăng nhập tài khoản Google của bạn.
2. Nhấn vào ô chọn Project ở góc trên bên trái → nhấn **New Project** → đặt tên (ví dụ: `CrossPoint Reader`) → nhấn **Create**.
   - Nhớ chọn đúng Project vừa tạo ở thanh trên cùng.
3. Vào menu **APIs & Services → Library** (hoặc **Enabled APIs & services → + Enable APIs and services**).
4. Tìm **`Google Drive API`**, bấm vào và nhấn **Enable**.

### Bước 2: Cấu hình OAuth Consent Screen (Google Auth Platform)
*(Tuỳ giao diện Google Cloud, mục này có thể nằm ở **Google Auth Platform** hoặc **APIs & Services → OAuth consent screen**).*
1. Nhấn **Get started** / **Configure consent screen**:
   - **App name:** Đặt tên tuỳ ý (ví dụ: `Sticky Reader`).
   - **User support email:** Chọn email Gmail của bạn.
   - **Audience / User Type:** Chọn **External** (dùng cho tài khoản `@gmail.com` cá nhân).
   - **Contact Information:** Nhập email của bạn → nhấn **Create / Save**.
2. **Thêm Test users (Bắt buộc):**
   - Vào mục **Audience** (hoặc tab **Test users** trong OAuth consent screen).
   - Tại **Test users**, nhấn **+ Add users**.
   - Nhập chính xác địa chỉ **Gmail** chứa sách trên Google Drive của bạn → nhấn **Save**.
   - *(Giữ nguyên trạng thái **Testing**, KHÔNG cần bấm Publish app).*
3. **Thêm quyền chỉ đọc (Scope):**
   - Vào mục **Data Access** (hoặc **Scopes** trong OAuth consent screen) → nhấn **Add or remove scopes**.
   - Dán `https://www.googleapis.com/auth/drive.readonly` (hoặc tìm và tích quyền *See and download all your Google Drive files*) → nhấn **Update** → **Save**.

### Bước 3: Tạo Client ID & Client Secret
1. Vào mục **Clients** (hoặc **APIs & Services → Credentials → + Create Credentials → OAuth client ID**).
2. **Application type:** Chọn **`TVs and Limited Input devices`**.
3. **Name:** Đặt tên tuỳ ý (ví dụ: `CrossPoint E-Reader`) → nhấn **Create**.
4. Một hộp thoại hiện ra chứa **Client ID** (đuôi `.apps.googleusercontent.com`) và **Client Secret**. Hãy copy cả hai giá trị này.

### Bước 4: Điền vào file `config.json` trên máy đọc sách

#### Cách 1: Cấu hình trực tiếp trên Web UI của máy (Dễ nhất — không cần tháo thẻ nhớ)
1. Bật **File Transfer / Web UI** trên máy đọc sách.
2. Mở trình duyệt trên máy tính/điện thoại vào trang **Cài đặt → Dịch vụ & Plugin** (`http://crosspoint.local/settings#services` hoặc `http://crosspoint.local/plugins`, thay `crosspoint.local` bằng IP của máy nếu cần).
3. Tại thẻ **Google Drive**, điền **Client ID** và **Client Secret** → nhấn **Lưu cấu hình** (có sẵn hướng dẫn từng bước và nút xoá phiên đăng nhập nếu muốn đổi tài khoản Google).

#### Cách 2: Chép thủ công lên thẻ SD

Bạn cần điền `client_id` và `client_secret` vào file `config.json` trong thư mục plugin (`/.crosspoint/plugins/google-drive/config.json` nếu cài qua Plugin Hub, hoặc `/plugins/google-drive/config.json` nếu cài thủ công):

```json
{
  "client_id": "YOUR_CLIENT_ID.apps.googleusercontent.com",
  "client_secret": "YOUR_CLIENT_SECRET"
}
```
*(Tuỳ chọn: thêm `"dest_dir": "/books/TenThuMuc"` nếu muốn đổi thư mục lưu sách mặc định `/books/GoogleDrive`. Bạn KHÔNG cần tạo `token.json` — máy đọc sách sẽ tự tạo file này ở Bước 5).*

#### Cách đưa `config.json` lên máy nhanh:
- **Cách A — Qua Wi-Fi (không cần tháo thẻ nhớ):**
  1. Bật **File Transfer** (Chuyển file qua Wi-Fi) trên máy đọc sách.
  2. Trên máy tính/điện thoại, mở trình duyệt tới địa chỉ Web UI kèm đường dẫn thư mục plugin, ví dụ:
     `http://crosspoint.local/files?path=/.crosspoint/plugins/google-drive`
     *(hoặc thay `crosspoint.local` bằng địa chỉ IP hiển thị trên màn hình máy đọc sách)*.
  3. Tạo sẵn file `config.json` trên máy tính với nội dung trên rồi nhấn **Upload** để ghi đè file cũ.
- **Cách B — Cắm thẻ nhớ SD vào máy tính:**
  - Trên Windows: bật **View → Show → Hidden items** để thấy thư mục ẩn `.crosspoint`.
  - Trên macOS: nhấn tổ hợp phím **`Cmd + Shift + .`** trong Finder để hiện thư mục ẩn `.crosspoint`.
  - Mở `config.json` bằng Notepad / TextEdit / VS Code, điền thông tin và lưu lại (giữ nguyên định dạng JSON, không thêm dấu phẩy thừa).

---

### Bước 5: Quét mã QR để đăng nhập trên máy đọc sách
1. Bật **Wi-Fi** trên máy đọc sách.
2. Từ màn hình chính, vào **Plugin (Plugins)** → chọn **Google Drive**.
3. Chọn **Đăng nhập (Sign in)** — màn hình E-ink sẽ hiện **Mã xác thực (Code)**, đường link `google.com/device` và **Mã QR**.
4. Dùng điện thoại quét mã QR (hoặc mở trình duyệt vào `https://www.google.com/device`), nhập mã hiển thị trên màn hình E-ink.
5. Chọn đúng tài khoản Gmail đã thêm ở mục **Test users**:
   - Nếu thấy cảnh báo *"Google hasn't verified this app"* (Ứng dụng chưa được xác minh), nhấn **Continue (Tiếp tục)** — đây là app cá nhân do chính bạn tạo nên hoàn toàn an toàn.
   - Nhấn **Allow (Cho phép)** để cấp quyền chỉ đọc Google Drive.
6. Chờ vài giây, máy đọc sách sẽ tự động lưu `token.json` và hiển thị thư mục Google Drive của bạn. Từ các lần sau bạn có thể mở trực tiếp mà không cần quét QR lại!

---

## Hướng dẫn sử dụng hàng ngày
1. Bật **Wi-Fi** → mở **Plugin → Google Drive**.
2. Chạm vào thư mục để mở, nhấn **Back** để quay lại thư mục cha.
3. Chạm vào file sách (`.epub`, `.pdf`, `.txt`, `.mobi`, `.cbz`) để tải về `/books/GoogleDrive/`.

---

## Xử lý lỗi thường gặp (Troubleshooting)

| Lỗi gặp phải | Nguyên nhân & Cách khắc phục |
|---|---|
| **Đăng nhập thất bại / Sign-in failed** ngay khi mở | Kiểm tra lại `config.json` (đã điền đủ `client_id` và `client_secret` chưa, có đúng JSON không) và kiểm tra OAuth Client có đúng loại **TVs and Limited Input devices** không. |
| **Điện thoại báo `Error 403: access_denied`** | Bạn chưa thêm địa chỉ Gmail đang đăng nhập vào danh sách **Test users** trong Google Cloud Console (mục Audience / OAuth consent screen). |
| **Cảnh báo "Google hasn't verified this app"** | Bình thường đối với app cá nhân ở chế độ Testing — nhấn **Continue (Tiếp tục)** để xác nhận. |
| **Không thấy file sách trong thư mục** | Plugin lọc chỉ hiển thị thư mục và 5 định dạng sách: `.epub`, `.pdf`, `.txt`, `.mobi`, `.cbz` (không hiển thị Google Docs/Sheets/ảnh hoặc file trong Thùng rác). |
| **Không thấy thư mục `.crosspoint`** | Thư mục bắt đầu bằng dấu `.` bị ẩn mặc định trên Windows/macOS và Web File Manager. Hãy bật hiện file ẩn hoặc mở thẳng URL `?path=/.crosspoint/plugins/google-drive`. |
| **Muốn đổi sang tài khoản Google khác** | Xoá file `token.json` trong thư mục plugin rồi mở lại **Google Drive** trên máy đọc sách để quét mã QR mới. |
