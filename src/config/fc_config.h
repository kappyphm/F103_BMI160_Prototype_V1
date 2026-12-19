#pragma once

/* User flight params, per-item. Defaults: Appendix B / SDD 8.2. */

#define LOOP_PERIOD_US 2500u /* fixed 400 Hz */

#define BOARD_MOUNT_YAW 270 /* deg: 0/90/180/270 (REQ-045) */
#define BOARD_MOUNT_FLIP 1 /* 0 normal, 1 flipped (REQ-046) */

#define GYRO_CAL_TIME_MS 1500u
#define GYRO_CAL_MAX_STD_DEG_S 1.0f
#define MADGWICK_BETA 0.1f
#define IMU_READ_FAIL_LIMIT 40u /* 100 ms at 400 Hz (SDD 6.7) */
