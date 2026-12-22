# CrossNext for Seeed reTerminal Sticky v2.2.10 (beta)

Bản beta **v2.2.10** (nhánh `feat/auto-save-highlight`, trên nền `v2.2.7`) mang thao tác highlight nhanh kiểu Plato lên trình đọc EPUB cảm ứng: **giữ ngón → kéo liền mạch → nhấc tay là lưu highlight ngay**, menu hiện ra sau đó cho phép **Xóa** (hoàn tác ngay cả trong `My Clippings.txt`), **Sửa đoạn đánh dấu** hoặc **Xong**.
**v2.2.10** (beta, `feat/auto-save-highlight` on top of `v2.2.7`) brings Plato-style touch highlighting to the EPUB reader: **hold → drag in one continuous stroke → lift to auto-save**, followed by a quick **Delete** (undo) / **Edit** / **Done** popup.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/`.
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder.
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync modules and the Vietnamese pack for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Thay đổi trong v2.2.10
- **Highlight tự lưu kiểu Plato trên màn hình cảm ứng (`ClipSelectionActivity`, `EpubReaderActivity`, `MappedInputManager`, `ClippingsManager`)**:
  - Giữ ngón lên một chữ rồi kéo luôn sang các chữ khác trong một thao tác liền mạch (không cần nhấc tay giữa chừng).
  - Nhấc tay khi chọn từ **2 chữ trở lên**: highlight được lưu ngay vào sách và ghi vào `/My Clippings.txt`, rồi hiện menu **Đã lưu trích dẫn** với **Xóa** (hoàn tác cả trong sách lẫn phần vừa ghi ở cuối `My Clippings.txt`), **Sửa đoạn đánh dấu** và **Xong**.
  - **Không xung đột với Dịch / Định nghĩa**: giữ rồi nhấc trên **1 chữ** (kèm vùng đệm `14 px` tránh rung tay khi giữ) vẫn mở thanh **Dịch / Định nghĩa** như cũ và không tự lưu; giữ lên khoảng trắng sẽ nuốt nhả chạm để không nhảy trang nhầm.

### Bao gồm từ v2.2.7
- **Cân đối tỉ lệ & nét vẽ icon (`PET`, `Apps`, Home, Quick Settings, Settings)**, **hiển thị `README.md` plugin có định dạng**, font thẻ nhớ UI, ẩn mục theo hồ sơ, vùng chạm 3x3 và Thời Tiết.

## English

### Changes in v2.2.10
- **Plato-style hold-drag-lift auto-save highlights (`ClipSelectionActivity`, `EpubReaderActivity`, `MappedInputManager`, `ClippingsManager`)**:
  - Hold on a word and drag continuously in a single gesture without lifting first (`wasScreenLongPressKeepContact`).
  - Lifting off a multi-word selection (**2+ words**) saves the highlight immediately to both the book and `/My Clippings.txt`, then opens a follow-up **Clipping Saved** popup with **Delete** (undoes both the saved clipping and the `/My Clippings.txt` tail append if untouched), **Edit**, and **Done**.
  - **Single-word Translate / Define preserved**: holding and lifting on a single word (protected by a `14 px` hold deadzone) still opens the **Translate / Define** action bar without auto-saving; holding on blank space swallows the release so it never triggers an accidental page tap.

### Included from v2.2.7
- **Balanced 1:1 UI icons (`PET`, `Apps`, Home, Quick Settings, Settings)**, **formatted plugin `README.md` viewer**, SD UI fonts, per-profile item hiding, 3x3 Touch Zones and redesigned Weather app.
