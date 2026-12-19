#include <stdbool.h>
#include <stdint.h>

#include "drivers/led/led.h"
#include "drivers/timebase/timebase.h"
#include "system/system_clock.h"

int main(void)
{
    system_clock_init();
    timebase_init();
    led_init();

    bool on = false;
    uint64_t next_us = timebase_now_us();

    for (;;) {
        uint64_t now_us = timebase_now_us();

        if (now_us >= next_us) {
            on = !on;
            led_set(on);
            next_us = now_us + 100000u; /* 100 ms toggle */
        }
    }
}
