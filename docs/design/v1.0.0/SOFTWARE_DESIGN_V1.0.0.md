# Tài liệu thiết kế phần mềm firmware Flight Controller — FC-FW-SDD-001

| Mục | Nội dung |
|---|---|
| Mã tài liệu | FC-FW-SDD-001 |
| Phiên bản | 1.0.1 |
| Ngày lập | 2026-12-19 |
| Trạng thái | Bản thiết kế cơ sở cho firmware V1 (đã errata trước khi viết mã) |
| Căn cứ | FC-FW-SRS-001 V1.0.0 (đặc tả yêu cầu đã chốt) |
| Áp dụng cho | Firmware cho board Prototype-F103_BMI160-FC chạy STM32F103CB + BMI160 |

| Phiên bản | Ngày | Mô tả thay đổi |
|---|---|---|
| 1.0.0 | 2026-12-19 | Phát hành bản thiết kế cơ sở. |
| 1.0.1 | 2026-12-19 | Errata trước khi viết mã: bổ sung khởi tạo clock 72 MHz; chốt hệ trục thân phải tay và bảng dấu; sửa remap TIM3/AFIO; sửa công thức checksum iBus kèm frame mẫu; bổ sung trình tự khởi tạo BMI160 và ngữ nghĩa lỗi đọc; sửa slew-limit theo frame PWM và miễn đường cắt motor; sửa tích phân PID giữ phần dư; thêm cổng chất lượng hiệu chuẩn gyro; định nghĩa lại hành vi FAULT và sửa truy vết §11. |

Tài liệu này mô tả thiết kế phần mềm của firmware flight controller thuộc dự
án này: cấu trúc module, hợp đồng dữ liệu, thuật toán điều khiển, máy trạng
thái và các giá trị tham số chốt ở giai đoạn thiết kế. Mọi quyết định trong
tài liệu đều suy ra từ đặc tả yêu cầu FC-FW-SRS-001 và đặc điểm phần cứng
của board đích.

---

## 1. Giới thiệu

### 1.1 Mục đích

Tài liệu này là cơ sở trực tiếp cho việc viết mã nguồn firmware V1. Tài
liệu chốt các vấn đề sau:

- Kiến trúc tổng quát và vòng lặp điều khiển.
- Tổ chức thư mục, trách nhiệm từng module và ranh giới phụ thuộc.
- Hợp đồng dữ liệu giữa các module.
- Thuật toán: chuẩn hoá tín hiệu RC, ước lượng tư thế, PID số nguyên, cascade
  Angle, trộn Horizon, HandLaunch, Failsafe Glide, mixer và ánh xạ đầu ra.
- Bảng máy trạng thái theo thứ tự ưu tiên của REQ-035.
- Giá trị cụ thể cho các tham số mà Phụ lục B của đặc tả để mở ở giai đoạn
  thiết kế.
- Kế hoạch kiểm thử trên host và trên phần cứng thật.

### 1.2 Tài liệu liên quan

| Mã | Tài liệu |
|---|---|
| [FC-SRS] | FC-FW-SRS-001 V1.0.0 — đặc tả yêu cầu phần mềm firmware |
| [PLAT] | `platformio.ini` của dự án — cấu hình build cho board `genericSTM32F103CB` |

Các thuật ngữ dùng trong tài liệu này tuân theo Phụ lục C của FC-FW-SRS-001.
Đơn vị dùng trong thiết kế: µs, ms, độ (°), °/s, g; dải số viết dạng "a–b".

### 1.3 Quy ước đọc tài liệu

- Mã định danh trong tài liệu (tên hàm, kiểu, hằng số) viết bằng tiếng Anh,
  đúng dạng sẽ dùng trong mã nguồn (mục 5).
- Các giá trị số ghi kèm đơn vị; giá trị "điểm khởi đầu để bench" là giá trị
  khởi tạo cho kiểm thử trên bàn, được phép tinh chỉnh khi bay thử và ghi lại
  kết quả vào bảng cấu hình.
- Tham chiếu yêu cầu dùng mã `REQ-…`, `HW-…`, `VER-…` của FC-FW-SRS-001.

### 1.4 Thuật ngữ và viết tắt dùng trong tài liệu này

| Thuật ngữ/viết tắt | Ý nghĩa áp dụng trong tài liệu |
|---|---|
| Arm / chốt arm | Trạng thái cho phép motor quay theo lệnh, được đặt bởi công tắc Arm kết hợp throttle thấp và bị xoá ngay khi hạ công tắc |
| Latch | Cờ nhớ trạng thái (vd đã phóng HandLaunch trong chu kỳ Arm hiện tại), chỉ xoá theo điều kiện định nghĩa |
| Deadband | Vùng giá trị cần lái quanh tâm bị ép về 0 trước khi tuyến tính hoá lại ra toàn dải |
| Permille | Thang chuẩn hoá nguyên: cần lái −1000..1000, throttle 0..1000 |
| Centi-°/s | Tốc độ góc kiểu nguyên, độ/giây nhân 100 |
| AFIO | Ngoại vi ánh xạ chân và cấu hình debug port trên STM32F103 (thanh ghi `MAPR`) |
| CCR | Thanh ghi so sánh của timer, quyết định độ rộng xung PWM |
| Preload | Cơ chế nạp giá trị CCR vào thanh ghi hoạt động tại sự kiện cập nhật của timer |
| RCC / APB1 / APB2 | Cây clock ngoại vi: bộ điều khiển reset-clock và hai nhánh bus ngoại vi |
| HSE / PLL | Thạch anh ngoài 8 MHz của board / vòng khoá tần số nâng SYSCLK |
| ISR | Trình phục vụ ngắt |
| UEV | Sự kiện cập nhật của timer (tràn bộ đếm), mốc chuyển giá trị preload |

## 2. Kiến trúc tổng quan

### 2.1 Nguyên tắc kiến trúc

1. **Một vòng lặp chính (superloop) 400 Hz, không hệ điều hành** (REQ-065).
   Nhịp vòng lặp là hằng số thiết kế vì PID dùng số nguyên không chia cho
   `dt` (mục 6.8); đổi nhịp vòng lặp là đổi ý nghĩa của gain.
2. **Ba tầng phụ thuộc một chiều:** `main` → `flight` (logic bay) →
   `drivers` (thao tác phần cứng). Module ở tầng `flight` không bao giờ chạm
   trực tiếp thanh ghi; mọi truy cập phần cứng đi qua hàm của `drivers`.
3. **Mỗi driver sở hữu trọn vẹn ngoại vi của thiết bị mình điều khiển**
   (SPI1 cho IMU, USART3 cho bộ thu, TIM3 cho motor, TIM4 cho servo). Board
   đích cố định nên không tách thêm một tầng truy cập ngoại vi dùng chung.
4. **Hợp đồng theo thiết bị:** IMU và bộ thu RC truy cập qua giao diện hàm
   chung (`imu_*`, `rc_*`); mỗi thiết bị cụ thể có một file triển khai duy
   nhất được biên dịch. Thêm thiết bị/giao thức mới chỉ thêm file triển khai
   mới, không sửa logic phía trên (REQ-002).
5. **Không cấp phát động:** toàn bộ trạng thái nằm trong các struct do
   `main` sở hữu tĩnh và truyền xuống; không dùng `malloc`.
6. **Không chặn:** không có hàm chờ có điều kiện dừng; mọi chờ đợi đều là so
   sánh mốc thời gian trong vòng lặp. Ngắt chỉ làm hai việc ngắn: nạp byte
   USART3 vào vòng đệm và tăng bộ đếm thời gian hệ thống.

### 2.2 Sơ đồ luồng dữ liệu trong một chu kỳ điều khiển

```
USART3 ──IRQ──▶ vòng đệm ──▶ rc_poll() ──▶ pilot_input_update()
                                      │        (map kênh, chuẩn hoá, deadband,
                                      │         decode switch, link-loss)
                                      ▼
BMI160 ◀─SPI── imu_read() ──▶ attitude_update() ──▶ roll/pitch/gyro (tầng flight)
                                      │
        pilot_demands + attitude ─────┴──▶ flight_control_step()
                                                │  ưu tiên trạng thái, cascade PID,
                                                │  HandLaunch, Failsafe, slew limit
                                                ▼
                                     control_demands (permille)
                                                ▼
                                     mixer_apply() ──▶ motor/servo (permille)
                                                ▼
                                     output_map_apply() ──▶ xung µs
                                                ▼
                               motor_set_us() / servo_set_us() ──▶ TIM3/TIM4
```

LED trạng thái được cập nhật từ trạng thái hiệu lực của chu kỳ.

### 2.3 Nhịp và ngân sách thời gian

| Nhịp | Giá trị | Căn cứ |
|---|---|---|
| Vòng lặp điều khiển | 400 Hz (chu kỳ 2500 µs) | Chốt theo mục 1.1; đủ nhanh cho động học thân cánh bằng trainer và phát hiện ném, còn dư địa CPU lớn trên F103CB |
| ODR BMI160 | 800 Hz | Gấp đôi nhịp loop để mỗi lần poll gần như luôn có mẫu mới (chân INT không nối, HW-02); ODR phải ≥ nhịp loop để tránh đọc trùng mẫu làm sai D-on-measurement |
| Tần số PWM đầu ra | 50 Hz (TIM3/TIM4 cấu hình phần cứng) | REQ-058, REQ-059 |
| Frame RC | Bất đồng bộ theo bộ thu; parse trong khoảng rảnh giữa các chu kỳ | Mục 6.4 |

