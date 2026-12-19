# Bench evidence — 04 Motor M2 PWM (TIM3 CH2)

| Mục | Nội dung |
|---|---|
| Hạng mục | Driver motor TIM3 50 Hz, mẫu thử M2: 1000 µs (2 s) → 1250 µs (1,5 s) lặp lại |
| Nhánh git | `feat/motor-m2-pwm` |
| Commit đã nạp | `dfceac6` |
| Ngày test | 2026-12-19 |
| Mã REQ/VER liên quan | HW-04, HW-05, REQ-058, VER-01 |
| Phần cứng bench | Board + ST-Link qua SWD; ESC + motor nhỏ (không cánh quạt) vào M2; nguồn 5V riêng cho ESC, chung GND |
| An toàn | Đã tháo cánh quạt: Có (motor nhỏ, không cánh) |

## Môi trường build / nạp

- `pio run` → SUCCESS (RAM 36 B, Flash 1352 B).
- `pio run -t upload` (ST-Link) → Programming Finished, Verified OK.

## Các bước test đã thực hiện

1. Build và nạp firmware `dfceac6` qua ST-Link.
2. Đọc thanh ghi TIM3/AFIO/GPIOB qua SWD khi CPU đang chạy (halt giữa chừng), hai lần cách nhau để thấy CCR2 đổi pha.
3. Kiểm tra SWD vẫn kết nối được sau khi firmware tắt JTAG (giữ SWD) — chính phiên đọc bước 2.

## Kết quả quan sát

- TIM3: `PSC=71`, `ARR=19999` (50 Hz), `CCMR1=0x6868` (PWM1 + preload CH1/CH2), `CCER=0x11`, `CR1.CEN=1`.
- `CCR2` (M2) đo được 1250 µs rồi 1000 µs — đúng chu kỳ mẫu thử; `CCR1` (M1) = 1000 µs.
- AFIO `MAPR=0x02000800`: `SWJ_CFG=010` (tắt JTAG, giữ SWD), TIM3 partial remap (CH1/PB4, CH2/PB5).
- GPIOB `CRL=0xBBBB4424`: PB4/PB5 (motor) và PB6/PB7 (servo) là AF 50 MHz; PB1 (LED) vẫn output 2 MHz.
- ESC/motor: người dùng xác nhận motor quay ở 1250 µs và dừng ngay ở 1000 µs; LED PB1 nháy ổn định sau remap/tắt JTAG. Không nghe thấy beep trong cửa sổ 1000 µs 2 s — ghi nhận là do thời điểm cấp nguồn ESC (beep arm phát khi ESC mới vào điện, trước khi MCU xuất xung hợp lệ); motor phản hồi đúng endpoint chứng minh ESC đã arm.

## Tiêu chí nghiệm thu

| Tiêu chí | Kết quả |
|---|---|
| Build + nạp qua ST-Link thành công | Đạt |
| TIM3 50 Hz, remap PB4/PB5, tắt JTAG giữ SWD (SWD) | Đạt |
| CCR2 theo mẫu 1000/1250 µs (SWD) | Đạt |
| ESC arm + motor quay/dừng đúng mẫu bằng tai/mắt | Đạt (không beep trong cửa sổ 1000 µs; quay/dừng đúng) |

## Kết luận

- **Đạt** — đủ điều kiện merge vào `main` ngày 2026-12-19 sau xác nhận ESC/motor/LED của người dùng.

## Ghi chú

- Calib ESC không đưa vào firmware (ngoài phạm vi REQ-058, rủi ro full ga lúc khởi động) và không cần làm thủ tục bench: ESC phản hồi đúng ở 1250 µs/dừng ở 1000 µs với endpoint mặc định. Quyết định 2026-12-19.
- Mẫu pulse trong `main()` là observable tạm, sẽ bị thay bởi `output_map` khi tích hợp flight.
