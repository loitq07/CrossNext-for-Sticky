# CrossNext for Seeed reTerminal Sticky v2.0.14 (Beta)

Bản thử nghiệm (**Beta Pre-release**) mở rộng kho từ điển App Store lên **54 bộ từ điển thuộc 21 ngôn ngữ**, sắp xếp đa dạng ngay từ đầu và bổ sung **bộ lọc theo ngôn ngữ** (`Ngôn ngữ / Language`) giúp chọn nhanh đúng cặp từ điển bạn cần.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/` (tiến độ đọc, cài đặt, dữ liệu app).
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder (progress, settings, app saves).
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ các module khớp với firmware mới; sau đó mở **App Store → Danh mục → Từ điển** và chọn ngôn ngữ bạn muốn trong bộ lọc **Ngôn ngữ**.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync existing modules for the new ABI, then open **App Store → Category → Dictionaries** and filter by **Language**.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — tiến trình sẽ chạy tiếp, toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset — progress resumes on its own; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Có gì mới ở v2.0.14 (Beta):
- **Mở rộng kho từ điển lên 54 bộ (21 ngôn ngữ)**:
  - Bổ sung nhiều bộ từ điển đơn ngữ và song ngữ quốc tế phổ biến: **Ả Rập** (Anh–Ả Rập, Ả Rập–Anh), **Hàn** (Hàn–Anh), **Pháp / Đức / Ý / Bồ Đào Nha / Nhật / Trung / Hà Lan / Ba Lan** (cả đơn ngữ lẫn song ngữ với tiếng Anh), **Thổ Nhĩ Kỳ**, **Thụy Điển**, **Séc**, **Hy Lạp**, **Thái**, **Indonesia**, **Hindi**, bên cạnh bộ **Anh – Việt / Việt – Anh / Tiếng Việt** và các cặp Việt ngữ khác.
  - Sắp xếp lại danh sách mặc định (`Tất cả`) để trang đầu hiển thị đa dạng nhiều ngôn ngữ phổ biến thay vì dồn một nhóm ngôn ngữ lên đầu.
- **Bộ lọc ngôn ngữ trong App Store → Từ điển**:
  - Thêm dropdown **Ngôn ngữ** ngay dưới **Danh mục** khi xem Từ điển, hiển thị số lượng từng ngôn ngữ (ví dụ: `Tiếng Anh (42)`, `Tiếng Việt (8)`, `Tiếng Ả Rập (2)`, `Tiếng Nhật (4)`,...) để lọc chỉ bằng 1 chạm.
- **Kế thừa đầy đủ từ v2.0.13**: menu dropdown chọn danh mục App Store, xác thực SHA-256 & resume tải dở.

---

## English

### What's New in v2.0.14 (Beta):
- **Expanded Dictionary Store to 54 dictionaries across 21 languages**:
  - Added popular monolingual and bilingual dictionaries for **Arabic** (EN–AR, AR–EN), **Korean** (KO–EN), **French, German, Italian, Portuguese, Japanese, Chinese, Dutch, Polish** (monolingual & EN pairs), **Turkish, Swedish, Czech, Greek, Thai, Indonesian, Hindi**, alongside **English–Vietnamese / Vietnamese–English** and other pairs.
  - Reordered the default `All` view so popular international languages appear right at the top instead of clustering one language first.
- **Language Filter Dropdown in App Store → Dictionaries**:
  - Added a **Language** dropdown right below **Category** when browsing Dictionaries, showing per-language counts (e.g., `English (42)`, `Arabic (2)`, `Japanese (4)`, `Vietnamese (8)`) for one-tap filtering.
- **Includes everything from v2.0.13**: App Store category dropdown, SHA-256 verification, and resumable Wi-Fi downloads.
