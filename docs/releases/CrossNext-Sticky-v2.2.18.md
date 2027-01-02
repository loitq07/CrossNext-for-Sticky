# CrossNext for Seeed reTerminal Sticky v2.2.18 (beta)

Bản beta **v2.2.18** (trên nền `v2.2.17`) bổ sung thanh trượt tiến độ đọc kiểu Kobo để kéo nhảy nhanh tới trang/vị trí trong sách EPUB và XTC (kèm chấm đánh dấu vị trí gốc và nút quay lại trang cũ).

**v2.2.18** (beta, on top of `v2.2.17`) adds a Kobo-style reading progress slider for quick page/position scrubbing in EPUB and XTC books (with an origin marker dot and a one-tap return link).

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/`.
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder.
2. **Bật Cập nhật Beta**: vào **Cài đặt → Hệ thống → Cập nhật Beta** để máy nhận bản beta này qua Wi-Fi.
   **Enable Beta updates**: turn on **Settings → System → Beta updates** to receive this beta via OTA.
3. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ module và gói tiếng Việt khớp với firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync modules and the Vietnamese pack with the new firmware.

> **Lưu ý khi cập nhật OTA / OTA note:** Lúc màn hình ở **0%** trong khoảng ~1 phút đầu là máy đang xóa phân vùng OTA 8 MB (`esp_ota_begin()`), nút bấm tạm thời không phản hồi. Vui lòng giữ nguyên máy và không tắt nguồn cho tới khi tiến trình chạy tiếp và tự khởi động lại.
> During OTA, the screen may sit at **0%** for about a minute while the 8 MB OTA slot is erased and buttons will not respond. Do not power off or reset; the whole update takes ~2–3 minutes.

---

## Tiếng Việt

### Có gì mới ở v2.2.18 (beta):
- **Thanh trượt tiến độ đọc kiểu Kobo (EPUB & XTC)**: khi mở menu đọc sách, thanh bar gọn hiện ở mép dưới mà không che phần nội dung trang phía trên.
  - Kéo hoặc chạm trực tiếp trên thanh trượt để nhảy nhanh tới vị trí bất kỳ (hiển thị xem trước `%` và tên chương khi kéo).
  - Sau khi nhảy sang trang khác, thanh trượt hiển thị **chấm đen tại vị trí xuất phát** và nút **Về trang X / Về X%** ở góc trên phải để quay lại chỉ với một chạm.
  - Nút **|<** / **>|** chuyển nhanh chương trước/sau, hàng dưới truy cập nhanh **Mục lục**, **Cỡ chữ/Giao diện**, **Tìm kiếm** (EPUB) và **Thêm**.
- **Bao gồm các sửa lỗi từ v2.2.17 (beta)**: kéo tay nắm sửa highlight nhạy hơn, popup sau khi bôi đen bỏ nút Xong, và thông báo `"Đã thoát chặn cảm ứng"`.

---

## English

### What's New in v2.2.18 (beta):
- **Kobo-style reading progress slider (EPUB & XTC)**: opening the reader menu now brings up a compact bottom bar that keeps the book page visible above it.
  - Drag or tap along the track to scrub to any position in the book (showing live `%` and chapter preview while dragging).
  - After jumping away, the track keeps a **black marker dot at your starting position** along with a **Back to page X / Back to X%** button for one-tap return.
  - Includes **|<** / **>|** chapter step buttons and quick bottom shortcuts to **Contents**, **Text/Layout**, **Search** (EPUB), and **More**.
- **Includes all fixes from v2.2.17 (beta)**: easier highlight handle dragging, streamlined post-highlight popup without Done button, and `"Touch unlocked"` toast.
