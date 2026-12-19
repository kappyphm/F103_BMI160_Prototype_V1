#pragma once

/*
 * board_config.h — pin map và cấu hình phần cứng nội bộ (SDD §8.1):
 * HW-01…HW-10 của FC-FW-SRS-001. Người dùng cuối không cần chạm file này.
 */

/* --- Clock (SDD §2.4): HSE 8 MHz -> PLL x9 -> SYSCLK 72 MHz --- */
#define BOARD_HSE_HZ 8000000u
#define BOARD_SYSCLK_HZ 72000000u

/* --- SPI1 tới BMI160 (SDD §2.3, §6.6): PA5=SCK, PA6=MISO, PA7=MOSI, PB0=CS --- */
#define BMI160_SPI_HZ 9000000u /* < giới hạn 10 MHz (HW-02) */
#define BMI160_ODR_HZ 800u

/* --- PWM đầu ra (HW-04, REQ-058/059) --- */
#define PWM_FREQ_HZ 50u
#define MOTOR_COUNT 2u /* M1=PB4/TIM3_CH1, M2=PB5/TIM3_CH2 */
#define SERVO_COUNT 4u /* S1..S4 = PB6..PB9 / TIM4_CH1..CH4 */
#define PWM_MIN_US 1000u
#define PWM_MAX_US 2000u
#define SERVO_CENTER_US 1500u

/* --- UART (HW-06): USART1 nạp firmware; USART3 nhận RC qua header J3 --- */
#define RC_UART_BAUD 115200u /* iBus (SDD §6.4) */

/* --- LED trạng thái (HW-08): D2 ở PB1, active-low --- */
#define LED_PORT 'B'
#define LED_PIN 1u
