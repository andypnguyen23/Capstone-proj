/*
 * imu.h
 *
 *  Created on: Dec 14, 2026
 *      Author: 23aph
 */

#ifndef INC_IMU_H_
#define INC_IMU_H_

#include "main.h"
#include <stdint.h>

#define LSM6DS3_WHO_AM_I   0x0F
#define LSM6DS3_CTRL1_XL   0x10
#define LSM6DS3_CTRL2_G    0x11
#define LSM6DS3_OUTX_L_G   0x22
#define LSM6DS3_OUTX_L_XL  0x28
#define LSM6DS3_INT1_CTRL  0x0D

typedef struct {
    int16_t ax, ay, az;
    int16_t gx, gy, gz;
} imu_raw_t;

uint8_t imu_read_reg(uint8_t reg);
void imu_write_reg(uint8_t reg, uint8_t val);
void imu_init(void);
void imu_read_raw(imu_raw_t *d);


#endif /* INC_IMU_H_ */
