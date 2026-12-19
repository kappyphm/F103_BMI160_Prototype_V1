#pragma once

/*
 * imu.h — hợp đồng IMU chung (SDD §6.6, TK-03).
 * Triển khai hiện tại: imu_bmi160.c (sở hữu SPI1). Đổi cảm biến chỉ
 * thêm file triển khai mới, không sửa logic phía trên.
 */
#include <stdbool.h>

#include "common/fc_types.h"

bool imu_init(void);
bool imu_read(imu_sample_t *sample); /* false khi giao tiếp thất bại */
