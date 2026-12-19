#pragma once

/* TIM4 CH1..CH4 -> S1..S4, servo us (REQ-059). 0..3 = S1..S4. */
#include <stdbool.h>
#include <stdint.h>

bool servo_init(void);
void servo_set_us(uint8_t index, uint32_t us);
