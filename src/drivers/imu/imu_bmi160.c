#include "imu.h"

#include <stddef.h>

#include "stm32f103xb.h"

#include "config/board_config.h"

#define BMI160_CHIP_ID 0xD1u
#define REG_CHIP_ID 0x00u
#define REG_PMU_STATUS 0x03u
#define REG_ACC_X 0x0Cu
#define REG_ACC_CONF 0x40u
#define REG_ACC_RANGE 0x41u
#define REG_GYR_CONF 0x42u
#define REG_GYR_RANGE 0x43u
#define REG_CMD 0x7Eu

#define CS_HIGH() (GPIOB->BSRR = (1u << 0))
#define CS_LOW() (GPIOB->BRR = (1u << 0))

static void delay_loops(uint32_t count)
{
    volatile uint32_t i;

    for (i = 0; i < count; i++) {
    }
}

static uint8_t spi_transfer(uint8_t data)
{
    uint32_t timeout = 100000u;

    while ((SPI1->SR & SPI_SR_TXE) == 0 && timeout > 0) {
        timeout--;
    }
    SPI1->DR = data;
    timeout = 100000u;
    while ((SPI1->SR & SPI_SR_RXNE) == 0 && timeout > 0) {
        timeout--;
    }
    return (uint8_t)SPI1->DR;
}

static void switch_to_spi(void)
{
    CS_LOW();
    (void)spi_transfer(0x80u | 0x7Fu);
    (void)spi_transfer(0u);
    CS_HIGH();
    delay_loops(72000u); /* ~1 ms */
}

static bool read_regs(uint8_t addr, uint8_t *buf, uint32_t len)
{
    (void)SPI1->DR;
    (void)SPI1->SR; /* clear stale OVR */
    CS_LOW();
    (void)spi_transfer(0x80u | (addr & 0x7Fu));
    for (uint32_t i = 0; i < len; i++) {
        buf[i] = spi_transfer(0u);
    }
    CS_HIGH();
    return (SPI1->SR & (SPI_SR_OVR | SPI_SR_MODF)) == 0;
}

static bool write_reg(uint8_t addr, uint8_t value)
{
    CS_LOW();
    (void)spi_transfer(addr & 0x7Fu);
    (void)spi_transfer(value);
    CS_HIGH();
    delay_loops(7200u);
    return (SPI1->SR & (SPI_SR_OVR | SPI_SR_MODF)) == 0;
}

static bool run_cmd(uint8_t cmd)
{
    uint8_t status = 1u;
    uint32_t timeout = 100000u;

    if (!write_reg(REG_CMD, cmd)) {
        return false;
    }
    while (status != 0 && timeout > 0) {
        if (!read_regs(REG_CMD, &status, 1u)) {
            return false;
        }
        timeout--;
    }
    return status == 0;
}

static bool set_odr_800(uint8_t conf_reg)
{
    uint8_t conf = 0;

    if (!read_regs(conf_reg, &conf, 1u)) {
        return false;
    }
    conf = (uint8_t)((conf & 0xF0u) | 0x0Cu); /* ODR bits: 1100 = 800 Hz */
    return write_reg(conf_reg, conf);
}

bool imu_init(void)
{
    uint8_t chip_id = 0;
    uint8_t pmu_status = 0;
    uint32_t timeout = 100000u;

    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPAEN | RCC_APB2ENR_SPI1EN;

    GPIOA->CRL &= ~(0xFu << 20); /* PA5 SCK */
    GPIOA->CRL &= ~(0xFu << 24); /* PA6 MISO */
    GPIOA->CRL &= ~(0xFu << 28); /* PA7 MOSI */
    GPIOA->CRL |= (0xBu << 20); /* AF push-pull 50 MHz */
    GPIOA->CRL |= (0x4u << 24); /* floating input */
    GPIOA->CRL |= (0xBu << 28);
    GPIOB->CRL &= ~0xFu; /* PB0 CS */
    GPIOB->CRL |= 0x2u; /* output 2 MHz push-pull */
    CS_HIGH();

    /* SPI1: master, mode 0, /8 = 9 MHz, software NSS. */
    SPI1->CR1 = (1u << 2) | (2u << 3) | (1u << 6) | (1u << 8) | (1u << 9);
    SPI1->CR2 = 0;

    switch_to_spi();
    if (!run_cmd(0xB6u)) { /* soft reset */
        return false;
    }
    switch_to_spi(); /* reset restores I2C interface */

    if (!read_regs(REG_CHIP_ID, &chip_id, 1u) || chip_id != BMI160_CHIP_ID) {
        return false;
    }

    if (!write_reg(REG_ACC_RANGE, 0x08u)) { /* +/-8 g */
        return false;
    }
    if (!write_reg(REG_GYR_RANGE, 0x00u)) { /* +/-2000 deg/s */
        return false;
    }
    if (!set_odr_800(REG_ACC_CONF) || !set_odr_800(REG_GYR_CONF)) {
        return false;
    }

    if (!run_cmd(0x11u) || !run_cmd(0x15u)) { /* accel/gyro normal */
        return false;
    }

    while (timeout > 0) {
        if (!read_regs(REG_PMU_STATUS, &pmu_status, 1u)) {
            return false;
        }
        if ((pmu_status & 0x34u) == 0x14u) {
            return true;
        }
        timeout--;
        delay_loops(7200u);
    }
    return false;
}



bool imu_read(imu_sample_t *sample)
{
    static uint32_t ok_count = 0;

    uint8_t raw[12];

    if (sample == NULL) {
        return false;
    }
    if (!read_regs(REG_ACC_X, raw, 12u)) {
        return false;
    }

    /* Register order 0x0C..0x17: gyro X/Y/Z, then accel X/Y/Z. */
    for (uint32_t axis = 0; axis < 3u; axis++) {
        int16_t gyro = (int16_t)((uint16_t)raw[axis * 2u] |
                                 ((uint16_t)raw[axis * 2u + 1u] << 8));
        int16_t accel = (int16_t)((uint16_t)raw[6u + axis * 2u] |
                                  ((uint16_t)raw[6u + axis * 2u + 1u] << 8));

        sample->accel_m_s2[axis] = (float)accel / 4096.0f * 9.80665f;
        sample->gyro_deg_s[axis] = (float)gyro / 16.384f;
    }

    ok_count++;
    if (ok_count >= 400u) {
        uint8_t chip_id = 0;
        uint8_t pmu_status = 0;

        ok_count = 0;
        if (!read_regs(REG_CHIP_ID, &chip_id, 1u) || chip_id != BMI160_CHIP_ID ||
            !read_regs(REG_PMU_STATUS, &pmu_status, 1u) ||
            (pmu_status & 0x34u) != 0x14u) {
            return false;
        }
    }
    return true;
}

