# CrossNext for Seeed reTerminal Sticky v2.1.6

Bản chính thức **v2.1.6** sửa lỗi **máy dùng màn hình mới (SSD2677) bị treo sau khi tắt nguồn hoặc ngủ**, và đưa toàn bộ tính năng của các bản beta v2.1.2 – v2.1.5 lên bản chính thức: đa hồ sơ, Power Menu kiểu Netflix, chú thích EPUB dạng popup, hướng dẫn thiết lập plugin ngay trên máy và tùy chọn làm tươi sạch giao diện.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ toàn bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules and the Vietnamese pack for the new ABI.
3. **Máy đang bị treo ở màn hình "Tắt nguồn"?** Cắm cáp USB và flash lại firmware này qua máy tính (Web Flasher hoặc `esptool`). Sách và dữ liệu trên thẻ nhớ không bị mất.
   **Unit stuck on the "Power off" screen?** Plug in USB and reflash this firmware from a computer (Web Flasher or `esptool`). Books and data on the microSD are kept.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Sửa lỗi
- **Màn hình mới (SSD2677) bị treo sau khi tắt nguồn hoặc ngủ**:
  - Khi tắt nguồn lúc vẫn còn cấp điện (ví dụ đang cắm USB) hoặc khi ngủ, máy giữ chân cấp nguồn màn hình ở mức tắt. Lúc mở lại, bước nhận diện màn hình chạy trước khi chân này được nhả nên đọc sai loại chip và nạp nhầm driver SSD1677 — mỗi lệnh gửi ra màn hình chờ hết 30 giây, máy đứng ở màn hình "Tắt nguồn".
  - Bước nhận diện giờ tự nhả chân cấp nguồn trước khi bật màn hình, và nhớ loại màn hình đã xác nhận qua mỗi lần ngủ nên không còn chọn nhầm driver.

### Tính năng mới (từ các bản beta v2.1.2 – v2.1.5)
- **Đa hồ sơ người đọc**: tạo, chuyển, đổi tên, xoá hồ sơ trong **Cài đặt → Hệ thống → Hồ sơ**; mỗi hồ sơ có tiến độ đọc, cài đặt, thống kê và dữ liệu app riêng. Chuyển nhanh ngay trong Quick Settings, hỗ trợ mã PIN.
- **Power Menu kiểu Netflix**: phần *Ai đang đọc?* với thẻ avatar chữ cái đầu ở trên, **Ngủ / Tắt nguồn / Khởi động lại** gọn ở dưới, cả chiều dọc lẫn ngang.
- **Chú thích EPUB dạng popup**: chạm vào chú thích để xem ngay trên trang đang đọc, hỗ trợ chú thích nhiều trang, nút **Xem trong sách** và nút **Quay lại** để trở về chỗ đang đọc.
- **Hướng dẫn thiết lập plugin trên máy**: nút **Hướng dẫn** trên màn hình chưa cấu hình / chưa đăng nhập của Dropbox và Google Drive; báo rõ khi thiếu `config.json` trước khi quét QR; tab **Dịch vụ & Plugin** trong Web Settings tải sẵn thẻ thiết lập plugin.
- **Tùy chọn Làm tươi sạch giao diện** (**Cài đặt → Hiển thị**, mặc định tắt): làm tươi toàn màn hình sạch hơn để giảm lưu ảnh và sọc ngang.
- **Giao diện gọn hơn**: trang Cài đặt chính hiển thị đủ 8 mục trên một trang, thanh hồ sơ Quick Settings thoáng chữ, xem trước *Có gì mới* trước khi cập nhật OTA.
- **Bản dịch đầy đủ** cho 39 ngôn ngữ trên các màn hình mới.

---

## English

### Fixes
- **New screen revision (SSD2677) froze after Power off or sleep**:
  - Powering off while the board stays powered (for example on USB) or going to sleep holds the panel power-enable pin off. On the next wake, screen detection ran before that hold was released, read the wrong chip ID and loaded the SSD1677 driver — every panel command then waited out a 30-second timeout and the unit sat on the "Power off" screen.
  - Detection now releases the panel power pin before powering the screen, and remembers the confirmed screen revision across sleep so it never falls back to the wrong driver.

### New features (from betas v2.1.2 – v2.1.5)
- **Multi-user profiles**: create, switch, rename and delete profiles in **Settings → System → Profiles**, each with its own reading progress, settings, stats and app saves. Switch from Quick Settings, with optional PIN.
- **Netflix-style Power Menu**: a *Who's reading?* section with initials avatar cards on top, **Sleep / Power off / Restart** grouped below, in portrait and landscape.
- **EPUB footnote popup**: tap a footnote to read it over the current page, with multi-page notes, **Show in book**, and a **Return** button back to where you were.
- **On-device plugin setup guides**: a **Guide** button on Dropbox and Google Drive's unconfigured / signed-out screens, a clear prompt when `config.json` is missing before QR sign-in, and plugin setup cards in Web Settings' **Services & Plugins** tab.
- **Optional Clean UI refresh** (**Settings → Display**, off by default): cleaner full refreshes to reduce ghosting and banding.
- **Tidier UI**: all 8 Settings Home rows on one page, a roomier Quick Settings profile bar, and *What's New* previews before installing an OTA update.
- **Full translations** for the new screens across all 39 languages.
