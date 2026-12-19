#pragma once

/*
 * gpio.h — ghi/đọc mức chân GPIO mức thấp (SDD §6.3).
 * API chân cụ thể (CS BMI160 PB0…) chốt ở hạng mục driver liên quan.
 */
#include <stdbool.h>
#include <stdint.h>

bool gpio_init(void);
