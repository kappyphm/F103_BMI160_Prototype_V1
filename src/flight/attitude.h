#pragma once

/* Mount transform, gyro calibration, attitude output (SDD 6.6). */
#include <stdbool.h>
#include <stdint.h>

#include "common/fc_types.h"
#include "flight/madgwick.h"

typedef struct {
    madgwick_t filter;
    attitude_t output;
    float gyro_bias_deg_s[3];
    int32_t mount_yaw_deg;
    int32_t mount_flip;
    float cal_gyro_sum[3];
    float cal_gyro_sumsq[3];
    float cal_accel_sum[3];
    uint32_t cal_count;
    uint64_t cal_start_us;
    uint64_t last_us;
    bool calibrated;
    bool cal_started;
} attitude_state_t;

void attitude_init(attitude_state_t *state);
void attitude_update(attitude_state_t *state, const imu_sample_t *sample, uint64_t now_us);

/* Sensor frame to body NED frame; yaw rotation is -yaw_deg (SDD 6.6). */
void attitude_mount_transform(int32_t yaw_deg, int32_t flip, const float in[3], float out[3]);
