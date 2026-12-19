#pragma once

/* IMU contract. Impl imu_bmi160.c owns SPI1 (SDD 6.6). */
#include <stdbool.h>

#include "common/fc_types.h"

bool imu_init(void);
bool imu_read(imu_sample_t *sample);