SPI1 tới BMI160 chạy ở tần số ≤ 10 MHz (HW-02); cấu hình thực tế 9 MHz
(72 MHz / 8). Đọc burst một mẫu (accel + gyro) tốn ước lượng 15–30 µs. Chi
phí Madgwick soft-float là hạng mục lớn nhất và phải đo thực tế ở mốc
`VER-01`; mục tiêu thiết kế là toàn bộ công việc một chu kỳ chiếm dưới 50%
chu kỳ 2500 µs trong trường hợp xấu nhất. `main` đếm số chu kỳ trễ hạn
(overrun) phục vụ phép đo này (mục 6.1).

### 2.4 Khởi tạo clock hệ thống 72 MHz (bắt buộc, làm đầu tiên)

Toàn bộ ngân sách thời gian mục 2.3, reload SysTick và tần số SPI đều giả
định SYSCLK = 72 MHz. Hàm khởi tạo framework mặc định chỉ cấu hình bảng
vector và không tự nâng clock, nên firmware tự cấu hình clock trước mọi
driver khác. Hàm `board_clock_init()` nội bộ trong `main.c` thực hiện đúng
trình tự:

1. Bật HSE (thạch anh ngoài 8 MHz, HW-01) và chờ cờ HSERDY với timeout có
   giới hạn. HSE không khởi động được → vào đường lỗi khởi động: bật clock
   GPIOB, cấu hình PB1 làm LED đầu ra và nháy mẫu SOS vô hạn, không khởi
   tạo các driver còn lại (motor không được cấp xung).
2. Cấu hình Flash với 2 wait-state và bật prefetch **trước** khi nâng
   SYSCLK vượt 48 MHz.
3. Đặt bộ chia: AHB ÷1 (72 MHz), APB1 ÷2 (36 MHz), APB2 ÷1 (72 MHz) — lưu ý
   khi APB1 dùng bộ chia khác 1, clock timer trên APB1 tự nhân đôi thành
   72 MHz (áp dụng cho TIM2–TIM4).
4. Chọn PLL lấy nguồn HSE, hệ số nhân ×9 (8 MHz → 72 MHz), bật PLL và chờ
   PLLRDY.
5. Chuyển SYSCLK sang PLL, chờ SWS xác nhận, rồi gán `SystemCoreClock =
   72000000` (hoặc gọi `SystemCoreClockUpdate()`).

Chỉ sau bước này mới gọi `timebase_init()` (reload SysTick suy ra từ
`SystemCoreClock`) và khởi tạo từng driver. Mỗi driver tự bật clock RCC
của ngoại vi mình dùng trong hàm khởi tạo.

## 3. Tổ chức thư mục và module

```
src/
  main.c                      # entry duy nhất: khởi tạo + superloop 400 Hz
  config/
    fc_config.h               # tham số bay do người dùng chỉnh (REQ-063)
    board_config.h            # pin map và cấu hình phần cứng nội bộ
  common/
    fc_types.h                # hợp đồng dữ liệu dùng chung giữa các tầng
    math_utils.h              # clamp và phép toán nhỏ dùng chung (static inline)
  drivers/
    timebase/ timebase.{h,c}  # SysTick 1 ms + nội suy VAL -> đồng hồ µs
    gpio/     gpio.{h,c}      # ghi/đọc chân GPIO mức thấp
    led/      led.{h,c}       # chân LED PB1 (active-low, HW-08)
    motor/    motor.{h,c}     # TIM3 CH1/CH2 -> M1/M2, xung µs cho ESC
    servo/    servo.{h,c}     # TIM4 CH1–CH4 -> S1–S4, xung µs cho servo
    imu/      imu.h           # hợp đồng IMU chung
                imu_bmi160.c  # triển khai cho BMI160 hiện tại (sở hữu SPI1)
    rc/       rc.h            # hợp đồng bộ thu chung
                rc_ibus.c     # triển khai giao thức iBus hiện tại (sở hữu USART3)
  flight/
    pilot_input.{h,c}         # map kênh, chuẩn hoá, decode switch, link-loss
    attitude.{h,c}            # biến đổi trục lắp đặt, hiệu chỉnh bias, gọi madgwick
    madgwick.{h,c}            # bộ lọc Madgwick 6DOF thuần toán
    pidf.{h,c}                # PID số nguyên theo trục
    flight_control.{h,c}      # máy trạng thái, cascade, HandLaunch/Failsafe hợp nhất
    hand_launch.{h,c}         # máy trạng thái phóng tay
    mixer.{h,c}               # hồ sơ trộn bề mặt + differential thrust (twin)
    output_map.{h,c}          # đảo chiều/offset/giới hạn theo kênh -> µs
    led_status.{h,c}          # mẫu nháy LED theo trạng thái (REQ-062)
```

### 3.1 Bảng trách nhiệm module

| Module | Chịu trách nhiệm | Không làm | REQ |
|---|---|---|---|
| `main` | Khởi tạo hệ thống theo thứ tự, chạy superloop 400 Hz, giữ các struct trạng thái | Chứa logic bay | REQ-063…066 |
| `config/fc_config.h` | Mọi tham số bay: ánh xạ kênh, ngưỡng, PID, mixer, mount, LED | Chứa logic | REQ-063 |
| `config/board_config.h` | Pin map, số kênh phần cứng, tần số ngoại vi | Tham số bay | HW-01…10 |
| `common/fc_types.h` | Struct/enum dùng chung: frame RC, demands, attitude, outputs | Thi hành thuật toán | — |
| `drivers/timebase` | Đồng hồ đơn điệu µs từ mốc khởi động | Chính sách lên lịch vòng lặp | REQ-051 |
| `drivers/gpio` | Ghi/đọc mức chân GPIO | Ý nghĩa thiết bị gắn chân | HW-02, HW-08 |
| `drivers/led` | Bật/tắt LED PB1 đúng cực active-low | Quyết định mẫu nháy | REQ-062 |
| `drivers/motor` | Khởi tạo TIM3, phát xung 1000–2000 µs, kẹp biên bảo vệ | Tính ga theo mixer | REQ-058 |
| `drivers/servo` | Khởi tạo TIM4, phát xung 1000–2000 µs, kẹp biên bảo vệ | Đảo chiều/offset (ở `output_map`) | REQ-059, REQ-061 |
| `drivers/imu` | Đọc accel/gyro đã quy đổi đơn vị vật lý theo hệ trục cảm biến | Mount remap, lọc, hiệu chỉnh bias | REQ-051 |
| `drivers/rc` | Nhận byte, phân tích frame giao thức, đóng dấu thời gian frame hợp lệ | Ý nghĩa kênh (ở `pilot_input`) | REQ-001, REQ-002 |
| `flight/pilot_input` | Gán kênh logic, chuẩn hoá/deadband, decode switch, phát hiện mất sóng và khôi phục có trễ hysteresis | Chọn chế độ bay cuối cùng | REQ-003…009 |
| `flight/attitude` | Biến đổi dữ liệu về hệ trục thân phải tay NED, hiệu chỉnh gyro bias có cổng chất lượng, khởi tạo và cấp dữ liệu cho madgwick, xuất roll/pitch/gyro-rate/độ lớn accel | Điều khiển bề mặt | REQ-044…057 |
| `flight/madgwick` | Ước lượng quaternion từ accel+gyro; chỉ xuất roll/pitch | Dùng yaw làm heading | REQ-052…056 |
| `flight/pidf` | Tính một trục điều khiển số nguyên có anti-windup và kẹp đầu ra | Biết ngữ nghĩa trục hay chế độ bay | REQ-011, REQ-015, REQ-016 |
| `flight/flight_control` | Áp thứ tự ưu tiên trạng thái, cascade Angle/Horizon, hợp nhất HandLaunch/Failsafe, giới hạn bước nhảy đầu ra | Trộn bề mặt, phát xung | REQ-009…018, REQ-035 |
| `flight/hand_launch` | Chờ ném, phát hiện gia tốc ném, chuỗi phóng, latch một lần/chu kỳ Arm | Các chế độ bay thường | REQ-023…029 |
| `flight/mixer` | Hồ sơ trainer/elevon/vtail, twin và differential thrust | Đảo chiều/offset kênh | REQ-036…042 |
| `flight/output_map` | Áp cờ đảo chiều, offset tâm, giới hạn xung từng kênh, quy đổi permille → µs, slew-limit theo frame PWM (miễn đường cắt motor khẩn cấp) | Tính lệnh điều khiển | REQ-014, REQ-043, REQ-061 |
| `flight/led_status` | Mẫu nháy không chặn theo trạng thái hiệu lực | Điều khiển LED mức thấp | REQ-062 |

### 3.2 Quy tắc phụ thuộc

- `flight/*.h` chỉ được include `common/fc_types.h`, `common/math_utils.h`
  và header của module `flight` khác. Không include header thanh ghi MCU.
- `drivers/*.h` không include header của `flight`.
- `main.c` là nơi duy nhất chạm cả hai tầng và sở hữu mọi struct trạng thái.

## 4. Hợp đồng dữ liệu dùng chung (`common/fc_types.h`)

Đơn vị của từng trường là một phần của hợp đồng; đổi đơn vị là đổi hợp đồng.

