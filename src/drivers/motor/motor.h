#pragma once

/* TIM3 CH1/CH2 -> M1/M2, ESC us (REQ-058). 0 = M1, 1 = M2. */
#include <stdbool.h>
#include <stdint.h>

bool motor_init(void);
void motor_set_us(uint8_t index, uint32_t us);
