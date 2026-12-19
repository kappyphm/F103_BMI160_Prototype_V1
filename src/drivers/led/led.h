#pragma once

/* PB1, active-low (HW-08). */
#include <stdbool.h>

void led_init(void);
void led_set(bool on);
