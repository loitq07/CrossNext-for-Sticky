# CrossNext for Seeed reTerminal Sticky v2.2.2

Bản **v2.2.2** sửa lỗi font: dấu tiếng Việt rõ hơn và không còn dòng chữ bị đổi sang font mảnh.
**v2.2.2** fixes font problems: Vietnamese diacritics are clearer and lines no longer switch to the thin fallback font.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/`.
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder.
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync modules and the Vietnamese pack for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Thay đổi trong v2.2.2
- **Dấu tiếng Việt** trong font pixel được vẽ lại theo độ dày nét chữ: dấu chấm dưới (ạ, ị, ộ…), dấu hỏi, ngã, mũ, móc đều đọc được ở mọi cỡ; `đ`/`Đ` rõ hơn. "Cài đặt", "nhiệt độ", "Cập nhật" không còn bị mất dấu.
- **Thêm ký tự còn thiếu** vào font pixel: `· … “ ” ‘ ’ – — ° × « » • −` và mũi tên `→ ←` theo từng cỡ chữ, nên các dòng chứa chúng không còn bị chuyển sang font mảnh, lệch kiểu với dòng khác.
- **Chọn font dự phòng thông minh hơn**: dòng nào chọn font có ít ký tự thiếu hơn; ô cỡ nhỏ dùng font dự phòng cỡ nhỏ.
- Công thức mẫu dùng `1/3` thay cho `⅓`.
- Tăng khoảng 2 KB flash.

## English

### Changes in v2.2.2
- **Vietnamese diacritics** in the pixel font are redrawn proportionally to the stroke weight: dot-below (ạ, ị, ộ…), hook, tilde, circumflex and horn marks stay legible at every size; `đ`/`Đ` are clearer. "Cài đặt", "nhiệt độ", "Cập nhật" no longer lose their marks.
- **Missing glyphs added** to the pixel font: `· … “ ” ‘ ’ – — ° × « » • −` and size-matched `→ ←` arrows, so lines containing them no longer fall back to the thin font and look inconsistent.
- **Smarter fallback font choice**: a line picks the face that is missing fewer glyphs; the smallest tile size uses a small fallback face.
- The sample recipe uses `1/3` instead of `⅓`.
- About 2 KB more flash.
