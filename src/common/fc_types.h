#pragma once

/* Shared contracts (SDD §4). Units are part of the contract. */
#include <stdbool.h>
#include <stdint.h>

#define RC_CHANNEL_COUNT 14u /* iBus */

typedef struct {
    uint16_t channel_us[RC_CHANNEL_COUNT];
    uint32_t frame_counter;
    uint64_t last_valid_us;
    bool has_valid_frame;
} rc_frame_t;

typedef enum {
    FLIGHT_MODE_MANUAL = 0,
    FLIGHT_MODE_ACRO,
    FLIGHT_MODE_ANGLE,
    FLIGHT_MODE_HORIZON
} flight_mode_t;

typedef struct {
    int32_t throttle_permille; /* 0..1000 */
    int32_t pitch_permille; /* -1000..1000 */
    int32_t roll_permille; /* -1000..1000 */
    int32_t yaw_permille; /* -1000..1000 */
    bool arm_switch_on;
    bool handlaunch_switch_on;
    flight_mode_t selected_mode;
    bool link_ok;
} pilot_demands_t;

typedef struct {
    float accel_m_s2[3];
    float gyro_deg_s[3];
} imu_sample_t;

/* Body frame, right-handed NED: X fwd, Y right, Z down. */
typedef struct {
    float roll_deg;
    float pitch_deg;
    float gyro_deg_s[3];
    float accel_mag_g;
    bool valid;
} attitude_t;

typedef struct {
    int32_t throttle_permille; /* 0..1000 */
    int32_t pitch_permille; /* -1000..1000 */
    int32_t roll_permille; /* -1000..1000 */
    int32_t yaw_permille; /* -1000..1000 */
} control_demands_t;

typedef struct {
    int32_t motor_permille[2]; /* 0..1000 */
    int32_t servo_permille[4]; /* -1000..1000 */
    bool motor_cut_immediate; /* bypass slew limit this cycle */
} mixer_outputs_t;
