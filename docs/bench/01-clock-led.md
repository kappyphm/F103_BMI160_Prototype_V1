# Bench evidence — 01 Clock 72 MHz + LED PB1 + timebase

| Mục | Nội dung |
|---|---|
| Hạng mục | Clock 72 MHz, SysTick timebase, LED PB1 nháy nhanh |
| Nhánh git | `feat/clock-led` |
| Commit đã nạp | `60a1534` |
| Ngày test | 2026-12-19 |
| Mã REQ/VER liên quan | HW-01, REQ-065, VER-01 |
| Phần cứng bench | Board STM32F103CB + ST-Link qua SWD; servo vào S1, ESC+motor nhỏ vào M2 (chưa dùng ở hạng mục này) |
| Nguồn cấp | 5V riêng, chung GND; board cấp qua ST-Link/SWD khi nạp |
| An toàn | Không có cánh quạt (motor chưa được cấp xung ở hạng mục này) |

## Môi trường build / nạp

- `pio run` → SUCCESS (RAM 36 B, Flash 772 B).
- `pio run -t upload` (ST-Link) → Programming Finished, Verified OK, target reset.

## Các bước test đã thực hiện

1. Build và nạp firmware `60a1534` qua ST-Link.
2. Đọc `SystemCoreClock` qua SWD/OpenOCD (halt, `mdw` tại địa chỉ symbol).
3. Đọc `tick_ms` hai lần trong một phiên OpenOCD, cách nhau bởi `reset run` + `sleep 2000`.

## Kết quả quan sát

- `SystemCoreClock` = `0x044AA200` = 72 000 000 — đúng mục tiêu 72 MHz (SDD §2.4).
- `tick_ms` lần 1 = 4923; sau reset + sleep 2000 ms, lần 2 = 2065 — SysTick đếm đúng thời gian thực.
- LED PB1: firmware đang chạy vòng nháy 100 ms bằng `timebase_now_us()` sau nạp; **đang chờ người dùng xác nhận bằng mắt** (LED D2 nháy nhanh, không sáng/tắt cố định).

## Tiêu chí nghiệm thu

| Tiêu chí | Kết quả |
|---|---|
| Build + nạp qua ST-Link thành công | Đạt |
| `SystemCoreClock` = 72 000 000 qua SWD | Đạt |
| SysTick/timebase đếm đúng 1 ms | Đạt |
| LED PB1 nháy nhanh quan sát bằng mắt | Chờ xác nhận |

## Kết luận

- **Chưa nghiệm thu** — chờ xác nhận LED bằng mắt; đạt xác nhận này sẽ cập nhật kết luận thành Đạt và merge vào `main`.

## Ghi chú

- Đường SOS khi HSE/PLL lỗi chỉ kiểm chứng bằng đọc mã (SDD §6.7); không rút thạch anh để test trên board thật ở hạng mục này.
