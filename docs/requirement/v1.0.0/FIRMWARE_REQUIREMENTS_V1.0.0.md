# Đặc tả yêu cầu phần mềm firmware Flight Controller — FC-FW-SRS-001

| Mục | Nội dung |
|---|---|
| Mã tài liệu | FC-FW-SRS-001 |
| Trạng thái | Baseline đã chốt V1.0.0 |
| Ngày lập | 2026-12-19 |
| Áp dụng cho | Firmware cho board Prototype-F103_BMI160-FC chạy STM32F103CB + BMI160 |
| Tài liệu nguồn phần cứng | https://github.com/kappyphm/Prototype-F103_BMI160-FC |

| Phiên bản | Ngày | Mô tả thay đổi |
|---|---|---|
| 1.0.0 | 2026-12-19 | Phát hành đầu tiên. |

---

## 1. Giới thiệu

### 1.1 Mục đích

Tài liệu này đặc tả các yêu cầu đối với firmware biến board STM32F103CB +
BMI160 thành flight controller ổn định chuyến bay cho máy bay điều khiển từ
xa (RC) cánh bằng nhỏ.

### 1.2 Phạm vi

Firmware V1 phải:

- Nhận tín hiệu điều khiển RC, gán thành các kênh logic có thể cấu hình.
- Cung cấp các chế độ bay Manual và Auto (Acro, Angle, Horizon).
- Cung cấp các chức năng hỗ trợ: Arm, HandLaunch, Failsafe Glide.
- Cung cấp profile mixer sẵn cho trainer, elevon, vtail; mỗi profile có biến
  thể twin 2 động cơ bật/tắt bằng một cài đặt.
- Ổn định chuyến bay bằng IMU 6 trục BMI160 (không la bàn, không áp kế).

Ngoài phạm vi V1: GPS/định vị, giữ độ cao, la bàn, hiển thị trên màn hình
(OSD), telemetry, blackbox, đọc điện áp pin và cảnh báo pin yếu, buzzer,
phần mềm cấu hình trên máy tính/điện thoại, lưu tham số vào flash, ghi dữ liệu
(datalog).

### 1.3 Tài liệu tham chiếu

| Mã | Tài liệu | Mức áp dụng |
|---|---|---|
| [1] | Repository phần cứng Prototype-F103_BMI160-FC (sơ đồ, bố trí chân, ghi chú phần cứng cho firmware) — https://github.com/kappyphm/Prototype-F103_BMI160-FC | Chuẩn mực cho ràng buộc phần cứng |
| [2] | Bosch BMI160 datasheet (cấu hình SPI, thanh ghi, giới hạn 10 MHz) | Chuẩn mực kỹ thuật cảm biến |
| [3] | FAA, *Pilot's Handbook of Aeronautical Knowledge* | Nguồn thuật ngữ hàng không (tham khảo) |

## 2. Mô tả tổng quan

### 2.1 Bối cảnh sản phẩm

```
Bộ phát TX ──(radio)──▶ Bộ thu RX ──iBus──▶ USART3 ┌──────────────────┐
                                                    │  Firmware FC     │──▶ ESC ──▶ Động cơ
BMI160 ◀──SPI1 polling── STM32F103CB ◀─────────────┤  (tài liệu này)  │──▶ Servo (4 kênh)
USART1: nạp firmware (ROM bootloader qua BOOT0)     │                  │──▶ LED PB1
SWD (ST-Link): nạp/debug khi phát triển             └──────────────────┘
```

### 2.2 Ràng buộc phần cứng (HW)

