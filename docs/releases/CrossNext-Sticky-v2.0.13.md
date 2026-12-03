# CrossNext for Seeed reTerminal Sticky v2.0.13 (Beta)

Bản thử nghiệm (**Beta Pre-release**) tích hợp **kho từ điển StarDict ngay trong App Store** (danh mục **Từ điển / Dictionaries**, tải trực tiếp qua Wi-Fi vào thẻ microSD không cần máy tính), kèm sẵn **26 bộ từ điển phổ biến** bao gồm **Anh – Việt**, **Việt – Anh**, **Tiếng Việt** và nhiều ngôn ngữ quốc tế, đồng thời đổi thanh tab App Store sang **menu dropdown chọn danh mục** dễ đọc hơn trên màn hình e-ink.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Nếu nâng cấp từ bản cũ hơn v2.0.5** (hoặc muốn cài thêm ngôn ngữ chữ tượng hình/Ả Rập/Do Thái/Thái), tải `CrossNext-Sticky-Resources.zip` đính kèm, giải nén và chép `apps/`, `fonts/`, `languages/` vào gốc thẻ nhớ (giữ nguyên các file `*.cplang` đã tải từ App Store).
   **If upgrading from older than v2.0.5** (or if you need non-Latin UI fallback fonts/keyboards), extract `CrossNext-Sticky-Resources.zip` and copy `apps/`, `fonts/`, and `languages/` to the microSD root (keep existing `*.cplang` packs).
3. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ các module khớp với firmware mới; sau đó mở **App Store → Danh mục → Từ điển** để tải các bộ từ điển bạn cần.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules for the new ABI, then open **App Store → Category → Dictionaries** to download the dictionaries you want.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Có gì mới ở v2.0.13 (Beta):
- **Tải từ điển StarDict trực tiếp trên App Store (Danh mục Từ điển)**:
  - Thay thanh tab chật hẹp bằng **menu dropdown chọn danh mục** (`Tất cả`, `Trò chơi`, `Ứng dụng`, `Ngôn ngữ`, `Từ điển`, `Tài nguyên`) giúp hiển thị đầy đủ, rõ ràng trên màn hình 3.7".
  - Thêm mục **Từ điển**, đọc danh mục động (`dictionaries.json`) từ máy chủ và lưu cache cục bộ tại `/.crosspoint/dictionaries-catalog.json` để xem lại cả khi ngoại tuyến.
  - Sẵn sàng **26 bộ từ điển phổ biến**:
    - **Tiếng Việt:** **Anh – Việt** (386k từ, Hồ Ngọc Đức / OVDP, hỗ trợ tự động tách gốc từ tiếng Anh), **Việt – Anh** (42k từ), **Từ điển Tiếng Việt** (23.8k từ), **Nhật – Việt**, **Trung – Việt**, **Hàn – Việt**, **Việt – Hàn**, **Pháp – Việt**.
    - **Quốc tế:** **English Simple**, **Spanish Wiktionary** và các cặp song ngữ **WikDict** (Anh ↔ Tây Ban Nha, Pháp, Đức, Bồ Đào Nha, Ý, Nga, Nhật, Trung).
  - Kiểm tra dung lượng thẻ nhớ trước khi tải, hỗ trợ tải tiếp phần dở nếu rớt mạng, xác thực **SHA-256** từng tệp, và hỗ trợ xoá gọn từ điển ngay trong App Store.
  - Sau khi tải xong, vào **Cài đặt → Đọc sách → Định nghĩa từ / Dịch từ** để chọn từ điển sử dụng khi đọc EPUB.
- **Kế thừa đầy đủ từ v2.0.12**: nút **Tải tất cả** ở đáy App Store, bộ 50 icon riêng không trùng, và hiển thị nhiệt độ/độ ẩm SHT40 trong Quick Settings.

---

## English

### What's New in v2.0.13 (Beta):
- **On-device StarDict Dictionary Store & Category Dropdown in App Store**:
  - Replaced the crowded horizontal tab bar with a clean **Category dropdown selector** (`All`, `Games`, `Apps`, `Languages`, `Dictionaries`, `Resources`) so full labels remain readable on the 3.7" screen.
  - Added the **Dictionaries** category powered by a dynamic `dictionaries.json` catalog (cached locally at `/.crosspoint/dictionaries-catalog.json` for offline browsing), letting users install dictionaries over Wi-Fi without a computer.
  - Pre-populated with **26 popular dictionaries**:
    - **Vietnamese:** **English – Vietnamese** (386k entries, OVDP, with irregular English lemmatization enabled), **Vietnamese – English** (42k entries), **Vietnamese Monolingual** (23.8k entries), plus Japanese/Chinese/Korean/French ↔ Vietnamese.
    - **Global Languages:** **English Simple**, **Spanish Wiktionary**, and **WikDict** bilingual pairs (EN ↔ ES, FR, DE, PT, IT, RU, JA, ZH).
  - Checks microSD free space before transfer, resumes completed files after interrupted downloads, verifies every file with **SHA-256**, and supports clean deletion from the Store.
  - Once installed, select your dictionaries under **Settings → Reader → Define words / Translate words**.
- **Includes everything from v2.0.12**: bottom **Download all** button in App Store, 50 unique 1-bit app/game icons, and SHT40 temperature/humidity readout in Quick Settings.
