/* Host tests for flight/attitude + flight/madgwick (SDD 10.1).
   Body NED: roll right +, pitch nose up +, gyro x/y/z follow the same signs.
   Accel input is specific force, so flat rest accel is (0, 0, -1 g). */
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include "flight/attitude.h"

#define G 9.80665f
#define DEG_TO_RAD 0.0174532925f
#define STEP_US 2500u

static int failures;

#define CHECK_NEAR(actual, expected, tol, msg)                                                     \
    do {                                                                                           \
        float a_ = (actual);                                                                       \
        float e_ = (expected);                                                                     \
        if (fabsf(a_ - e_) > (tol)) {                                                              \
            printf("FAIL %s: got %.3f, expected %.3f (tol %.3f)\n", msg, a_, e_, (float)(tol));    \
            failures++;                                                                            \
        }                                                                                          \
    } while (0)

#define CHECK_TRUE(cond, msg)                                                                      \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL %s\n", msg);                                                              \
            failures++;                                                                            \
        }                                                                                          \
    } while (0)

/* Inverse of attitude_mount_transform, to build sensor-frame samples. */
static void sensor_from_body(int32_t yaw, int32_t flip, const float body[3], float sensor[3]) {
    float x;
    float y;

    switch (yaw) {
    case 90:
        x = -body[1];
        y = body[0];
        break;
    case 180:
        x = -body[0];
        y = -body[1];
        break;
    case 270:
        x = body[1];
        y = -body[0];
        break;
    default:
        x = body[0];
        y = body[1];
        break;
    }
    sensor[0] = x;
    sensor[1] = flip ? -y : y;
    sensor[2] = flip ? -body[2] : body[2];
}

static void feed(attitude_state_t *state, const float accel_body[3], const float gyro_body[3],
                 uint64_t now_us) {
    imu_sample_t sample;

    sensor_from_body(state->mount_yaw_deg, state->mount_flip, accel_body, sample.accel_m_s2);
    sensor_from_body(state->mount_yaw_deg, state->mount_flip, gyro_body, sample.gyro_deg_s);
    attitude_update(state, &sample, now_us);
}

/* Feed a still sample until the 1500 ms calibration window closes. */
static uint64_t calibrate(attitude_state_t *state, const float accel_body[3],
                          const float gyro_body[3], uint64_t start_us) {
    uint64_t now_us = start_us;

    for (int i = 0; i < 700 && !state->calibrated; i++) {
        feed(state, accel_body, gyro_body, now_us);
        now_us += STEP_US;
    }
    return now_us;
}

static void test_mount_transform(void) {
    const float in[3] = {1.0f, 2.0f, 3.0f};
    float out[3];

    attitude_mount_transform(0, 0, in, out);
    CHECK_NEAR(out[0], 1.0f, 0.001f, "mount yaw0 flip0 x");
    CHECK_NEAR(out[1], 2.0f, 0.001f, "mount yaw0 flip0 y");
    CHECK_NEAR(out[2], 3.0f, 0.001f, "mount yaw0 flip0 z");

    attitude_mount_transform(0, 1, in, out);
    CHECK_NEAR(out[0], 1.0f, 0.001f, "mount flip x");
    CHECK_NEAR(out[1], -2.0f, 0.001f, "mount flip y");
    CHECK_NEAR(out[2], -3.0f, 0.001f, "mount flip z");

    /* SDD 6.6: yaw step rotates by -BOARD_MOUNT_YAW about the vertical. */
    attitude_mount_transform(90, 0, in, out);
    CHECK_NEAR(out[0], 2.0f, 0.001f, "mount yaw90 x");
    CHECK_NEAR(out[1], -1.0f, 0.001f, "mount yaw90 y");
    CHECK_NEAR(out[2], 3.0f, 0.001f, "mount yaw90 z");
}

static void test_all_mounts_flat(void) {
    const float accel_flat[3] = {0.0f, 0.0f, -G};
    const float gyro_bias[3] = {0.4f, -0.3f, 0.2f};
    const float gyro_rate[3] = {10.4f, 19.7f, 30.2f}; /* rate + bias */
    const int32_t yaws[4] = {0, 90, 180, 270};

    for (int f = 0; f < 2; f++) {
        for (int i = 0; i < 4; i++) {
            attitude_state_t state;
            char msg[64];

            attitude_init(&state);
            state.mount_yaw_deg = yaws[i];
            state.mount_flip = f;
            uint64_t now_us = calibrate(&state, accel_flat, gyro_bias, 0);

            snprintf(msg, sizeof(msg), "mount yaw%ld flip%d calibrated", (long)yaws[i], f);
            CHECK_TRUE(state.calibrated && state.output.valid, msg);
            snprintf(msg, sizeof(msg), "mount yaw%ld flip%d roll", (long)yaws[i], f);
            CHECK_NEAR(state.output.roll_deg, 0.0f, 0.5f, msg);
            snprintf(msg, sizeof(msg), "mount yaw%ld flip%d pitch", (long)yaws[i], f);
            CHECK_NEAR(state.output.pitch_deg, 0.0f, 0.5f, msg);
            snprintf(msg, sizeof(msg), "mount yaw%ld flip%d gyro bias removed", (long)yaws[i], f);
            CHECK_NEAR(state.output.gyro_deg_s[0], 0.0f, 0.05f, msg);
            CHECK_NEAR(state.output.accel_mag_g, 1.0f, 0.01f, "accel mag 1g");

            feed(&state, accel_flat, gyro_rate, now_us);
            snprintf(msg, sizeof(msg), "mount yaw%ld flip%d gyro x sign", (long)yaws[i], f);
            CHECK_NEAR(state.output.gyro_deg_s[0], 10.0f, 0.1f, msg);
            snprintf(msg, sizeof(msg), "mount yaw%ld flip%d gyro y sign", (long)yaws[i], f);
            CHECK_NEAR(state.output.gyro_deg_s[1], 20.0f, 0.1f, msg);
            snprintf(msg, sizeof(msg), "mount yaw%ld flip%d gyro z sign", (long)yaws[i], f);
            CHECK_NEAR(state.output.gyro_deg_s[2], 30.0f, 0.1f, msg);
        }
    }
}

