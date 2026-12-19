#pragma once

/* Board pins/clocks. HW-01..10, FC-FW-SRS-001. */

#define BOARD_HSE_HZ 8000000u
#define BOARD_SYSCLK_HZ 72000000u

#define BMI160_SPI_HZ 9000000u /* < 10 MHz max (HW-02) */
#define BMI160_ODR_HZ 800u

#define PWM_FREQ_HZ 50u
#define PWM_MIN_US 1000u
#define PWM_MAX_US 2000u
#define SERVO_CENTER_US 1500u

#define RC_UART_BAUD 115200u /* iBus */

#define LED_PORT 'B' /* PB1, active-low (HW-08) */
#define LED_PIN 1u