```c
/* Frame RC thô từ driver giao thức: giá trị kênh theo µs của bộ thu,
   kèm mốc thời gian hoàn tất frame hợp lệ gần nhất. */
typedef struct {
    uint16_t channel_us[RC_CHANNEL_COUNT]; /* RC_CHANNEL_COUNT = 14 (iBus) */
    uint32_t frame_counter;                /* tăng mỗi frame hợp lệ mới */
    uint64_t last_valid_us;                /* mốc µs của frame hợp lệ gần nhất */
    bool     has_valid_frame;
} rc_frame_t;

/* Lệnh người lái sau khi decode: permille trừ throttle. */
typedef enum {
    FLIGHT_MODE_MANUAL = 0,
    FLIGHT_MODE_ACRO,
    FLIGHT_MODE_ANGLE,
    FLIGHT_MODE_HORIZON
} flight_mode_t;

typedef struct {
    int32_t throttle_permille;  /* 0..1000 */
    int32_t pitch_permille;     /* -1000..1000, + = yêu cầu mũi lên (kéo cần về phía người lái) */
    int32_t roll_permille;      /* -1000..1000, + = yêu cầu bank phải */
    int32_t yaw_permille;       /* -1000..1000, + = yêu cầu mũi sang phải */
    bool    arm_switch_on;
    bool    handlaunch_switch_on;
    flight_mode_t selected_mode; /* theo CH6/CH7, chưa áp ưu tiên */
    bool    link_ok;             /* còn sóng theo REQ-007/008 */
} pilot_demands_t;

/* Dữ liệu IMU do driver trả: hệ trục cảm biến (x,y,z), đơn vị vật lý. */
typedef struct {
    float accel_m_s2[3];
    float gyro_deg_s[3];
} imu_sample_t;

/* Tư thế sau attitude: hệ trục thân phải tay NED — X mũi / Y phải / Z xuống.
   roll_deg dương = bank phải, pitch_deg dương = mũi lên trên. */
typedef struct {
    float roll_deg;
    float pitch_deg;
    float gyro_deg_s[3];  /* [0] rate roll (bank phải +), [1] rate pitch (mũi lên +),
                             [2] rate yaw (mũi phải +); đã biến đổi trục và trừ bias */
    float accel_mag_g;    /* độ lớn accel, phục vụ phát hiện ném */
    bool  valid;
} attitude_t;

/* Lệnh điều khiển sau PID, trước mixer: permille. */
typedef struct {
    int32_t throttle_permille;  /* 0..1000 */
    int32_t pitch_permille;     /* -1000..1000 */
    int32_t roll_permille;      /* -1000..1000 */
    int32_t yaw_permille;       /* -1000..1000 */
} control_demands_t;

/* Đầu ra sau mixer, trước output_map: permille. */
typedef struct {
    int32_t motor_permille[2];  /* M1, M2: 0..1000 */
    int32_t servo_permille[4];  /* S1..S4: -1000..1000 */
    bool    motor_cut_immediate; /* true khi phải cắt motor ngay (disarm/FAULT/
                                    failsafe cắt ga): output_map bỏ qua slew-limit
                                    cho đường motor ở chu kỳ này */
} mixer_outputs_t;
```

Quy đổi sang xung ở `output_map` (mục 6.12):

- Motor: `us = 1000 + throttle_permille` (permille 0..1000 → 1000..2000 µs).
- Servo: `us = 1500 + servo_permille / 2` (permille -1000..1000 → 1000..2000 µs
  qua tâm 1500 µs).

## 5. Quy ước mã nguồn

Quy ước này áp dụng cho mọi file `.c/.h` trong `src/`:

- **Tên file:** `snake_case` (`pilot_input.c`, `imu_bmi160.c`).
- **Hàm:** `module_verb_noun` (`pidf_update`, `bmi160` không xuất hiện trong
  tên hàm công khai của tầng IMU — hợp đồng dùng tiền tố `imu_`; tên tiền tố
  thiết bị chỉ dùng cho hàm nội bộ `static` trong file triển khai).
- **Kiểu dữ liệu:** hậu tố `_t` (`pidf_t`, `attitude_t`). **Hằng số, giá trị
  enum, `#define` cấu hình:** `UPPER_SNAKE_CASE`.
- **Biến:** `snake_case`; cấm tiền tố kiểu dữ liệu (không Hungarian).
- **Trạng thái module** nằm trong struct thực thể (`pidf_t`, `attitude_t`,
  `hand_launch_t`…); hàm nhận con trỏ thực thể làm tham số đầu. Biến toàn
  cục chỉ được phép trong `main.c` (các thực thể do `main` sở hữu) và bộ đệm
  vòng của driver RC phía dưới ISR.
- **Header:** `#pragma once`; header của module chỉ khai báo giao diện, không
  include header thanh ghi, không định nghĩa biến.
- **Định dạng:** 4 khoảng trắng, ép buộc bằng `.clang-format` đặt ở gốc dự
  án; biên dịch với `-Wall -Wextra`.
- **Lỗi:** hàm khởi tạo/khởi động trả `bool`; không dùng ngoại lệ, không
  `setjmp`, không cấp phát động. Mọi giá trị đầu vào không tin cậy (kênh RC,
  đọc cảm biến) đều được kẹp/gác trước khi dùng.
- **Chú thích và định danh:** tiếng Anh; tài liệu thiết kế và đặc tả dùng
  tiếng Việt.

## 6. Thiết kế chi tiết từng module

### 6.1 `main.c` và vòng lặp chính

Thứ tự khởi tạo: `board_clock_init()` (mục 2.4) → `timebase_init()` →
`gpio_init()` / `led` ở trạng thái tắt
→ `motor_init()`, `servo_init()` (phát xung tối thiểu/trung lập ngay) →
`imu_init()` → `rc_init()`. Nếu `imu_init()` thất bại, firmware vào trạng
thái lỗi nghiêm trọng (mục 9) và không bao giờ arm (REQ-057).

Vòng lặp chính:

```c
uint64_t deadline_us = timebase_now_us() + LOOP_PERIOD_US;
while (1) {
    rc_poll();                        /* việc nhẹ ở khoảng rảnh */
    uint64_t now_us = timebase_now_us();
    if (now_us >= deadline_us) {
        flight_control_step(now_us);  /* toàn bộ công việc một chu kỳ */
        deadline_us += LOOP_PERIOD_US;
        if (now_us >= deadline_us) {
            /* trễ quá một chu kỳ: bỏ chu kỳ lỡ, không chạy bù dồn dập */
            overrun_count++;
            deadline_us = now_us + LOOP_PERIOD_US;
        }
    }
}
```

`LOOP_PERIOD_US = 2500` (400 Hz). LED được cập nhật trong
`flight_control_step` mỗi chu kỳ bằng mốc `now_us` truyền xuống. Biến
`overrun_count` phục vụ đo đạc ở mốc VER-01 (xem qua debugger, không phát
ra ngoài).

### 6.2 `drivers/timebase` — SysTick 1 ms + nội suy `VAL`

- SysTick cấu hình reload từ `SystemCoreClock / 1000` (71999 tại 72 MHz),
  ngắt mỗi 1 ms; ISR chỉ tăng `volatile uint32_t tick_ms`.
- Ưu tiên SysTick đặt **thấp hơn USART3** để byte RC không bị tick chen
  ngang khi đang chờ xử lý.
- `timebase_now_us()` trả `uint64_t` suy ra từ `tick_ms` và phần lẻ trong
  ms hiện tại:

  ```c
  uint64_t timebase_now_us(void)
  {
      uint32_t ms_before, ms_after, val;
      do {
          ms_before = tick_ms;
          val = SysTick->VAL;
          ms_after = tick_ms;
      } while (ms_before != ms_after);
      uint32_t frac_us = (SYSTICK_RELOAD - val) / (SystemCoreClock / 1000000u);
      return (uint64_t)ms_after * 1000u + frac_us;
  }
  ```

  Vòng đọc lặp loại bỏ race ở biên ms. `tick_ms` tràn sau ~49,7 ngày —
  dài hơn nhiều tuổi thọ một phiên cấp nguồn.
- So sánh mốc thời gian dùng phép trừ trên `uint64_t` (không wrap trong
  thực tế sử dụng), ví dụ hết hạn: `now_us - start_us >= interval_us`.
- `timebase` không chứa chính sách lên lịch; deadline là của `main.c`.

### 6.3 `drivers/gpio`, `drivers/led`, `drivers/motor`, `drivers/servo`

- `gpio`: bật clock GPIO tại thời điểm khởi tạo các driver dùng chân tương
  ứng; cung cấp ghi mức chân cho CS BMI160 (PB0) và LED (PB1 là việc của
  `led`).
- `led`: PB1 active-low (HW-08); `led_set(bool on)` dịch mức logic sang mức
  vật lý.
- `motor`: TIM3 (M1 = PB4/CH1, M2 = PB5/CH2, HW-04) ở 50 Hz có preload cho
  CCR; `motor_set_us(index, us)` kẹp `us` vào 1000..2000 trước khi ghi
  capture/compare (có preload). Khi khởi tạo, cả hai kênh ở 1000 µs (REQ-020).
  Trên board này M1/M2 nằm ở PB4/PB5 nên khởi tạo của driver bắt buộc gồm:
  bật clock AFIO; trong `AFIO->MAPR` đặt `SWJ_CFG = 010` (tắt JTAG, giữ
  SWD — giải phóng PB4 khỏi mặc định NJTRST, HW-05) và đặt
  `TIM3_REMAP = partial` (bit 11 = 1, bit 10 = 0) để TIM3 CH1/CH2 xuất ra
  PB4/PB5 thay vì PA6/PA7. Thiếu một trong hai đặt cấu hình này thì M1/M2
  không có xung dù timer chạy đúng.