| ID | Ràng buộc |
|---|---|
| HW-01 | MCU STM32F103CB (LQFP-48, thạch anh ngoài 8 MHz) — 128 KB flash, 20 KB RAM; là mục tiêu build và cấu hình chính |
| HW-02 | IMU Bosch BMI160 giao tiếp SPI1 4 dây (SCK=PA5, MISO=PA6, MOSI=PA7, CS=PB0), tối đa 10 MHz; chân INT1/INT2 không nối nên dữ liệu phải poll |
| HW-03 | BMI160 khởi động ở chế độ I2C; firmware phải chuyển sang SPI bằng cạnh lên CS (đọc giả lập chỉ số `0x7F`) hoặc đặt bit `spi_en` trong NV_CONF trước khi giao tiếp thật |
| HW-04 | 6 kênh PWM: M1=PB4/TIM3_CH1, M2=PB5/TIM3_CH2, S1=PB6/TIM4_CH1, S2=PB7/TIM4_CH2, S3=PB8/TIM4_CH3, S4=PB9/TIM4_CH4 |
| HW-05 | PB4 mặc định là NJTRST; để dùng M1/TIM3_CH1 firmware phải tắt JTAG và giữ SWD |
| HW-06 | USART1 (PA9/PA10, header J2) chuyên dụng nạp firmware; USART3 (PB10/PB11, header J3 đánh nhãn "UART2") chuyên dụng cho bộ thu RC |
| HW-07 | USART1/USART3 không đảo tín hiệu trong phần cứng; SBUS (tín hiệu đảo) cần mạch đảo ngoài |
| HW-08 | LED trạng thái D2 ở PB1, active-low; LED nguồn D1 nối trực tiếp 3V3, không điều khiển bằng firmware |
| HW-09 | Nạp chương trình qua ROM bootloader (giữ nút BOOT0 khi cấp nguồn/reset) hoặc SWD qua 2 testpad mặt dưới |
| HW-10 | Nguồn 5 V qua header hoặc JST-SH, ổn áp AP2112K-3.3 (600 mA); không có bảo vệ ngược cực/cầu chì/TVS — không cấp đồng thời nhiều nguồn 5 V |

### 2.3 Giả định và phụ thuộc

- Board được lắp phẳng cố định trên thân máy bay; người dùng đặt hướng mũi
  và tư thế lắp thường/lật ngược phù hợp rồi khai báo tham số tương ứng
  (xem REQ-045…REQ-048).
- Lúc cấp nguồn để hiệu chỉnh, máy bay đứng yên và đặt phẳng.
- Giá trị kênh iBus chuẩn 1000–2000 µs, tâm 1500 µs (REQ-003); phải kiểm
  chứng lại với bộ thu thực tế trên bàn test.
- Không có la bàn và áp kế: heading tuyệt đối và độ cao không tồn tại trong
  firmware V1 (REQ-054, REQ-033).

### 2.4 Quyết định thiết kế đã chốt (DEC)

| ID | Quyết định | Nội dung | Triển khai tại |
|---|---|---|---|
| DEC-01 | Toolchain | PlatformIO + framework CMSIS bare-metal trên STM32F103CB | REQ-065 |
| DEC-02 | Cơ chế cấu hình V1 | Biên dịch bằng `#define`; chưa có configurator/CLI/lưu flash | REQ-063 |
| DEC-03 | Giao thức RC | iBus trước; SBUS/ELRS sau; ELRS dùng CRSF hay SBUS chưa chốt | REQ-001, REQ-002 |
| DEC-04 | Phân vai UART | USART1 chỉ nạp firmware; USART3 chỉ nối bộ thu RC | HW-06 |
| DEC-05 | Ánh xạ kênh | Gán kênh theo số kênh của bộ thu xuất ra, cấu hình bằng define; không phụ thuộc bố trí switch của bộ phát | REQ-004 |
| DEC-06 | Chế độ bay | CH6 là công tắc tổng Manual/Auto; CH7 (3 nấc) chọn Acro/Angle/Horizon khi ở Auto | REQ-009 |
| DEC-07 | HandLaunch | CH8 chỉ bật chức năng (chỉ ở Auto); kích hoạt bằng Arm + phát hiện gia tốc ném; latch một lần/chu kỳ Arm | REQ-023…REQ-029 |
| DEC-08 | Failsafe Glide | Cắt ga về 0, roll giữ phẳng, pitch hơi chúc xuống | REQ-030…REQ-034 |
| DEC-09 | Differential thrust | Lấy từ lệnh yaw sau xử lý | REQ-040 |
| DEC-10 | Lắp đặt IMU | Lắp phẳng cố định; tự hiệu chỉnh lúc khởi động; cấu hình góc xoay và lật ngược bằng define | REQ-044…REQ-050 |
| DEC-11 | Horizon | Trong ±35% tâm cần lái là Angle; đẩy xa hơn chuyển dần sang Acro | REQ-013 |
| DEC-12 | Ước lượng tư thế bay | Madgwick từ accel + gyro, chỉ pitch/roll tuyệt đối; yaw chỉ dùng rate | REQ-052…REQ-056 |
| DEC-13 | Ngữ nghĩa trục yaw | Lái skid/slip bằng yaw-rate, không lái heading như quadcopter FPV; cấm heading-hold | REQ-017, REQ-018 |

