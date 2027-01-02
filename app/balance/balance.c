/* app/balance/balance.c */

#include <stdint.h>

#include "balance.h"
#include "config.h"
#include "util.h"

void balance_init(balance_t *ctrl)
{
    ctrl->kp_angle = BAL_KP_ANGLE;
    ctrl->kd_angle = BAL_KD_ANGLE;
    ctrl->kp_speed = BAL_KP_SPEED;
    ctrl->kp_pos   = BAL_KP_POS;
    ctrl->ki_pos   = BAL_KI_POS;

    lpf_init(&ctrl->pitch_rate_lpf, BAL_PITCH_RATE_LPF);
    lpf_init(&ctrl->vel_lpf, BAL_VEL_LPF);
    lpf_init(&ctrl->accel_lpf, BAL_ACCEL_LPF);
    balance_reset(ctrl);
}

void balance_reset(balance_t *ctrl)
{
    ctrl->pos_int     = 0.0f;
    ctrl->wheel_speed = 0.0f;
    ctrl->accel       = 0.0f;
    lpf_reset(&ctrl->pitch_rate_lpf);
    lpf_reset(&ctrl->vel_lpf);
    lpf_reset(&ctrl->accel_lpf);
}

float balance_update(balance_t *ctrl, float imu_angle, float imu_gyro, int32_t pos_steps)
{
    /* Measurements in the wheel frame. Steppers do not slip under normal load, so the last
     * commanded speed is the measured speed. */
    ctrl->pitch      = PITCH_SIGN * (imu_angle + PITCH_OFFSET);
    ctrl->pitch_rate = lpf_update(&ctrl->pitch_rate_lpf, PITCH_SIGN * imu_gyro * UTIL_DEG2RAD);
    ctrl->pos        = (float)pos_steps * M_PER_STEP;
    ctrl->vel        = lpf_update(&ctrl->vel_lpf, ctrl->wheel_speed * WHEEL_RADIUS);

    /* Position loop (PI); the target is where balancing started. Anti-windup keeps ki * pos_int
     * within BAL_VEL_SP_MAX. */
    ctrl->pos_err = util_clamp(-ctrl->pos, -BAL_POS_ERR_MAX, BAL_POS_ERR_MAX);
    if (ctrl->ki_pos > 0.0f)
    {
        float pos_int_max = BAL_VEL_SP_MAX / ctrl->ki_pos;

        ctrl->pos_int =
            util_clamp(ctrl->pos_int + (ctrl->pos_err * CONTROL_DT), -pos_int_max, pos_int_max);
    }
    else
    {
        ctrl->pos_int = 0.0f;
    }
    ctrl->vel_sp = util_clamp((ctrl->kp_pos * ctrl->pos_err) + (ctrl->ki_pos * ctrl->pos_int),
                              -BAL_VEL_SP_MAX, BAL_VEL_SP_MAX);

    /* Speed loop (P): to speed up toward +x the body must first lean toward +x. */
    ctrl->pitch_sp = util_clamp(ctrl->kp_speed * (ctrl->vel_sp - ctrl->vel), -BAL_PITCH_SP_MAX,
                                BAL_PITCH_SP_MAX);

    /* Angle loop (PD): the wheels accelerate toward the fall to get under the body. */
    ctrl->dv = util_clamp((ctrl->kp_angle * (ctrl->pitch - ctrl->pitch_sp)) +
                              (ctrl->kd_angle * ctrl->pitch_rate),
                          -BAL_DV_MAX, BAL_DV_MAX);

    /* The angle loop outputs an acceleration, steppers take a speed. */
    float prev_speed  = ctrl->wheel_speed;
    ctrl->wheel_speed = util_clamp(ctrl->wheel_speed + (ctrl->dv / WHEEL_RADIUS), -WHEEL_SPEED_MAX,
                                   WHEEL_SPEED_MAX);

    /* From the clamped speed, not from dv: at WHEEL_SPEED_MAX the robot stops accelerating. */
    ctrl->accel =
        lpf_update(&ctrl->accel_lpf, (ctrl->wheel_speed - prev_speed) * WHEEL_RADIUS / CONTROL_DT);
    return ctrl->wheel_speed;
}
