#include "flight/madgwick.h"

#include <math.h>

#include "config/fc_config.h"

#define RAD_TO_DEG 57.2957795f

static float vec_mag(const float v[3]) {
    return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

void madgwick_init(madgwick_t *filter, const float gravity_body[3]) {
    float mag = vec_mag(gravity_body);

    if (mag == 0.0f) {
        filter->q[0] = 1.0f;
        filter->q[1] = 0.0f;
        filter->q[2] = 0.0f;
        filter->q[3] = 0.0f;
        return;
    }

    float gx = gravity_body[0] / mag;
    float gy = gravity_body[1] / mag;
    float gz = gravity_body[2] / mag;
    float roll = atan2f(gy, gz);
    float pitch = atan2f(-gx, sqrtf(gy * gy + gz * gz));

    float cx = cosf(roll * 0.5f);
    float sx = sinf(roll * 0.5f);
    float cy = cosf(pitch * 0.5f);
    float sy = sinf(pitch * 0.5f);

    /* Yaw starts at 0; only roll/pitch leave this module (REQ-054). */
    filter->q[0] = cy * cx;
    filter->q[1] = cy * sx;
    filter->q[2] = sy * cx;
    filter->q[3] = -sy * sx;
}

void madgwick_update(madgwick_t *filter, const float gyro_rad_s[3],
                     const float gravity_body[3], float dt_s) {
    if (dt_s <= 0.0f) {
        return;
    }

    float w = filter->q[0];
    float x = filter->q[1];
    float y = filter->q[2];
    float z = filter->q[3];
    float ox = gyro_rad_s[0];
    float oy = gyro_rad_s[1];
    float oz = gyro_rad_s[2];

    float q_dot[4];
    q_dot[0] = 0.5f * (-x * ox - y * oy - z * oz);
    q_dot[1] = 0.5f * (w * ox + y * oz - z * oy);
    q_dot[2] = 0.5f * (w * oy + z * ox - x * oz);
    q_dot[3] = 0.5f * (w * oz + x * oy - y * ox);

    float mag = vec_mag(gravity_body);
    if (mag > 0.0f) {
        float mx = gravity_body[0] / mag;
        float my = gravity_body[1] / mag;
        float mz = gravity_body[2] / mag;

        /* Error between predicted and measured gravity direction in body. */
        float f1 = 2.0f * (x * z - w * y) - mx;
        float f2 = 2.0f * (y * z + w * x) - my;
        float f3 = 1.0f - 2.0f * x * x - 2.0f * y * y - mz;

        float grad[4];
        grad[0] = -2.0f * y * f1 + 2.0f * x * f2;
        grad[1] = 2.0f * z * f1 + 2.0f * w * f2 - 4.0f * x * f3;
        grad[2] = -2.0f * w * f1 + 2.0f * z * f2 - 4.0f * y * f3;
        grad[3] = 2.0f * x * f1 + 2.0f * y * f2;

        float grad_mag =
            sqrtf(grad[0] * grad[0] + grad[1] * grad[1] + grad[2] * grad[2] +
                  grad[3] * grad[3]);
        if (grad_mag > 0.0f) {
            float step = MADGWICK_BETA / grad_mag;
            for (int i = 0; i < 4; i++) {
                q_dot[i] -= step * grad[i];
            }
        }
    }

    float q_mag = 0.0f;
    for (int i = 0; i < 4; i++) {
        filter->q[i] += q_dot[i] * dt_s;
        q_mag += filter->q[i] * filter->q[i];
    }
    q_mag = sqrtf(q_mag);
    if (q_mag == 0.0f) {
        filter->q[0] = 1.0f;
        filter->q[1] = 0.0f;
        filter->q[2] = 0.0f;
        filter->q[3] = 0.0f;
        return;
    }
    for (int i = 0; i < 4; i++) {
        filter->q[i] /= q_mag;
    }
}

void madgwick_roll_pitch_deg(const madgwick_t *filter, float *roll_deg, float *pitch_deg) {
    float w = filter->q[0];
    float x = filter->q[1];
    float y = filter->q[2];
    float z = filter->q[3];

    /* Gravity direction in body frame; roll right and pitch up are positive. */
    float gx = 2.0f * (x * z - w * y);
    float gy = 2.0f * (y * z + w * x);
    float gz = 1.0f - 2.0f * x * x - 2.0f * y * y;

    *roll_deg = atan2f(gy, gz) * RAD_TO_DEG;
    *pitch_deg = atan2f(-gx, sqrtf(gy * gy + gz * gz)) * RAD_TO_DEG;
}
