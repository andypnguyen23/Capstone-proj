/*
 * lsm6ds3.c
 *
 * Hardware-independent LSM6DS3 driver. See lsm6ds3.h.
 */

#include "lsm6ds3.h"

static int write_reg(lsm6ds3_t *dev, uint8_t reg, uint8_t val)
{
    return dev->bus.write(dev->bus.ctx, reg, &val, 1);
}

int lsm6ds3_init(lsm6ds3_t *dev, const lsm6ds3_bus_t *bus)
{
    if (dev == 0 || bus == 0 || bus->read == 0 || bus->write == 0 || bus->delay_ms == 0) {
        return LSM6DS3_ERR_ARG;
    }
    dev->bus = *bus;

    /* The first read after a reset can fail, so retry before giving up. */
    int found = 0;
    for (int tries = 0; tries < LSM6DS3_ID_RETRIES; tries++) {
        uint8_t id = 0;
        if (dev->bus.read(dev->bus.ctx, LSM6DS3_REG_WHO_AM_I, &id, 1) != 0) {
            return LSM6DS3_ERR_BUS;
        }
        if (id == LSM6DS3_WHO_AM_I_VALUE) {
            found = 1;
            break;
        }
        if (tries < LSM6DS3_ID_RETRIES - 1) {
            dev->bus.delay_ms(dev->bus.ctx, LSM6DS3_RETRY_DELAY_MS);
        }
    }
    if (!found) {
        return LSM6DS3_ERR_ID;
    }

    if (write_reg(dev, LSM6DS3_REG_CTRL3_C, 0x44) != 0) return LSM6DS3_ERR_BUS;  /* BDU + address auto-increment */
    if (write_reg(dev, LSM6DS3_REG_CTRL1_XL, 0x40) != 0) return LSM6DS3_ERR_BUS; /* 104 Hz, 2 g */
    if (write_reg(dev, LSM6DS3_REG_CTRL2_G, 0x40) != 0) return LSM6DS3_ERR_BUS;  /* 104 Hz, 245 dps */
    if (write_reg(dev, LSM6DS3_REG_INT1_CTRL, 0x03) != 0) return LSM6DS3_ERR_BUS; /* data ready on INT1 */

    return LSM6DS3_OK;
}

int lsm6ds3_read_raw(lsm6ds3_t *dev, lsm6ds3_raw_t *out)
{
    if (dev == 0 || out == 0) {
        return LSM6DS3_ERR_ARG;
    }

    uint8_t b[12];
    if (dev->bus.read(dev->bus.ctx, LSM6DS3_REG_OUTX_L_G, b, 12) != 0) {
        return LSM6DS3_ERR_BUS;
    }

    /* Each value is two bytes, low byte first. */
    out->gx = (int16_t)(((uint16_t)b[1]  << 8) | b[0]);
    out->gy = (int16_t)(((uint16_t)b[3]  << 8) | b[2]);
    out->gz = (int16_t)(((uint16_t)b[5]  << 8) | b[4]);
    out->ax = (int16_t)(((uint16_t)b[7]  << 8) | b[6]);
    out->ay = (int16_t)(((uint16_t)b[9]  << 8) | b[8]);
    out->az = (int16_t)(((uint16_t)b[11] << 8) | b[10]);
    return LSM6DS3_OK;
}

void lsm6ds3_raw_to_units(const lsm6ds3_raw_t *raw, lsm6ds3_data_t *out)
{
    /* 2 g range: 0.061 mg per count. 245 dps range: 8.75 mdps per count. */
    out->ax_mg   = (int32_t)raw->ax * 61 / 1000;
    out->ay_mg   = (int32_t)raw->ay * 61 / 1000;
    out->az_mg   = (int32_t)raw->az * 61 / 1000;
    out->gx_mdps = (int32_t)raw->gx * 875 / 100;
    out->gy_mdps = (int32_t)raw->gy * 875 / 100;
    out->gz_mdps = (int32_t)raw->gz * 875 / 100;
}
