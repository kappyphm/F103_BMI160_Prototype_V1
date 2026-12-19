# Phụ lục A — Bảng truy vết (FC-FW-SRS-001)

Tài liệu gốc: `FIRMWARE_REQUIREMENTS_V1.0.0.md`.

## A.1 Ánh xạ quyết định (QĐ → DEC)

| Mã cũ | Mã mới | Quyết định | REQ triển khai |
|---|---|---|---|
| QĐ-1 | DEC-01 | Toolchain PlatformIO + CMSIS bare-metal, STM32F103CB | REQ-065 |
| QĐ-2 | DEC-02 | Cấu hình biên dịch bằng `#define` | REQ-036, REQ-063 |
| QĐ-3 | DEC-03 | iBus trước; SBUS/ELRS sau | REQ-001, REQ-002, REQ-003 |
| QĐ-4 | DEC-04 | Phân vai UART1/USART3 | HW-06 |
| QĐ-5 | DEC-05 | Gán kênh theo số kênh bộ thu | REQ-004, REQ-005 |
| QĐ-6 | DEC-06 | CH6 tổng Manual/Auto; CH7 chọn 3 chế độ Auto | REQ-009 |
| QĐ-7 | DEC-07 | HandLaunch: CH8 bật chức năng, Arm + gia tốc ném kích hoạt | REQ-023…REQ-029 |
| QĐ-8 | DEC-08 | Failsafe Glide cắt ga, phẳng, chúc xuống nhẹ | REQ-007, REQ-008, REQ-030…REQ-034 |
| QĐ-9 | DEC-09 | Differential thrust từ lệnh yaw sau xử lý | REQ-040…REQ-042 |
| QĐ-10 | DEC-10 | Lắp đặt IMU và hai tham số chiều lắp | REQ-044…REQ-048 |
| QĐ-11 | DEC-11 | Horizon ±35% là Angle, vượt ngưỡng trộn sang Acro | REQ-013 |
| QĐ-12 | DEC-12 | Madgwick accel+gyro cho pitch/roll; yaw chỉ rate | REQ-052…REQ-056 |
| QĐ-13 | DEC-13 | Yaw là skid/slip, cấm heading-hold | REQ-017, REQ-018, REQ-042 |

## A.2 Ánh xạ ràng buộc phần cứng (mục 2 cũ → HW)

| Mã cũ | Mã mới | Nội dung | REQ liên quan |
|---|---|---|---|
| §2 bảng MCU | HW-01 | STM32F103CB 128 KB/20 KB | REQ-065 |
| §2 bảng IMU + chân SPI1 + INT | HW-02 | BMI160 SPI1, polling | REQ-051 |
| §2 ghi chú BMI160 I2C | HW-03 | Chuyển chế độ SPI lúc khởi động | — (thiết kế) |
| §2 bảng PWM | HW-04 | 6 kênh TIM3/TIM4 | REQ-058…REQ-060 |
| §2 ghi chú PB4 NJTRST | HW-05 | Tắt JTAG để dùng M1 | REQ-058 |
| §2 bảng UART | HW-06 | Phân vai USART1/USART3 | REQ-001, REQ-066 |
| §2 ghi chú đảo tín hiệu | HW-07 | SBUS cần mạch đảo ngoài | REQ-002 |
| §2 bảng LED | HW-08 | LED PB1 active-low | REQ-062 |
| §2 bảng nạp chương trình | HW-09 | BOOT0 ROM bootloader / SWD | REQ-066 |
| §2 bảng nguồn | HW-10 | 5 V, AP2112K-3.3, không bảo vệ | — (vận hành) |

## A.3 Ánh xạ yêu cầu (R- cũ → REQ)

