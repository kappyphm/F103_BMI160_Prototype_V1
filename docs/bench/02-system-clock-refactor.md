# Bench evidence — 02 Refactor system_clock (chuyển clock init khỏi main.c)

| Mục | Nội dung |
|---|---|
| Hạng mục | Chuyển `board_clock_init()` + đường SOS lỗi clock từ `main.c` sang `src/system/system_clock.{h,c}`, đổi tên `system_clock_init()` |
| Nhánh git | `refactor/system-clock` |
| Ngày test | 2026-12-19 |
| Mã REQ/VER liên quan | HW-01, REQ-065, VER-01 (hành vi không đổi so với 01-clock-led) |
| Phần cứng bench | Board STM32F103CB + ST-Link qua SWD |
| An toàn | Không có cánh quạt; motor chưa được cấp xung |

## Môi trường build / nạp

- `pio run` → SUCCESS (RAM 36 B, Flash 780 B).
- `pio run -t upload` (ST-Link) → Programming Finished, Verified OK.

## Các bước test đã thực hiện

1. Build và nạp bản refactor.
2. Đọc `SystemCoreClock` qua SWD/OpenOCD.
3. Người dùng quan sát LED sau khi nạp bản thử.

## Kết quả quan sát

- `SystemCoreClock` = `0x044AA200` = 72 000 000 — không đổi sau refactor.
- LED D2 nháy nhanh như trước (người dùng xác nhận "oke" sau khi nạp bản thử).
- `main.c` giảm 92 dòng; toàn bộ logic clock/SOS nằm trong `src/system/system_clock.c`.

## Tiêu chí nghiệm thu

| Tiêu chí | Kết quả |
|---|---|
| Build + nạp qua ST-Link thành công | Đạt |
| Clock 72 MHz + LED nháy không đổi hành vi | Đạt |

## Kết luận

- **Đạt** — đủ điều kiện merge vào `main` ngày 2026-12-19.

## Ghi chú

- Lệch hình thức so với SDD §2.4/§3 (SDD ghi `board_clock_init()` nội bộ trong `main.c`, không có thư mục `system/`): refactor chỉ đổi vị trí đặt code, trình tự và hành vi giữ nguyên; lệch này được ghi nhận tại hồ sơ này.
