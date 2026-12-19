#pragma once

/*
 * servo.h — TIM4 CH1..CH4 -> S1..S4, xung µs cho servo (REQ-059, SDD §6.3).
 * index: 0..3 = S1..S4 (PB6..PB9). Khởi tạo ở 1500 µs.
 */
#include <stdbool.h>
#include <stdint.h>

bool servo_init(void);
void servo_set_us(uint8_t index, uint32_t us);
