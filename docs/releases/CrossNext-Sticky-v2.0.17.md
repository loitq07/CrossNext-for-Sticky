# CrossNext for Seeed reTerminal Sticky v2.0.17 (Beta)

Bản thử nghiệm (**Beta Pre-release**) tập trung sửa các lỗi thực tế do người dùng phản hồi trên Sticky: tách riêng **Power Off** khỏi Sleep, tự dọn và cập nhật trực tiếp **Home Menu / Quick Settings** khi xóa hoặc sắp xếp lại ứng dụng, kích hoạt **Wi-Fi & QR thật cho ToyBox Tools** (Kitchen Recipes & Decision Picker), cùng cải tiến tạo User mới ở **RxNudge** và bảng chọn bàn phím BLE trong **MicroNotes**.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ toàn bộ module khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Có gì mới ở v2.0.17 (Beta):
- **Tách riêng Power Off và Sleep (`HalPowerManager`, `SleepActivity`, `main.cpp`)**:
  - Chọn **Power off** (từ Power Menu hoặc nút nguồn trong Quick Settings) giờ giữ `showBootScreen = true`, không ghi đè Quick Resume hay vẽ màn hình `"Sleeping"`, mà hiển thị màn hình `"Power off"` riêng biệt rõ ràng.
  - Bổ sung bước chờ nhả nút nguồn + debounce 40ms trước khi ngắt `PWR_HOLD` / `PWR_LOCK` (`GPIO45` / `GPIO46`), tránh nhiễu phím gây nhảy vào deep-sleep reboot hoặc giữ nhầm trạng thái Sleep.
- **Sửa Home Menu & Quick Settings khi xóa hoặc sắp xếp ứng dụng**:
  - Tự động dọn (`prune`) các shortcut trỏ tới app/plugin đã xóa trong `AppStoreActivity`, và lọc chỉ hiển thị app còn tồn tại trên thẻ nhớ (`shelf::hasItem`) ở cả Home lẫn Quick Settings.
  - Sửa lỗi file config menu bị hỏng khiến `HomeMenuStore` / `QuickMenuStore` khóa `readOnly`, giúp thay đổi thứ tự menu lưu và cập nhật **trực tiếp** lên màn hình Home ngay lập tức.
  - Hiển thị ghi chú ở màn hình tùy biến menu khi đang dùng bố cục Boox (icon cố định).
- **Kích hoạt Wi-Fi & QR thật cho ToyBox Tools (`toyboxtools`)**:
  - Thay thế các stub giả lập trong **Kitchen Recipes** và **Decision Picker** bằng kết nối Wi-Fi thật + vẽ mã QR (`qrcode.h`), hỗ trợ **Wi-Fi nhà đã lưu** (`toybox.local` qua mDNS), tự động fallback sang **SoftAP `TOYBOX-XXXX`** kèm captive portal DNS, xử lý tắt BLE trước khi bật Wi-Fi (`bleturner::switchOff()`), tạm nhường `devmode`, và fetch công thức trực tiếp qua `SecureHttpClient`.
- **Cải tiến RxNudge & MicroNotes**:
  - **RxNudge**: thêm nút **`+`** cạnh nhãn hồ sơ để tạo thêm người dùng mới (`User 2`, `User 3`, ...) trực tiếp trên màn hình.
  - **MicroNotes**: chạm **`BLE KB`** để mở bảng quét và chọn kết nối / ngắt kết nối bàn phím BLE trực tiếp.
- **Kế thừa đầy đủ từ v2.0.16**: đồng bộ CrossDesign System (CDS) toàn bộ game, tiếng Việt cho 5 game Toybox & Sticky Lotus, chống ghosting định kỳ.

---

## English

### What's New in v2.0.17 (Beta):
- **Dedicated Power Off vs Sleep (`HalPowerManager`, `SleepActivity`, `main.cpp`)**:
  - Selecting **Power off** (from Power Menu or Quick Settings) now keeps `showBootScreen = true`, skips Sleep/Quick Resume state, disables timer wake, and displays a dedicated `"Power off"` screen instead of `"Sleeping"`.
  - Added power-button release wait + 40ms debounce before dropping `PWR_HOLD` / `PWR_LOCK` (`GPIO45` / `GPIO46`) latches to prevent key bounce from aborting deep sleep into `esp_restart()`.
- **Menu Pruning & Live Home Refresh**:
  - Automatically prunes deleted app shortcuts from Home Menu and Quick Settings when uninstalling apps in `AppStoreActivity`, and filters unavailable shortcuts across Home/Quick Settings.
  - Removed the `readOnly` lock on corrupted menu store files in `HomeMenuStore` / `QuickMenuStore` so menu reorganizations save cleanly and refresh **live** on Home, plus added a notice for fixed icons under the Boox home layout.
- **Real Wi-Fi & QR Support in ToyBox Tools (`toyboxtools`)**:
  - Replaced the Wi-Fi/QR stubs in **Kitchen Recipes** and **Decision Picker** with full QR rendering (`qrcode.h`), saved home Wi-Fi mDNS (`toybox.local`), and SoftAP captive portal fallback (`TOYBOX-XXXX`), including BLE teardown before starting Wi-Fi, `devmode` handoff, and HTTPS recipe fetching via `SecureHttpClient`.
- **RxNudge & MicroNotes UX Improvements**:
  - **RxNudge**: added a **`+`** button next to the profile pill to create additional users right in the app.
  - **MicroNotes**: tapping **`BLE KB`** now opens an inline BLE keyboard scanner/picker to connect or disconnect peripherals directly.
- **Includes everything from v2.0.16**: CrossDesign System sync across all native/Pocket Play games, Vietnamese localization for Toybox & Sticky Lotus, and periodic anti-ghosting.
