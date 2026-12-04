# CrossNext for Seeed reTerminal Sticky v2.0.16 (Beta)

Bản thử nghiệm (**Beta Pre-release**) đồng bộ **toàn bộ hệ thống game** theo ngôn ngữ thiết kế **CrossDesign System (CDS)** (hỗ trợ đồng nhất cả nền Header Sáng & Header Tối), bổ sung **tiếng Việt cho 5 game Toybox & Sticky Lotus**, sửa hiển thị header/tương phản nút và tăng cường **chống mờ/ghosting** định kỳ cho các game.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ toàn bộ module khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Có gì mới ở v2.0.16 (Beta):
- **Đồng bộ CrossDesign System (CDS) cho toàn bộ game (Giai đoạn 1–3)**:
  - Thống nhất `UnifiedDesignTokens`, `ToyboxTokens`, `ToyboxScreen`, `PixelMenu` và `CardPanels` theo chế độ Header Sáng / Tối (`chrome::lightHeader`), bo góc, nét viền và màu chữ tương phản chuẩn trên toàn bộ game native.
  - Cập nhật **23 game Pocket Play** (`pocketplay/ui`, `PocketPlayActivity`) dùng header CDS với cụm pin/Wi-Fi/Bluetooth/đồng hồ, nút Back chuẩn, bo góc theo theme và làm tươi sạch (`HALF_REFRESH`) định kỳ.
- **Nâng cấp 5 game Toybox + tiếng Việt đầy đủ**:
  - **Blackjack, Memory, Hi-Lo, Codebreaker, Tower of Hanoi** chuyển sang header CDS 72px (bố cục dịch xuống sạch sẽ, không ảnh hưởng `toyboxtools`), làm tươi `HALF_REFRESH` định kỳ và hiển thị **tiếng Việt có dấu đầy đủ** khi chọn ngôn ngữ Tiếng Việt.
- **Sửa lỗi & chống ghosting cho Castle Duel, Wavelength, Sticky Lotus**:
  - **Castle Duel**: sửa chiều cao vùng chơi tránh đè header 72px, căn nút Back theo `HeaderBackTapTarget`, đường kẻ dither ở theme sáng và `HALF_REFRESH` định kỳ.
  - **Wavelength**: sửa nút chọn hai đầu thang ở theme sáng (trước đây bị chữ trắng trên nền trắng) và thêm `HALF_REFRESH` định kỳ.
  - **Sticky Lotus**: bổ sung giao diện **tiếng Việt** cho Cài đặt/Xúc xắc/Hồ sơ, bo góc theo theme sáng/tối và `HALF_REFRESH` định kỳ mỗi 12 lần chạm.
- **Kế thừa đầy đủ từ v2.0.15**: tự hạ nguồn cao áp chống mờ khi để không (`SSD2677` / `SSD1677`) và giảm ghosting ở Home, Quick Settings, danh sách.

---

## English

### What's New in v2.0.16 (Beta):
- **CrossDesign System (CDS) Sync Across All Games (Phases 1–3)**:
  - Unified `UnifiedDesignTokens`, `ToyboxTokens`, `ToyboxScreen`, `PixelMenu`, and `CardPanels` for both Light and Dark header themes (`chrome::lightHeader`), corner radii, stroke weights, and contrast fixes across native games.
  - Upgraded all **23 Pocket Play games** (`pocketplay/ui`, `PocketPlayActivity`) with the CDS header status cluster (battery, Wi-Fi, Bluetooth, clock), touch back target, theme-aware radii, and periodic `HALF_REFRESH`.
- **Upgraded 5 Toybox Games + Vietnamese Localization**:
  - **Blackjack, Memory, Hi-Lo, Codebreaker, and Tower of Hanoi** now use the 72px CDS header (cleanly keeping `toyboxtools` untouched), periodic `HALF_REFRESH`, and full **Vietnamese UI localization**.
- **Fixes & Anti-Ghosting for Castle Duel, Wavelength, and Sticky Lotus**:
  - **Castle Duel**: fixed playfield clearance below the 72px CDS header, aligned touch back with `HeaderBackTapTarget`, dithered divider in light theme, and periodic `HALF_REFRESH`.
  - **Wavelength**: fixed invisible white-on-white endpoint buttons in light theme and added periodic `HALF_REFRESH`.
  - **Sticky Lotus**: added **Vietnamese localization** for Settings, Dice, and Profiles, light/dark corner polarity, and periodic `HALF_REFRESH` every 12 taps.
- **Includes everything from v2.0.15**: idle panel power-off (`SSD2677` / `SSD1677`) to prevent e-ink fading and periodic clean refreshes on Home, Quick Settings, and list screens.
