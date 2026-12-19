#pragma once

/*
 * motor.h — TIM3 CH1/CH2 -> M1/M2, xung µs cho ESC (REQ-058, SDD §6.3).
 * index: 0 = M1 (PB4), 1 = M2 (PB5). Khởi tạo ở 1000 µs (REQ-020).
 */
#include <stdbool.h>
#include <stdint.h>

bool motor_init(void);
void motor_set_us(uint8_t index, uint32_t us);
