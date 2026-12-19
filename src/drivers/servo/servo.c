#include "servo.h"

#include "stm32f103xb.h"

#include "common/math_utils.h"

#define SERVO_CHANNELS 4u /* S1..S4 */

/* 1 tick = 1 us: 72 MHz timer clock, PSC=71; ARR=19999 -> 50 Hz. */
void servo_set_us(uint8_t index, uint32_t us)
{
    if (index >= SERVO_CHANNELS) {
        return;
    }
    us = clamp_u32(us, 1000u, 2000u);
    (&TIM4->CCR1)[index] = us;
}

bool servo_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;

    /* PB6..PB9: AF push-pull, 50 MHz. */
    GPIOB->CRL &= ~(0xFu << 24);
    GPIOB->CRL &= ~(0xFu << 28);
    GPIOB->CRL |= (0xBu << 24);
    GPIOB->CRL |= (0xBu << 28);
    GPIOB->CRH &= ~0xFu;
    GPIOB->CRH &= ~(0xFu << 4);
    GPIOB->CRH |= 0xBu;
    GPIOB->CRH |= (0xBu << 4);

    TIM4->PSC = 71u;
    TIM4->ARR = 19999u;

    /* CH1..CH4: PWM mode 1 + preload. */
    TIM4->CCMR1 = (6u << 4) | (6u << 12) | (1u << 3) | (1u << 11);
    TIM4->CCMR2 = (6u << 4) | (6u << 12) | (1u << 3) | (1u << 11);
    TIM4->CCER = (1u << 0) | (1u << 4) | (1u << 8) | (1u << 12);

    for (uint8_t i = 0; i < SERVO_CHANNELS; i++) {
        servo_set_us(i, 1500u);
    }

    TIM4->EGR = TIM_EGR_UG;
    TIM4->CR1 |= TIM_CR1_CEN;

    return true;
}