- `servo`: TIM4 (S1..S4 = PB6..PB9, HW-04) ở 50 Hz;
  `servo_set_us(index, us)` kẹp 1000..2000; khởi tạo ở 1500 µs.

Cả hai driver đều tự bật clock RCC của timer và GPIO do mình dùng.

### 6.4 `drivers/rc` — hợp đồng chung và triển khai iBus

Hợp đồng trong `rc.h`:

```c
bool rc_init(void);
void rc_poll(void);                       /* rút vòng đệm, parse khi đủ frame */
bool rc_get_latest(rc_frame_t *out);      /* sao chép frame hợp lệ gần nhất */
```

Triển khai hiện tại `rc_ibus.c` sở hữu USART3 (PB10/PB11, HW-06):

- 115200 baud, 8 bit dữ liệu, 1 stop, không parity.
- ISR RX chỉ ghi byte vào vòng đệm tròn 128 byte và tăng chỉ số đầu; không
  parse trong ISR. Tràn vòng đệm thì ghi đè byte cũ nhất (kênh RC tự phục
  hồi ở frame kế tiếp).
- `rc_poll()` chạy ở khoảng rảnh của vòng lặp chính: máy phân tích frame
  32 byte gồm 2 byte đầu `0x20 0x40`, 14 kênh `uint16` little-endian (mỗi
  kênh 2 byte), 2 byte checksum. Checksum tính bằng
  `0xFFFF − tổng(30 byte đầu)`, so sánh với 2 byte little-endian cuối frame
  (tức là checksum nhận được hợp lệ khi
  `tổng 30 byte đầu + checksum ≡ 0xFFFF`). Frame mẫu để đối chiếu: header
  `20 40`, các kênh `[1000, 1500, 1500, 1500, 1000, 2000, 1500, 1000, 1500×6]`
  cho checksum `0xF33D` (hai byte cuối `3D F3`). Frame sai checksum hoặc sai
  độ dài bị bỏ qua và máy phân tích tự đồng bộ lại ở byte đầu hợp lệ kế tiếp.
- Mỗi frame hợp lệ đóng dấu `last_valid_us = timebase_now_us()` tại thời
  điểm parse xong và tăng `frame_counter`.

Thêm giao thức mới sau này: tạo file triển khai mới thực hiện đúng ba hàm
`rc_*` và cho biên dịch đúng một file triển khai tại một thời điểm; tầng
trên không thay đổi (REQ-002).

### 6.5 `flight/pilot_input` — từ kênh vật lý đến lệnh người lái

Trạng thái nội bộ gồm bộ đếm frame khôi phục và cờ link. Mỗi chu kỳ
`flight_control` gọi `pilot_input_update(now_us)`:

1. Lấy frame mới nhất từ `rc_get_latest()`. Nếu `frame_counter` vừa tăng:
   - Nếu đang mất sóng: tăng chuỗi frame hợp lệ liên tiếp; đủ
     `RC_RECOVERY_FRAMES` (mặc định 5) frame liên tiếp thì khôi phục link
     (REQ-008).
   - Nếu đang có sóng: đặt lại chuỗi về 0.
2. `link_ok = has_valid_frame && (now_us - last_valid_us <= RC_TIMEOUT_US)`
   với `RC_TIMEOUT_US = 200000` (REQ-007). Mất sóng thắng mọi lựa chọn chế
   độ ở tầng trên.
3. Gán kênh logic theo define (mặc định Phụ lục B): throttle, pitch, roll,
   yaw, arm, mode tổng, chọn mode Auto, HandLaunch. Số kênh vật lý nằm
   trong `fc_config.h`; đổi bộ thu/bố trí cần không sửa logic (REQ-004).
4. Chuẩn hoá (REQ-006), mọi giá trị đều kẹp về dải đích:
   - Pitch/roll/yaw: `permille = clamp((us - 1500) * 1000 / 500, -1000, 1000)`
     rồi áp deadband quanh tâm: nếu `|x| <= DEADBAND` → 0; ngược lại tuyến
     tính hoá lại về dải đầy (`sign(x) * (|x| - DEADBAND) * 1000 /
     (1000 - DEADBAND)`) để cần vẫn đạt 100% ở đầu hành trình.
     `DEADBAND` mặc định 50 permille (±5%).
   - Quy ước dấu lệnh (khớp bảng dấu mục 6.6): sau chuẩn hoá, áp cờ đảo cần
     `RC_PITCH_INVERT` (mặc định bật), `RC_ROLL_INVERT` và `RC_YAW_INVERT`
     (mặc định tắt) trong `fc_config.h`. Với mặc định này, kéo cần pitch về
     phía người lái (kênh giảm) cho lệnh pitch dương = mũi lên; đẩy cần roll
     sang phải cho lệnh bank phải; đẩy cần yaw sang phải cho lệnh mũi phải.
     Bộ phát đã đảo kênh ở phía phát thì tắt cờ tương ứng tại đây.
   - Throttle: `permille = clamp((us - 1000), 0, 1000)`.
5. Decode công tắc (REQ-005, ngưỡng trong `fc_config.h`):
   - Công tắc 2 nấc: ON khi `us > 1500`.
   - Công tắc 3 nấc (CH7): thấp `us < 1250` → Acro, trung bình
     `1250..1750` → Angle, cao `us > 1750` → Horizon (khi CH6 ở Auto).
   - CH6: Manual/Auto theo ngưỡng 2 nấc.

Không có frame hợp lệ nào từ lúc khởi động: `link_ok = false`, các kênh
lệnh bằng 0 (throttle 0).

### 6.6 `drivers/imu` và `flight/attitude`, `flight/madgwick`

**Hợp đồng `imu.h`:**

```c
bool imu_init(void);
bool imu_read(imu_sample_t *sample);   /* false khi giao tiếp thất bại */
```

**Triển khai `imu_bmi160.c`** (sở hữu SPI1 PA5/PA6/PA7 + CS PB0):

- Tần số SPI 9 MHz, mode 0 (CPOL=0, CPHA=0), tối đa 10 MHz (HW-02). Định
  dạng giao dịch SPI và trình tự byte cụ thể tuân thủ datasheet BMI160,
  nằm trong driver kèm trích dẫn mục datasheet tương ứng; tài liệu này
  chỉ chốt các điều kiện chấp nhận dưới đây, không đóng cứng trình tự byte.
- Điều kiện chấp nhận khi khởi tạo (mọi bước chờ đều có timeout giới hạn,
  quá giới hạn → `imu_init` trả `false`, REQ-057):
  1. Chuyển được từ chế độ I2C mặc định sang SPI (HW-03), kể cả chuyển lại
     sau soft-reset vì reset đưa interface về I2C.
  2. Soft-reset hoàn tất và chip ID đọc được đúng kỳ vọng (`0xD1`); sai
     lệch → fail.
  3. Cấu hình: ODR 800 Hz cho accel và gyro; tầm đo accel ±8 g (đủ dư
     địa cho ngưỡng phát hiện ném ở mục 6.10), gyro ±2000 °/s; lọc nội bộ
     của cảm biến theo mặc định tương ứng ODR.
  4. Accel và gyro đều ở chế độ normal, xác nhận qua thanh ghi trạng thái
     PMU; quá timeout chờ → fail.
- Độ nhạy quy đổi theo tầm đo đã cấu hình: accel ±8 g = 4096 LSB/g;
  gyro ±2000 °/s = 16,384 LSB/(°/s). `imu_read()` đọc burst một lần các
  thanh ghi accel+gyro, quy đổi raw → m/s² và °/s, trả theo thứ tự trục
  cảm biến x, y, z. Không trừ bias, không biến đổi trục ở tầng này.
- Ngữ nghĩa lỗi khi đang chạy: `imu_read()` trả `false` khi (a) cờ lỗi SPI
  (tràn/ lỗi chế độ) được phát hiện trong giao dịch, hoặc (b) phép kiểm tra
  định kỳ — đọc lại trạng thái PMU và chip ID mỗi 400 lần đọc thành công
  (1 giây) — cho kết quả sai lệch. SPI không có ACK/CRC nên ngoài hai
  nguồn tín hiệu này, driver không suy đoán lỗi từ nội dung mẫu.

**`flight/attitude`** biến đổi mẫu về hệ trục thân phải tay **NED** —
X hướng mũi, Y sang phải, Z hướng xuống (REQ-044 được diễn đạt trong hệ
phải tay này; "lên trên" trong đặc tả là −Z). Cả frame cảm biến lẫn frame
NED đều phải tay, nên phép biến đổi lắp đặt là một phép quay đúng áp dụng
nhất quán cho accel lẫn gyro, gồm hai bước nguyên:

1. Lật ngược (`BOARD_MOUNT_FLIP = 1`): `(x, y, z) → (x, −y, −z)` — tương
   đương xoay 180° quanh trục mũi của board.
2. Xoay lắp đặt quanh trục đứng thêm `−BOARD_MOUNT_YAW` (0°/90°/180°/270°)
   bằng hoán vị có dấu nguyên trên (x, y), z giữ nguyên.

**Quy ước dấu chuẩn (khớp cho cả attitude, PID và mixer):**

