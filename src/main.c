#include <stdbool.h>
#include <stdint.h>

#include "config/fc_config.h"
#include "drivers/imu/imu.h"
#include "drivers/led/led.h"
#include "drivers/motor/motor.h"
#include "drivers/servo/servo.h"
#include "drivers/timebase/timebase.h"
#include "flight/attitude.h"
#include "system/system_clock.h"

static bool imu_ok;
static uint32_t imu_fail_count;
static attitude_state_t attitude_state;
static attitude_t attitude_out;

int main(void) {
    system_clock_init();
    timebase_init();
    led_init();
    servo_init();
    motor_init();
    imu_ok = imu_init();
    attitude_init(&attitude_state);

    bool on = false;
    uint64_t next_us = timebase_now_us();
    /* TODO(servo-s1-pwm): replace sweep with output_map. */
    static const uint32_t servo_steps_us[4] = {1500u, 2000u, 1500u, 1000u};
    uint8_t servo_step = 0;
    uint64_t servo_next_us = timebase_now_us() + 1000000u;
    /* TODO(motor-m2-pwm): replace pulse test with output_map. */
    bool motor_high = false;
    uint64_t motor_next_us = timebase_now_us() + 2000000u;
    uint64_t imu_next_us = timebase_now_us();

    for (;;) {
        uint64_t now_us = timebase_now_us();

        if (now_us >= next_us) {
            on = !on;
            led_set(on);
            /* Fast blink while calibrating or IMU is not valid. */
            next_us = now_us + (attitude_out.valid ? 500000u : 50000u);
        }

        if (now_us >= servo_next_us) {
            servo_step = (uint8_t)((servo_step + 1u) % 4u);
            servo_set_us(0, servo_steps_us[servo_step]);
            servo_next_us = now_us + 1000000u;
        }

        if (now_us >= imu_next_us) {
            if (imu_ok) {
                imu_sample_t sample;

                if (imu_read(&sample)) {
                    imu_fail_count = 0;
                    attitude_update(&attitude_state, &sample, now_us);
                    attitude_out = attitude_state.output;
                } else {
                    imu_fail_count++;
                    attitude_out.valid = false;
                    if (imu_fail_count >= IMU_READ_FAIL_LIMIT) {
                        imu_ok = false;
                    }
                }
            }
            imu_next_us = now_us + LOOP_PERIOD_US;
        }

        if (now_us >= motor_next_us) {
            motor_high = !motor_high;
            motor_set_us(1, motor_high ? 1250u : 1000u);
            motor_next_us = now_us + (motor_high ? 1500000u : 2000000u);
        }
    }
}
