# CrossNext for Seeed reTerminal Sticky v2.2.17 (beta)

Bản beta **v2.2.17** (trên nền `v2.2.16`) sửa tính năng kéo tay nắm khi sửa highlight, bỏ nút Xong ở popup sau khi bôi đen, và thêm thông báo nhỏ khi thoát chế độ không cảm ứng.

**v2.2.17** (beta, on top of `v2.2.16`) fixes dragging selection handles when editing highlights, removes the Done button from the post-highlight popup, and shows a small notification when exiting No Touch mode.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/`.
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder.
2. **Bật Cập nhật Beta**: vào **Cài đặt → Hệ thống → Cập nhật Beta** để máy nhận bản beta này qua Wi-Fi.
   **Enable Beta updates**: turn on **Settings → System → Beta updates** to receive this beta via OTA.
3. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ module và gói tiếng Việt khớp với firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync modules and the Vietnamese pack with the new firmware.

> **Lưu ý khi cập nhật OTA / OTA note:** Lúc màn hình ở **0%** trong khoảng ~1 phút đầu là máy đang xóa phân vùng OTA 8 MB (`esp_ota_begin()`), nút bấm tạm thời không phản hồi. Vui lòng giữ nguyên máy và không tắt nguồn cho tới khi tiến trình chạy tiếp và tự khởi động lại.
> During OTA, the screen may sit at **0%** for about a minute while the 8 MB OTA slot is erased and buttons will not respond. Do not power off or reset; the whole update takes ~2–3 minutes.

---

## Tiếng Việt

### Có gì mới ở v2.2.17 (beta):
- **Sửa highlight kéo tay nắm dễ dàng hơn**: mở rộng vùng chạm của 2 tay nắm đầu/cuối và tự dời thanh nút `Lưu trích dẫn` xuống dưới khi đoạn highlight nằm sát mép trên trang.
- **Popup sau khi bôi đen gọn hơn**: bỏ nút **Xong**, chỉ giữ **Xóa** và **Sửa đoạn đánh dấu**; chạm ra ngoài popup tương đương với Xong.
- **Thông báo thoát chế độ không cảm ứng**: hiển thị thông báo nhỏ `"Đã thoát chặn cảm ứng"` trong 2 giây khi bật lại cảm ứng (giữ Up+Down hoặc tắt trong Cài đặt).

---

## English

### What's New in v2.2.17 (beta):
- **Highlight editing handle drag fix**: enlarged touch hit targets for the start/end handles and moved the `Save quote` bar below the selection when near the top of the page.
- **Streamlined saved-highlight popup**: removed the **Done** button (keeping **Delete** and **Edit highlight**); tapping outside dismisses the popup.
- **No Touch exit notification**: displays a brief `"Touch unlocked"` toast for 2 seconds when exiting No Touch mode (via Up+Down hold or Settings).
