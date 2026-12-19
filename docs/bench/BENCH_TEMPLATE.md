# Bench evidence — <tên hạng mục>

| Mục | Nội dung |
|---|---|
| Hạng mục | |
| Nhánh git | `feat/…` |
| Commit đã nạp | `<hash>` |
| Ngày test | |
| Mã REQ/VER liên quan | |
| Phần cứng bench | Board, ST-Link qua SWD; servo vào S1; ESC+motor nhỏ vào M2 (điền theo thực tế lần test) |
| Nguồn cấp | 5V riêng cho servo/ESC + chung GND với board; không cấp đồng thời nhiều nguồn 5V (HW-10) |
| An toàn | Đã tháo cánh quạt khi test motor: Có/Không |

## Môi trường build / nạp

- Lệnh build (`pio run`), upload (`pio run -t upload`, ST-Link qua SWD), kết quả build:

## Các bước test đã thực hiện

1.
2.

## Kết quả quan sát

- LED / servo / motor / giá trị đọc qua debugger (chip ID, accel, gyro, `SystemCoreClock`…):

## Tiêu chí nghiệm thu

| Tiêu chí | Kết quả |
|---|---|
| | Đạt / Chưa đạt |

## Kết luận

- **Đạt** — đủ điều kiện merge vào `main` / **Chưa đạt** — giữ nhánh, ghi rõ còn thiếu:

## Ghi chú

-
