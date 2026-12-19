# Phụ lục B — Bảng tham số và giá trị mặc định (FC-FW-SRS-001)

Phụ lục của `FIRMWARE_REQUIREMENTS_V1.0.0.md`.

| Tham số | Giá trị mặc định | Đơn vị | Dùng bởi | Chốt ở |
|---|---|---|---|---|
| Ánh xạ kênh CH1–CH8 | CH1=Throttle, CH2=Pitch, CH3=Roll, CH4=Yaw, CH5=Arm, CH6=Manual/Auto, CH7=chọn mode, CH8=HandLaunch | — | REQ-004 | Đã chốt |
| Ngưỡng switch 2 nấc | 1500 | µs | REQ-005 | Đã chốt |
| Ngưỡng chia vùng switch 3 nấc | 1250 / 1750 | µs | REQ-005, REQ-009 | Đã chốt |
| Deadband quanh tâm | (thiết kế) | chuẩn hoá | REQ-006 | Thiết kế |
| Timeout mất sóng RC | 200 | ms | REQ-007, REQ-030 | Đã chốt (mặc định) |
| Số frame hợp lệ để khôi phục | (thiết kế) | frame | REQ-008 | Thiết kế |
| Ngưỡng Horizon (Angle↔Acro) | 35 | % độ lệch cần lái | REQ-013 | Đã chốt |
| Bước nhảy xung tối đa khi chuyển mode | (thiết kế) | µs/chu kỳ | REQ-014 | Thiết kế |
| Hệ số PID từng trục roll/pitch/yaw | (thiết kế, bay thử) | — | REQ-011, REQ-016 | Thiết kế/bay thử |
| Throttle tối đa để arm | 5 | % | REQ-019 | Đã chốt |
| Throttle phóng HandLaunch | 100 | % | REQ-025 | Đã chốt |
| Thời gian HandLaunch (timer) | 4 | giây | REQ-027 | Đã chốt (mặc định) |
| Ngưỡng phát hiện gia tốc ném | (thiết kế) | m/s² hoặc g | REQ-026 | Thiết kế |
| Ngưỡng hủy HandLaunch bằng cần lái | (thiết kế) | chuẩn hoá | REQ-029 | Thiết kế |
| Pitch đặt lệnh khi Failsafe | −5 | ° | REQ-031 | Đã chốt |
| Lượng chênh differential tối đa | (thiết kế, bay thử) | % | REQ-040, REQ-041 | Thiết kế/bay thử |
| `BOARD_MOUNT_YAW` | 0 (các giá trị 90/180/270) | ° | REQ-045 | Đã chốt (mặc định) |
| `BOARD_MOUNT_FLIP` | 0=thường, 1=lật ngược | — | REQ-046 | Đã chốt |
| Thời gian hiệu chỉnh gyro lúc khởi động | 1–2 | giây | REQ-049, REQ-050 | Đã chốt (khoảng) |
| ODR BMI160 và nhịp vòng lặp điều khiển | (thiết kế) | Hz | REQ-051 | Thiết kế |
| Hệ số beta Madgwick | (thiết kế) | — | REQ-055 | Thiết kế |
| Tần số PWM motor/servo | 50 | Hz | REQ-058, REQ-059 | Đã chốt |
| Xung motor tối thiểu/tối đa | 1000 / 2000 | µs | REQ-058, REQ-060 | Đã chốt |
| Xung servo tối thiểu/tâm/tối đa | 1000 / 1500 / 2000 | µs | REQ-059, REQ-060 | Đã chốt |
| Giới hạn đầu servo theo kênh | (thiết kế nếu cần) | µs | REQ-061 | Thiết kế |
| Nhịp nháy LED từng trạng thái | (thiết kế) | — | REQ-062 | Thiết kế |
