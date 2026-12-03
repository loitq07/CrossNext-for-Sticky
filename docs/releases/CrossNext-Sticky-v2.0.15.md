# CrossNext for Seeed reTerminal Sticky v2.0.15 (Beta)

Bản thử nghiệm (**Beta Pre-release**) khắc phục triệt để tình trạng **màn hình tự mờ dần khi để không** (đặc biệt ở thanh header tối) và **giảm ghosting tích tụ ở header / màn hình UI** thông qua tự động hạ nguồn cao áp lúc nhàn rỗi và làm tươi toàn phần định kỳ.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ các module khớp với firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Có gì mới ở v2.0.15 (Beta):
- **Chống mờ màn hình khi để không (Idle Panel Power-Off)**:
  - Khắc phục lỗi driver **SSD2677** giữ nguồn cao áp / VCOM (`PON`) bật liên tục sau `FAST_REFRESH` hoặc grayscale, và hạ nguồn sau **1,5 giây** nhàn rỗi trên cả **SSD2677** lẫn **SSD1677** (sau grayscale). Nhờ vậy màn hình và thanh header đen không còn bị mờ dần khi để yên.
- **Giảm ghosting rõ rệt ở header & màn hình UI**:
  - Bổ sung làm tươi sạch (`HALF_REFRESH`) định kỳ cho **Home** (sau mỗi 10 lần `FAST_REFRESH`), **Quick Settings** (sau mỗi 10 lần cập nhật) và các **màn hình danh sách** (Cài đặt, Thư viện, Duyệt file... sau mỗi 15 lần vẽ).
  - Tránh đánh thức Home vẽ lại vô ích mỗi phút khi layout hiện tại không hiển thị đồng hồ.
- **Kế thừa đầy đủ từ v2.0.14**: 54 bộ từ điển (21 ngôn ngữ) & bộ lọc Ngôn ngữ trên App Store, dropdown danh mục, tải hàng loạt & hiển thị SHT40 trên Quick Settings.

---

## English

### What's New in v2.0.15 (Beta):
- **Fix E-Ink Fading While Idle (Idle Panel Power-Off)**:
  - Fixed the **SSD2677** driver leaving high-voltage / VCOM (`PON`) energized after `FAST_REFRESH` and grayscale updates, and automatically powers down panel analog rails after **1.5 s** of display inactivity on both **SSD2677** and **SSD1677** (after grayscale). Screens and dark header bars stay crisp instead of washing out when left idle.
- **Reduce Header & UI Ghosting**:
  - Added periodic clean refreshes (`HALF_REFRESH`) for **Home** (every 10 fast updates), **Quick Settings** (every 10 fast/window updates), and **list screens** (Settings, Library, File Browser, etc. every 15 renders).
  - Skipped unnecessary 1-minute Home repaints when the active layout has no visible clock.
- **Includes everything from v2.0.14**: 54 dictionaries across 21 languages with Language filtering in App Store, category dropdown, Download All, and live SHT40 climate readout in Quick Settings.
