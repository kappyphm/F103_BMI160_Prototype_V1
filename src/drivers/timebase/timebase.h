#pragma once

/* SysTick 1 ms + VAL interpolation -> us clock (SDD 6.2). */
#include <stdint.h>

void timebase_init(void);
uint64_t timebase_now_us(void);