static void test_roll_tracking(void) {
    const float accel_flat[3] = {0.0f, 0.0f, -G};
    const float gyro_zero[3] = {0.0f, 0.0f, 0.0f};
    attitude_state_t state;

    attitude_init(&state);
    uint64_t now_us = calibrate(&state, accel_flat, gyro_zero, 0);
    CHECK_TRUE(state.calibrated, "roll tracking calibrated");

    for (int i = 1; i <= 400; i++) {
        float phi = 10.0f * (float)i * 0.0025f * DEG_TO_RAD;
        float accel[3] = {0.0f, -sinf(phi) * G, -cosf(phi) * G};
        float gyro[3] = {10.0f, 0.0f, 0.0f};

        feed(&state, accel, gyro, now_us);
        now_us += STEP_US;
    }
    CHECK_NEAR(state.output.roll_deg, 10.0f, 1.0f, "roll right 10 deg");
    CHECK_NEAR(state.output.pitch_deg, 0.0f, 1.0f, "pitch stays 0 in roll");
}

static void test_pitch_tracking(void) {
    const float accel_flat[3] = {0.0f, 0.0f, -G};
    const float gyro_zero[3] = {0.0f, 0.0f, 0.0f};
    attitude_state_t state;

    attitude_init(&state);
    uint64_t now_us = calibrate(&state, accel_flat, gyro_zero, 0);
    CHECK_TRUE(state.calibrated, "pitch tracking calibrated");

    for (int i = 1; i <= 400; i++) {
        float theta = 10.0f * (float)i * 0.0025f * DEG_TO_RAD;
        float accel[3] = {sinf(theta) * G, 0.0f, -cosf(theta) * G};
        float gyro[3] = {0.0f, 10.0f, 0.0f};

        feed(&state, accel, gyro, now_us);
        now_us += STEP_US;
    }
    CHECK_NEAR(state.output.pitch_deg, 10.0f, 1.0f, "pitch nose up 10 deg");
    CHECK_NEAR(state.output.roll_deg, 0.0f, 1.0f, "roll stays 0 in pitch");
}

static void test_yaw_rate_only(void) {
    const float accel_flat[3] = {0.0f, 0.0f, -G};
    const float gyro_zero[3] = {0.0f, 0.0f, 0.0f};
    const float gyro_yaw[3] = {0.0f, 0.0f, 30.0f};
    attitude_state_t state;

    attitude_init(&state);
    uint64_t now_us = calibrate(&state, accel_flat, gyro_zero, 0);

    for (int i = 0; i < 400; i++) {
        feed(&state, accel_flat, gyro_yaw, now_us);
        now_us += STEP_US;
    }
    CHECK_NEAR(state.output.roll_deg, 0.0f, 0.5f, "yaw spin keeps roll 0");
    CHECK_NEAR(state.output.pitch_deg, 0.0f, 0.5f, "yaw spin keeps pitch 0");
    CHECK_NEAR(state.output.gyro_deg_s[2], 30.0f, 0.1f, "yaw rate positive nose right");
}

static void test_cal_gate_rejects_motion(void) {
    const float accel_flat[3] = {0.0f, 0.0f, -G};
    const float gyro_zero[3] = {0.0f, 0.0f, 0.0f};
    attitude_state_t state;

    attitude_init(&state);
    uint64_t now_us = 0;
    for (int i = 0; i < 601; i++) {
        float gyro[3] = {(i % 2) ? 5.0f : -5.0f, 0.0f, 0.0f};

        feed(&state, accel_flat, gyro, now_us);
        now_us += STEP_US;
    }
    CHECK_TRUE(!state.calibrated && !state.output.valid, "moving cal window rejected");

    calibrate(&state, accel_flat, gyro_zero, now_us);
    CHECK_TRUE(state.calibrated && state.output.valid, "still cal window accepted after reject");
}

static void test_tilt_init_from_accel(void) {
    float phi = 10.0f * DEG_TO_RAD;
    float accel_roll10[3] = {0.0f, -sinf(phi) * G, -cosf(phi) * G};
    const float gyro_zero[3] = {0.0f, 0.0f, 0.0f};
    attitude_state_t state;

    attitude_init(&state);
    calibrate(&state, accel_roll10, gyro_zero, 0);
    CHECK_TRUE(state.calibrated, "tilt init calibrated");
    CHECK_NEAR(state.output.roll_deg, 10.0f, 0.5f, "init roll from accel");
    CHECK_NEAR(state.output.pitch_deg, 0.0f, 0.5f, "init pitch from accel");
}

int main(void) {
    test_mount_transform();
    test_all_mounts_flat();
    test_roll_tracking();
    test_pitch_tracking();
    test_yaw_rate_only();
    test_cal_gate_rejects_motion();
    test_tilt_init_from_accel();

    if (failures == 0) {
        printf("PASS: all attitude/madgwick host tests\n");
        return 0;
    }
    printf("FAIL: %d check(s) failed\n", failures);
    return 1;
}
