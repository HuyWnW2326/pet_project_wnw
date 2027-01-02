/* drivers/mpu6050.h */

#ifndef DRIVERS_MPU6050_H
#define DRIVERS_MPU6050_H

#include <stdint.h>

#include "chip/i2c.h"

/* MPU-6050 accelerometer and gyroscope. No function waits for the chip: the caller sleeps for the
 * times given below, so the driver needs neither a tick nor an OS. The caller configures the bus.
 */

#define MPU6050_ADDR       0x68U /* AD0 = GND */
#define MPU6050_STARTUP_MS 100U  /* after power-up, mpu6050_reset() and mpu6050_config() */
#define MPU6050_SAMPLE_LEN 12U   /* accel XYZ, temperature, gyro XY */

typedef enum
{
    MPU6050_DLPF_260HZ,
    MPU6050_DLPF_184HZ,
    MPU6050_DLPF_94HZ,
    MPU6050_DLPF_44HZ,
    MPU6050_DLPF_21HZ,
    MPU6050_DLPF_10HZ,
    MPU6050_DLPF_5HZ
} mpu6050_dlpf_t;

typedef enum
{
    MPU6050_GYRO_250DPS,
    MPU6050_GYRO_500DPS,
    MPU6050_GYRO_1000DPS,
    MPU6050_GYRO_2000DPS
} mpu6050_gyro_range_t;

typedef enum
{
    MPU6050_ACCEL_2G,
    MPU6050_ACCEL_4G,
    MPU6050_ACCEL_8G,
    MPU6050_ACCEL_16G
} mpu6050_accel_range_t;

typedef struct
{
    mpu6050_dlpf_t dlpf;
    mpu6050_gyro_range_t gyro;
    mpu6050_accel_range_t accel;
} mpu6050_cfg_t;

typedef struct
{
    i2c_id_t i2c;
    uint8_t addr;
    uint8_t who_am_i;  /* value read by mpu6050_probe(), 0 if no answer */
    float gyro_scale;  /* [deg/s per LSB] */
    float accel_scale; /* [g per LSB] */
    uint8_t buf[MPU6050_SAMPLE_LEN];
} mpu6050_t;

/* The axes needed for a rotation about Y. */
typedef struct
{
    float ax; /* [g] */
    float az; /* [g] */
    float gy; /* [deg/s] */
} mpu6050_sample_t;

/* Polling calls return 0 or an error of i2c_read() / i2c_write(). */

/* Bind dev to the bus and check WHO_AM_I, which answers even while the chip sleeps.
 * -ERR_NODEV: no answer (who_am_i is 0) or an unknown chip. */
int mpu6050_probe(mpu6050_t *dev, i2c_id_t i2c, uint8_t addr);

/* Back to the reset values, asleep. Then wait MPU6050_STARTUP_MS. */
int mpu6050_reset(mpu6050_t *dev);

/* Wake the chip on the gyro PLL and set filter and ranges. Then wait MPU6050_STARTUP_MS. */
int mpu6050_config(mpu6050_t *dev, const mpu6050_cfg_t *cfg);

int mpu6050_read(mpu6050_t *dev, mpu6050_sample_t *sample);

/* Same read by interrupt and DMA; see i2c_read_start(). When cb reports 0, and before the next
 * read, mpu6050_get_sample() converts the result. */
int mpu6050_read_start(mpu6050_t *dev, i2c_cb_t cb, void *arg);
void mpu6050_get_sample(const mpu6050_t *dev, mpu6050_sample_t *sample);

#endif /* DRIVERS_MPU6050_H */
