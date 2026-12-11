# CrossNext for Seeed reTerminal Sticky v2.2.0

Bản **v2.2.0** thêm màn hình ngủ **Đồng hồ chấm** (giờ, ngày, pin, nhiệt độ, độ ẩm) và tùy chọn **Đơn vị nhiệt độ °C / °F** áp dụng toàn máy. Bản này cũng phát hành chính thức các tính năng của các bản beta v2.1.7–v2.1.9: **Ẩn chữ ở Home**, **Chặn cảm ứng** và **Nghiêng để lật trang**.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ toàn bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules and the Vietnamese pack for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Mới trong v2.2.0
- **Màn hình ngủ Đồng hồ chấm** (**Cài đặt → Hiển thị → Màn hình ngủ → Đồng hồ chấm**): giờ lớn dạng ma trận chấm, ngày (theo thứ tự ngày/tháng của máy), pin có biểu tượng đầy/vơi, và nhiệt độ + độ ẩm từ cảm biến trên máy (tự ẩn nếu máy không có cảm biến). Hiển thị theo định dạng giờ 12/24 đang cài; ở 12 giờ có thêm SA/CH.
- **Cập nhật đồng hồ khi ngủ**: máy tự thức dậy để vẽ lại giờ theo chu kỳ **Cập nhật đồng hồ sau mỗi** (mặc định 5 phút, đặt 0 để giữ nguyên giờ). Chu kỳ ngắn tốn pin hơn.
- **Đơn vị nhiệt độ °C / °F** (**Cài đặt → Hiển thị → Đơn vị nhiệt độ**, mặc định °C): áp dụng cho Đồng hồ chấm, nhiệt độ trên màn hình ngủ, bảng Frontlight/Quick, Công cụ, Sticky Lab và Thời tiết. Nút UNIT trong Thời tiết đổi chính tùy chọn này.
- **Bản dịch**: các chuỗi mới có đủ 38 ngôn ngữ.

### Từ các bản beta v2.1.7–v2.1.9
- **Ẩn chữ ở Home** (**Cài đặt → Hiển thị**, mặc định tắt): với Home **Dạng trượt** và **Dạng trượt 2**, ẩn tên sách, tác giả và nhãn chữ dưới các biểu tượng menu, dùng chỗ trống để phóng to ảnh bìa và biểu tượng.
- **Chặn cảm ứng trên Sticky**: **giữ đồng thời phím Lên và Xuống khoảng 1 giây** để bật hoặc tắt; ô **Chặn cảm ứng** luôn có trong Quick Settings khi đang đọc sách.
- **Nghiêng để lật trang trở lại** khi máy có cảm biến nghiêng (LSM6DS3).

---

## English

### New in v2.2.0
- **Dot clock sleep screen** (**Settings → Display → Sleep screen → Dot clock**): a big dot-matrix time, the date (day/month order follows the device's date format), the battery with a fill-level icon, and temperature + humidity from the on-board sensor (hidden when the device has no sensor). It follows the 12/24-hour clock setting; 12-hour mode adds AM/PM.
- **Clock refresh while asleep**: the device wakes itself to redraw the time every **Update clock every** (default 5 minutes; set 0 to leave the time as it was). Shorter intervals use more battery.
- **Temperature unit °C / °F** (**Settings → Display → Temperature unit**, default °C): applies to the Dot clock, the climate badge on sleep screens, the Frontlight/Quick panel, Tools, Sticky Lab and Weather. The UNIT button in Weather changes this same setting.
- **Translations**: the new strings are translated into all 38 languages.

### From the v2.1.7–v2.1.9 betas
- **Hide Home text** (**Settings → Display**, off by default): on the **Carousel** and **Carousel 2** Home layouts, hides the book title, author and the labels under the menu icons, and uses the space for bigger covers and icons.
- **No Touch on Sticky**: **hold Up and Down together for about 1 second** to turn it on or off; the **No Touch** tile is always in Quick Settings while reading.
- **Tilt Page Turn is back** when the tilt sensor (LSM6DS3) is present.
