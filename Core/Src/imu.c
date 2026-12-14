/*
 * imu.c
 *
 *  Created on: Dec 14, 2026
 *      Author: 23aph
 */

#include "imu.h"

extern SPI_HandleTypeDef hspi1;

static void cs_low(void)
{
    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_RESET);
}

static void cs_high(void)
{
    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_SET);
}

uint8_t imu_read_reg(uint8_t reg)
{
    uint8_t tx[2] = { (uint8_t)(reg | 0x80), 0x00 };
    uint8_t rx[2] = { 0, 0 };

    cs_low();
    HAL_SPI_TransmitReceive(&hspi1, tx, rx, 2, 100);
    cs_high();

    return rx[1];
}

void imu_write_reg(uint8_t reg, uint8_t val)
{
    uint8_t tx[2] = { (uint8_t)(reg & 0x7F), val };

    cs_low();
    HAL_SPI_Transmit(&hspi1, tx, 2, 100);
    cs_high();
}
