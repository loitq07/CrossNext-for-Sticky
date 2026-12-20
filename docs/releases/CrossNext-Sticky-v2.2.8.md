# CrossNext for Seeed reTerminal Sticky v2.2.8 (beta)

Bản beta thử nghiệm **v2.2.8** từ nhánh `demo/espeak-buzzer` bổ sung ứng dụng **TTS demo** trong Kệ **Apps**, chạy **eSpeak-NG** (giấy phép GPLv3) và phát âm thanh PCM qua **còi buzzer** trên Sticky bằng PWM 78 kHz; cùng toàn bộ các cải tiến từ bản v2.2.7.
**v2.2.8** (beta, from `demo/espeak-buzzer`) adds an experimental **TTS demo** app under **Apps**, running **eSpeak-NG** (GPLv3) and playing PCM audio through the Sticky's passive **buzzer** via 78 kHz PWM; and includes all improvements from v2.2.7.

> **Lưu ý thử nghiệm & bản quyền / Experimental & license note:**
> - Tính năng đọc qua buzzer đang ở mức thử nghiệm (âm lượng nhỏ và có thể rè do đặc tính phần cứng buzzer, chưa kiểm thử trên máy thật trước khi đóng gói).
> - Bản beta này tích hợp thư viện `arduino-espeak-ng` theo giấy phép **GPLv3**.
> - This buzzer TTS demo is experimental (low volume / distortion expected from the passive buzzer, not hardware-tested before packaging) and includes `arduino-espeak-ng` under **GPLv3**.

## Trước khi cập nhật / Before you update

1. **Sao lưu thẻ nhớ**, đặc biệt là thư mục ẩn `/.crosspoint/`.
   **Back up your microSD**, especially the hidden `/.crosspoint/` folder.
2. **Sau khi cập nhật**, vào Home và chọn **Cập nhật ngay** (cần Wi-Fi) để đồng bộ module và gói tiếng Việt khớp với ABI firmware mới.
   **After updating**, accept the app update on Home (needs Wi-Fi) to sync modules and the Vietnamese pack for the new ABI.

> **Lưu ý cập nhật OTA / OTA note:** sau khi bấm Cập nhật, màn hình có thể **đứng ở 0% khoảng 1 phút** (máy đang xoá vùng nhớ flash cũ) và nút bấm tạm không phản hồi. Đừng tắt hay reset máy — toàn bộ mất khoảng 2–3 phút.
> After tapping Update, the screen may **sit at 0% for about a minute** while the old slot is erased, and buttons won't respond. Don't power off or reset; the whole update takes about 2–3 minutes.

---

## Tiếng Việt

### Thay đổi trong v2.2.8
- **Ứng dụng thử nghiệm TTS demo (eSpeak-NG qua buzzer)**: mở tại **Apps → TTS demo**; hỗ trợ đọc mẫu tiếng Việt, tiếng Anh hoặc file `/tts.txt` trên thẻ nhớ (UTF-8, tối đa ~4000 byte), nút Dừng, chỉnh âm lượng (0–5) và tốc độ đọc. Âm thanh 22,05 kHz được lọc bỏ âm trầm và phát bằng xung PWM 78,125 kHz qua ngắt timer trên chân buzzer.

### Bao gồm từ v2.2.7
- **Cân đối tỉ lệ & nét vẽ icon (`PET`, `Apps`, Home, Quick Settings, Settings)** và **hiển thị `README.md` plugin có định dạng**, cùng font thẻ nhớ UI, ẩn mục theo hồ sơ, vùng chạm 3x3 và Thời Tiết.

## English

### Changes in v2.2.8
- **Experimental TTS demo app (eSpeak-NG via buzzer)**: available under **Apps → TTS demo**; speaks Vietnamese or English samples or `/tts.txt` from microSD (UTF-8, up to ~4000 bytes), with Stop, volume (0–5) and speed controls. Outputs 22.05 kHz audio high-pass filtered and driven as 78.125 kHz LEDC PWM duty updates via a hardware timer ISR on the buzzer pin.

### Included from v2.2.7
- **Balanced 1:1 UI icons (`PET`, `Apps`, Home, Quick Settings, Settings)**, **formatted plugin `README.md` viewer**, SD UI fonts, per-profile item hiding, 3x3 Touch Zones and redesigned Weather app.