| Mã cũ (trước chuẩn hoá) | Mã mới | Nội dung rút gọn | Mục đích kiểm chứng |
|---|---|---|---|
| §4.1 (iBus bắt buộc) | REQ-001 | Nhận FlySky iBus qua USART3 | VER-02 |
| §4.1 (module SBUS/ELRS sau) | REQ-002 | Module giao thức độc lập | VER-02 (Kiểm tra) |
| §4.1 (dải 1000–2000 µs) | REQ-003 | Giả định dải kênh iBus | VER-02 |
| R-4.1 | REQ-004 | Gán kênh bằng define | VER-02 |
| R-4.2 | REQ-005 | Ngưỡng switch bằng define | VER-02 |
| R-4.3 | REQ-006 | Chuẩn hoá kênh + deadband | VER-02 |
| R-4.4 (phần phát hiện mất sóng) | REQ-007 | Timeout mất sóng 200 ms | VER-04 |
| R-4.4 (phần hysteresis) | REQ-008 | Khôi phục sau hysteresis | VER-04 |
| §5 bảng + QĐ-6 | REQ-009 | Chọn chế độ bằng CH6/CH7 | VER-02 |
| §5 bảng Manual | REQ-010 | Manual passthrough | VER-02 |
| §5 bảng Acro | REQ-011 | Acro PID tốc độ góc | VER-04 |
| §5 bảng Angle | REQ-012 | Angle giữ phẳng theo trọng lực | VER-03 |
| §5 bảng Horizon + QĐ-11 | REQ-013 | Horizon ±35% trộn Acro | VER-04 |
| R-5.1 | REQ-014 | Chuyển chế độ không giật quá bước cấu hình | VER-03 |
| R-5.2 (lõi PID + vòng ngoài) | REQ-015 | Lõi PID dùng chung | VER-03 (Kiểm tra) |
| R-5.2 (gain theo trục) | REQ-016 | Gain PID riêng từng trục | VER-03 (Kiểm tra) |
| R-5.3 (yaw là yaw-rate) | REQ-017 | Ngữ nghĩa skid/slip | VER-03 |
| R-5.3 (cấm heading-hold) | REQ-018 | Không lưu/kéo về heading | VER-03 |
| R-6.1.1 | REQ-019 | Điều kiện arm | VER-02 |
| R-6.1.2 (motor tối thiểu) | REQ-020 | Motor 1000 µs khi chưa arm | VER-02 |
| R-6.1.2 (servo khi disarm) | REQ-021 | Servo theo Manual/trung lập ở Auto | VER-02 (Biểu diễn) |
| R-6.1.3 | REQ-022 | Hạ Arm cắt motor ngay | VER-02 |
| R-6.2.1 | REQ-023 | CH8 bật chức năng, chỉ ở Auto | VER-04 |
| R-6.2.2 | REQ-024 | Trạng thái chờ ném | VER-04 (Biểu diễn) |
| R-6.2.3 (kích hoạt + chuỗi phóng) | REQ-025 | Phát hiện ném → chuỗi phóng | VER-04 |
| R-6.2.3 (ngưỡng/chống giả) | REQ-026 | Ngưỡng phát hiện là define | VER-04 |
| R-6.2.4 (timer) | REQ-027 | Hết timer về mode Auto | VER-04 |
| R-6.2.4 (latch) | REQ-028 | Một lần phóng/chu kỳ Arm | VER-04 (Biểu diễn) |
| R-6.2.5 | REQ-029 | Điều kiện hủy HandLaunch | VER-04 |
| R-6.3.1 | REQ-030 | Kích hoạt Failsafe, thắng mọi mode | VER-04 |
| R-6.3.2 (ga/roll/pitch) | REQ-031 | Cắt ga, phẳng, chúc −5° | VER-04 |
| R-6.3.2 (yaw) | REQ-032 | Dập yaw-rate, không heading | VER-04 |
| R-6.3.3 | REQ-033 | Lượn tới khi có sóng lại | VER-04 |
| R-6.3.4 | REQ-034 | Thoát Failsafe không giật | VER-04 |
| §6.4 | REQ-035 | Thứ tự ưu tiên xung đột | VER-04 |
| R-7.1 | REQ-036 | Chọn profile/twin một cài đặt | VER-02 (Kiểm tra) |
| §7.1 bảng profile | REQ-037 | Bảng bề mặt theo profile | VER-02 |
| R-7.2 | REQ-038 | Công thức trộn elevon/vtail/trainer | VER-02, VER-04 |
| R-7.3 (lần 1, elevon đơn) | REQ-039 | Elevon đơn không bề mặt yaw | VER-02 (Kiểm tra) |
| R-7.2.1 + R-7.2.3 (nguồn lệnh) | REQ-040 | Differential từ lệnh yaw sau xử lý | VER-04 |
| R-7.2.2 | REQ-041 | Chênh tối đa %, kẹp 0–100% | VER-04 |
| R-7.2.3 (mục đích) | REQ-042 | Chỉ tạo skid/yaw-rate, không heading | VER-03 |
| R-7.3 (lần 2, đảo chiều) | REQ-043 | Cờ đảo chiều từng bề mặt | VER-02 |
| R-8.1 | REQ-044 | Lắp phẳng, quy ước trục máy bay | VER-03 (Kiểm tra) |
| R-8.2 (yaw) | REQ-045 | `BOARD_MOUNT_YAW` | VER-03 |
| R-8.2 (flip) | REQ-046 | `BOARD_MOUNT_FLIP` | VER-03 |
| R-8.2 (biến đổi trục) | REQ-047 | Biến đổi accel/gyro sang hệ trục thân | VER-03 |
| R-8.2 (người lắp đặt) | REQ-048 | Người dùng đặt define khớp silkscreen | VER-03 (Kiểm tra) |
| R-8.3 (gyro bias) | REQ-049 | Hiệu chỉnh gyro lúc khởi động | VER-01 (Biểu diễn) |
| R-8.3 (mặt phẳng accel) | REQ-050 | Tham chiếu accel lúc khởi động | VER-01 (Biểu diễn) |
| R-8.4 | REQ-051 | Polling BMI160 qua SPI | VER-01 (Kiểm tra, Phân tích) |
| R-8.5 (Madgwick) | REQ-052 | Madgwick 6DOF cho roll/pitch | VER-03 |
| R-8.5 (chỉ roll/pitch tuyệt đối) | REQ-053 | Phạm vi dùng attitude tuyệt đối | VER-03 |
| R-8.5 (yaw của quaternion) | REQ-054 | Cấm dùng yaw Madgwick làm heading | VER-03 (Kiểm tra) |
| R-8.5 (beta/khởi tạo) | REQ-055 | Beta là define, khởi tạo từ accel boot | VER-03 (Kiểm tra) |
| R-8.6 | REQ-056 | Yaw chỉ dùng rate từ gyro | VER-03 |
| R-8.7 | REQ-057 | Lỗi BMI160: cấm arm, báo LED | VER-01 |
| §9 bảng (motor) | REQ-058 | PWM motor 50 Hz 1000–2000 µs | VER-01 |
| §9 bảng (servo) | REQ-059 | PWM servo 50 Hz, tâm 1500 µs | VER-01 |
| R-9.1 | REQ-060 | Kênh thừa M2=1000 µs, S3/S4=1500 µs | VER-01 |
| R-9.2 | REQ-061 | Endpoint và offset servo | VER-04 |
| §10 bảng LED | REQ-062 | Mẫu nháy LED PB1 | VER-01, VER-04 (Biểu diễn) |
| §11 (một file cấu hình) | REQ-063 | Tập trung tham số `#define` | VER-01 (Kiểm tra) |
| §11 (mặc định an toàn) | REQ-064 | Mặc định an toàn cho trainer nhỏ | VER-01 (Kiểm tra, Biểu diễn) |
| §12 + QĐ-1 | REQ-065 | Build PlatformIO/CMSIS cho CB | VER-01 (Kiểm tra) |
| §2/HW-09 (nạp chương trình) | REQ-066 | ROM bootloader / SWD | VER-01 (Biểu diễn) |

## A.4 Truy vết ngược: tiêu chí nghiệm thu → yêu cầu

| Mã nghiệm thu (cũ §15) | Mã mới | REQ bao phủ |
|---|---|---|
| Mốc bring-up | VER-01 | HW-01…HW-10, REQ-051, REQ-057…REQ-060, REQ-062…REQ-066 |
| Mốc iBus passthrough | VER-02 | REQ-001…REQ-010, REQ-019…REQ-022, REQ-036…REQ-039, REQ-043 |
| Mốc Angle | VER-03 | REQ-011…REQ-018, REQ-042, REQ-044…REQ-056 |
| Mốc hoàn thiện | VER-04 | REQ-023…REQ-035, REQ-040…REQ-042, REQ-061, REQ-062 |
