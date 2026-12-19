/*
 * main.c — entry duy nhất: khởi tạo + superloop 400 Hz (SDD FC-FW-SDD-001 §6.1).
 *
 * Giai đoạn 0 (base): skeleton khung dự án, CHƯA có logic khởi tạo phần cứng.
 * Logic clock/LED và từng driver sẽ được triển khai theo từng hạng mục
 * trên nhánh git riêng và chỉ merge vào main sau khi test bench đạt
 * (xem AGENTS.md §8 và docs/bench/).
 */
#include "config/fc_config.h"

int main(void)
{
    /* TODO: feat/clock-led — board_clock_init() 72 MHz, timebase, LED. */
    while (1) {
    }
}
