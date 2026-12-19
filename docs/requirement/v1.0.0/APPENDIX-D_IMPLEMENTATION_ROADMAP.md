# Phụ lục D — Lộ trình triển khai và tình trạng bench test (FC-FW-SRS-001)

Phụ lục **thông tin** (không phải yêu cầu) của `FIRMWARE_REQUIREMENTS_V1.0.0.md`.
Nội dung dưới đây mô tả kế hoạch thực hiện và hiện trạng thiết bị; khi kế
hoạch thay đổi, cập nhật phụ lục này mà không làm thay đổi thân đặc tả.

## D.1 Tình trạng thiết bị hiện có

- Board hoàn chỉnh đã nối ST-Link qua SWD.
- 1–2 servo cơ, 1 bộ ESC + motor; servo cắm S1, ESC + motor cắm M2 khi test.
- Bộ thu iBus: **đã có** (cập nhật 2026-12-19).

## D.2 Lộ trình tăng dần

1. **Bring-up**: LED PB1, xuất PWM kiểm tra trên S1/M2, đọc BMI160 qua SPI
   và xem giá trị bằng debugger SWD. Yêu cầu an toàn: **tháo propeller**
   khi test motor trên bàn.
2. **iBus passthrough**: nhận tín hiệu USART3, chuẩn hoá kênh logic, Manual
   passthrough qua mixer trainer, Arm bằng CH5.
3. **IMU + Angle**: hiệu chỉnh lúc khởi động, Madgwick cho roll/pitch, Angle
   mode; kiểm chứng bằng tay nghiêng mô hình trên bàn và xác nhận yaw chỉ
   dập rate theo skid/slip, không tự kéo về heading cũ (REQ-017, REQ-018,
   REQ-056).
4. **Hoàn thiện**: Acro, Horizon, đủ 3 profile + twin/differential,
   HandLaunch, Failsafe Glide, đủ mã LED.
5. **Mở rộng** (sau V1): SBUS, ELRS, và — nếu cần — cơ chế lưu tham số xuống
   flash thay cho define.

## D.3 Lưu ý kiểm tra mixer với thiết bị hiện có

Mixer có tối đa 6 đầu ra trong khi bench hiện có tối đa 2 servo và 1 ESC:
kiểm tra các kênh còn lại bằng cách xem giá trị CCR/debugger và lần lượt cắm
servo vào từng kênh S1–S4. Chiều đúng/sai của bề mặt kiểm chứng ở mốc
`VER-02` trên bàn trước khi gắn lên mô hình bay thật.