| Đại lượng | Dương nghĩa là | Hệ quả kiểm chứng |
|---|---|---|
| Roll và gyro rate trục X | Bank sang phải (cánh phải chúc xuống) | Nghiêng board phải → roll tăng, gx > 0 |
| Pitch và gyro rate trục Y | Mũi lên trên | Nâng mũi board → pitch tăng, gy > 0 |
| Gyro rate trục Z | Mũi quay sang phải | Xoay mũi phải → gz > 0 |
| Accel ở trạng thái phẳng yên tại chỗ | `(0, 0, +1 g)` theo NED | Mọi tổ hợp mount đúng đều cho kết quả này sau biến đổi |
| Lệnh pitch (mục 6.5, 6.9) | Mũi lên | Kéo cần về phía người lái → lệnh dương |
| Lệnh roll / yaw | Bank phải / mũi phải | Đẩy cần phải → lệnh dương |

Tổ hợp này bao phủ đủ 8 tư thế lắp phẳng của REQ-046; cả 8 tổ hợp đều phải
cho accel nằm yên `(0, 0, +1 g)` và dấu nghiêng đúng bảng trên — kiểm chứng
bằng test vector ở mục 10.1 và trên bàn ở mốc VER-03 theo chỉ dẫn ở REQ-048
(đặt board theo silkscreen rồi khai báo define tương ứng). Giả định nền:
các trục của cảm biến trên board thẳng hàng với hệ trục silkscreen của
board; giả định này được xác nhận ở VER-01 bằng cách nghiêng board theo
từng hướng đã biết và đọc dấu accel thô.

Hiệu chỉnh lúc khởi động (REQ-049, REQ-050):

- `attitude` ở trạng thái hiệu chỉnh trong `GYRO_CAL_TIME_MS` mặc định
  1500 ms đầu tiên; trong thời gian này firmware thu thập mẫu gyro và accel
  — máy bay phải đứng yên, đặt phẳng.
- Cổng chất lượng cuối cửa sổ hiệu chỉnh: hiệu chuẩn chỉ được chấp nhận
  khi **cả hai** điều kiện đạt — độ lệch chuẩn của gyro từng trục dưới
  `GYRO_CAL_MAX_STD_DEG_S` (mặc định 1,0 °/s) và độ lớn accel trung bình
  trong 0,9–1,1 g. Không đạt → xoá mẫu, mở cửa sổ hiệu chỉnh mới ngay
  (LED vẫn nháy nhanh), tuyệt đối không lấy trung bình của mẫu động làm
  bias. Bias gyro là trung bình của cửa sổ đạt cổng.
- Vector accel trung bình của cửa sổ đạt dùng để khởi tạo quaternion cho
  `madgwick` (roll/pitch theo trọng lực, yaw khởi tạo 0). Hiệu chỉnh lại
  chỉ xảy ra bằng cấp nguồn lại; không có đường hiệu chuẩn lại giữa chuyến
  bay ở V1.

Mỗi chu kỳ sau hiệu chỉnh:

1. Đọc mẫu, biến đổi trục, trừ bias gyro.
2. Gọi `madgwick_update` với gyro đổi sang rad/s, accel m/s², và `dt` đo
   thực (hiệu `now_us` liên tiếp, kẹp trong [0, 10 ms]).
3. Xuất `attitude_t`: roll/pitch từ madgwick, gyro-rate theo trục thân (°/s),
   độ lớn accel theo g, cờ `valid`.

**`flight/madgwick`** là module thuần toán 6DOF: trạng thái quaternion,
hệ số beta cấu hình bằng define `MADGWICK_BETA` (mặc định 0,1). Giao diện
chỉ xuất **roll và pitch**; thành phần yaw của quaternion không được đưa ra
ngoài module, bảo đảm bằng thiết kế rằng không nơi nào dùng yaw làm heading
tuyệt đối (REQ-052…056).

### 6.7 Thứ tự khởi tạo cảm biến và lỗi khởi động

`imu_init()` thất bại (sai chip ID, SPI không hồi đáp, PMU không vào
normal) → `flight_control` vào trạng thái `FAULT` cố định: motor ở
1000 µs, servo trung lập, cấm arm, LED báo lỗi nghiêm trọng (REQ-057,
REQ-062). Lỗi đọc mẫu lẻ trong khi chạy (`imu_read()` trả `false` theo
định nghĩa ở mục 6.6): bỏ qua cập nhật tư thế chu kỳ đó và đếm lỗi liên
tiếp; từ `IMU_READ_FAIL_LIMIT` (mặc định 40, tương đương 100 ms) lỗi liên
tiếp trở lên thì chuyển `FAULT` như trên. `FAULT` dính tới khi cấp nguồn
lại.

### 6.8 `flight/pidf` — PID số nguyên theo trục

Một thực thể `pidf_t` cho mỗi trục roll/pitch/yaw, dùng chung lõi tính
(REQ-015). Gain theo trục nằm trong bảng hằng số cấu hình
(`PID_ROLL_KP`…). Công thức mỗi chu kỳ (đếm số nguyên, tích phân theo nhịp
lặp cố định 400 Hz):

```c
error        = setpoint - actual;                    /* centi-°/s */
p_term       = (int64_t)error * kp;
if (i_enabled) {
    i_acc     += (int64_t)error * ki;                /* tích lũy chưa chia, giữ phần dư */
    i_acc      = clamp(i_acc, -I_ACC_LIMIT, I_ACC_LIMIT);
    i_term     = i_acc / 1000;
} else {
    i_acc      = 0;
    i_term     = 0;
}
d_term       = -(int64_t)(actual - prev_actual) * kd; /* D-on-measurement */
f_term       = (int64_t)setpoint * kff;
output       = clamp((p_term + i_term + d_term + f_term) / 100, -1000, 1000);
prev_actual  = actual;
```

- Đơn vị vào/ra: setpoint và actual là **centi-°/s**; đầu ra permille
  [-1000, 1000] là lệnh trực tiếp cho mixer.
- `I_ACC_LIMIT = 100000000` (tương đương phần đóng góp tích phân tối đa
  ±100000 trước phép chia 100, tức ±1000 ở đầu ra) là cơ chế chống bão hòa
  tích phân. Tích lũy chưa chia loại bỏ vùng chết do cắt số nguyên ở sai
  số nhỏ: mọi sai số khác 0 đều tích lũy được qua đủ chu kỳ.
- D luôn là D-on-measurement: nhiễu do giật cần ở setpoint không đi qua D.
- FF giữ trong struct; gain mặc định 0 cho cả ba trục ở V1.
- Giá trị gain khởi tạo cho bench (tinh chỉnh khi bay thử):
  roll/pitch `Kp=5, Ki=6, Kd=1`; yaw `Kp=3, Ki=4, Kd=1`.
- `pidf_reset()` xoá tích phân và `prev_actual`, được gọi khi disarm, khi
  chuyển chế độ bay, và khi vào HandLaunch/Failsafe (chống bước nhảy đầu
  ra, REQ-014).

Vòng tư thế ngoài (Angle/Horizon/Failsafe/HandLaunch) là P-only, map sai số
góc thành rate setpoint (mục 6.9), dùng chung PID tốc độ góc ở trong
(REQ-015).

### 6.9 `flight/flight_control` — máy trạng thái và điều khiển

Mỗi chu kỳ, `flight_control_step()` thực hiện đúng thứ tự:

1. **Cập nhật đầu vào:** `pilot_input_update(now_us)`, đọc
   `attitude_update(now_us)` (đọc IMU một lần/chu kỳ ở nhịp 400 Hz từ
   ODR 800 Hz).
2. **Chốt arm** (REQ-019, REQ-022): chốt `armed` chỉ được đặt khi công tắc
   Arm bật **và** throttle ≤ 5%; hạ công tắc Arm ở bất kỳ lúc nào xoá chốt
   ngay. Chốt giữ nguyên khi throttle tăng sau đó.
3. **Phân giải trạng thái hiệu lực** theo bảng mục 7.
4. **Tính lệnh điều khiển** theo trạng thái (dưới đây), ghi vào
   `control_demands_t`.
5. **Mixer → output_map → driver motor/servo**, cập nhật LED.

Hành vi theo chế độ (đã gồm trường hợp chưa arm):

- **Chưa arm:** motor 1000 µs và đặt `motor_cut_immediate` (nhảy thẳng tới
  đích, không qua slew-limit). Servo: ở Manual đi thẳng theo cần lái để
  thử bề mặt (REQ-021); ở Auto giữ trung lập (lệnh roll/pitch/yaw = 0).
  Không chạy PID.
- **Manual (đã arm):** lệnh đi thẳng từ cần lái qua mixer, không PID
  (REQ-010). Yaw đi thẳng (REQ-017).
- **Acro:** rate setpoint từng trục `= stick_permille * MAX_RATE_centi / 1000`
  với mặc định roll/pitch 300 °/s, yaw 150 °/s. PID tốc độ góc trên cả ba
  trục (REQ-011); yaw ở tâm dập yaw-rate về 0 và không sinh phản ứng trả
  mũi (REQ-017, REQ-018).
- **Angle:** lệnh góc từng trục roll/pitch `= stick_permille *
  MAX_ANGLE_centi / 1000` (mặc định ±35°). Rate setpoint vòng ngoài
  `= clamp((góc_lệnh − góc_hiện_tại) * ANGLE_KP / 100, ±MAX_RATE)` theo centi-°, kẹp
  trong ±rate setpoint tương ứng của Acro; `ANGLE_KP` mặc định 3 cho cả
  roll/pitch. Yaw như Acro (REQ-012).
- **Horizon:** trộn tuyến tính theo từng trục roll/pitch độc lập. Với
  độ lệch cần `s = |stick_permille| / 1000`:
  - `s ≤ 0,35` → hành vi Angle thuần.
  - `s > 0,35` → trọng số Acro `w = (s − 0,35) / 0,65` (kẹp 0..1), rate
    setpoint cuối `= (1−w) · rate_angle + w · rate_acro`. Ngưỡng 0,35 cấu
    hình bằng `HORIZON_THRESHOLD_PERCENT` (mặc định 35) (REQ-013, DEC-11).
