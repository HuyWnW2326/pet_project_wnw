/* app/balance/attitude.h */

#ifndef BALANCE_ATTITUDE_H
#define BALANCE_ATTITUDE_H

#include "drivers/mpu6050.h"

/* Rotation about the MPU Y axis, parallel to the wheel axle on PCB v3. Complementary filter: the
 * gyro for fast motion, the accelerometer against its drift. */
typedef struct
{
    float gy_bias;     /* [deg/s] */
    float ax_comp;     /* [g] the robot's own acceleration on MPU X, removed from ax */
    float gy;          /* [deg/s] bias removed */
    float accel_angle; /* [rad] from the accelerometer alone */
    float angle;       /* [rad] filter output */
} attitude_t;

/* Start from a sample taken at rest. */
void attitude_init(attitude_t *att, float gy_bias, const mpu6050_sample_t *sample);

/* One filter step, called every dt seconds. */
void attitude_update(attitude_t *att, const mpu6050_sample_t *sample, float dt);

#endif /* BALANCE_ATTITUDE_H */
