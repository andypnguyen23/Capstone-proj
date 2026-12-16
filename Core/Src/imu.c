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

void imu_init(void)
{
	imu_write_reg(0x12, 0x44);              // CTRL3_C: block data update + address auto-increment
	imu_write_reg(LSM6DS3_CTRL1_XL, 0x40);  // 104 Hz, 2 g full scale
	imu_write_reg(LSM6DS3_CTRL2_G,  0x40);  // 104 Hz, 245 dps full scale
    imu_write_reg(LSM6DS3_INT1_CTRL, 0x03);   // INT1 on accelerometer and gyro data ready
}

void imu_read_raw(imu_raw_t *d)
{
    uint8_t tx[13] = { (uint8_t)(LSM6DS3_OUTX_L_G | 0x80) };
    uint8_t rx[13] = {0};

    cs_low();
    HAL_SPI_TransmitReceive(&hspi1, tx, rx, 13, 100);
    cs_high();

    d->gx = (int16_t)((rx[2]  << 8) | rx[1]);
    d->gy = (int16_t)((rx[4]  << 8) | rx[3]);
    d->gz = (int16_t)((rx[6]  << 8) | rx[5]);
    d->ax = (int16_t)((rx[8]  << 8) | rx[7]);
    d->ay = (int16_t)((rx[10] << 8) | rx[9]);
    d->az = (int16_t)((rx[12] << 8) | rx[11]);
}