- **HandLaunch:** do `hand_launch` quyết định trạng thái con; khi đang chờ
  ném hoặc đang phóng, lệnh được ghi đè như mục 6.10.
- **Failsafe Glide:** throttle = 0 (đặt `motor_cut_immediate`); roll giữ phẳng (vòng Angle với góc lệnh
  0); pitch đặt lệnh `FAILSAFE_PITCH_DEG` mặc định −5°; yaw dập yaw-rate
  về 0, không kéo mũi về heading nào (REQ-030…032). Duy trì tới khi link
  khôi phục theo REQ-008, khi thoát thì trả về chế độ đang chọn và
  throttle tăng lại không giật nhờ chốt arm giữ nguyên + slew-limit ở
  `output_map` (REQ-034).

Chuyển chế độ: mọi lần thay đổi trạng thái hiệu lực đều gọi
`pidf_reset()` cho cả ba trục trước khi tính lệnh mới (REQ-014).

### 6.10 `flight/hand_launch` — phóng tay

Trạng thái con: `IDLE`, `WAIT_THROW` (chờ ném), `THROWING` (đang phóng),
`DONE` (đã phóng xong trong chu kỳ Arm hiện tại). Điều kiện vào/ra:

- Chỉ xét tới khi CH8 ON (`handlaunch_switch_on`), chế độ đã chọn là Auto
  và đã arm (REQ-023, REQ-024). Ở Manual bỏ qua hoàn toàn.
- `WAIT_THROW`: motor ở 1000 µs; phát hiện ném khi độ lớn accel vượt
  `HANDLAUNCH_ACCEL_THRESHOLD_MG` (giá trị khởi điểm 2000 mg — ngưỡng này
  gồm cả 1 g trọng lực và **chưa chốt cuối**, phải căn theo dữ liệu accel
  cầm/bê/ném thu được ở VER-04) **liên tục**
  `HANDLAUNCH_CONFIRM_CYCLES` chu kỳ (mặc định 10, tức 25 ms) — tiêu chí
  xác nhận theo thời gian giúp cầm/bê/đặt máy bay không kích hoạt giả
  (REQ-025, REQ-026).
- `THROWING`: roll/pitch giữ phẳng bằng vòng Angle (góc lệnh 0), yaw dập
  rate về 0, throttle = 100% (`HANDLAUNCH_THROTTLE_PERCENT` mặc định 100).
  Hết `HANDLAUNCH_TIME_MS` (mặc định 4000 ms) → `DONE`, trả điều khiển về
  chế độ Auto đang chọn kể cả khi CH8 còn ON (REQ-027).
- Latch: `DONE`/đã phóng chỉ được xoá khi hạ Arm (REQ-028).
- Huỷ ngay ở mọi trạng thái con khi: tắt CH8, gạt CH6 sang Manual, hạ Arm,
  mất sóng, hoặc `|pitch|` hay `|roll|` vượt
  `HANDLAUNCH_CANCEL_STICK_PERMILLE` (mặc định 600) (REQ-029).

### 6.11 `flight/mixer` — hồ sơ bề mặt và twin

Chọn hồ sơ bằng một define duy nhất lúc biên dịch `MIXER_PROFILE`
(`TRAINER`/`ELEVON`/`VTAIL`) và `TWIN_MOTOR` bật/tắt (REQ-036). Đầu ra
luôn là `motor_permille[2]` + `servo_permille[4]`; rẽ nhánh hồ sơ bằng
`#if` lúc biên dịch trong `mixer_apply()`.

Quy ước dấu bề mặt (áp dụng trong bảng này): `servo_permille` dương nghĩa
là mép sau của bề mặt đi **lên**, riêng rudder dương nghĩa là mép sau sang
**phải**. Lệnh lớn hơn 0 theo mục 4: pitch dương = mũi lên, roll dương =
bank phải. Từ hai quy ước này suy ra dấu của mixer; chiều cơ khí thật của
từng servo (dương = mép sau lên hay xuống) do cờ đảo chiều ở
`output_map` xử lý và kiểm chứng ở VER-02.

| Hồ sơ | S1 | S2 | S3 | S4 |
|---|---|---|---|---|
| Trainer 1 motor | Aileron trái = −roll | Aileron phải = +roll | Elevator = +pitch | Rudder = +yaw |
| Trainer twin | như trên | như trên | như trên | như trên |
| Elevon (1 motor & twin) | Elevon trái = pitch − roll | Elevon phải = pitch + roll | trung lập | trung lập |
| Vtail (1 motor & twin) | Ruddervator trái = pitch − yaw | Ruddervator phải = pitch + yaw | trung lập | trung lập |

Đọc bảng theo quy ước trên: pitch dương nâng cả hai elevon/ruddervator
(mép sau lên); roll dương hạ elevon trái và nâng elevon phải (bank phải);
yaw dương ở vtail cho hai ruddervator lệch ngược dấu nhau để tạo moment
mũi phải.

- Motor một động cơ: M1 = throttle, M2 = 0 (1000 µs).
- Ở elevon một động cơ, lệnh yaw không phát ra bề mặt nào (REQ-039).
- **Twin/differential:** độ lệch suy từ lệnh yaw **sau xử lý** (đầu ra yaw
  của bộ điều khiển ở Auto, cần lái sau deadband ở Manual — DEC-09):
  `diff = yaw_permille * TWIN_DIFF_MAX_PERCENT / 100`;
  `M1 = clamp(throttle + diff, 0, 1000)`, `M2 = clamp(throttle − diff, 0, 1000)`.
  Phần vượt bị kẹp mà không bù sang motor còn lại (REQ-040, REQ-041).
  `TWIN_DIFF_MAX_PERCENT` mặc định 30, tinh chỉnh khi bay thử.
- Dấu cộng/trừ ở elevon/vtail và chiều từng bề mặt được chốt bằng cờ đảo
  chiều ở `output_map` và kiểm chứng trên bàn ở VER-02.

### 6.12 `flight/output_map` — từ permille đến xung

Trạng thái gồm xung đích hiện tại và xung đã áp cho 6 kênh. Mỗi chu kỳ
điều khiển `output_map` tính xung đích rồi cho xung đã áp tiến về đích;
bước tiến bị giới hạn bởi slew-limit đo tại biên PWM:

1. **Quy đổi đích** permille → µs theo mục 4, rồi đảo chiều từng servo bằng
   `SERVO_REVERSE_S1..S4` (đổi dấu lệnh quanh tâm; motor không đảo chiều)
   (REQ-043), cộng offset tâm `SERVO_CENTER_OFFSET_US_Sn` và kẹp vào
   khoảng `[SERVO_MIN_US_Sn, SERVO_MAX_US_Sn]` cấu hình riêng từng kênh
   (mặc định 1000..2000 µs) (REQ-061).
2. **Slew-limit theo frame PWM:** xung đã áp chỉ dịch tối đa
   `OUTPUT_SLEW_MAX_US_PER_FRAME` (mặc định 100 µs) **mỗi frame PWM 20 ms**
   về phía đích — module đếm 8 chu kỳ điều khiển cho một frame và chỉ cho
   phép một bước slew tại mỗi lần đếm đủ. Đây là định nghĩa đo được của
   REQ-014 tại đầu ra vật lý (khớp nhịp preload của TIM3/TIM4); toàn dải
   1000 µs cần 10 frame (200 ms), cùng cỡ thời gian dịch chuyển của servo
   thông thường.
3. **Miễn trừ đường cắt motor:** khi `mixer_outputs_t.motor_cut_immediate`
   đúng (hạ Arm, `FAULT`, hoặc Failsafe cắt ga), xung motor đã áp nhảy
   thẳng tới đích 1000 µs ngay trong chu kỳ phát hiện — slew-limit không
   áp cho hai kênh motor trong chu kỳ đó (REQ-022, REQ-030). Servo vẫn
   qua slew-limit bình thường.
4. Ghi xung đã áp vào `motor_set_us()` / `servo_set_us()`; driver kẹp biên
   tuyệt đối 1000..2000 µs lần cuối trước thanh ghi.

### 6.13 `flight/led_status` — mẫu nháy LED PB1

Trạng thái LED nằm trong máy trạng thái hiệu lực (mục 7); `led_status`
nhận trạng thái mỗi chu kỳ và tự suy mẫu theo `now_us`, không chặn. Định
nghĩa mẫu:

| Trạng thái | Mẫu | Chu kỳ |
|---|---|---|
| Khởi động/hiệu chỉnh | Nháy nhanh: sáng 100 ms, tắt 100 ms | 200 ms |
| Sẵn sàng chờ Arm (đã hiệu chỉnh, chưa arm) | Sáng đặc | — |
| Đã Arm | Nháy đôi: sáng 100 ms, tắt 100 ms, sáng 100 ms, tắt 700 ms | 1000 ms |
| HandLaunch (chờ ném hoặc đang phóng) | Nháy đơn: sáng 100 ms, tắt 400 ms | 500 ms |
| Failsafe Glide | Nháy chậm: sáng 250 ms, tắt 750 ms | 1000 ms |
| Lỗi nghiêm trọng | SOS: 3×(sáng 150 ms/tắt 150 ms), 3×(sáng 450 ms/tắt 150 ms), 3×(sáng 150 ms/tắt 150 ms), nghỉ 1000 ms | ~7,5 s |

