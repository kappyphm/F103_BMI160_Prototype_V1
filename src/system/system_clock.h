#pragma once

/* HSE -> PLL x9 -> SYSCLK 72 MHz. Must run before any other driver (SDD 2.4). */
void system_clock_init(void);
