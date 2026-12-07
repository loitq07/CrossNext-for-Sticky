# CrossNext for Seeed reTerminal Sticky v2.1.4 (Beta)

Phiên bản thử nghiệm **v2.1.4 (beta)** đưa cơ chế chống lưu ảnh vào tùy chọn **Làm tươi sạch giao diện** (`Clean UI refresh`, mặc định tắt để giữ nguyên tốc độ phản hồi nhanh), mở rộng **thanh chuyển hồ sơ trên Quick Settings** chống đè dấu tiếng Việt, và tinh chỉnh **trang Cài đặt chính** hiển thị trọn vẹn 8/8 mục trên một trang.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ toàn bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules and the Vietnamese pack for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Điểm mới ở v2.1.4 (Beta):
- **Tùy chọn Làm tươi sạch giao diện (`Clean UI refresh`)**:
  - Thêm mục **Cài đặt → Hiển thị → Làm tươi sạch giao diện** (riêng cho Sticky, mặc định **Tắt** để giữ tốc độ lật menu/Home/ảnh mượt như gốc).
  - Khi bật, hệ thống thực hiện làm tươi toàn phần ở Home, danh sách menu, màn hình chờ và trình xem ảnh để giảm bóng ma và sọc ngang.
- **Quick Settings Profile Switcher thoáng và rõ hơn**:
  - Tăng chiều cao thanh hồ sơ hiện tại (`72px`/`76px`), tăng kích thước avatar & nút **Chuyển**, và tách vùng cắt hai dòng chữ để tên hồ sơ tiếng Việt có dấu không bị đè lên dòng trạng thái.
- **Trang Cài đặt chính gọn trọn 1 trang**:
  - Tinh chỉnh lề/khoảng cách hàng trong Settings Home và rút gọn dòng mô tả mục **Kết nối** tiếng Việt, giúp hiển thị đủ cả 8 mục trên một màn hình mà không bị ngắt dòng.
- **Kế thừa toàn bộ tính năng từ v2.1.3 (Beta)**:
  - Chuyển đổi hồ sơ trong Quick Settings, Power Menu kiểu Netflix, xem trước What's New khi cập nhật OTA, popup chú thích EPUB, hồ sơ nhiều người dùng, i18n 39 ngôn ngữ & BookOrbit sync.

---

## English

### Highlights in v2.1.4 (Beta):
- **Optional Clean UI Refresh Setting**:
  - Added **Settings → Display → Clean UI refresh** (Sticky-only, **Off** by default to preserve fast native UI responsiveness).
  - When enabled, applies cleaner full refreshes across Home, menus, Sleep screen, and Image Viewer to minimize ghosting and banding.
- **Taller Quick Settings Profile Switcher**:
  - Increased the profile bar height (`72px`/`76px`), enlarged the avatar and **Switch** button, and clipped the two text lines cleanly so accented characters never overlap.
- **Single-Page Settings Home Layout**:
  - Refined row padding/text spacing and shortened the Vietnamese Network subtitle so all 8 Settings Home items fit cleanly on a single page without wrapping.
- **Includes All v2.1.3 (Beta) Features**:
  - Quick Settings profile switcher, Netflix-style Power Menu, pre-update What's New previews, EPUB footnote popup, multi-user profiles, 39-language i18n, and BookOrbit sync.
