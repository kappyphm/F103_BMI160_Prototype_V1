#include <stdbool.h>
#include <stdint.h>

#include "stm32f103xb.h"

#include "config/board_config.h"
#include "drivers/led/led.h"
#include "drivers/timebase/timebase.h"

extern uint32_t SystemCoreClock;

static void delay_loops(uint32_t count)
{
    volatile uint32_t i;

    for (i = 0; i < count; i++) {
    }
}

static void led_raw(bool on)
{
    if (on) {
        GPIOB->BRR = (1u << 1);
    } else {
        GPIOB->BSRR = (1u << 1);
    }
}

/* HSE/PLL failure: SOS on PB1 forever, no drivers (SDD 2.4). */
static void clock_fail_sos(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    GPIOB->CRL &= ~(0xFu << 4);
    GPIOB->CRL |= (0x2u << 4);

    for (;;) {
        for (int n = 0; n < 3; n++) {
            led_raw(true);
            delay_loops(400000u);
            led_raw(false);
            delay_loops(400000u);
        }
        for (int n = 0; n < 3; n++) {
            led_raw(true);
            delay_loops(1200000u);
            led_raw(false);
            delay_loops(400000u);
        }
        for (int n = 0; n < 3; n++) {
            led_raw(true);
            delay_loops(400000u);
            led_raw(false);
            delay_loops(400000u);
        }
        delay_loops(2700000u);
    }
}

static void board_clock_init(void)
{
    uint32_t timeout = 1000000u;

    RCC->CR |= RCC_CR_HSEON;
    while ((RCC->CR & RCC_CR_HSERDY) == 0 && timeout > 0) {
        timeout--;
    }
    if (timeout == 0) {
        clock_fail_sos();
    }

    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

    /* APB1 /2, APB2 /1, PLL source HSE, PLL x9. */
    RCC->CFGR = RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL_0 |
                RCC_CFGR_PLLMULL_1 | RCC_CFGR_PLLMULL_2;

    RCC->CR |= RCC_CR_PLLON;
    timeout = 1000000u;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0 && timeout > 0) {
        timeout--;
    }
    if (timeout == 0) {
        clock_fail_sos();
    }

    RCC->CFGR |= RCC_CFGR_SW_PLL;
    timeout = 1000000u;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL && timeout > 0) {
        timeout--;
    }
    if (timeout == 0) {
        clock_fail_sos();
    }

    SystemCoreClock = BOARD_SYSCLK_HZ;
}

int main(void)
{
    board_clock_init();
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