## 3. Yêu cầu cụ thể

### 3.1 Đầu vào điều khiển từ xa và ánh xạ kênh

| ID | Yêu cầu | Nguồn | Kiểm chứng |
|---|---|---|---|
| REQ-001 | Firmware phải nhận tín hiệu FlySky iBus qua USART3 ở V1. | DEC-03 | Kiểm thử |
| REQ-002 | Firmware phải tổ chức đầu vào RC dưới dạng các module giao thức độc lập để thêm SBUS (qua mạch đảo ngoài) và ELRS sau mà không sửa logic phía trên. | DEC-03 | Kiểm tra |
| REQ-003 | Parser phải giả định giá trị kênh iBus trong khoảng 1000–2000 µs với tâm 1500 µs, và cho phép hiệu chỉnh bằng define sau khi kiểm chứng với bộ thu thực tế. | DEC-03 | Kiểm thử |
| REQ-004 | Firmware phải cho phép gán số kênh vật lý của bộ thu cho từng chức năng logic bằng define, với mặc định: CH1=Throttle, CH2=Pitch, CH3=Roll, CH4=Yaw, CH5=Arm, CH6=Manual/Auto, CH7=chọn chế độ Auto, CH8=HandLaunch (Phụ lục B). | DEC-05 | Kiểm thử, Kiểm tra |
| REQ-005 | Ngưỡng phân biệt công tắc 2 nấc và ngưỡng chia vùng công tắc 3 nấc phải cấu hình bằng define. | DEC-05 | Kiểm tra |
| REQ-006 | Firmware phải chuẩn hoá kênh logic về [-1, +1] cho pitch/roll/yaw và [0, 1] cho throttle, với deadband quanh tâm cấu hình bằng define. | — | Kiểm thử |
| REQ-007 | Firmware phải phát hiện mất tín hiệu RC khi không nhận được frame hợp lệ liên tục quá thời gian timeout cấu hình được (mặc định 200 ms, Phụ lục B) và kích hoạt Failsafe Glide (REQ-030). | DEC-08 | Kiểm thử |
| REQ-008 | Firmware chỉ được khôi phục điều khiển sau mất sóng khi đã nhận đủ số frame hợp lệ liên tiếp cấu hình được (hysteresis) để tránh chập chờn ở rìa vùng phủ sóng. | DEC-08 | Kiểm thử |

### 3.2 Chế độ bay

Điều kiện chuyển chế độ do CH6/CH7 quyết định; Failsafe thắng mọi lựa chọn
chế độ (REQ-030, REQ-035).

| Chế độ | Điều kiện chọn | Hành vi |
|---|---|---|
| Manual | CH6 ở mức Manual | Đi thẳng từ cần lái qua mixer, không PID, không tự cân bằng |
| Acro | CH6=Auto và CH7 ở vị trí thấp | Ổn định tốc độ góc bằng PID con quay hồi chuyển trên roll/pitch/yaw; cần lái ra lệnh tốc độ quay |
| Angle | CH6=Auto và CH7 ở vị trí trung bình | Giữ phẳng theo trọng lực: roll/pitch từ Madgwick (mục 3.7) làm PID giữ thân phẳng khi cần lái ở tâm; đẩy cần lái là nghiêng thân theo góc lệnh tỉ lệ với độ lệch |
| Horizon | CH6=Auto và CH7 ở vị trí cao | Lai Angle/Acro: trong ±35% tâm cần lái hành vi như Angle, vượt ngưỡng trộn dần sang Acro (REQ-013) |

