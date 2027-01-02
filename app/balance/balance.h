/* app/balance/balance.h */

#ifndef BALANCE_BALANCE_H
#define BALANCE_BALANCE_H

#include <stdint.h>

#include "lpf.h"

/* Cascade that holds the robot at its start position:
 *   position (PI) -> velocity setpoint -> speed (P) -> pitch setpoint -> angle (PD)
 * Everything is in the wheel frame: +x is the direction of positive wheel speed, pitch > 0 is the
 * body leaning toward +x. All gains are then positive. No hardware access. */
typedef struct
{
    float kp_angle;
    float kd_angle;
    float kp_speed;
    float kp_pos;
    float ki_pos;

    float pitch;       /* [rad] */
    float pitch_rate;  /* [rad/s] filtered */
    float pos;         /* [m] */
    float vel;         /* [m/s] filtered, from the commanded wheel speed */
    float pos_err;     /* [m] */
    float pos_int;     /* [m*s] */
    float vel_sp;      /* [m/s] */
    float pitch_sp;    /* [rad] */
    float dv;          /* [m/s] wheel speed change of this step */
    float wheel_speed; /* [rad/s] output */
    float accel;       /* [m/s^2] filtered, from the change of wheel_speed */

    lpf_t pitch_rate_lpf;
    lpf_t vel_lpf;
    lpf_t accel_lpf;
} balance_t;

void balance_init(balance_t *ctrl);
void balance_reset(balance_t *ctrl);

/* One control step, called every CONTROL_DT. imu_angle [rad] and imu_gyro [deg/s] about the same
 * axis; pos_steps: average step count of both wheels. Returns the wheel speed [rad/s]. */
float balance_update(balance_t *ctrl, float imu_angle, float imu_gyro, int32_t pos_steps);

#endif /* BALANCE_BALANCE_H */
