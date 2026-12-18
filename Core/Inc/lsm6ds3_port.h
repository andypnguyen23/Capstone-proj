/*
 * lsm6ds3_port.h
 *
 * The STM32-specific part of the IMU driver: SPI1 + the IMU_CS pin + HAL_Delay.
 */

#ifndef LSM6DS3_PORT_H
#define LSM6DS3_PORT_H

#include "lsm6ds3.h"

extern const lsm6ds3_bus_t lsm6ds3_stm32_bus;

/* Creates the SPI bus mutex. Call after osKernelInitialize() and before starting the tasks. */
void lsm6ds3_port_init(void);

#endif /* LSM6DS3_PORT_H */