| ID | Yêu cầu | Nguồn | Kiểm chứng |
|---|---|---|---|
| REQ-009 | Firmware phải chọn chế độ bay theo CH6 (công tắc tổng Manual/Auto) và CH7 (3 nấc: thấp=Acro, trung bình=Angle, cao=Horizon), đúng bảng trên. | DEC-06 | Kiểm thử |
| REQ-010 | Ở Manual, firmware không được áp PID hay tự cân bằng; đầu ra phải đi thẳng từ cần lái (sau chuẩn hoá và mixer). | DEC-06 | Kiểm thử |
| REQ-011 | Ở Acro, firmware phải ổn định tốc độ góc bằng PID theo tín hiệu con quay trên cả ba trục, với cần lái ra lệnh tốc độ quay. | — | Kiểm thử |
| REQ-012 | Ở Angle, firmware phải giữ thân phẳng theo trọng lực khi cần lái ở tâm, và nghiêng thân theo góc lệnh tỉ lệ với độ lệch cần lái khi đẩy cần. | DEC-12 | Kiểm thử, Biểu diễn |
| REQ-013 | Ở Horizon, firmware phải hành vi như Angle trong vùng ±35% độ lệch cần lái (ngưỡng cấu hình được) và trộn dần sang Acro khi vượt ngưỡng. | DEC-11 | Kiểm thử |
| REQ-014 | Khi chuyển giữa các chế độ, firmware không được tạo bước nhảy xung servo vượt quá một bước tối đa cấu hình được trong một chu kỳ điều khiển. | — | Kiểm thử |
| REQ-015 | Acro/Angle/Horizon phải dùng chung một lõi PID tốc độ góc; Angle/Horizon chỉ cộng vòng tư thế ngoài cho roll/pitch. | — | Kiểm tra |
| REQ-016 | Hệ số PID phải cấu hình riêng cho từng trục roll/pitch/yaw bằng define. | — | Kiểm tra |
| REQ-017 | Ở mọi chế độ, đầu ra yaw phải được xử lý như lệnh tốc độ góc quay quanh trục đứng thân (yaw-rate) cho skid/slip: Manual đi thẳng qua mixer; Acro/Angle/Horizon dùng PID tốc độ góc giữ yaw-rate theo cần lái, cần lái ở tâm thì dập yaw-rate về 0. | DEC-13 | Kiểm thử |
| REQ-018 | Firmware không được lưu, so sánh hay kéo mũi máy bay về bất kỳ heading nào; xoay thân quanh trục đứng không được sinh phản ứng tự trả mũi về hướng cũ. | DEC-13 | Kiểm thử, Biểu diễn |

> Giải thích thông tin (không phải yêu cầu): hướng mũi thực tế quyết định
> bởi bank (roll) và quỹ đạo bay; rudder chỉ chỉnh skid/slip và phối hợp
> khi quay vòng. Đây là điểm khác biệt cốt lõi so với điều khiển yaw trên
> quadcopter FPV.

### 3.3 Arm

| ID | Yêu cầu | Nguồn | Kiểm chứng |
|---|---|---|---|
| REQ-019 | Motor chỉ được quay theo lệnh khi công tắc Arm (CH5) bật và throttle ≤ 5%. | — | Kiểm thử |
| REQ-020 | Khi chưa arm, firmware phải xuất xung tối thiểu 1000 µs cho mọi kênh motor. | — | Kiểm thử |
| REQ-021 | Khi chưa arm: ở Manual, servo phải hoạt động theo cần lái để thử bề mặt trên bàn; ở Auto, servo phải giữ bề mặt ở vị trí trung lập theo mặt phẳng đã hiệu chỉnh. | — | Biểu diễn |
| REQ-022 | Hạ công tắc Arm ở bất kỳ thời điểm nào phải cắt motor về mức tối thiểu ngay. | — | Kiểm thử |