## 7. Máy trạng thái tổng thể

Trạng thái hiệu lực được phân giải mới mỗi chu kỳ theo hai lớp. Lớp A là
cổng tiền-phục-vụ (firmware chưa sẵn sàng hoặc chưa arm); lớp B áp dụng
khi đã arm và tuân đúng thứ tự ưu tiên REQ-035:

**Lớp A — cổng tiền-phục-vụ:**

| Ưu tiên | Trạng thái | Điều kiện vào | Hành vi chính |
|---|---|---|---|
| A1 | `FAULT` | `imu_init` thất bại, hoặc lỗi đọc IMU liên tiếp vượt giới hạn | Motor 1000 µs (miễn slew), servo **trung lập ở mọi chế độ**, cấm arm, LED SOS; dính tới khi cấp nguồn lại |
| A2 | `CALIBRATING` | Vẫn trong thời gian hiệu chuẩn khởi động (kể cả khi phải hiệu chuẩn lại do cổng chất lượng) | Motor 1000 µs, servo trung lập, LED nháy nhanh |
| A3 | `DISARMED` | Chưa có chốt arm (công tắc Arm tắt, hoặc throttle > 5% lúc bật Arm) | Motor 1000 µs (miễn slew); servo theo REQ-021 (Manual: đi thẳng; Auto: trung lập) |

**Lớp B — đã arm, theo thứ tự REQ-035:**

| Ưu tiên | Trạng thái | Điều kiện vào | Hành vi chính |
|---|---|---|---|
| B1 | `FAILSAFE` | Đã arm và `link_ok = false` | Failsafe Glide như mục 6.9 (motor cắt ngay, servo qua slew) |
| B2 | `HANDLAUNCH_WAIT` / `HANDLAUNCH_THROW` | Đã arm, CH8 ON, Auto, chưa latch, chưa huỷ | Như mục 6.10 |
| B3 | `MANUAL` / `ACRO` / `ANGLE` / `HORIZON` | Còn lại, theo CH6/CH7 đã decode | Như mục 6.9 |

Chuyển từ lớp B về lớp A chỉ xảy ra qua hạ Arm (về `DISARMED`) hoặc lỗi IMU
liên tiếp (về `FAULT`); cả hai đều cắt motor ngay không qua slew-limit.
`FAULT` đứng trên `CALIBRATING` vì lỗi khởi tạo IMU phát hiện ngay trước
hiệu chuẩn, và hiệu chuẩn lại do cổng chất lượng vẫn ở A2 chứ không rơi
xuống A3.

## 8. Cấu hình

### 8.1 Hai file cấu hình

- `config/fc_config.h` — mọi tham số người dùng thay đổi để bay: ánh xạ
  kênh, ngưỡng công tắc, timeout RC, deadband, PID từng trục, gain vòng
  Angle, rate/góc tối đa, ngưỡng Horizon, HandLaunch, twin, mixer, mount,
  giới hạn servo, nhịp LED. Đổi tham số không sửa logic (REQ-063).
- `config/board_config.h` — phần cứng nội bộ: pin map theo HW-04/HW-06,
  tần số SPI, số kênh RC, các hằng số suy ra từ board. Người dùng cuối
  không cần chạm vào file này.

### 8.2 Bảng tham số chốt ở giai đoạn thiết kế (bổ sung Phụ lục B)

Các giá trị dưới đây là giá trị triển khai đã chốt trong thiết kế này,
thay thế các mục "(thiết kế)" của Phụ lục B khi viết mã; việc đồng bộ
ngược sang Phụ lục B thực hiện ở phiên bản đặc tả kế tiếp.

Các giá trị đánh dấu `(bench)` là điểm khởi đầu cho kiểm thử trên bàn,
tinh chỉnh khi bay thử rồi ghi lại giá trị cuối cùng vào `fc_config.h`.

| Tham số | Giá trị | Đơn vị | Lý do chốt |
|---|---|---|---|
| Nhịp vòng lặp điều khiển | 400 | Hz | Thiên bằng giữa độ nhạy điều khiển, chi phí xử lý trên F103CB và ngân sách đo được ở VER-01 |
| ODR BMI160 (accel & gyro) | 800 | Hz | Gấp đôi nhịp loop để mẫu luôn mới khi poll; vẫn trong dải cấu hình chuẩn của cảm biến |
| Tần số SPI tới BMI160 | 9 | MHz | Dưới giới hạn 10 MHz (HW-02) với dư địa clock APB |
| Tầm đo accel / gyro | ±8 g / ±2000 | g, °/s | Dư địa cho gia tốc ném và tỉ lệ quay không bão hòa |
| Deadband quanh tâm cần lái | 50 (bench) | permille | Khử rung cần ở tâm mà giữ đủ hành trình sau tuyến tính hoá lại |
| Số frame hợp lệ để khôi phục link | 5 | frame | Hysteresis chống chập chờn rìa sóng (REQ-008), ~vài chục ms ở nhịp frame thực tế |
| `MAX_RATE_ROLL/PITCH` | 300 | °/s | Rate setpoint tối đa cho trainer nhỏ ở Acro (bench) |
| `MAX_RATE_YAW` | 150 | °/s | Yaw chỉ để khử trượt bên, không cần nhanh như roll/pitch |
| `MAX_ANGLE_ROLL/PITCH` | 35 | ° | Góc nghiêng tối đa ở Angle khi đẩy hết cần (bench) |
| `ANGLE_KP` roll/pitch | 3 | — | Map sai số góc (°) sang rate setpoint (°/s) êm, kiểm chứng ở VER-03 |
| PID rate roll/pitch | Kp 5, Ki 6, Kd 1, Kff 0 | — | Điểm khởi đầu bench cho trainer nhỏ (bench) |
| PID rate yaw | Kp 3, Ki 4, Kd 1, Kff 0 | — | Êm hơn roll/pitch vì chỉ dập yaw-rate (bench) |
| Ngưỡng phát hiện ném | 2000, xác nhận 10 chu kỳ (tạm thời) | mg, chu kỳ | Khởi điểm cho bench: 2 g trong 25 ms liên tục; chốt cuối theo dữ liệu accel cầm/bê/ném thu ở VER-04 (REQ-026) |
| Cổng chất lượng hiệu chuẩn gyro | Độ lệch chuẩn < 1,0 °/s từng trục; \|accel\| trung bình 0,9–1,1 g | °/s, g | Không đạt thì hiệu chuẩn lại từ đầu, không lấy mẫu động làm bias |
| Ngưỡng huỷ HandLaunch bằng cần | 600 | permille | Đẩy cần rõ ràng mới huỷ, nhịp 400 Hz lọc nhiễu tay |
| Chênh lệch twin tối đa | 30 | % | Đủ tạo moment yaw cho trainer twin mà không ăn hết ga (bench) |
| Bước nhảy xung tối đa / frame PWM | 100 | µs/frame | Chống giật khi chuyển mode/xuất Failsafe, đo tại biên PWM 50 Hz; miễn slew cho đường cắt motor khẩn cấp (REQ-014, REQ-022) |
| Beta Madgwick | 0,1 | — | Khởi đầu chuẩn cho vòng 400 Hz; tinh chỉnh theo độ ổn định mức ở VER-03 (bench) |
| Thời gian hiệu chỉnh gyro | 1500 | ms | Giữa khoảng 1–2 s của REQ-049, đủ mẫu trung bình ở 400 Hz |
| Giới hạn xung servo mặc định | 1000–2000, offset 0 | µs | Toàn dải chuẩn; hẹp lại theo từng kênh khi lắp đặt thật (REQ-061) |
| Nhịp mẫu LED | Theo bảng mục 6.13 | ms | Phân biệt rõ 6 trạng thái bằng mắt thường (REQ-062) |

## 9. Xử lý lỗi và trạng thái an toàn

| Tình huống | Xử lý |
|---|---|
| HSE không khởi động được lúc khởi tạo clock | Không khởi tạo driver nào khác; PB1 nháy SOS vô hạn bằng tự xoay vòng chờ trong `board_clock_init()` (mục 2.4) |
| Cửa sổ hiệu chuẩn không đạt cổng chất lượng | Xoá mẫu, mở cửa sổ hiệu chuẩn mới; không arm, LED nháy nhanh (mục 6.6) |
| `imu_init()` thất bại lúc khởi động | `FAULT`: motor 1000 µs, servo trung lập, không bao giờ đặt chốt arm, LED SOS (REQ-057) |
| Đọc IMU lỗi lẻ tẻ | Bỏ qua cập nhật tư thế chu kỳ đó, tăng bộ đếm lỗi liên tiếp; đủ 40 lần (100 ms) thì vào `FAULT` |
| Mất sóng RC | `FAILSAFE` như mục 6.9; khôi phục chỉ sau 5 frame hợp lệ liên tiếp (REQ-007, REQ-008) |
| Frame RC sai checksum | Bỏ frame, không cập nhật mốc frame hợp lệ; chuỗi khôi phục bị ngắt nếu đến từ lúc đang mất sóng |
| Tràn vòng đệm USART3 | Ghi đè byte cũ nhất; máy phân tích tự đồng bộ ở frame kế tiếp |
| Overrun vòng lặp (một chu kỳ vượt 2,5 ms) | Bỏ chu kỳ lỡ, không chạy bù; tăng `overrun_count` để đo ở VER-01. Overrun lặp lại là lỗi thiết kế phải hạ nhịp hoặc tối ưu, không được chấp nhận lặng lẽ |
| Vòng lặp chính bị treo do mã lỗi | Ngoài phạm vi xử lý phần mềm ở V1; quy trình kiểm thử ở mục 11 phải loại bỏ đường treo trước khi bay |

