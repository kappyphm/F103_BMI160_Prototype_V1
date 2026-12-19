#pragma once

/*
 * timebase.h — SysTick 1 ms + nội suy VAL -> đồng hồ µs đơn điệu (SDD §6.2).
 * Triển khai ở hạng mục timebase trên branch riêng.
 */
#include <stdint.h>

void timebase_init(void);
uint64_t timebase_now_us(void);
