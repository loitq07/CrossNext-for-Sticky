# CrossNext for Seeed reTerminal Sticky v2.2.16

Bản phát hành chính thức **v2.2.16** tổng hợp toàn bộ tính năng và bản sửa lỗi từ các bản beta `v2.2.9`, `v2.2.12` và `v2.2.14` trên nền `v2.2.7`: **Đọc to sách EPUB (eSpeak-NG) qua Bluetooth LE Audio**, **Highlight tự lưu kiểu Plato**, **chữ khử răng cưa ổn định hơn với ít bóng mờ**, **cỡ chữ tới 24 pt**, **Ghi chú giọng nói offline** và **khôi phục ô chọn Truyền file web**.

Public release **v2.2.16** rolls up all features and fixes from the `v2.2.9`, `v2.2.12`, and `v2.2.14` betas on top of `v2.2.7`: **EPUB Read Aloud (eSpeak-NG) over Bluetooth LE Audio**, **Plato-style auto-save highlights**, **steadier anti-aliased rendering with less ghosting**, **font sizes up to 24 pt**, **offline Voice Notes**, and **Web File Transfer checkbox fixes**.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/`.
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder.
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync modules and the Vietnamese pack with the new firmware.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Thay đổi trong v2.2.16
- **Đọc to sách EPUB & Ứng dụng TTS (Bluetooth LE Audio)**:
  - Mở **Thêm / Menu → Đọc to (TTS)** trong trình đọc EPUB để nghe đọc liên tục và tự động lật trang qua chương; chỉnh giọng (`Tự động` / `VI` / `EN`), tốc độ (`130–250` WPM), âm lượng (`40–100%`) và ghép đôi tai nghe LE Audio (`LC3 48 kHz`).
  - Mở **Apps → TTS (LE Audio)** để ghép đôi tai nghe và đọc thử mẫu / `/tts.txt`; khắc phục lỗi crash `espeak_free` khi thoát màn hình TTS và chỉnh icon không trùng với Voice Notes.
  - *Lưu ý phần cứng Sticky:* chỉ hỗ trợ tai nghe **Bluetooth LE Audio** (không dùng được Bluetooth Classic A2DP hay tai nghe USB-C có dây; Wi-Fi không dùng chung khi phát LE Audio). Tích hợp `arduino-espeak-ng` (**GPLv3**) và `liblc3` (**Apache-2.0**).
- **Highlight tự lưu kiểu Plato**: giữ ngón lên một chữ, kéo liền mạch sang các chữ khác (`>= 2` chữ) rồi nhấc tay để lưu highlight ngay vào sách và `/My Clippings.txt` (kèm popup **Xóa** / **Sửa** / **Xong**); giữ 1 chữ vẫn mở **Dịch / Định nghĩa** như cũ.
- **Đọc mượt hơn & ít bóng mờ hơn**: dựng lớp xám khử răng cưa trong PSRAM khi RAM trong bị phân mảnh; làm sạch danh sách sau mỗi 8 lần vẽ (trước 15), Home sau mỗi 6 (trước 10), mặc định máy mới sau mỗi 10 trang khi đọc; chuẩn bị trang sau sớm hơn và chờ 1,5 giây mới giảm xung nhịp.
- **Thêm cỡ chữ 20, 22 và 24 pt**: dùng với font vector và font bitmap trên thẻ nhớ có sẵn các cỡ này.
- **Ghi chú giọng nói (Voice Notes) trở lại mục Apps**: ghi âm offline thành file `.wav` trong `/notes/` (đã lọc độ lệch nền micro); tự chuyển giọng nói thành chữ khi có Wi-Fi và Groq API key.
- **Trang Truyền file trên web**: hiện lại ô chọn file/thư mục và nút Chọn tất cả cập nhật đúng theo lựa chọn.

## English

### Changes in v2.2.16
- **EPUB Read Aloud & Standalone TTS App (Bluetooth LE Audio)**:
  - Open **More / Menu → Read Aloud** in the EPUB reader for continuous synthesized reading with auto page turns, `Auto` / `VI` / `EN` voice selection, speech rate (`130–250` WPM), volume (`40–100%`), and LE Audio earbud pairing (`LC3 48 kHz`).
  - Open **Apps → TTS (LE Audio)** to pair earbuds and play VI/EN samples or `/tts.txt`; includes the `espeak_free` flash-rodata crash fix and a dedicated play icon separate from Voice Notes.
  - *Sticky hardware note:* requires **Bluetooth LE Audio** earbuds (Classic Bluetooth A2DP and wired USB-C audio are not supported on Sticky; Wi-Fi cannot be active during LE Audio playback). Includes `arduino-espeak-ng` (**GPLv3**) and `liblc3` (**Apache-2.0**).
- **Plato-style auto-save highlights**: hold, drag continuously across 2+ words, and lift to save immediately to the book and `/My Clippings.txt` (with **Delete** / **Edit** / **Done** popup); holding a single word still opens **Translate / Define**.
- **Steadier reading & less ghosting**: builds anti-aliasing gray layers in PSRAM when internal RAM is fragmented; clean refreshes every 8 list paints, 6 Home paints, and 10 reading pages on new installs; earlier page prefetch and 1.5 s idle CPU downclock delay.
- **New 20, 22 and 24 pt font sizes**: supported for vector fonts and microSD bitmap fonts that include those sizes.
- **Voice Notes is back in Apps**: records offline to `.wav` files in `/notes/` (with microphone DC-bias removal), and transcribes when Wi-Fi + Groq API key are configured.
- **Web File Transfer page**: restores file/folder checkboxes and Select all synchronization.