### 3.4 HandLaunch

| ID | Yêu cầu | Nguồn | Kiểm chứng |
|---|---|---|---|
| REQ-023 | CH8 trên ngưỡng 1500 µs (ON) chỉ bật chức năng HandLaunch và chỉ có hiệu lực khi CH6 ở Auto; ở Manual firmware phải bỏ qua CH8. | DEC-07 | Kiểm thử |
| REQ-024 | Khi đã arm trong lúc chức năng HandLaunch bật, firmware phải vào trạng thái chờ ném với motor ở mức idle tối thiểu 1000 µs và chưa bắt đầu chuỗi phóng. | DEC-07 | Biểu diễn |
| REQ-025 | Khi BMI160 phát hiện gia tốc ném trong trạng thái chờ, firmware phải bắt đầu chuỗi phóng: giữ roll/pitch phẳng bằng vòng Angle, dập yaw-rate về 0, throttle ở mức phóng 100%. | DEC-07 | Kiểm thử, Biểu diễn |
| REQ-026 | Ngưỡng và tiêu chí phát hiện gia tốc ném phải cấu hình bằng define và không được kích hoạt giả khi cầm/bê/đặt máy bay. | DEC-07 | Kiểm thử |
| REQ-027 | Hết thời gian phóng (timer, mặc định 4 giây — Phụ lục B), firmware phải kết thúc HandLaunch và trả điều khiển về chế độ Auto đang chọn theo CH7, kể cả khi CH8 còn ON. | DEC-07 | Kiểm thử |
| REQ-028 | Mỗi chu kỳ Arm chỉ được phóng một lần; chốt nhớ (latch) chỉ được xóa khi hạ Arm. Muốn phóng lại phải hạ Arm, arm lại rồi ném lại. | DEC-07 | Biểu diễn |
| REQ-029 | Firmware phải hủy HandLaunch ngay (kể cả lúc chờ ném lẫn đang phóng) khi: tắt CH8, gạt CH6 sang Manual, hạ Arm, mất sóng RC, hoặc cần lái elevator/aileron vượt ngưỡng hủy cấu hình được. | DEC-07 | Kiểm thử |

### 3.5 Failsafe Glide và thứ tự ưu tiên

| ID | Yêu cầu | Nguồn | Kiểm chứng |
|---|---|---|---|
| REQ-030 | Khi mất tín hiệu RC theo REQ-007, firmware phải kích hoạt Failsafe Glide; Failsafe thắng mọi chế độ bay và HandLaunch. | DEC-08 | Kiểm thử |
| REQ-031 | Trong Failsafe Glide, firmware phải cắt throttle về 0, giữ roll phẳng bằng vòng Angle và đặt lệnh pitch chúc xuống −5° (giá trị define mặc định, Phụ lục B). | DEC-08 | Kiểm thử |
| REQ-032 | Trong Failsafe Glide, firmware phải dập yaw-rate về 0 và không được kéo mũi về heading nào hay tự quẹo vòng tròn. | DEC-08 | Kiểm thử |
| REQ-033 | Trong Failsafe Glide, firmware phải duy trì đường lượn cho tới khi tín hiệu RC hợp lệ trở lại theo REQ-008, vì không có áp kế nên không phát hiện độ cao hay chạm đất. | DEC-08 | Phân tích, Kiểm thử |
| REQ-034 | Khi thoát Failsafe, firmware phải trả điều khiển về chế độ đang chọn và cho throttle tăng lại theo cần lái mà không giật. | DEC-08 | Kiểm thử |
| REQ-035 | Khi xung đột, firmware phải áp thứ tự ưu tiên: (1) chưa arm — motor tối thiểu; (2) mất sóng — Failsafe Glide; (3) HandLaunch đang chạy/chờ ném; (4) chế độ bình thường theo CH6/CH7. | — | Kiểm thử |

