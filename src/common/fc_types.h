#pragma once

/*
 * fc_types.h — hợp đồng dữ liệu dùng chung giữa các tầng (SDD §4).
 * Đơn vị của từng trường là một phần của hợp đồng; đổi đơn vị là đổi hợp đồng.
 */
#include <stdbool.h>
#include <stdint.h>

/* Số kênh vật lý của bộ thu iBus (SDD §6.4). */
#define RC_CHANNEL_COUNT 14u

/* Frame RC thô từ driver giao thức: giá trị kênh theo µs của bộ thu,
 * kèm mốc thời gian hoàn tất frame hợp lệ gần nhất. */
typedef struct {
    uint16_t channel_us[RC_CHANNEL_COUNT];
    uint32_t frame_counter; /* tăng mỗi frame hợp lệ mới */
    uint64_t last_valid_us; /* mốc µs của frame hợp lệ gần nhất */
    bool has_valid_frame;
} rc_frame_t;

/* Lệnh người lái sau khi decode: permille trừ throttle. */
typedef enum {
    FLIGHT_MODE_MANUAL = 0,
    FLIGHT_MODE_ACRO,
    FLIGHT_MODE_ANGLE,
    FLIGHT_MODE_HORIZON
} flight_mode_t;

typedef struct {
    int32_t throttle_permille; /* 0..1000 */
    int32_t pitch_permille; /* -1000..1000, + = yêu cầu mũi lên */
    int32_t roll_permille; /* -1000..1000, + = yêu cầu bank phải */
    int32_t yaw_permille; /* -1000..1000, + = yêu cầu mũi sang phải */
    bool arm_switch_on;
    bool handlaunch_switch_on;
    flight_mode_t selected_mode; /* theo CH6/CH7, chưa áp ưu tiên */
    bool link_ok; /* còn sóng theo REQ-007/008 */
} pilot_demands_t;

/* Dữ liệu IMU do driver trả: hệ trục cảm biến (x,y,z), đơn vị vật lý. */
typedef struct {
    float accel_m_s2[3];
    float gyro_deg_s[3];
} imu_sample_t;

/* Tư thế sau attitude: hệ trục thân phải tay NED — X mũi / Y phải / Z xuống.
 * roll_deg dương = bank phải, pitch_deg dương = mũi lên trên. */
typedef struct {
    float roll_deg;
    float pitch_deg;
    float gyro_deg_s[3]; /* [0] roll (+bank phải), [1] pitch (+mũi lên),
                            [2] yaw (+mũi phải); đã biến đổi trục, trừ bias */
    float accel_mag_g; /* độ lớn accel, phục vụ phát hiện ném */
    bool valid;
} attitude_t;

/* Lệnh điều khiển sau PID, trước mixer: permille. */
typedef struct {
    int32_t throttle_permille; /* 0..1000 */
    int32_t pitch_permille; /* -1000..1000 */
    int32_t roll_permille; /* -1000..1000 */
    int32_t yaw_permille; /* -1000..1000 */
} control_demands_t;

/* Đầu ra sau mixer, trước output_map: permille. */
typedef struct {
    int32_t motor_permille[2]; /* M1, M2: 0..1000 */
    int32_t servo_permille[4]; /* S1..S4: -1000..1000 */
    bool motor_cut_immediate; /* true: output_map bỏ qua slew-limit
                                 cho đường motor trong chu kỳ này */
} mixer_outputs_t;
