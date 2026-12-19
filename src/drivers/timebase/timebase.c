#include "timebase.h"

#include "stm32f103xb.h"

#include "config/board_config.h"

extern uint32_t SystemCoreClock;

static volatile uint32_t tick_ms;

void SysTick_Handler(void)
{
    tick_ms++;
}

void timebase_init(void)
{
    NVIC_SetPriority(SysTick_IRQn, 3); /* below USART3 */
    SysTick->LOAD = SystemCoreClock / 1000u - 1u;
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk |
                    SysTick_CTRL_ENABLE_Msk;
}

uint64_t timebase_now_us(void)
{
    uint32_t before;
    uint32_t after;
    uint32_t val;

    do {
        before = tick_ms;
        val = SysTick->VAL;
        after = tick_ms;
    } while (before != after);

    uint32_t frac_us = ((BOARD_SYSCLK_HZ / 1000u - 1u) - val) /
                       (BOARD_SYSCLK_HZ / 1000000u);
    return (uint64_t)after * 1000u + frac_us;
}