### 3.6 Mixer và chế độ twin

| Profile | Motor một động cơ | Motor twin | S1 | S2 | S3 | S4 |
|---|---|---|---|---|---|---|
| Trainer | M1 | M1=trái, M2=phải | Aileron trái | Aileron phải | Elevator | Rudder |
| Elevon | M1 | M1=trái, M2=phải | Elevon trái | Elevon phải | Không dùng | Không dùng |
| Vtail | M1 | M1=trái, M2=phải | Ruddervator trái | Ruddervator phải | Không dùng | Không dùng |

| ID | Yêu cầu | Nguồn | Kiểm chứng |
|---|---|---|---|
| REQ-036 | Việc chọn profile và bật/tắt twin phải là một cài đặt duy nhất cấu hình bằng define lúc biên dịch (VD `MIXER_PROFILE` + `TWIN_MOTOR`). | DEC-02 | Kiểm tra |
| REQ-037 | Firmware phải phát bề mặt đúng bảng profile trên cho từng chế độ một động cơ và twin. | — | Biểu diễn, Kiểm thử |
| REQ-038 | Elevon phải trộn lệnh pitch/roll vào hai elevon; Vtail phải trộn lệnh pitch/yaw vào hai ruddervator; Trainer phát thẳng từng bề mặt. | — | Kiểm thử |
| REQ-039 | Ở profile elevon một động cơ, firmware không được phát lệnh yaw ra bề mặt nào (không có bề mặt yaw). | — | Kiểm tra |
| REQ-040 | Khi bật twin, firmware phải cộng/trừ đối xứng một lượng chênh suy ra từ lệnh yaw sau xử lý (rudder stick qua deadband/expo ở Manual; đầu ra yaw của bộ điều khiển ở Auto) vào hai motor quanh lệnh throttle. | DEC-09 | Kiểm thử |
| REQ-041 | Lượng chênh tối đa của twin phải là tham số phần trăm cấu hình bằng define; công suất từng motor phải kẹp trong [0%, 100%] và phần vượt bị cắt mà không bù trừ sang motor còn lại. | DEC-09 | Kiểm thử, Phân tích |
| REQ-042 | Differential thrust chỉ tạo moment yaw cho skid/slip và yaw-rate; firmware không được dùng nó để lái hay giữ heading. | DEC-09, DEC-13 | Kiểm thử |
| REQ-043 | Mỗi bề mặt đầu ra phải có cờ đảo chiều cấu hình bằng define. | — | Biểu diễn |

### 3.7 IMU, lắp đặt và ước lượng tư thế

