# CrossNext for Seeed reTerminal Sticky v2.1.2 (Beta)

Phiên bản thử nghiệm **v2.1.2 (beta)** bổ sung **popup Footnote (chú thích) trực tiếp khi đọc EPUB** kèm nút **Xem trong sách (`Show in book`)** và nút **Quay lại (`Return`)**, **Hồ sơ nhiều người dùng (`Multi-user Profiles`)**, cùng độ phủ **i18n toàn diện**.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ toàn bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules and the Vietnamese pack for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Điểm mới ở v2.1.2 (Beta):
- **Popup Footnote khi đọc sách EPUB**:
  - Chạm vào chú thích hoặc mở từ menu *Các liên kết và chú thích cuối trang* sẽ hiển thị **popup nổi ngay trên trang đang đọc** thay vì đẩy thẳng sang trang chứa chú thích.
  - Hỗ trợ phân trang cho chú thích dài (`< 1 / N >`), đóng nhanh bằng nút `X` hoặc chạm ra ngoài popup để tiếp tục đọc ngay tại chỗ.
  - Bổ sung nút **Xem trong sách (`Show in book`)** để nhảy đến trang gốc của chú thích khi cần, và giữ nút nổi **Quay lại (`Return`)** ở góc màn hình để quay về đúng đoạn sách đang đọc dở.
  - Trích xuất XHTML theo luồng cho mọi cấu trúc EPUB phổ biến (`<aside>`, `<li>`, `<p>`, `<div id>`, `<a id/name>` nội tuyến, `<dt>/<dd>`).
- **Hồ sơ nhiều người dùng (Multi-user Profiles)**:
  - Thêm **Cài đặt → Hệ thống → Hồ sơ** để tạo, chuyển đổi, đổi tên và xoá hồ sơ người dùng.
  - Tách riêng tiến độ đọc, cài đặt, thống kê, từ điển và dữ liệu ứng dụng cho từng hồ sơ.
- **Phủ i18n toàn diện**:
  - Bổ sung và đồng bộ chuỗi dịch đầy đủ cho toàn bộ giao diện, ứng dụng và 39 tệp ngôn ngữ (kèm gói tiếng Việt `/languages/vi.cplang`).
- **Kế thừa toàn bộ tính năng từ v2.1.1**:
  - BookOrbit sync & catalog, popup tra từ điển trực tiếp, Quotes mới, cỡ chữ vector 22 pt, Home Button Gestures, Power Off wallpaper, chống ghosting SSD2677 và cảm biến SHT40.

---

## English

### Highlights in v2.1.2 (Beta):
- **EPUB Footnote Popup with Show in Book & Return**:
  - Tapping a footnote link (or opening it from *Links and footnotes*) now displays an **inline overlay popup** directly over the current reading page instead of pushing you away from your place.
  - Supports multi-page footnotes (`< 1 / N >`), quick dismissal via `X` or tapping outside, and a **Show in book** button when you want to jump to the note's location.
  - Jumping via **Show in book** displays the floating **Return** button on the footnote page so you can jump right back to where you were reading.
  - Streaming Expat XHTML extractor supports common EPUB note structures (`<aside>`, `<li>`, `<p>`, `<div id>`, inline `<a id/name>`, `<dt>/<dd>`).
- **Multi-user Profiles**:
  - Adds **Settings → System → Profiles** to create, switch, rename, and delete user profiles with isolated reading progress, settings, stats, and app saves.
- **Full UI & 39-Language i18n Coverage**:
  - Complete localization pass across UI screens, apps, and the new footnote popup across all 39 translation files and `.cplang` packs.
- **Includes everything from v2.1.1**:
  - BookOrbit sync & catalog, inline dictionary popup, Quotes redesign, 22 pt vector font, Home button gestures, Power Off wallpaper, SSD2677 anti-ghosting, and SHT40 climate overlays.
