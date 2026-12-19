# Bench evidence — 05 BMI160 SPI (chip ID, cấu hình, burst read)

| Mục | Nội dung |
|---|---|
| Hạng mục | Driver `imu_bmi160`: SPI1 9 MHz mode 0, switch I2C→SPI, soft-reset, chip ID, cấu hình ±8g/±2000°/s/ODR 800Hz, burst accel+gyro |
| Nhánh git | `feat/bmi160-spi-id` |
| Commit đã nạp | `46d6e5c` |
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
- Mẫu accel khi board nằm yên phẳng ~1g và dấu trục theo bảng SDD §6.6: **chờ người dùng đặt board trên bàn phẳng để chốt** — trong các lần đọc, board đang bị cầm/xoay (gyro X≈127°/s, Z≈212°/s, |accel|≈0g) nên chưa có mẫu tĩnh hợp lệ.
- Đọc mẫu định kỳ 100 Hz trong `main` không làm hỏng mẫu servo/motor song song (LED/servo/motor không ghi nhận bất thường; mẫu cũ vẫn được nạp cùng firmware này).

## Tiêu chí nghiệm thu

| Tiêu chí | Kết quả |
|---|---|
| Build + nạp qua ST-Link thành công | Đạt |
| Chip ID 0xD1 + PMU normal + cấu hình đọc lại đúng (SWD) | Đạt |
| Burst == đọc đơn từng byte | Đạt |
| Mẫu tĩnh ~1g + dấu trục khi đặt phẳng | Chờ xác nhận |

## Kết luận

- **Chưa nghiệm thu** — chờ mẫu tĩnh khi board đặt phẳng trên bàn; đạt thì cập nhật kết luận và merge vào `main`.

## Ghi chú

- Giao thức SPI đã đối chiếu datasheet BMI160 mục 3.2.2 (đọc nhiều byte: chỉ gửi byte điều khiển đầu, địa chỉ tự tăng khi CSB giữ low; không byte giả sau địa chỉ).
- Việc biến đổi trục lắp đặt/quy đổi dấu thuộc hạng mục `attitude` sau này theo SDD §6.6; hạng mục này chỉ chốt driver ở hệ trục cảm biến.
