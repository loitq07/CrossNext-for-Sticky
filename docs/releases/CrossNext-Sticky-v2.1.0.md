# CrossNext for Seeed reTerminal Sticky v2.1.0

Phiên bản phát hành chính thức (**Stable Release**), tổng hợp toàn bộ nâng cấp từ chuỗi bản thử nghiệm v2.0.10–v2.0.17 cùng các bản sửa lỗi quan trọng về **Auto-Sleep / Deep Sleep**, **Power Off Wallpaper**, **chống ghosting SSD2677**, **quét BLE MicroNotes**, **quản lý đầy đủ User/thuốc trên RxNudge**, **22 ứng dụng & trò chơi mới**, **54 từ điển StarDict** và **cảm biến nhiệt độ/độ ẩm SHT40**.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ toàn bộ module khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Điểm mới nổi bật ở v2.1.0:
- **Sửa Auto-Sleep, Power Off & chống ghosting e-ink**:
  - **Auto-Sleep & Deep Sleep**: sửa lỗi bit trạng thái `0x10` của bộ điều khiển cảm ứng GT911 phát sinh sự kiện phím Home ảo liên tục trên thiết bị không có phím Home điện dung, đồng thời bật pull-up/pull-down RTC GPIO cho chân wake nguồn `EXT1`.
  - **Power Off theo hình nền & mặc định nền sáng**: tách riêng hoàn toàn khỏi Sleep/Quick Resume, ưu tiên `/poweroff.bmp` (`/.crosspoint/poweroff.bmp`) hoặc theo chế độ Sleep Wallpaper đang chọn, và dùng nền trắng sạch thay cho màn hình đen toàn phần ở chế độ mặc định.
  - **Chống ghosting màn hình SSD2677**: xử lý ghosting nặng khi đọc sách, tự hạ cao áp panel khi để không (`SSD2677` / `SSD1677`) và làm tươi sạch định kỳ ở Home, Quick Settings, danh sách, và các trò chơi.
  - **Tối ưu đánh chỉ mục sách (`BookPrep`)**: tránh báo lỗi đánh chỉ mục nhầm và bỏ qua các bước re-index dư thừa.
- **22 ứng dụng mới, 54 từ điển đa ngữ & giao diện đồng bộ**:
  - Bổ sung 22 ứng dụng tiện ích & trò chơi mới từ Playground / PocketPlay (RxNudge, MicroNotes, ToyBox Tools, các game bàn cờ/logic...), bộ icon mới đồng bộ cho từng app/game, hỗ trợ nút **Tải tất cả** trong App Store và bộ lọc danh mục.
  - Tích hợp **54 bộ từ điển StarDict** đa ngữ trong App Store, cho phép tải và tra từ ngoại tuyến.
  - Đồng bộ toàn bộ **23 game Pocket Play + 5 game Toybox** theo hệ thống **CrossDesign System (CDS)** (header sáng/tối thống nhất, tiếng Việt cho Toybox & Sticky Lotus).
- **Nâng cấp MicroNotes, RxNudge & ToyBox Tools**:
  - **MicroNotes**: sửa lỗi nút `SCAN` trong bảng chọn bàn phím BLE không quét khi Bluetooth đang bật (tách quyền điều khiển `BleKeyboardHost` khỏi trình page turner, tự giải phóng Wi-Fi trước khi scan, hiển thị lỗi kết nối rõ ràng).
  - **RxNudge**: bổ sung trình quản lý hồ sơ (chuyển user, **đổi tên**, **xóa cả user mặc định Anna/Ben**, thêm `+ NEW USER`) và trình tạo/xóa thuốc tùy chỉnh (`+ CUSTOM MED` với bàn phím cảm ứng nội bộ + chuyển danh sách `MY MEDS` / `PRESETS`).
  - **ToyBox Tools (Kitchen Recipes & Decision Picker)**: hỗ trợ kết nối Wi-Fi nhà (`toybox.local`), SoftAP `TOYBOX-XXXX` và mã QR quét thật từ điện thoại.
- **Cảm biến khí hậu SHT40 & Home Menu/Quick Settings**:
  - Hiển thị nhiệt độ & độ ẩm từ cảm biến SHT40 trên màn hình Clock, tất cả Sleep Screen và footer của Quick Settings.
  - Menu Home & Quick Settings tự dọn shortcut của app đã gỡ, cho phép chỉnh sửa trực tiếp không còn bị khóa `readOnly` và bổ sung nút điều chỉnh trong Quick Settings.

---

## English

### Highlights in v2.1.0:
- **Auto-Sleep, Power Off Wallpaper & SSD2677 Anti-Ghosting**:
  - **Auto-Sleep & Deep Sleep**: fixed GT911 status bit `0x10` firing spurious virtual home-key touch activity on touch-only boards without a capacitive Home key (which kept resetting the inactivity timer), and configured explicit RTC GPIO pull-up/pull-down on the `EXT1` power wake pin.
  - **Power Off Wallpaper & Clean Light Default**: cleanly separated Power Off from Sleep/Quick Resume, added support for `/poweroff.bmp` (`/.crosspoint/poweroff.bmp`) and selected Sleep Wallpapers, and changed the default Power Off look to a clean white background instead of inverted all-black.
  - **SSD2677 Anti-Ghosting & Idle Panel Power-Off**: eliminated heavy ghosting while reading on `SSD2677` panels, added idle panel power-off (`SSD2677` / `SSD1677`), and added periodic clean refreshes across Home, Quick Settings, lists, and games.
  - **BookPrep Reliability**: avoided false book indexing errors and redundant re-indexing.
- **22 New Apps, 54 StarDict Dictionaries & Refreshed Icons**:
  - Added 22 utility apps and games ported from Playground & PocketPlay with unique icons, category filtering, and one-tap **Download all** in the App Store.
  - Added **54 multi-language StarDict dictionaries** to the App Store for offline lookup.
  - Unified all **23 Pocket Play + 5 Toybox games** on **CrossDesign System (CDS)** with light/dark header support and Vietnamese localization for Toybox games & Sticky Lotus.
- **MicroNotes BLE, RxNudge & ToyBox Tools Improvements**:
  - **MicroNotes**: fixed BLE keyboard `SCAN` doing nothing while Bluetooth is enabled (prevents `bleturner` from tearing down `BleKeyboardHost`, coordinates Wi-Fi teardown before scanning, and reports connection errors inline).
  - **RxNudge**: added full profile management (switch, **rename**, **delete any user including default Anna/Ben**, `+ NEW USER`) and custom medication management (`+ CUSTOM MED` via inline touch keyboard plus `MY MEDS` / `PRESETS` switching and deletion).
  - **ToyBox Tools (Kitchen Recipes & Decision Picker)**: real Wi-Fi mDNS (`toybox.local`), `TOYBOX-XXXX` SoftAP captive portal, and scannable QR codes.
- **SHT40 Climate & Live Menu Updates**:
  - Displays live SHT40 temperature & humidity in Clock, all Sleep Screens, and the Quick Settings footer.
  - Auto-prunes uninstalled apps from Home/Quick Settings, removes the menu-store write lock for live reordering, and adds a Quick Settings adjust button.
