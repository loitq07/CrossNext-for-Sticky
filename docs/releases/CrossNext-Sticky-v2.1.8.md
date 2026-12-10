# CrossNext for Seeed reTerminal Sticky v2.1.8

Bản **v2.1.8** đưa ô **Khóa cảm ứng** vào Quick Settings mỗi khi đang đọc sách, và phát hành chính thức các tính năng của bản beta v2.1.7: **Ẩn chữ ở Home**, **Khóa cảm ứng** trên Sticky (giữ Lên + Xuống để khóa/mở) và **Nghiêng để lật trang**.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ toàn bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules and the Vietnamese pack for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Mới trong v2.1.8
- **Ô Khóa cảm ứng luôn có khi đọc sách**: vuốt mở Quick Settings trong lúc đọc sẽ luôn thấy ô **Khóa cảm ứng**, kể cả khi ô này đang bị ẩn trong phần tùy chỉnh Quick Settings. Ở các màn hình khác, Quick Settings giữ nguyên như bạn đã tùy chỉnh.

### Từ bản beta v2.1.7
- **Ẩn chữ ở Home** (**Cài đặt → Hiển thị**, mặc định tắt): với Home **Dạng trượt** và **Dạng trượt 2**, ẩn tên sách, tác giả và nhãn chữ dưới các biểu tượng menu. Phần trống được dùng để phóng to ảnh bìa và biểu tượng. Dải **Tiếp tục đọc sách**, các chấm chuyển sách và thanh tiến độ vẫn giữ nguyên. Lần đầu bật, máy tạo lại ảnh bìa cỡ mới cho các sách gần đây.
- **Khóa cảm ứng trên Sticky**: **giữ đồng thời phím Lên và Xuống khoảng 1 giây** để khóa hoặc mở khóa cảm ứng, có rung/tiếng xác nhận; các phím vẫn hoạt động khi khóa. Bật từ Quick Settings hoặc Cài đặt sẽ hiện hướng dẫn cách mở khóa trước. Khởi động lại máy cũng luôn mở khóa.
- **Nghiêng để lật trang trở lại**: ô bật/tắt trong Quick Settings và mục trong Cài đặt xuất hiện lại khi máy có cảm biến nghiêng (LSM6DS3).

---

## English

### New in v2.1.8
- **Touch lock tile always there while reading**: Quick Settings opened over a book always shows the **Touchscreen lock** tile, even if it is hidden in the Quick Settings configuration. Elsewhere, Quick Settings stays as you configured it.

### From the v2.1.7 beta
- **Hide Home text** (**Settings → Display**, off by default): on the **Carousel** and **Carousel 2** Home layouts, hides the book title, author and the labels under the menu icons, and uses the space for bigger covers and icons. The **Continue reading** strip, book dots and progress bar stay. The first time it is turned on, covers for recent books are regenerated at the new size.
- **Touchscreen lock on Sticky**: **hold Up and Down together for about 1 second** to lock or unlock touch, with haptic/buzzer confirmation; buttons keep working while locked. Locking from Quick Settings or Settings first explains how to unlock. Restarting always unlocks.
- **Tilt Page Turn is back**: the Quick Settings tile and the Settings row return when the tilt sensor (LSM6DS3) is present.
