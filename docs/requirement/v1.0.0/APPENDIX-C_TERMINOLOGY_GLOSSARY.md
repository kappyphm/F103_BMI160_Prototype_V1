# Phụ lục C — Thuật ngữ và từ viết tắt (FC-FW-SRS-001)

Phụ lục của `FIRMWARE_REQUIREMENTS_V1.0.0.md`.

## C.1 Thuật ngữ

| Thuật ngữ chuẩn (tiếng Việt) | Thuật ngữ gốc (English) | Định nghĩa áp dụng trong tài liệu | Nguồn |
|---|---|---|---|
| yêu cầu | requirement | Điều kiện/phát biểu ràng buộc hệ thống phải thỏa, là đối tượng truy vết từ quyết định tới kiểm chứng | ISO 24765 |
| kiểm chứng | verification | Đánh giá sản phẩm phần mềm ở một giai đoạn có đáp ứng yêu cầu đặt ra cho giai đoạn đó hay không | ISO 24765 |
| thẩm định | validation | Đánh giá sản phẩm có đáp ứng nhu cầu người dùng trong môi trường vận hành thật hay không (ngoài phạm vi tài liệu này) | ISO 24765 |
| cấu hình | configuration | Tập hợp các tham số `#define` quyết định hành vi khi biên dịch | ISO 24765 |
| chế độ bay | flight mode | Cách thức điều khiển thân máy bay của firmware (Manual/Acro/Angle/Horizon) | — (tài liệu này) |
| cần lái | stick | Cần điều khiển trục của bộ phát, giá trị chuẩn hoá [-1,+1] hoặc [0,1] | — (tài liệu này) |
| bộ phát | transmitter (TX) | Thiết bị người lái cầm, phát tín hiệu radio | — |
| bộ thu | receiver (RX) | Thiết bị trên mô hình nhận tín hiệu radio, xuất ra giao thức nối tiếp cho FC | — |
| khởi động | boot | Quá trình firmware bắt đầu chạy từ lúc cấp nguồn/reset, gồm hiệu chỉnh | — |
| nạp chương trình | firmware upload/flash | Ghi firmware vào flash MCU qua ROM bootloader hoặc SWD | ISO 24765 |
| trượt bên | sideslip | Góc giữa trục dọc thân máy bay và hướng của vectơ vận tốc | FAA |
| trượt ra ngoài (skid) | skid | Trạng thái mũi hướng ra ngoài vòng quay (nội dung yaw thừa so với bank); rudder ở đây dùng để khử skid | FAA |
| trượt vào trong (slip) | slip | Trạng thái mũi hướng vào trong vòng quay (bank thừa so với rudder); rudder dùng để giảm slip | FAA |
| nghiêng ngang (bank) | bank | Độ nghiêng của cánh so với mặt phẳng ngang khi quay vòng, điều khiển bằng roll | FAA |
| hướng mũi | heading | Hướng trục dọc thân máy bay đo theo mặt đất (chỉ dùng để diễn đạt điều cấm REQ-018/REQ-054, firmware không có heading) | FAA |
| phóng tay | hand launch | Thao tác ném máy bay bằng tay để cất cánh | — (tài liệu này) |
| hạ cánh | landing | Đưa máy bay xuống đất có kiểm soát | FAA |
| tư thế bay | attitude | Định hướng của thân trong không gian, ở đây gồm roll và pitch tham chiếu trọng lực | FAA |
| tốc độ góc quay quanh trục đứng thân | yaw rate | Tốc độ góc quanh trục thân song song (khi phẳng) với trục đứng; tín hiệu điều khiển yaw duy nhất của firmware | — (tài liệu này) |
| mất sóng | link loss | Trạng thái không nhận được frame RC hợp lệ liên tục quá timeout (REQ-007) | — (tài liệu này) |

## C.2 Từ viết tắt

| Viết tắt | Dạng đầy đủ | Ý nghĩa trong tài liệu |
|---|---|---|
| RC | radio control | Điều khiển từ xa bằng sóng radio |
| FC | flight controller | Bộ điều khiển chuyến bay (board STM32F103CB + BMI160) |
| IMU | inertial measurement unit | Cụm cảm biến quán tính 6 trục BMI160 |
| PID | proportional–integral–derivative | Bộ điều khiển phản hồi ba thành phần |
| PWM | pulse-width modulation | Điều chế độ rộng xung xuất ra ESC/servo |
| SPI | Serial Peripheral Interface | Giao tiếp nối tiếp STM32F103CB ↔ BMI160 |
| UART/USART | universal asynchronous receiver/transmitter | Giao tiếp nối tiếp không đồng bộ (USART1 nạp firmware, USART3 nhận RC) |
| ESC | electronic speed controller | Bộ điều khiển tốc độ động cơ không chổi than |
| LED | light-emitting diode | Điốt phát quang báo trạng thái (PB1) |
| TX | transmitter | Bộ phát (tay điều khiển) |
| RX | receiver | Bộ thu trên mô hình |
| SWD | Serial Wire Debug | Giao tiếp nạp/debug qua ST-Link |
| ODR | output data rate | Tần suất xuất dữ liệu của BMI160 |
| OSD | on-screen display | Hiển thị thông tin lên màn hình video (ngoài phạm vi) |
| GPS | Global Positioning System | Định vị vệ tinh (ngoài phạm vi) |
| CRSF | Crossfire protocol | Giao thức của ELRS (chưa chốt cho V1) |
| SBUS | serial bus (FrSky/Futaba) | Giao thức nối tiếp đảo tín hiệu, cần mạch đảo ngoài |
| CHn | channel n | Kênh logic thứ n của bộ thu theo ánh xạ REQ-004 |
