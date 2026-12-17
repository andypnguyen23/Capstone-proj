/*
 * lsm6ds3.h
 *
 * Hardware-independent driver for the LSM6DS3 accelerometer/gyroscope.
 * This file and lsm6ds3.c include no STM32 headers. All bus access and
 * delays go through the function pointers in lsm6ds3_bus_t, so the same
 * code runs on the STM32 (see lsm6ds3_port.c) and in PC unit tests
 * (see tests/test_lsm6ds3.c).
 */

#ifndef LSM6DS3_H
#define LSM6DS3_H

#include <stdint.h>

#define LSM6DS3_WHO_AM_I_VALUE   0x69
#define LSM6DS3_ID_RETRIES       5
#define LSM6DS3_RETRY_DELAY_MS   20

/* Register addresses */
#define LSM6DS3_REG_INT1_CTRL    0x0D
#define LSM6DS3_REG_WHO_AM_I     0x0F
#define LSM6DS3_REG_CTRL1_XL     0x10
#define LSM6DS3_REG_CTRL2_G      0x11
#define LSM6DS3_REG_CTRL3_C      0x12
#define LSM6DS3_REG_OUTX_L_G     0x22   /* gyro X low byte; accel follows at 0x28 */

/* Return codes */
#define LSM6DS3_OK               0
#define LSM6DS3_ERR_BUS         (-1)    /* a bus read or write failed */
#define LSM6DS3_ERR_ID          (-2)    /* WHO_AM_I never matched */
#define LSM6DS3_ERR_ARG         (-3)    /* null pointer argument */

/*
 * Bus access supplied by the platform. read and write return 0 on success
 * and nonzero on failure. The platform code handles the details of the bus
 * (chip select, the SPI read bit, etc.).
 */
typedef struct {
    int  (*write)(void *ctx, uint8_t reg, const uint8_t *data, uint16_t len);
    int  (*read)(void *ctx, uint8_t reg, uint8_t *data, uint16_t len);
    void (*delay_ms)(void *ctx, uint32_t ms);
    void *ctx;                          /* passed back to every callback */
} lsm6ds3_bus_t;

typedef struct {
    lsm6ds3_bus_t bus;
} lsm6ds3_t;

/* Raw sensor counts */
typedef struct {
    int16_t ax, ay, az;
    int16_t gx, gy, gz;
} lsm6ds3_raw_t;

/* Converted values: acceleration in milli-g, rotation rate in milli-deg/s */
typedef struct {
    int32_t ax_mg, ay_mg, az_mg;
    int32_t gx_mdps, gy_mdps, gz_mdps;
} lsm6ds3_data_t;

/*
 * Checks WHO_AM_I (retrying a few times, since the first read after a reset
 * can fail), then configures 104 Hz output, 2 g and 245 dps full scale, block
 * data update, and the data-ready signal on INT1.
 */
int lsm6ds3_init(lsm6ds3_t *dev, const lsm6ds3_bus_t *bus);

/* Reads gyro and accelerometer output registers in one 12-byte burst. */
int lsm6ds3_read_raw(lsm6ds3_t *dev, lsm6ds3_raw_t *out);

/* Converts raw counts to physical units for the ranges set in init. */
void lsm6ds3_raw_to_units(const lsm6ds3_raw_t *raw, lsm6ds3_data_t *out);

#endif /* LSM6DS3_H */
