#include "flight/attitude.h"

#include <math.h>
#include <string.h>

#include "config/fc_config.h"

#define GRAVITY_M_S2 9.80665f
#define DEG_TO_RAD 0.0174532925f
#define DT_MAX_US 10000u

void attitude_mount_transform(int32_t yaw_deg, int32_t flip, const float in[3], float out[3]) {
    float x = in[0];
    float y = flip ? -in[1] : in[1];
    float z = flip ? -in[2] : in[2];

    switch (yaw_deg) {
    case 90:
        out[0] = y;
        out[1] = -x;
        break;
    case 180:
        out[0] = -x;
        out[1] = -y;
        break;
    case 270:
        out[0] = -y;
        out[1] = x;
        break;
    default:
        out[0] = x;
        out[1] = y;
        break;
    }
    out[2] = z;
}

void attitude_init(attitude_state_t *state) {
    static const float gravity_down[3] = {0.0f, 0.0f, 1.0f};

    memset(state, 0, sizeof(*state));
    state->mount_yaw_deg = BOARD_MOUNT_YAW;
    state->mount_flip = BOARD_MOUNT_FLIP;
    madgwick_init(&state->filter, gravity_down);
}

static void cal_reset(attitude_state_t *state) {
    memset(state->cal_gyro_sum, 0, sizeof(state->cal_gyro_sum));
    memset(state->cal_gyro_sumsq, 0, sizeof(state->cal_gyro_sumsq));
    memset(state->cal_accel_sum, 0, sizeof(state->cal_accel_sum));
    state->cal_count = 0;
    state->cal_started = false;
}

static bool cal_evaluate(attitude_state_t *state) {
    float n = (float)state->cal_count;
    float accel_mean[3];

    for (int i = 0; i < 3; i++) {
        float bias = state->cal_gyro_sum[i] / n;
        float var = state->cal_gyro_sumsq[i] / n - bias * bias;
        float std = sqrtf(var > 0.0f ? var : 0.0f);

        if (std >= GYRO_CAL_MAX_STD_DEG_S) {
            return false;
        }
        state->gyro_bias_deg_s[i] = bias;
        accel_mean[i] = state->cal_accel_sum[i] / n;
    }

    float accel_mag_g =
        sqrtf(accel_mean[0] * accel_mean[0] + accel_mean[1] * accel_mean[1] +
              accel_mean[2] * accel_mean[2]) /
        GRAVITY_M_S2;
    if (accel_mag_g < 0.9f || accel_mag_g > 1.1f) {
        return false;
    }

    /* Accel measures specific force; gravity direction is its opposite. */
    float gravity_body[3] = {-accel_mean[0], -accel_mean[1], -accel_mean[2]};
    madgwick_init(&state->filter, gravity_body);
    return true;
}

void attitude_update(attitude_state_t *state, const imu_sample_t *sample, uint64_t now_us) {
    float accel_body[3];
    float gyro_body[3];

    attitude_mount_transform(state->mount_yaw_deg, state->mount_flip, sample->accel_m_s2,
                             accel_body);
    attitude_mount_transform(state->mount_yaw_deg, state->mount_flip, sample->gyro_deg_s,
                             gyro_body);

    state->output.accel_mag_g =
        sqrtf(accel_body[0] * accel_body[0] + accel_body[1] * accel_body[1] +
              accel_body[2] * accel_body[2]) /
        GRAVITY_M_S2;

    if (!state->calibrated) {
        if (!state->cal_started) {
            state->cal_start_us = now_us;
            state->cal_started = true;
        }
        for (int i = 0; i < 3; i++) {
            state->cal_gyro_sum[i] += gyro_body[i];
            state->cal_gyro_sumsq[i] += gyro_body[i] * gyro_body[i];
            state->cal_accel_sum[i] += accel_body[i];
            state->output.gyro_deg_s[i] = gyro_body[i];
        }
        state->cal_count++;
        state->output.valid = false;
        state->last_us = now_us;

        if (now_us - state->cal_start_us >= (uint64_t)GYRO_CAL_TIME_MS * 1000u) {
            if (cal_evaluate(state)) {
                state->calibrated = true;
                madgwick_roll_pitch_deg(&state->filter, &state->output.roll_deg,
                                        &state->output.pitch_deg);
                for (int i = 0; i < 3; i++) {
                    state->output.gyro_deg_s[i] = gyro_body[i] - state->gyro_bias_deg_s[i];
                }
                state->output.valid = true;
            } else {
                /* Moving sample must never become bias; start a new window. */
                cal_reset(state);
            }
        }
        return;
    }

    uint64_t dt_us = now_us > state->last_us ? now_us - state->last_us : 0;
    if (dt_us > DT_MAX_US) {
        dt_us = DT_MAX_US;
    }
    state->last_us = now_us;

    float gyro_rad_s[3];
    float gravity_body[3];
    for (int i = 0; i < 3; i++) {
        state->output.gyro_deg_s[i] = gyro_body[i] - state->gyro_bias_deg_s[i];
        gyro_rad_s[i] = state->output.gyro_deg_s[i] * DEG_TO_RAD;
        gravity_body[i] = -accel_body[i];
    }

    madgwick_update(&state->filter, gyro_rad_s, gravity_body, (float)dt_us * 1.0e-6f);
    madgwick_roll_pitch_deg(&state->filter, &state->output.roll_deg, &state->output.pitch_deg);
    state->output.valid = true;
}
