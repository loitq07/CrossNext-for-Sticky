# CrossNext for Seeed reTerminal Sticky v2.1.7 (Beta)

Bản beta **v2.1.7** thêm tùy chọn **Ẩn chữ ở Home** (Home chỉ còn ảnh bìa và biểu tượng lớn), đưa **Khóa cảm ứng** lên Sticky (giữ Lên + Xuống để khóa/mở) và bật lại **Nghiêng để lật trang**.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ toàn bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules and the Vietnamese pack for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Tính năng mới
- **Ẩn chữ ở Home** (**Cài đặt → Hiển thị**, mặc định tắt): với Home **Dạng trượt** và **Dạng trượt 2**, ẩn tên sách, tác giả và nhãn chữ dưới các biểu tượng menu. Phần trống được dùng để phóng to ảnh bìa và biểu tượng. Dải **Tiếp tục đọc sách**, các chấm chuyển sách và thanh tiến độ vẫn giữ nguyên. Lần đầu bật, máy tạo lại ảnh bìa cỡ mới cho các sách gần đây.
- **Khóa cảm ứng trên Sticky**: **giữ đồng thời phím Lên và Xuống khoảng 1 giây** để khóa hoặc mở khóa cảm ứng, có rung/tiếng xác nhận; các phím vẫn hoạt động khi khóa. Bật từ Quick Settings hoặc Cài đặt sẽ hiện hướng dẫn cách mở khóa trước. Khởi động lại máy cũng luôn mở khóa.
- **Nghiêng để lật trang trở lại**: ô bật/tắt trong Quick Settings và mục trong Cài đặt xuất hiện lại khi máy có cảm biến nghiêng (LSM6DS3).

### Bao gồm từ v2.1.6
- Sửa lỗi máy dùng màn hình mới (SSD2677) bị treo ở màn hình "Tắt nguồn" sau khi tắt nguồn hoặc ngủ.

---

## English

### New features
- **Hide Home text** (**Settings → Display**, off by default): on the **Carousel** and **Carousel 2** Home layouts, hides the book title, author and the labels under the menu icons, and uses the space for bigger covers and icons. The **Continue reading** strip, book dots and progress bar stay. The first time it is turned on, covers for recent books are regenerated at the new size.
- **Touchscreen lock on Sticky**: **hold Up and Down together for about 1 second** to lock or unlock touch, with haptic/buzzer confirmation; buttons keep working while locked. Locking from Quick Settings or Settings first explains how to unlock. Restarting always unlocks.
- **Tilt Page Turn is back**: the Quick Settings tile and the Settings row return when the tilt sensor (LSM6DS3) is present.

### Included from v2.1.6
- Fixed new-screen (SSD2677) units freezing on the "Power off" screen after Power off or sleep.