| ID | Yêu cầu | Nguồn | Kiểm chứng |
|---|---|---|---|
| REQ-044 | Board phải được lắp phẳng cố định; hệ trục máy bay quy ước sau biến đổi: X hướng mũi, Y sang phải, Z hướng lên trên. | DEC-10 | Kiểm tra |
| REQ-045 | Góc xoay lắp đặt của board quanh trục đứng phải cấu hình bằng define `BOARD_MOUNT_YAW` (mặc định 0°, các giá trị 90°/180°/270°). | DEC-10 | Kiểm tra, Kiểm thử |
| REQ-046 | Tư thế thường/lật ngược của board phải cấu hình bằng define `BOARD_MOUNT_FLIP` (0=thường, 1=lật ngược); mọi tổ hợp yaw × flip (8 tư thế lắp phẳng) phải hoạt động. | DEC-10 | Kiểm thử |
| REQ-047 | Firmware phải biến đổi accel/gyro thô về hệ trục máy bay theo REQ-045/REQ-046 trước khi đưa vào bộ lọc Madgwick và vòng điều khiển. | DEC-10 | Kiểm thử |
| REQ-048 | Người dùng phải đặt board theo chiều mũi và tư thế dự định (đối chiếu silkscreen) rồi đặt `BOARD_MOUNT_YAW`/`BOARD_MOUNT_FLIP` tương ứng trong file cấu hình. | DEC-10 | Kiểm tra |
| REQ-049 | Lúc khởi động, firmware phải tự hiệu chỉnh độ lệch gyro (bias) trong 1–2 giây đầu khi máy bay đứng yên. | DEC-10 | Biểu diễn |
| REQ-050 | Lúc khởi động, firmware phải lấy vector accel làm tham chiếu mặt phẳng đất trời; máy bay phải đặt phẳng lúc cấp nguồn cho lần hiệu chỉnh này. | DEC-10 | Biểu diễn |
| REQ-051 | Firmware phải đọc BMI160 bằng polling qua SPI ở nhịp vòng lặp điều khiển; cấu hình ODR/bộ lọc và nhịp vòng lặp phải tính đến giới hạn SPI 10 MHz và tài nguyên STM32F103CB. | HW-02 | Kiểm tra, Phân tích |
| REQ-052 | Firmware phải ước lượng roll/pitch bằng bộ lọc Madgwick 6DOF từ accel + gyro; không dùng bộ lọc bù (complementary) hay Mahony ở V1. | DEC-12 | Kiểm thử, Phân tích |
| REQ-053 | Chỉ roll/pitch tham chiếu trọng lực mới được dùng làm tư thế tuyệt đối cho Angle, Horizon, HandLaunch và Failsafe. | DEC-12 | Kiểm thử |
| REQ-054 | Thành phần yaw của quaternion Madgwick không được dùng làm heading tuyệt đối ở bất kỳ chế độ nào. | DEC-12 | Kiểm tra |
| REQ-055 | Hệ số beta của Madgwick phải cấu hình bằng define; giá trị khởi tạo của bộ lọc phải lấy từ accel lúc khởi động theo REQ-050. | DEC-12 | Kiểm tra |
| REQ-056 | Trục yaw chỉ được dùng yaw-rate quanh trục thân từ gyro làm tín hiệu điều khiển/dập dao động, và không được tích phân yaw-rate thành góc heading để điều khiển. | DEC-12, DEC-13 | Kiểm thử |
| REQ-057 | Nếu đọc BMI160 thất bại lúc khởi động, firmware phải giữ motor ở mức tối thiểu, cấm arm và báo lỗi bằng LED theo REQ-062. | — | Kiểm thử |

### 3.8 Đầu ra PWM và LED trạng thái

| Kênh | Vai trò | Tần số | Xung |
|---|---|---|---|
| M1, M2 | Điều khiển tốc độ động cơ (ESC) | 50 Hz | 1000–2000 µs (1000 µs = ga 0%) |
| S1–S4 | Servo bề mặt | 50 Hz | 1000–2000 µs (tâm 1500 µs) |

| ID | Yêu cầu | Nguồn | Kiểm chứng |
|---|---|---|---|
| REQ-058 | Firmware phải phát xung 50 Hz, 1000–2000 µs cho kênh motor M1/M2. | HW-04 | Kiểm thử |
| REQ-059 | Firmware phải phát xung 50 Hz, 1000–2000 µs với tâm 1500 µs cho kênh servo S1–S4. | HW-04 | Kiểm thử |
| REQ-060 | Ở chế độ một động cơ, M2 phải giữ xung 1000 µs; ở elevon/vtail, S3/S4 phải giữ xung trung lập 1500 µs. | — | Kiểm thử |
| REQ-061 | Firmware phải hỗ trợ giới hạn đầu servo theo từng kênh và hiệu chỉnh tâm bằng độ lệch (offset) kết hợp cờ đảo chiều (REQ-043), cấu hình bằng define. | — | Kiểm thử |
| REQ-062 | Firmware phải điều khiển LED PB1 active-low theo trạng thái: nháy nhanh = đang khởi động/hiệu chỉnh; sáng đặc = sẵn sàng chờ Arm; nháy đôi = đã Arm; nháy riêng = HandLaunch đang chạy; nháy chậm = Failsafe; nháy kiểu SOS = lỗi nghiêm trọng. | HW-08 | Biểu diễn |

