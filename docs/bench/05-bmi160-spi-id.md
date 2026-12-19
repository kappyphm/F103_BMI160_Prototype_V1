# Bench evidence — 05 BMI160 SPI (chip ID, cấu hình, burst read)

| Mục | Nội dung |
|---|---|
| Hạng mục | Driver `imu_bmi160`: SPI1 9 MHz mode 0, switch I2C→SPI, soft-reset, chip ID, cấu hình ±8g/±2000°/s/ODR 800Hz, burst accel+gyro |
| Nhánh git | `feat/bmi160-spi-id` |
| Commit đã nạp | `d560364` (sau fix thứ tự thanh ghi accel/gyro) |
| Ngày test | 2026-12-19 |
| Mã REQ/VER liên quan | HW-02, HW-03, REQ-051, REQ-057, VER-01 |
| Phần cứng bench | Board + ST-Link qua SWD; servo S1 và ESC/motor M2 vẫn nối (mẫu test cũ còn chạy song song) |
| An toàn | Không có cánh quạt |

## Môi trường build / nạp

- `pio run` → SUCCESS. `pio run -t upload` (ST-Link) → Verified OK.

## Các bước test đã thực hiện

1. Build/nạp `46d6e5c`; đọc `bmi160_ok`, `bmi160_sample` qua SWD khi CPU đang chạy.
2. Đối chiếu burst 12 byte với đọc từng thanh ghi riêng lẻ, cộng PMU_STATUS, nhiệt độ (0x20), ACC_CONF..GYR_RANGE đọc lại.
3. Sửa hai lỗi phát hiện qua đối chiếu: độ dài burst dùng `sizeof(con trỏ)` (=4 thay vì 12) và cờ SPI OVR cũ giữa các giao dịch.
4. Gỡ toàn bộ mảng debug tạm (burst/single/temp/conf) khỏi firmware sau đối chiếu; giữ nguyên observable mẫu IMU trong `main`.

## Kết quả quan sát

- `imu_init()` đạt: chuyển I2C→SPI, soft-reset, chip ID `0xD1`, PMU normal.
- Đọc lại cấu hình: ACC_CONF=0x2C (800 Hz), ACC_RANGE=0x08 (±8 g), GYR_CONF=0x2C (800 Hz), GYR_RANGE=0x00 (±2000 °/s); PMU_STATUS=0x14; nhiệt độ ~30 °C.
- Burst 12 byte (0x0C..0x17) trùng khớp từng byte với đọc đơn; địa chỉ tự tăng khi giữ CSB low đúng datasheet Bosch BMI160 §3.2.2 (không byte giả).
- Mẫu tĩnh khi board kẹp cố định trên giá (đọc 3 lần cách nhau 2 s, commit `d560364`): accel ≈ (−0,28; −1,63; +9,87) m/s², |accel| = 1,02 g lặp lại ổn định; gyro ≈ (−0,4; −0,3; −0,4) °/s (bias chưa trừ, thuộc hạng mục `attitude`). Trọng lực nằm chủ yếu ở trục Z cảm biến nên board đang phẳng, Z cảm biến hướng lên.
- Lỗi đã sửa trong lúc test: thứ tự thanh ghi dữ liệu 0x0C..0x17 là gyro trước, accel sau (datasheet register map) — bản đầu đọc ngược khiến accel ≈ 0 g và gyro "thấy" trọng lực khi đứng yên.
- Đọc mẫu định kỳ 100 Hz trong `main` không làm hỏng mẫu servo/motor song song (LED/servo/motor không ghi nhận bất thường; mẫu cũ vẫn được nạp cùng firmware này).

## Tiêu chí nghiệm thu

| Tiêu chí | Kết quả |
|---|---|
| Build + nạp qua ST-Link thành công | Đạt |
| Chip ID 0xD1 + PMU normal + cấu hình đọc lại đúng (SWD) | Đạt |
| Burst == đọc đơn từng byte | Đạt |
| Mẫu tĩnh ~1g khi kẹp cố định | Đạt (1,02 g, gyro ~0) |

## Kết luận

- **Đạt** — đủ điều kiện merge vào `main` ngày 2026-12-19 sau mẫu tĩnh trên giá kẹp.

## Ghi chú

- Giao thức SPI đã đối chiếu datasheet BMI160 mục 3.2.2 (đọc nhiều byte: chỉ gửi byte điều khiển đầu, địa chỉ tự tăng khi CSB giữ low; không byte giả sau địa chỉ).
- Việc biến đổi trục lắp đặt/quy đổi dấu thuộc hạng mục `attitude` sau này theo SDD §6.6; hạng mục này chỉ chốt driver ở hệ trục cảm biến.
