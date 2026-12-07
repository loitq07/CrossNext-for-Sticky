# CrossNext for Seeed reTerminal Sticky v2.1.3 (Beta)

Phiên bản thử nghiệm **v2.1.3 (beta)** bổ sung **thông tin hồ sơ hiện tại & chuyển đổi nhanh ngay trong Quick Settings**, thiết kế lại **Power Menu tách phần chọn hồ sơ lên trên theo phong cách Netflix trực quan**, cải thiện **chống bóng ma / sọc ngang SSD2677**, cùng **xem trước What's New trước khi cập nhật OTA**.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ toàn bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules and the Vietnamese pack for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Điểm mới ở v2.1.3 (Beta):
- **Quick Settings tích hợp hồ sơ & chuyển đổi nhanh**:
  - Hiển thị ngay thanh **Hồ sơ hiện tại** với avatar chữ cái đầu, tên hồ sơ, trạng thái mã PIN / số lượng hồ sơ và nút **Chuyển**.
  - Chạm để mở lưới chọn hồ sơ trực tiếp ngay trong Quick Settings (hỗ trợ xác thực PIN và nút Quản lý hồ sơ).
- **Power Menu kiểu Netflix trực quan**:
  - Tách phần **Chuyển hồ sơ (*Ai đang đọc?*)** lên section phía trên với lưới thẻ avatar chữ cái đầu, đánh dấu hồ sơ đang dùng và biểu tượng khóa PIN, kèm nút **Quản lý** ở góc phải.
  - Section **Nguồn** nằm gọn bên dưới với các nút Ngủ, Tắt nguồn, Khởi động lại (hỗ trợ cả cảm ứng và phím cứng, màn hình dọc & ngang).
- **Hiển thị & cập nhật hệ thống**:
  - Giảm bóng ma và sọc ngang trên màn hình SSD2677.
  - Xem trước danh sách thay đổi qua các phiên bản trung gian trước khi bấm cập nhật OTA.
- **Bổ sung đầy đủ chuỗi dịch i18n**:
  - Đầy đủ chuỗi dịch tiếng Anh, tiếng Việt và tiếng Tây Ban Nha cho toàn bộ giao diện hồ sơ mới.
- **Kế thừa toàn bộ tính năng từ v2.1.2 (Beta)**:
  - Popup chú thích EPUB kèm *Xem trong sách* & *Quay lại*, hồ sơ nhiều người dùng độc lập dữ liệu, phủ i18n 39 ngôn ngữ và BookOrbit sync.

---

## English

### Highlights in v2.1.3 (Beta):
- **Profile Info & Switcher in Quick Settings**:
  - Displays an **active profile bar** right inside Quick Settings with an initials avatar, active profile name, PIN/profile-count status, and a **Switch** button.
  - Tapping opens an inline Netflix-style profile switcher inside Quick Settings with PIN verification and quick access to **Manage**.
- **Netflix-style Power Menu**:
  - Separates **Switch Profile (*Who's reading?*)** into a visual upper section with centered initials avatar cards, active profile highlight, PIN lock badges, and a **Manage** button.
  - Keeps **Sleep**, **Power off**, and **Restart** cleanly grouped in the lower section across both portrait and landscape orientations.
- **Display & OTA Improvements**:
  - Reduces SSD2677 e-ink ghosting and horizontal banding.
  - View intermediate *What's New* changelogs before installing an OTA update.
- **Complete i18n Coverage**:
  - Full translations added for English, Vietnamese, and Spanish across the new profile UI.
- **Includes everything from v2.1.2 (Beta)**:
  - EPUB footnote popup with *Show in book* & *Return*, multi-user isolated profiles, 39-language i18n, and BookOrbit sync.