### 3.9 Cấu hình, xây dựng và nạp chương trình

| ID | Yêu cầu | Nguồn | Kiểm chứng |
|---|---|---|---|
| REQ-063 | Mọi tham số người dùng phải nằm tập trung tại một file cấu hình `#define`; đổi tham số không được sửa logic. | DEC-02 | Kiểm tra |
| REQ-064 | Giá trị mặc định của mọi tham số (Phụ lục B) phải an toàn cho máy bay trainer nhỏ khi kiểm tra trên bàn. | — | Kiểm tra, Biểu diễn |
| REQ-065 | Firmware phải được xây dựng bằng PlatformIO + CMSIS bare-metal cho board đích `genericSTM32F103CB` (không dùng RTOS ở V1). | DEC-01, HW-01 | Kiểm tra |
| REQ-066 | Firmware phải nạp được qua ROM bootloader trên USART1 (giữ BOOT0 khi cấp nguồn/reset) hoặc SWD qua ST-Link. | HW-09 | Biểu diễn |

## 4. Kiểm chứng và nghiệm thu

| ID | Tiêu chí | Phạm vi REQ | Phương pháp |
|---|---|---|---|
| VER-01 | Mốc bring-up: LED nháy đúng mẫu khởi động; đọc được ID và dữ liệu BMI160 hợp lý qua debugger; servo S1 và motor M2 chạy theo xung kiểm tra và dừng ngay khi hạ lệnh. Tháo propeller khi test motor trên bàn. | HW-01…HW-10, REQ-051, REQ-057…REQ-060, REQ-062, REQ-065, REQ-066 | Kiểm thử, Biểu diễn |
| VER-02 | Mốc iBus: 4 kênh chính và 4 kênh phụ nhận đúng; Arm/cancel motor bằng CH5; chuyển Manual/Auto bằng CH6; bề mặt đúng chiều theo cờ đảo chiều. | REQ-001…REQ-010, REQ-019…REQ-022, REQ-037, REQ-038, REQ-043 | Kiểm thử |
| VER-03 | Mốc Angle: nghiêng board trái/phải/chúi xuống thì servo chống nghiêng đúng hướng; đặt phẳng thì về trung lập; xoay quanh trục đứng không tự kéo về hướng cũ; rudder tạo skid/yaw-rate hoặc lệch ga twin đúng dấu. | REQ-011…REQ-018, REQ-044…REQ-056 | Kiểm thử, Biểu diễn |
| VER-04 | Mốc hoàn thiện: CH8 ở Manual không kích hoạt; arm không mô phỏng ném thì không phóng, mô phỏng gia tốc ném mới kích hoạt rồi tự trả điều khiển sau timer, tắt CH8 giữa chừng hủy được; rút bộ thu khi đang arm thì motor cắt và cánh phẳng lượn xuống; twin lệch ga đúng dấu và bị kẹp giới hạn. | REQ-023…REQ-042, REQ-061, REQ-062 | Kiểm thử |

## 5. Phụ lục

Các phụ lục là thành phần của tài liệu này, được tách thành file riêng trong
cùng thư mục `requirement/`:

| Phụ lục | File | Nội dung |
|---|---|---|
| A | `APPENDIX-A_TRACEABILITY_MATRIX.md` | Bảng truy vết DEC/HW/REQ ↔ VER, kèm ánh xạ mã cũ trước chuẩn hoá |
| B | `APPENDIX-B_PARAMETER_DEFAULTS.md` | Bảng tham số/define và giá trị mặc định |
| C | `APPENDIX-C_TERMINOLOGY_GLOSSARY.md` | Thuật ngữ, từ viết tắt và nguồn định nghĩa |
| D | `APPENDIX-D_IMPLEMENTATION_ROADMAP.md` | Lộ trình triển khai và tình trạng bench test (thông tin, không phải yêu cầu) |

---
*Hết thân tài liệu FC-FW-SRS-001 V1.0.0.*
