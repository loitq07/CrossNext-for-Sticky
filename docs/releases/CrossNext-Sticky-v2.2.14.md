# CrossNext for Seeed reTerminal Sticky v2.2.14 (beta)

Bản beta **v2.2.14** (trên nền `v2.2.12`) giúp đọc sách mượt và ít bóng mờ hơn, thêm cỡ chữ tới **24 pt**, và đưa **Ghi chú giọng nói** trở lại mục Apps, ghi âm được cả khi không có mạng.
**v2.2.14** (beta, on top of `v2.2.12`) makes reading smoother with less ghosting, adds font sizes up to **24 pt**, and brings **Voice Notes** back to Apps with offline recording.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/`.
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder.
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ module và gói tiếng Việt khớp với firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync modules and the Vietnamese pack with the new firmware.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Thay đổi trong v2.2.14
- **Chữ khử răng cưa ổn định hơn**: khi RAM trong bị đầy hoặc phân mảnh, trình đọc EPUB chuyển sang dùng PSRAM để dựng lớp xám.
- **Ít bóng mờ hơn**: danh sách tự làm sạch màn hình sau mỗi 8 lần vẽ (trước là 15), Home sau mỗi 6 lần (trước là 10). Khi đọc, máy cài mới làm mới sau mỗi 10 trang (trước là 15); máy đang dùng giữ giá trị đã lưu, đổi được trong Cài đặt.
- **Phản hồi nhanh hơn**: trang kế tiếp được chuẩn bị sớm hơn, và máy chờ 1,5 giây không thao tác mới giảm xung nhịp (trước là 0,3 giây).
- **Thêm cỡ chữ 20, 22 và 24 pt**: dùng được với font vector và font bitmap trên thẻ nhớ có sẵn các cỡ này. Bộ font bitmap mặc định vẫn tối đa 18 pt.
- **Ghi chú giọng nói trở lại mục Apps**: ghi âm được khi không có Wi-Fi hoặc chưa có Groq API key, lưu thành file `.wav` trong `/notes/`. Có key và Wi-Fi thì máy chuyển giọng nói thành chữ như trước. Đã lọc độ lệch nền của micro để không khuếch đại nhầm khoảng lặng.
- **Trang Truyền file trên web**: hiện lại ô chọn file và thư mục, ô Chọn tất cả cập nhật đúng theo các mục đã chọn.

### Bao gồm từ v2.2.12
- **Highlight tự lưu kiểu Plato**: giữ ngón, kéo liền mạch rồi nhấc tay để lưu highlight ngay.

## English

### Changes in v2.2.14
- **Steadier anti-aliased text**: when internal RAM is full or fragmented, the EPUB reader now builds the gray layers in PSRAM.
- **Less ghosting**: lists do a clean refresh every 8 paints (was 15) and Home every 6 (was 10). New installs refresh every 10 pages while reading (was 15); existing devices keep their saved value, which you can change in Settings.
- **Faster response**: the next page is prepared sooner, and the CPU slows down after 1.5 seconds idle instead of 0.3.
- **New 20, 22 and 24 pt font sizes**: available for vector fonts and for microSD bitmap fonts that include those sizes. The bundled bitmap fonts still stop at 18 pt.
- **Voice Notes is back in Apps**: record without Wi-Fi or a Groq API key; recordings are saved as `.wav` files in `/notes/`. With a key and Wi-Fi, speech is transcribed as before. Microphone bias is now removed so silence is no longer boosted by mistake.
- **Web File Transfer page**: file and folder checkboxes are back, and Select all follows the current selection.

### Included from v2.2.12
- **Plato-style auto-save highlights**: hold, drag in one stroke, and lift to save a highlight.
