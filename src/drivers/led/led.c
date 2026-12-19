#include "led.h"

#include "stm32f103xb.h"

#define LED_PIN_MASK (1u << 1) /* PB1 */

void led_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    GPIOB->CRL &= ~(0xFu << 4);
    GPIOB->CRL |= (0x2u << 4); /* PB1: output 2 MHz, push-pull */
    led_set(false);
}

void led_set(bool on)
{
    if (on) {
        GPIOB->BRR = LED_PIN_MASK; /* active-low */
    } else {
        GPIOB->BSRR = LED_PIN_MASK;
    }
}
