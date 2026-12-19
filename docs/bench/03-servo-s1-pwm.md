# Bench evidence — 03 Servo S1 PWM (TIM4 CH1)

| Mục | Nội dung |
|---|---|
| Hạng mục | Driver servo TIM4 50 Hz, mẫu quét S1 1500→2000→1500→1000 µs (1 s/bước) |
| Nhánh git | `feat/servo-s1-pwm` |
| Commit đã nạp | `0158d60` |
| Ngày test | 2026-12-19 |
| Mã REQ/VER liên quan | HW-04, REQ-059, VER-01 |
| Phần cứng bench | Board + ST-Link qua SWD; servo cắm S1; nguồn 5V riêng cho servo, chung GND |
| An toàn | Không có cánh quạt; motor M2 chưa được cấp xung ở hạng mục này |

## Môi trường build / nạp

- `pio run` → SUCCESS (RAM 36 B, Flash 1052 B).
- `pio run -t upload` (ST-Link) → Programming Finished, Verified OK.

## Các bước test đã thực hiện

1. Build và nạp firmware `0158d60` qua ST-Link.
2. Đọc thanh ghi TIM4 qua SWD/OpenOCD khi CPU đang chạy (halt giữa chừng, không reset).
3. Hai lần đọc `CCR1` cách nhau 2,5 s để thấy mẫu quét tiến triển.

## Kết quả quan sát

- TIM4: `CR1.CEN=1`, `PSC=71`, `ARR=19999` (50 Hz), `CCMR1/CCMR2=0x6868` (PWM1 + preload cả 4 kênh), `CCER=0x1111`.
- `CCR1` đo được 1000 µs ở một thời điểm; phiên đọc hai mẫu: 2000 µs rồi 1500 µs — đúng chu kỳ mẫu quét.
- `CCR2..CCR4` = 1500 µs (chưa có servo ở các kênh này).
- Servo ở S1: người dùng xác nhận bằng mắt servo đảo giữa tâm và hai biên theo chu kỳ ~4 s. Góc mỗi phía hơi nhỏ được ghi nhận là đúng kỳ vọng MG90S (500–2500 µs = 180°, xem Ghi chú), không phải lỗi PWM; việc nới dải quét chẩn đoán được gác lại.

## Tiêu chí nghiệm thu

| Tiêu chí | Kết quả |
|---|---|
| Build + nạp qua ST-Link thành công | Đạt |
| TIM4 cấu hình 50 Hz, CCR theo mẫu quét (SWD) | Đạt |
| Servo S1 quay theo mẫu bằng mắt | Đạt |

## Kết luận

- **Đạt** — đủ điều kiện merge vào `main` ngày 2026-12-19 sau xác nhận servo bằng mắt của người dùng.

## Ghi chú

- Mẫu quét trong `main()` là observable tạm của hạng mục, sẽ bị thay bởi `output_map` khi tích hợp flight.
- MG90S: dải xung datasheet 500–2500 µs ứng với 180°±3°, trung lập 1500 µs. Dải chuẩn firmware 1000–2000 µs (REQ-059) ứng với ~±45° mỗi phía — khớp quan sát, không phải lỗi PWM. Nới dải quét rộng hơn để chẩn đoán được gác lại theo quyết định 2026-12-19.
