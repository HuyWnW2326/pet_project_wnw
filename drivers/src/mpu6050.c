/* drivers/src/mpu6050.c */

#include <stdint.h>

#include "arch/err.h"
#include "chip/i2c.h"
#include "drivers/mpu6050.h"

#define MPU6050_REG_CONFIG       0x1AU
#define MPU6050_REG_GYRO_CONFIG  0x1BU
#define MPU6050_REG_ACCEL_CONFIG 0x1CU
#define MPU6050_REG_ACCEL_XOUT_H 0x3BU
#define MPU6050_REG_PWR_MGMT_1   0x6BU
#define MPU6050_REG_WHO_AM_I     0x75U

#define MPU6050_WHO_AM_I_GENUINE 0x68U
#define MPU6050_WHO_AM_I_CLONE   0x98U /* register compatible; fitted on the robot PCB v3 */

#define MPU6050_PWR_DEVICE_RESET 0x80U
#define MPU6050_PWR_CLKSEL_GYROX 0x01U /* PLL on gyro X, steadier than the internal 8 MHz RC */
#define MPU6050_FS_SEL_POS       3U

static const float g_mpu6050_gyro_scales[]  = {1.0f / 131.0f, 1.0f / 65.5f, 1.0f / 32.8f,
                                               1.0f / 16.4f};
static const float g_mpu6050_accel_scales[] = {1.0f / 16384.0f, 1.0f / 8192.0f, 1.0f / 4096.0f,
                                               1.0f / 2048.0f};

/* Static: i2c_read_start() still reads it after mpu6050_read_start() has returned. */
static const uint8_t g_mpu6050_sample_reg = MPU6050_REG_ACCEL_XOUT_H;

static int mpu6050_write_reg(const mpu6050_t *dev, uint8_t reg, uint8_t val)
{
    const uint8_t bytes[] = {reg, val};

    return i2c_write(dev->i2c, dev->addr, bytes, sizeof(bytes));
}

static float mpu6050_get_raw(const uint8_t *bytes)
{
    return (float)(int16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
}

int mpu6050_probe(mpu6050_t *dev, i2c_id_t i2c, uint8_t addr)
{
    const uint8_t reg = MPU6050_REG_WHO_AM_I;

    dev->i2c      = i2c;
    dev->addr     = addr;
    dev->who_am_i = 0U;

    int ret = i2c_read(i2c, addr, &reg, 1U, &dev->who_am_i, 1U);

    if (ret != 0)
    {
        return ret;
    }
    if ((dev->who_am_i != MPU6050_WHO_AM_I_GENUINE) && (dev->who_am_i != MPU6050_WHO_AM_I_CLONE))
    {
        return -ERR_NODEV;
    }
    return 0;
}

int mpu6050_reset(mpu6050_t *dev)
{
    return mpu6050_write_reg(dev, MPU6050_REG_PWR_MGMT_1, MPU6050_PWR_DEVICE_RESET);
}

int mpu6050_config(mpu6050_t *dev, const mpu6050_cfg_t *cfg)
{
    /* Wake first: the other registers are written with the chip running. */
    const uint8_t regs[][2] = {
        {MPU6050_REG_PWR_MGMT_1, MPU6050_PWR_CLKSEL_GYROX},
        {MPU6050_REG_GYRO_CONFIG, (uint8_t)((uint32_t)cfg->gyro << MPU6050_FS_SEL_POS)},
        {MPU6050_REG_ACCEL_CONFIG, (uint8_t)((uint32_t)cfg->accel << MPU6050_FS_SEL_POS)},
        {MPU6050_REG_CONFIG, (uint8_t)cfg->dlpf},
    };

    for (uint32_t i = 0; i < (sizeof(regs) / sizeof(regs[0])); i++)
    {
        int ret = mpu6050_write_reg(dev, regs[i][0], regs[i][1]);

        if (ret != 0)
        {
            return ret;
        }
    }

    dev->gyro_scale  = g_mpu6050_gyro_scales[cfg->gyro];
    dev->accel_scale = g_mpu6050_accel_scales[cfg->accel];
    return 0;
}

int mpu6050_read(mpu6050_t *dev, mpu6050_sample_t *sample)
{
    int ret = i2c_read(dev->i2c, dev->addr, &g_mpu6050_sample_reg, 1U, dev->buf, sizeof(dev->buf));

    if (ret == 0)
    {
        mpu6050_get_sample(dev, sample);
    }
    return ret;
}

int mpu6050_read_start(mpu6050_t *dev, i2c_cb_t cb, void *arg)
{
    return i2c_read_start(dev->i2c, dev->addr, &g_mpu6050_sample_reg, 1U, dev->buf,
                          sizeof(dev->buf), cb, arg);
}

/* buf: AX AY AZ TEMP GX GY, two bytes each, high byte first. */
void mpu6050_get_sample(const mpu6050_t *dev, mpu6050_sample_t *sample)
{
    sample->ax = mpu6050_get_raw(&dev->buf[0]) * dev->accel_scale;
    sample->az = mpu6050_get_raw(&dev->buf[4]) * dev->accel_scale;
    sample->gy = mpu6050_get_raw(&dev->buf[10]) * dev->gyro_scale;
}
