/*
 * lsm6ds3_port.c
 *
 * The only file in the IMU driver that knows about the STM32 HAL. It
 * implements the bus callbacks over SPI1 with software chip select.
 */

#include "lsm6ds3_port.h"
#include "main.h"
#include <string.h>

extern SPI_HandleTypeDef hspi1;

#define PORT_MAX_WRITE   8
#define PORT_MAX_READ    12

static void cs_low(void)  { HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_RESET); }
static void cs_high(void) { HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_SET); }

static int port_write(void *ctx, uint8_t reg, const uint8_t *data, uint16_t len)
{
    (void)ctx;
    uint8_t buf[1 + PORT_MAX_WRITE];

    if (len > PORT_MAX_WRITE) {
        return -1;
    }
    buf[0] = reg & 0x7F;                 /* top bit clear = write */
    memcpy(&buf[1], data, len);

    cs_low();
    HAL_StatusTypeDef st = HAL_SPI_Transmit(&hspi1, buf, (uint16_t)(len + 1), 100);
    cs_high();
    return (st == HAL_OK) ? 0 : -1;
}

static int port_read(void *ctx, uint8_t reg, uint8_t *data, uint16_t len)
{
    (void)ctx;
    uint8_t tx[1 + PORT_MAX_READ] = {0};
    uint8_t rx[1 + PORT_MAX_READ];

    if (len > PORT_MAX_READ) {
        return -1;
    }
    tx[0] = reg | 0x80;                  /* top bit set = read */

    cs_low();
    HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(&hspi1, tx, rx, (uint16_t)(len + 1), 100);
    cs_high();
    if (st != HAL_OK) {
        return -1;
    }
    memcpy(data, &rx[1], len);           /* rx[0] is the byte clocked in during the address */
    return 0;
}

static void port_delay(void *ctx, uint32_t ms)
{
    (void)ctx;
    HAL_Delay(ms);
}

const lsm6ds3_bus_t lsm6ds3_stm32_bus = {
    port_write,
    port_read,
    port_delay,
    0
};
