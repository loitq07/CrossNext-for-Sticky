# CrossNext for Seeed reTerminal Sticky v2.1.1

Phiên bản phát hành **v2.1.1**, tổng hợp và đồng bộ các tính năng mới nhất từ **CrossNext 2.0.4 – 2.1.0** lên **CrossNext for Sticky**, nổi bật với **BookOrbit** (đồng bộ vị trí đọc tự động khi ngủ/thức & duyệt catalog), **popup tra từ điển trực tiếp**, **thiết kế mới cho Trích dẫn (Quotes)**, **tối ưu tốc độ đọc EPUB & font 22 pt**, **cử chỉ nút Home**, và **Desktop Book Preparer 2.0.7**.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ toàn bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules and the Vietnamese pack for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Điểm mới ở v2.1.1:
- **BookOrbit (`2.1.0`) — đồng bộ vị trí đọc & duyệt catalog từ xa**:
  - Hỗ trợ **đồng bộ tự động khi ngủ và khi thức** (`Sync on sleep` / `Sync on wake`) giữa các thiết bị, kèm popup xem trước ngay trên màn hình ngủ và tự huỷ an toàn nếu nhấn nút nguồn đánh thức lại.
  - Thêm mục **Cài đặt → Kết nối → BookOrbit**, mục **Đồng bộ với BookOrbit** trong menu đọc sách EPUB, đồng bộ hàng loạt các sách đang chờ và tải sách trực tiếp từ catalog BookOrbit.
- **Popup tra từ điển trực tiếp & cải tiến Từ điển**:
  - Chạm/chọn từ để mở **popup định nghĩa nhỏ gọn** ngay trên trang đang đọc mà không che toàn màn hình, hỗ trợ tra liên hoàn, đánh dấu đã tra, và đọc sâu hơn từ bảng chi tiết.
- **Thiết kế mới cho Trích dẫn (Quotes) & Quản lý thư viện**:
  - Giao diện **Trích dẫn (`Quotes`)** được làm mới hoàn toàn, hỗ trợ đánh dấu/ghim trích dẫn và hiển thị trích dẫn làm màn hình ngủ (`Highlights`).
  - Thêm tuỳ chọn **Đặt lại thống kê sách** (`Reset book statistics`) trong chi tiết sách.
  - Tối ưu phát hiện và ghi nhớ sách không có ảnh bìa (`CoverAbsence`) để Home tải lưới bìa nhanh hơn đáng kể.
- **Trình đọc EPUB, Quick Settings & Phím điều khiển**:
  - **EPUB Reader nhanh & mượt hơn**: dựng menu More và danh sách cỡ chữ lười (`lazy loading`), bổ sung **cỡ chữ vector 22 pt**, tối ưu sao chép framebuffer khi mở/đóng bảng đọc, và sửa điều hướng quay lại từ chú thích (`footnote back`).
  - **Quick Settings**: sửa lỗi cắt chữ khi hiển thị đồng hồ 12h/24h.
  - **Home Button Gestures**: tuỳ chọn độ trễ cử chỉ nút Home (`None / 100 ms / 200 ms`, nhấn đơn cố định về Home).
- **Desktop Book Preparer (`2.0.7`)**:
  - Đồng bộ công cụ chuẩn bị sách trên máy tính với nhiều sửa lỗi transaction cache và trạng thái thư viện, giữ nguyên định danh **Sticky**.
- **Giữ nguyên toàn bộ cải tiến đặc thù của Sticky từ v2.1.0**:
  - Power Off wallpaper & nền sáng, chống ghosting SSD2677, cảm biến nhiệt độ/độ ẩm SHT40, MicroNotes BLE, RxNudge, 22 app mới & 54 từ điển StarDict.

---

## English

### Highlights in v2.1.1:
- **BookOrbit (`2.1.0`) — automatic reading position sync & remote catalog**:
  - Adds automatic **Sync on sleep** and **Sync on wake** across devices with an inline sleep-screen progress preview that cancels cleanly if you wake the reader with the power button.
  - Adds **Settings → Connectivity → BookOrbit**, **Sync with BookOrbit** in the EPUB reader menu, batch sync for pending books, and direct downloads from the BookOrbit catalog.
- **Inline Dictionary Popup & Dictionary Improvements**:
  - Word lookup now opens a **compact overlay popup** directly over the reading page with chained lookups and word tracking.
- **Quotes Redesign, Book Stats Reset & Faster Cover Grid**:
  - Redesigned **Quotes** experience with streamlined browsing and sleep highlight support.
  - Adds **Reset book statistics** per book while keeping reading position and bookmarks intact.
  - Caches books with no declared cover (`CoverAbsence`) so the Home cover grid loads significantly faster.
- **EPUB Reader Optimizations, 22 pt Font, Quick Settings & Home Gestures**:
  - Lazy construction of reader menu rows and font size lists, new **22 pt vector font size**, faster stored BW buffer copying, and improved footnote back navigation.
  - Fixes 12h/24h clock display width in Quick Settings.
  - Simplifies Home button timing presets (`None / 100 ms / 200 ms`) with single press fixed to Home.
- **Desktop Book Preparer (`2.0.7`)**:
  - Updated desktop preparer shell and engine with safer cache transactions and library status reporting while preserving Sticky branding.
- **Includes all Sticky-specific features from v2.1.0**:
  - Power Off wallpaper & light default, SSD2677 anti-ghosting & idle panel power-off, SHT40 climate overlays, MicroNotes BLE, RxNudge user/medication management, 22 App Store apps, and 54 StarDict dictionaries.
