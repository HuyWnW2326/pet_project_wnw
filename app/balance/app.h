/* app/balance/app.h */

#ifndef BALANCE_APP_H
#define BALANCE_APP_H

#include <stdint.h>

typedef enum
{
    APP_STATE_IMU_SETUP,    /* looking for the IMU, then calibrating it */
    APP_STATE_WAIT_UPRIGHT, /* until the robot is held upright and still */
    APP_STATE_BALANCING,
    APP_STATE_FALLEN
} app_state_t;

/* Wheel frame, as in balance.h. The fields after pitch_rate are 0 unless balancing. */
typedef struct
{
    app_state_t state;
    uint32_t imu_errors; /* samples lost */
    float pitch;         /* [rad] */
    float pitch_rate;    /* [rad/s] */
    float pitch_sp;      /* [rad] */
    float vel;           /* [m/s] */
    float vel_sp;        /* [m/s] */
    float pos;           /* [m] */
    float wheel_speed;   /* [rad/s] */
} app_status_t;

/* Create the control task and its semaphores. Call between OSInit() and OSStart(). */
void app_init(void);

/* Consistent copy of the control task's values. Call from a task. */
void app_get_status(app_status_t *status);

#endif /* BALANCE_APP_H */