Motor giữ ở 1000 µs trong mọi trạng thái `FAULT`, `CALIBRATING`,
`DISARMED` và khi chưa có liên kết RC hợp lệ lần nào.

## 10. Chiến lược kiểm thử

### 10.1 Kiểm thử trên host (không cần phần cứng)

Môi trường `native` của PlatformIO biên dịch các module **thuần** (không
include header thanh ghi) kèm hàm `main` kiểm thử riêng trong `test/`:

| Nhóm | Trường hợp tiêu biểu |
|---|---|
| `pidf` | Chỉ-P cho sai số cố định; tích phân tích lũy và bị kẹp ở giới hạn; sai số nhỏ liên tục (vd 100 centi-°/s) vẫn tích lũy được qua đủ chu kỳ (không vùng chết); D không giật khi setpoint nhảy (D-on-measurement); `pidf_reset` xoá trạng thái |
| `madgwick` + `attitude` | Đặt phẳng → roll/pitch ≈ 0 và accel NED ≈ (0, 0, +1 g) ở **cả 8 tổ hợp yaw×flip**; nâng mũi 10° → pitch ≈ +10°; nghiêng phải 10° → roll ≈ +10°; xoay mũi phải → gz > 0 (theo bảng dấu mục 6.6) |
| `pilot_input` | Chuẩn hoá biên 1000/1500/2000 µs; deadband kề tâm; kéo cần pitch xuống cho lệnh dương (mũi lên), đẩy roll/yaw phải cho lệnh dương; decode công tắc 2 nấc và 3 nấc tại đúng ngưỡng; mất sóng sau 200 ms; khôi phục sau đúng 5 frame liên tiếp và bị ngắt nếu xen frame lỗi |
| `mixer` | Theo quy ước mép-sau-lên: trainer trái=−roll/phải=+roll; elevon/vtail cộng-trừ đúng bảng mục 6.11; twin kẹp 0..1000 không bù trừ; motor đơn giữ M2 ở 0 |
| `hand_launch` | Dưới ngưỡng không kích hoạt; vượt ngưỡng đủ số chu kỳ xác nhận mới phóng; latch chỉ xoá khi hạ Arm; huỷ bởi CH8/CH6/Arm/mất sóng/cần lái |
| `rc_ibus` parser | Frame mẫu mục 6.4 (checksum `0xF33D`) được nhận đúng 14 kênh; sửa một byte dữ liệu thì bị loại; mất byte giữa frame và tự đồng bộ ở frame sau |
| `output_map` | Đảo chiều quanh tâm, offset, kẹp giới hạn từng kênh; slew-limit không vượt 100 µs/frame PWM trên đường thường; khi `motor_cut_immediate` đúng thì motor về 1000 µs trong một chu kỳ |

### 10.2 Kiểm thử trên phần cứng (bench)

Theo đúng bốn mốc nghiệm thu của đặc tả, không thay đổi:

- **VER-01** — bring-up: trước hết xác nhận `board_clock_init()` chạy —
  `SystemCoreClock` đọc qua debugger bằng 72000000 và ở bản build kiểm tra
  chuyên dụng, bật/tắt PB1 mỗi chu kỳ điều khiển cho sóng vuông 200 Hz
  (chu kỳ 5 ms) đo bằng thiết bị ngoài. Sau đó LED khởi động, đọc BMI160
  qua SWD (gồm đối chiếu dấu accel thô khi nghiêng board theo giả định
  trục mục 6.6), xung kiểm tra trên S1/M2; **đo thời gian một chu kỳ**
  và số overrun để khẳng định ngân sách mục 2.3 trước khi tăng bất kỳ
  nhịp nào. Tháo propeller khi thử motor.
- **VER-02** — iBus passthrough và Arm bằng CH5 theo mục 6.5, `output_map`.
- **VER-03** — Angle bằng tay nghiêng mô hình: chiều chống nghiêng, dấu
  của 8 tổ hợp mount, yaw chỉ dập rate không trả mũi (REQ-017, REQ-018).
- **VER-04** — HandLaunch mô phỏng (**tháo cánh quạt** khi giả lập ném
  trên bàn; thu dữ liệu accel cầm/bê/ném để chốt ngưỡng mục 6.10),
  Failsafe khi rút bộ thu, twin lệch ga đúng dấu và bị kẹp.

Mã firmware chính không chứa đường kiểm thử; phép đo nhịp dùng biến đếm
overrun và bộ đếm chu kỳ đọc qua debugger.

## 11. Truy vết yêu cầu ↔ module ↔ mốc kiểm chứng

| Yêu cầu | Module đảm nhiệm chính | Mốc |
|---|---|---|
| HW-01…HW-10 | `board_config.h`, toàn bộ `drivers/` | VER-01 |
| REQ-001…008 | `drivers/rc/rc_ibus.c`, `flight/pilot_input` | VER-02 |
| REQ-009…010 | `flight/pilot_input` (decode), `flight/flight_control` | VER-02, VER-03 |
| REQ-011…018 | `flight/pidf`, `flight/flight_control`, `flight/madgwick` | VER-03 |
| REQ-019…022 | `flight/flight_control` (chốt arm), `drivers/motor` | VER-02 |
| REQ-023…029 | `flight/hand_launch`, `flight/flight_control` | VER-04 |
| REQ-030…035 | `flight/pilot_input` (phát hiện), `flight/flight_control` (hành vi) | VER-04 |
| REQ-036…042 | `flight/mixer` | VER-02, VER-04 |
| REQ-043 | `flight/output_map` | VER-02 |
| REQ-061 | `flight/output_map` | VER-04 |
| REQ-044…050 | `flight/attitude`, `drivers/imu` | VER-03 |
| REQ-051 | `drivers/imu`, `drivers/timebase`, `main` | VER-01 |
| REQ-052…056 | `flight/madgwick`, `flight/attitude` | VER-03 |
| REQ-057 | `main` (khởi tạo), `flight/flight_control` (FAULT) | VER-01 |
| REQ-058…060 | `drivers/motor`, `drivers/servo`, `flight/mixer` | VER-01 |
| REQ-062 | `flight/led_status`, `drivers/led` | VER-01, VER-04 |
| REQ-063…064 | `config/fc_config.h` | VER-01 |
| REQ-065…066 | `platformio.ini`, quy trình nạp theo HW-09 | VER-01 |

## 12. Các quyết định thiết kế của tài liệu này

| Mã | Quyết định | Lý do |
|---|---|---|
| TK-01 | Superloop nhịp cố định 400 Hz, không RTOS, không `dt` trong PID | Đơn giản, xác định được ngân sách thời gian; phù hợp toolchain bare-metal (REQ-065) |
| TK-02 | Tầng `flight` không chạm thanh ghi; mỗi driver sở hữu trọn ngoại vi của thiết bị mình | Board cố định một đích; ranh giới trách nhiệm rõ mà không thêm tầng trung gian |
| TK-03 | IMU và RC qua hợp đồng hàm chung, một file triển khai được biên dịch tại một thời điểm | Mở rộng thiết bị/giao thức sau này mà không sửa logic trên (REQ-002); chi phí ở V1 chỉ là file header hợp đồng |
| TK-04 | Đường điều khiển số nguyên có thang (permille, centi-°/s); float chỉ ở ước lượng tư thế | Xác định tuyệt đối, không tràn/phân kỳ số thực trên đường nóng; Madgwick vẫn dùng float theo REQ-052 rồi cast xuống centi-°/s ở ranh giới của `attitude` |
| TK-05 | Timebase = SysTick 1 ms + nội suy `VAL`; scheduler deadline ở `main` | Tick chuẩn 1 ms, không chiếm timer, chịu trễ 1 ms, độ phân giải mốc 1 µs cho deadline 2,5 ms |
| TK-06 | Hai file cấu hình: `fc_config.h` (bay) và `board_config.h` (board) | Người dùng chỉ chạm file bay; pin map tách khỏi "tham số người dùng" của REQ-063 |
| TK-07 | Không cấp phát động, không chặn, không parse trong ISR | Trạng thái tĩnh kiểm soát được; đường treo duy nhất còn lại nằm ở mã lỗi và được loại bằng kiểm thử |
| TK-08 | Kiểm thử host cho module thuần ngay từ đầu, kèm bench VER-01…04 | Sai lệch thuật toán bị bắt trước khi lên phần cứng; số đo nhịp ở VER-01 là cơ sở khẳng định TK-01 |
| TK-09 | Tự cấu hình clock 72 MHz trước mọi driver, fail HSE thì dừng ở đường lỗi khởi động | Mọi ngân sách/tham số thời gian suy ra từ 72 MHz; clock sai lặng lẽ phá toàn bộ tầng thời gian |
| TK-10 | Hệ trục thân phải tay NED làm hệ tính toán duy nhất, kèm bảng dấu stick/gyro/bề mặt tường minh | Phép quay lắp đặt nhất quán cho accel lẫn gyro; dấu vòng ngoài và vòng trong không thể ngược nhau một cách lặng lẽ |
| TK-11 | Slew-limit đo tại frame PWM, miễn hoàn toàn cho đường cắt motor khẩn cấp | Định nghĩa REQ-014 đo được tại đầu ra vật lý; cắt ga khẩn cấp không bị trễ bởi bộ lọc |

---

*Hết tài liệu FC-FW-SDD-001 V1.0.1.*
