/*
 * test_lsm6ds3.c
 *
 * Unit tests for the LSM6DS3 driver. They run on a PC against a mock bus, so
 * no STM32 hardware or headers are needed.
 *
 * Build and run: see the Makefile in this folder.
 */

#include <stdio.h>
#include <string.h>
#include "lsm6ds3.h"

static int failures = 0;
static int checks = 0;

#define CHECK_EQ(actual, expected)                                              \
    do {                                                                        \
        long a_ = (long)(actual), e_ = (long)(expected);                        \
        checks++;                                                               \
        if (a_ != e_) {                                                         \
            printf("  FAIL %s:%d: %s = %ld, expected %ld\n",                    \
                   __FILE__, __LINE__, #actual, a_, e_);                        \
            failures++;                                                         \
        }                                                                       \
    } while (0)

/* ---- Mock bus: a fake register file plus a log of what the driver did ---- */

typedef struct {
    uint8_t regs[256];
    int who_fail_count;          /* WHO_AM_I reads that return 0x00 before succeeding */
    int fail_all_reads;          /* make every read return an error */
    int fail_all_writes;         /* make every write return an error */
    int who_reads;               /* how many times WHO_AM_I was read */
    int n_writes;
    uint8_t write_reg[16];
    uint8_t write_val[16];
    int n_delays;
    uint32_t total_delay_ms;
} mock_t;

static int mock_write(void *ctx, uint8_t reg, const uint8_t *data, uint16_t len)
{
    mock_t *m = (mock_t *)ctx;
    if (m->fail_all_writes) {
        return -1;
    }
    for (uint16_t i = 0; i < len; i++) {
        if (m->n_writes < 16) {
            m->write_reg[m->n_writes] = (uint8_t)(reg + i);
            m->write_val[m->n_writes] = data[i];
            m->n_writes++;
        }
        m->regs[(uint8_t)(reg + i)] = data[i];
    }
    return 0;
}

static int mock_read(void *ctx, uint8_t reg, uint8_t *data, uint16_t len)
{
    mock_t *m = (mock_t *)ctx;
    if (m->fail_all_reads) {
        return -1;
    }
    for (uint16_t i = 0; i < len; i++) {
        uint8_t r = (uint8_t)(reg + i);
        if (r == LSM6DS3_REG_WHO_AM_I) {
            m->who_reads++;
            if (m->who_fail_count > 0) {
                m->who_fail_count--;
                data[i] = 0x00;
                continue;
            }
        }
        data[i] = m->regs[r];
    }
    return 0;
}

static void mock_delay(void *ctx, uint32_t ms)
{
    mock_t *m = (mock_t *)ctx;
    m->n_delays++;
    m->total_delay_ms += ms;
}

static void mock_setup(mock_t *m, lsm6ds3_bus_t *bus)
{
    memset(m, 0, sizeof(*m));
    m->regs[LSM6DS3_REG_WHO_AM_I] = LSM6DS3_WHO_AM_I_VALUE;
    bus->write = mock_write;
    bus->read = mock_read;
    bus->delay_ms = mock_delay;
    bus->ctx = m;
}

/* ---- Tests ---- */

static void test_init_ok(void)
{
    printf("test_init_ok\n");
    mock_t m; lsm6ds3_bus_t bus; lsm6ds3_t dev;
    mock_setup(&m, &bus);

    CHECK_EQ(lsm6ds3_init(&dev, &bus), LSM6DS3_OK);
    CHECK_EQ(m.who_reads, 1);
    CHECK_EQ(m.n_delays, 0);

    /* Configuration writes happen in this order. */
    CHECK_EQ(m.n_writes, 4);
    CHECK_EQ(m.write_reg[0], LSM6DS3_REG_CTRL3_C);   CHECK_EQ(m.write_val[0], 0x44);
    CHECK_EQ(m.write_reg[1], LSM6DS3_REG_CTRL1_XL);  CHECK_EQ(m.write_val[1], 0x40);
    CHECK_EQ(m.write_reg[2], LSM6DS3_REG_CTRL2_G);   CHECK_EQ(m.write_val[2], 0x40);
    CHECK_EQ(m.write_reg[3], LSM6DS3_REG_INT1_CTRL); CHECK_EQ(m.write_val[3], 0x03);
}

static void test_init_retries_after_first_failed_read(void)
{
    printf("test_init_retries_after_first_failed_read\n");
    mock_t m; lsm6ds3_bus_t bus; lsm6ds3_t dev;
    mock_setup(&m, &bus);
    m.who_fail_count = 1;            /* first WHO_AM_I read returns 0x00 */

    CHECK_EQ(lsm6ds3_init(&dev, &bus), LSM6DS3_OK);
    CHECK_EQ(m.who_reads, 2);
    CHECK_EQ(m.n_delays, 1);
    CHECK_EQ(m.total_delay_ms, LSM6DS3_RETRY_DELAY_MS);
    CHECK_EQ(m.n_writes, 4);
}

static void test_init_fails_when_id_never_matches(void)
{
    printf("test_init_fails_when_id_never_matches\n");
    mock_t m; lsm6ds3_bus_t bus; lsm6ds3_t dev;
    mock_setup(&m, &bus);
    m.regs[LSM6DS3_REG_WHO_AM_I] = 0x00;

    CHECK_EQ(lsm6ds3_init(&dev, &bus), LSM6DS3_ERR_ID);
    CHECK_EQ(m.who_reads, LSM6DS3_ID_RETRIES);
    CHECK_EQ(m.n_delays, LSM6DS3_ID_RETRIES - 1);
    CHECK_EQ(m.n_writes, 0);         /* must not configure a chip it can't identify */
}

static void test_init_reports_bus_errors(void)
{
    printf("test_init_reports_bus_errors\n");
    mock_t m; lsm6ds3_bus_t bus; lsm6ds3_t dev;

    mock_setup(&m, &bus);
    m.fail_all_reads = 1;
    CHECK_EQ(lsm6ds3_init(&dev, &bus), LSM6DS3_ERR_BUS);

    mock_setup(&m, &bus);
    m.fail_all_writes = 1;
    CHECK_EQ(lsm6ds3_init(&dev, &bus), LSM6DS3_ERR_BUS);
}

static void test_init_rejects_null_arguments(void)
{
    printf("test_init_rejects_null_arguments\n");
    mock_t m; lsm6ds3_bus_t bus; lsm6ds3_t dev;
    mock_setup(&m, &bus);

    CHECK_EQ(lsm6ds3_init(0, &bus), LSM6DS3_ERR_ARG);
    CHECK_EQ(lsm6ds3_init(&dev, 0), LSM6DS3_ERR_ARG);

    bus.read = 0;
    CHECK_EQ(lsm6ds3_init(&dev, &bus), LSM6DS3_ERR_ARG);
}

/* Bytes taken from the logic analyzer capture of a burst read (docs/):
 * MISO returned CE 00 16 FE E5 FF 00 03 A3 00 A8 C1 after the address byte. */
static const uint8_t captured_burst[12] = {
    0xCE, 0x00, 0x16, 0xFE, 0xE5, 0xFF, 0x00, 0x03, 0xA3, 0x00, 0xA8, 0xC1
};

static void test_read_raw_assembles_little_endian_values(void)
{
    printf("test_read_raw_assembles_little_endian_values\n");
    mock_t m; lsm6ds3_bus_t bus; lsm6ds3_t dev; lsm6ds3_raw_t raw;
    mock_setup(&m, &bus);
    CHECK_EQ(lsm6ds3_init(&dev, &bus), LSM6DS3_OK);

    memcpy(&m.regs[LSM6DS3_REG_OUTX_L_G], captured_burst, 12);
    CHECK_EQ(lsm6ds3_read_raw(&dev, &raw), LSM6DS3_OK);

    CHECK_EQ(raw.gx, 206);
    CHECK_EQ(raw.gy, -490);
    CHECK_EQ(raw.gz, -27);
    CHECK_EQ(raw.ax, 768);
    CHECK_EQ(raw.ay, 163);
    CHECK_EQ(raw.az, -15960);
}

static void test_read_raw_reports_bus_error(void)
{
    printf("test_read_raw_reports_bus_error\n");
    mock_t m; lsm6ds3_bus_t bus; lsm6ds3_t dev; lsm6ds3_raw_t raw;
    mock_setup(&m, &bus);
    CHECK_EQ(lsm6ds3_init(&dev, &bus), LSM6DS3_OK);

    m.fail_all_reads = 1;
    CHECK_EQ(lsm6ds3_read_raw(&dev, &raw), LSM6DS3_ERR_BUS);
    CHECK_EQ(lsm6ds3_read_raw(&dev, 0), LSM6DS3_ERR_ARG);
}

static void test_raw_to_units_matches_uart_output(void)
{
    printf("test_raw_to_units_matches_uart_output\n");
    lsm6ds3_raw_t raw = { .ax = 768, .ay = 163, .az = -15960,
                          .gx = 206, .gy = -490, .gz = -27 };
    lsm6ds3_data_t d;
    lsm6ds3_raw_to_units(&raw, &d);

    /* Integer math truncates toward zero. */
    CHECK_EQ(d.ax_mg, 46);
    CHECK_EQ(d.ay_mg, 9);
    CHECK_EQ(d.az_mg, -973);
    CHECK_EQ(d.gx_mdps, 1802);
    CHECK_EQ(d.gy_mdps, -4287);
    CHECK_EQ(d.gz_mdps, -236);
}

static void test_raw_to_units_one_g_and_zero(void)
{
    printf("test_raw_to_units_one_g_and_zero\n");
    lsm6ds3_raw_t raw = { .ax = 0, .ay = 0, .az = 16393, .gx = 0, .gy = 0, .gz = 0 };
    lsm6ds3_data_t d;
    lsm6ds3_raw_to_units(&raw, &d);

    CHECK_EQ(d.ax_mg, 0);
    CHECK_EQ(d.az_mg, 999);          /* 16393 counts is about 1 g */
    CHECK_EQ(d.gz_mdps, 0);
}

int main(void)
{
    test_init_ok();
    test_init_retries_after_first_failed_read();
    test_init_fails_when_id_never_matches();
    test_init_reports_bus_errors();
    test_init_rejects_null_arguments();
    test_read_raw_assembles_little_endian_values();
    test_read_raw_reports_bus_error();
    test_raw_to_units_matches_uart_output();
    test_raw_to_units_one_g_and_zero();

    printf("\n%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
