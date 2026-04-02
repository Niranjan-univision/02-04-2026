#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/of.h>
#include <linux/kernel.h>
#include <linux/math64.h>

/* Registers */
#define BMP280_REG_CTRL_MEAS 0xF4
#define BMP280_REG_CONFIG    0xF5

struct bmp280_calib {
    u16 dig_T1;
    s16 dig_T2, dig_T3;
    u16 dig_P1;
    s16 dig_P2, dig_P3, dig_P4, dig_P5;
    s16 dig_P6, dig_P7, dig_P8, dig_P9;
};

struct bmp280_data {
    struct i2c_client *client;
    struct bmp280_calib calib;
    int t_fine;
};

/* Read calibration */
static void bmp280_read_calib(struct bmp280_data *data)
{
    u8 buf[24];
    struct i2c_client *c = data->client;

    i2c_smbus_read_i2c_block_data(c, 0x88, 24, buf);

    data->calib.dig_T1 = buf[1] << 8 | buf[0];
    data->calib.dig_T2 = buf[3] << 8 | buf[2];
    data->calib.dig_T3 = buf[5] << 8 | buf[4];

    data->calib.dig_P1 = buf[7] << 8 | buf[6];
    data->calib.dig_P2 = buf[9] << 8 | buf[8];
    data->calib.dig_P3 = buf[11] << 8 | buf[10];
    data->calib.dig_P4 = buf[13] << 8 | buf[12];
    data->calib.dig_P5 = buf[15] << 8 | buf[14];
    data->calib.dig_P6 = buf[17] << 8 | buf[16];
    data->calib.dig_P7 = buf[19] << 8 | buf[18];
    data->calib.dig_P8 = buf[21] << 8 | buf[20];
    data->calib.dig_P9 = buf[23] << 8 | buf[22];
}

/* Configure sensor */
static void bmp280_configure(struct bmp280_data *data)
{
    struct i2c_client *c = data->client;

    i2c_smbus_write_byte_data(c, BMP280_REG_CTRL_MEAS, 0x27);
    i2c_smbus_write_byte_data(c, BMP280_REG_CONFIG, 0xA0);
}

/* Read temperature (returns value in 0.01 °C) */
static int bmp280_read_temp(struct bmp280_data *data)
{
    u8 buf[3];
    int adc_T;
    struct i2c_client *c = data->client;

    i2c_smbus_read_i2c_block_data(c, 0xFA, 3, buf);
    adc_T = (buf[0] << 12) | (buf[1] << 4) | (buf[2] >> 4);

    int var1 = ((((adc_T >> 3) - ((int)data->calib.dig_T1 << 1))) *
                ((int)data->calib.dig_T2)) >> 11;

    int var2 = (((((adc_T >> 4) - ((int)data->calib.dig_T1)) *
                  ((adc_T >> 4) - ((int)data->calib.dig_T1))) >> 12) *
                ((int)data->calib.dig_T3)) >> 14;

    data->t_fine = var1 + var2;

    return (data->t_fine * 5 + 128) >> 8;
}

/* Read pressure (Pa) */
static int bmp280_read_pressure(struct bmp280_data *data)
{
    u8 buf[3];
    int adc_P;
    struct i2c_client *c = data->client;

    i2c_smbus_read_i2c_block_data(c, 0xF7, 3, buf);
    adc_P = (buf[0] << 12) | (buf[1] << 4) | (buf[2] >> 4);

    s64 var1, var2, p;

    var1 = (s64)data->t_fine - 128000;
    var2 = var1 * var1 * data->calib.dig_P6;
    var2 += (var1 * data->calib.dig_P5) << 17;
    var2 += ((s64)data->calib.dig_P4) << 35;

    var1 = ((var1 * var1 * data->calib.dig_P3) >> 8) +
           ((var1 * data->calib.dig_P2) << 12);

    var1 = (((((s64)1) << 47) + var1) * data->calib.dig_P1) >> 33;

    if (var1 == 0)
        return 0;

    p = 1048576 - adc_P;
    p = div64_s64((p << 31) - var2, var1);
    p = p * 3125;

    var1 = (data->calib.dig_P9 * (p >> 13) * (p >> 13)) >> 25;
    var2 = (data->calib.dig_P8 * p) >> 19;

    p = ((p + var1 + var2) >> 8);

    return (int)p;
}

/* SYSFS */
static ssize_t temp_show(struct device *dev,
                         struct device_attribute *attr, char *buf)
{
    struct bmp280_data *data = dev_get_drvdata(dev);
    int t = bmp280_read_temp(data);

    return sprintf(buf, "%d.%02d\n", t / 100, t % 100);
}
static DEVICE_ATTR_RO(temp);

static ssize_t pressure_show(struct device *dev,
                             struct device_attribute *attr, char *buf)
{
    struct bmp280_data *data = dev_get_drvdata(dev);
    int p = bmp280_read_pressure(data);

    return sprintf(buf, "%d\n", p);
}
static DEVICE_ATTR_RO(pressure);

static struct attribute *bmp280_attrs[] = {
    &dev_attr_temp.attr,
    &dev_attr_pressure.attr,
    NULL,
};

static const struct attribute_group bmp280_group = {
    .attrs = bmp280_attrs,
};

/* PROBE */
static int bmp280_probe(struct i2c_client *client)
{
    struct bmp280_data *data;
    int ret;

    data = devm_kzalloc(&client->dev, sizeof(*data), GFP_KERNEL);
    if (!data)
        return -ENOMEM;

    data->client = client;
    i2c_set_clientdata(client, data);

    bmp280_read_calib(data);
    bmp280_configure(data);

    ret = sysfs_create_group(&client->dev.kobj, &bmp280_group);
    if (ret)
        return ret;

    dev_info(&client->dev, "BMP280 driver loaded\n");
    return 0;
}

static void bmp280_remove(struct i2c_client *client)
{
    sysfs_remove_group(&client->dev.kobj, &bmp280_group);
}

/* DTS match */
static const struct of_device_id bmp280_of_match[] = {
    { .compatible = "mycompany,bmp280" },
    {}
};
MODULE_DEVICE_TABLE(of, bmp280_of_match);

static struct i2c_driver bmp280_driver = {
    .driver = {
        .name = "bmp280_custom",
        .of_match_table = bmp280_of_match,
    },
    .probe = bmp280_probe,
    .remove = bmp280_remove,
};

module_i2c_driver(bmp280_driver);

MODULE_LICENSE("GPL");
