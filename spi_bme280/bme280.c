#include <linux/module.h>
#include <linux/spi/spi.h>
#include <linux/delay.h>

#define DRIVER_NAME "bmp280_spi"

/* Calibration parameters */
static u16 dig_T1;
static s16 dig_T2, dig_T3;

/* Read multiple bytes helper */
static int bmp280_read_regs(struct spi_device *spi, u8 reg, u8 *buf, int len)
{
    u8 tx = reg | 0x80;  // Set MSB for read
    struct spi_transfer t[2] = {};
    struct spi_message m;

    spi_message_init(&m);

    t[0].tx_buf = &tx;
    t[0].len = 1;
    spi_message_add_tail(&t[0], &m);

    t[1].rx_buf = buf;
    t[1].len = len;
    spi_message_add_tail(&t[1], &m);

    return spi_sync(spi, &m);
}

/* Read calibration data */
static int bmp280_read_calibration(struct spi_device *spi)
{
    u8 buf[6];

    if (bmp280_read_regs(spi, 0x88, buf, 6) < 0)
        return -EIO;

    dig_T1 = (buf[1] << 8) | buf[0];
    dig_T2 = (buf[3] << 8) | buf[2];
    dig_T3 = (buf[5] << 8) | buf[4];

    pr_info("Calibration T1=%u T2=%d T3=%d\n",
            dig_T1, dig_T2, dig_T3);

    return 0;
}

static int bmp280_probe(struct spi_device *spi)
{
    u8 id;
    u8 buf[3];
    s32 var1, var2, t_fine;
    s32 temperature;
    u32 raw_temp;
    u8 ctrl_meas = 0x27;   // Temp x1, Press x1, Normal mode

    spi->mode = SPI_MODE_3;
    spi->bits_per_word = 8;
    spi->max_speed_hz = 1000000;

    if (spi_setup(spi))
        return -EINVAL;

    /* Read Chip ID */
    id = spi_w8r8(spi, 0xD0);
    pr_info("BMP280 Chip ID: 0x%x\n", id);

    /* Read calibration data */
    if (bmp280_read_calibration(spi) < 0)
        return -EIO;

    /* Configure sensor */
    spi_write(spi, (u8[]){0xF4, ctrl_meas}, 2);
    msleep(100);

    /* Read raw temperature */
    if (bmp280_read_regs(spi, 0xFA, buf, 3) < 0)
        return -EIO;

    raw_temp = (buf[0] << 12) | (buf[1] << 4) | (buf[2] >> 4);

    pr_info("Raw Temperature: %u\n", raw_temp);

    /* Temperature compensation formula */
    var1 = ((((raw_temp >> 3) - ((s32)dig_T1 << 1))) * ((s32)dig_T2)) >> 11;
    var2 = (((((raw_temp >> 4) - ((s32)dig_T1)) *
              ((raw_temp >> 4) - ((s32)dig_T1))) >> 12) *
              ((s32)dig_T3)) >> 14;

    t_fine = var1 + var2;
    temperature = (t_fine * 5 + 128) >> 8;

    pr_info("Temperature = %d.%02d °C\n",
            temperature / 100,
            temperature % 100);

    return 0;
}

static void bmp280_remove(struct spi_device *spi)
{
    pr_info("BMP280 driver removed\n");
}

static const struct spi_device_id bmp280_id[] = {
    { "bmp280", 0 },
    { }
};
MODULE_DEVICE_TABLE(spi, bmp280_id);

static struct spi_driver bmp280_driver = {
    .driver = {
        .name = DRIVER_NAME,
    },
    .probe  = bmp280_probe,
    .remove = bmp280_remove,
    .id_table = bmp280_id,
};

module_spi_driver(bmp280_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shivani Narola");
MODULE_DESCRIPTION("BMP280 SPI Driver with Temperature Compensation");
