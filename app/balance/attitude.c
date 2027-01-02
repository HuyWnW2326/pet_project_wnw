/* app/balance/attitude.c */

#include <math.h>

#include "attitude.h"
#include "config.h"
#include "util.h"

/* A rotation of +angle about Y gives ax = -sin(angle), az = cos(angle): same sign as gy. */
static void attitude_measure(attitude_t *att, const mpu6050_sample_t *sample)
{
    att->gy          = sample->gy - att->gy_bias;
    att->accel_angle = atan2f(-(sample->ax - att->ax_comp), sample->az);
}

void attitude_init(attitude_t *att, float gy_bias, const mpu6050_sample_t *sample)
{
    att->gy_bias = gy_bias;
    att->ax_comp = 0.0f;
    attitude_measure(att, sample);
    att->angle = att->accel_angle;
}

void attitude_update(attitude_t *att, const mpu6050_sample_t *sample, float dt)
{
    attitude_measure(att, sample);
    att->angle = ((1.0f - IMU_COMP_ALPHA) * att->accel_angle) +
                 (IMU_COMP_ALPHA * (att->angle + (att->gy * UTIL_DEG2RAD * dt)));
}
