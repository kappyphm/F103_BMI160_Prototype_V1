#pragma once

/* Madgwick 6DOF, roll/pitch only (SDD 6.6, REQ-052..056).
   gravity_body: gravity direction (down) in body NED frame, any scale. */

typedef struct {
    float q[4]; /* w, x, y, z; rotates body frame to earth NED */
} madgwick_t;

void madgwick_init(madgwick_t *filter, const float gravity_body[3]);
void madgwick_update(madgwick_t *filter, const float gyro_rad_s[3],
                     const float gravity_body[3], float dt_s);
void madgwick_roll_pitch_deg(const madgwick_t *filter, float *roll_deg, float *pitch_deg);
