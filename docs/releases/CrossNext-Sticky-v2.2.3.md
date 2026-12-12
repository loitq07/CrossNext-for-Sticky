# CrossNext for Seeed reTerminal Sticky v2.2.3

Bản **v2.2.3** sửa lỗi mảnh nút "TRANG CHỦ" còn sót ở đáy màn hình sau khi swipe-up mở menu đọc sách.
**v2.2.3** fixes a leftover fragment of the "Home" button at the bottom of the screen after swiping up to open the reader menu.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/`.
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder.
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync modules and the Vietnamese pack for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Thay đổi trong v2.2.3
- **Sửa lỗi menu đọc sách**: khi swipe-up từ cạnh dưới để mở menu chữ, menu chỉ hiện một lần rồi biến mất, chỉ còn mảnh chữ "CHỦ" của nút "TRANG CHỦ" ở đáy màn hình (nhấn vẫn nhận). Nguyên nhân là lần làm mới cửa sổ nhỏ của chỉ báo vuốt cạnh vẫn chạy sau khi menu đã vẽ xong, làm lệch bộ nhớ so sánh của màn SSD1677. Giờ lần làm mới đó bị huỷ khi menu mở.

## English

### Changes in v2.2.3
- **Reader menu fix**: after swiping up from the bottom edge to open the text menu, the menu would show once and vanish, leaving only the "CHỦ" fragment of the "TRANG CHỦ" button at the bottom of the screen (taps still worked). The edge-swipe indicator's delayed small-window refresh still ran after the menu had been painted and desynced the SSD1677 panel's comparison buffer. That refresh is now cancelled when the menu opens.
