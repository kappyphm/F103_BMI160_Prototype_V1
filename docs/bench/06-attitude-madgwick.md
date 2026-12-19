# Bench evidence — 06 Attitude + Madgwick (mount, hiệu chỉnh gyro, roll/pitch)

| Mục | Nội dung |
|---|---|
| Hạng mục | `flight/attitude` + `flight/madgwick`: biến đổi trục lắp đặt, hiệu chỉnh gyro có cổng chất lượng, Madgwick 6DOF xuất roll/pitch và gyro-rate theo trục thân |
| Nhánh git | `feat/attitude-madgwick` |
| Commit đã nạp | `0c48af7` |
| Ngày test | 2026-12-19 |
| Mã REQ/VER liên quan | REQ-044…REQ-056, VER-03 (phần attitude; chưa có RX nên chưa test servo chống nghiêng) |
| Phần cứng bench | Board kẹp cố định trên giá, ST-Link qua SWD; không nối servo, ESC/motor hay bộ thu iBus. Mũi board hướng ra xa người vận hành |
| Nguồn cấp | Nguồn bench hiện tại của board; không cấp nguồn 5 V servo/ESC vì không nối các thiết bị này |
| An toàn | Không có cánh quạt, không nối ESC/motor |

## Môi trường build / nạp

- `pio run -e native` rồi chạy `.pio/build/native/program` → `PASS: all attitude/madgwick host tests`. Lần đầu chạy env `native` tải gói `platform-native` 1.2.1; compiler là gcc sẵn trên máy host.
- `pio run` → SUCCESS, không warning; flash 14.352 byte, RAM 308 byte.
- `pio run -t upload` (ST-Link) → Verified OK.
- Đọc biến `attitude_out`, `attitude_state`, `imu_ok`, `imu_fail_count` qua SWD bằng OpenOCD (`halt`, `mdw`, `resume`) tại địa chỉ symbol trong `firmware.elf`.

## Các bước test đã thực hiện

1. Host test vector: biến đổi mount đủ 8 tổ hợp yaw × flip, đặt phẳng, nghiêng phải 10°, nâng mũi 10°, xoay yaw chỉ ra yaw-rate, cổng hiệu chỉnh từ chối mẫu động, khởi tạo roll/pitch từ accel.
2. Nạp firmware, để board kẹp yên trên giá, chờ hiệu chỉnh 1.500 ms và đọc attitude qua SWD.
3. Nghiêng cạnh phải của board chúc xuống, giữ yên, đọc roll/pitch/gyro qua SWD.
4. Nâng mũi board lên, giữ yên, đọc roll/pitch/gyro qua SWD.
5. Xoay mũi board sang phải và sang trái qua lại quanh trục đứng trong lúc đọc liên tục qua SWD.
6. Reset board qua SWD trong lúc lắc board liên tục, đọc trạng thái hiệu chỉnh; sau đó giữ board phẳng yên và đọc lại.

## Kết quả quan sát

- Cấu hình mount chốt cho tư thế bench hiện tại: `BOARD_MOUNT_YAW=270`, `BOARD_MOUNT_FLIP=1`. Với yaw 0, nghiêng cạnh phải chúc xuống cho pitch khoảng -61,8°; mũi board hướng ra xa người vận hành nên yaw 270 là giá trị đúng theo REQ-048.
- Board phẳng trên giá sau hiệu chỉnh: `calibrated=1`, `valid=1`, `imu_ok=1`, `imu_fail_count=0`, roll khoảng +2,8°, pitch khoảng -2,8°, gyro sau trừ bias gần 0, độ lớn accel khoảng 1,01 g, bias gyro khoảng (-0,11; -0,41; 0,19) °/s. Góc lệch còn lại là độ nghiêng của giá kẹp.
- Nghiêng cạnh phải chúc xuống, giữ yên: roll +37,6°, pitch -4,5°, gyro gần 0. Roll dương khi bank phải, đúng bảng dấu SDD mục 6.6.
- Nâng mũi board, giữ yên: pitch +14,2°, roll +4,0°, gyro gần 0. Pitch dương khi mũi lên, đúng bảng dấu SDD mục 6.6.
- Xoay quanh trục đứng qua lại: gyro trục Z đọc được cả hai dấu, đỉnh khoảng +359 °/s và -343 °/s; roll chỉ quanh 0,9…5,2° và pitch quanh -8,2…-4,0° dù độ lớn accel có lúc lên khoảng 3,9 g do lắc giá. Roll/pitch không bị kéo theo heading; yaw chỉ xuất ra dạng yaw-rate.
- Lắc board trong lúc reset và hiệu chỉnh: `calibrated=0`, `valid=0`, gyro tức thời khoảng (45,8; 27,2; 82,2) °/s. Mẫu động không được lấy làm bias.
- Sau khi dừng lắc và giữ board phẳng yên: cửa sổ hiệu chỉnh tiếp theo đạt, `calibrated=1`, `valid=1`, roll khoảng +2,9°, pitch khoảng -2,8°.
- Mẫu nháy LED nhanh khi chưa hiệu chỉnh và nháy chậm khi đã valid đã có trong `main.c` nhưng chưa được người vận hành xác nhận bằng mắt trong lần test này.

## Tiêu chí nghiệm thu

| Tiêu chí | Kết quả |
|---|---|
| Host test 8 tổ hợp mount và bảng dấu roll/pitch/gyro | Đạt |
| Build + nạp qua ST-Link thành công | Đạt |
| Hiệu chỉnh đạt khi board kẹp yên, gyro sau trừ bias gần 0 | Đạt |
| Nghiêng phải cho roll dương, nâng mũi cho pitch dương | Đạt |
| Xoay yaw không kéo roll/pitch theo heading | Đạt |
| Cổng hiệu chỉnh từ chối mẫu động và đạt lại khi đứng yên | Đạt |

## Kết luận

- **Đạt** — đủ điều kiện merge vào `main` sau khi người dùng nghiệm thu. Phần servo chống nghiêng của VER-03 thuộc hạng mục tích hợp điều khiển khi có bộ thu iBus.

## Ghi chú

- Accel hệ thân khi phẳng là `(0, 0, -1 g)` theo nghĩa lực riêng mà accel kế đo được; vector trọng lực đưa vào Madgwick là chiều ngược lại, `(0, 0, +1 g)` theo NED. Bảng dấu SDD mục 6.6 ghi accel phẳng `(0, 0, +1 g)`, cần đối chiếu và sửa cách diễn đạt ở phiên bản tài liệu kế tiếp để phân biệt lực riêng với vector trọng lực.
- Giá trị `BOARD_MOUNT_YAW=270`, `BOARD_MOUNT_FLIP=1` ứng với tư thế lắp bench hiện tại và chiều mũi silkscreen hướng ra xa người vận hành; khi lắp lên mô hình bay phải đặt lại theo REQ-048 nếu tư thế board thay đổi.
