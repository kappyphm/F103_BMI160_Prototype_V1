#pragma once

/*
 * led.h — chân LED PB1 (active-low, HW-08; SDD §6.3).
 * led_set dịch mức logic sang mức vật lý; mẫu nháy thuộc flight/led_status.
 */
#include <stdbool.h>

void led_init(void);
void led_set(bool on);
