#include "motor.h"

#include "stm32f103xb.h"

#include "common/math_utils.h"

#define MOTOR_CHANNELS 2u /* M1, M2 */

void motor_set_us(uint8_t index, uint32_t us)
{
    if (index >= MOTOR_CHANNELS) {
        return;
    }
    us = clamp_u32(us, 1000u, 2000u);
    (&TIM3->CCR1)[index] = us;
}

bool motor_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN | RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    /* Disable JTAG, keep SWD: frees PB4 from NJTRST (HW-05). */
    AFIO->MAPR &= ~AFIO_MAPR_SWJ_CFG_Msk;
    AFIO->MAPR |= (0x2u << 24);
    /* TIM3 partial remap: CH1/PB4, CH2/PB5. */
    AFIO->MAPR &= ~AFIO_MAPR_TIM3_REMAP_Msk;
    AFIO->MAPR |= AFIO_MAPR_TIM3_REMAP_PARTIALREMAP;

    /* PB4/PB5: AF push-pull, 50 MHz. */
    GPIOB->CRL &= ~(0xFu << 16);
    GPIOB->CRL &= ~(0xFu << 20);
    GPIOB->CRL |= (0xBu << 16);
    GPIOB->CRL |= (0xBu << 20);

    /* 1 tick = 1 us: PSC=71, ARR=19999 -> 50 Hz. */
    TIM3->PSC = 71u;
    TIM3->ARR = 19999u;
    TIM3->CCMR1 = (6u << 4) | (6u << 12) | (1u << 3) | (1u << 11);
    TIM3->CCER = (1u << 0) | (1u << 4);

    motor_set_us(0, 1000u);
    motor_set_us(1, 1000u);

    TIM3->EGR = TIM_EGR_UG;
    TIM3->CR1 |= TIM_CR1_CEN;

    return true;
}
