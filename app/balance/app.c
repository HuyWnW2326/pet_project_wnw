/* app/balance/app.c */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <ucos_ii.h>

#include "app.h"
#include "attitude.h"
#include "balance.h"
#include "board/board.h"
#include "chip/clock.h"
#include "chip/gpio.h"
#include "chip/i2c.h"
#include "chip/tim.h"
#include "config.h"
#include "drivers/mpu6050.h"
#include "drivers/stepper.h"
#include "util.h"

#define CONTROL_TASK_PRIO      5U
#define CONTROL_TASK_STK_WORDS 256U

#define CONTROL_TIM_HZ 1000000UL /* 1 MHz */

/* OSTimeDly(n) lasts between n - 1 and n ticks; the extra one makes ms a minimum. */
#define MS_TO_TICKS(ms) ((((ms)*OS_TICKS_PER_SEC) / 1000U) + 1U)

/* A sample takes about 0.4 ms at 400 kHz; 2 ticks is the shortest timeout that is surely longer. */
#define IMU_TIMEOUT_TICKS 2U

static OS_STK g_control_stk[CONTROL_TASK_STK_WORDS];
static OS_EVENT *g_control_sem; /* posted every control period */
static OS_EVENT *g_imu_sem;     /* posted when a sample transfer ends */

static mpu6050_t g_imu;
static volatile int g_imu_ret;
static uint32_t g_imu_errors; /* debug: samples lost */

static stepper_t g_motor_left;
static stepper_t g_motor_right;
static attitude_t g_attitude;
static balance_t g_balance;

static app_state_t g_state;
static INT32U g_fall_time;

static void app_control_cb(tim_id_t id, tim_evt_t evt, void *arg)
{
    (void)id;
    (void)evt;
    (void)arg;
    (void)OSSemPost(g_control_sem);
}

static void app_imu_cb(i2c_id_t id, int ret, void *arg)
{
    (void)id;
    (void)arg;
    g_imu_ret = ret;
    (void)OSSemPost(g_imu_sem);
}

static void app_led_set(bool on)
{
    gpio_write(BOARD_LED, !on);
}

static void app_set_wheel_speed(float speed)
{
    float rate = speed / RAD_PER_STEP;

    stepper_set_rate(&g_motor_left, rate);
    stepper_set_rate(&g_motor_right, rate);
}

static void app_motors_init(void)
{
    const stepper_cfg_t left  = {.tim         = TIM_ID_2,
                                 .ch          = TIM_CH_1,
                                 .dir         = BOARD_MOTOR_DIR1,
                                 .dir_reverse = MOTOR_LEFT_DIR_REVERSE};
    const stepper_cfg_t right = {.tim         = TIM_ID_3,
                                 .ch          = TIM_CH_1,
                                 .dir         = BOARD_MOTOR_DIR2,
                                 .dir_reverse = MOTOR_RIGHT_DIR_REVERSE};

    stepper_init(&g_motor_left, &left);
    stepper_init(&g_motor_right, &right);
}

static int app_i2c_config(void)
{
    const i2c_cfg_t cfg = {.speed = 400000U, .duty = I2C_CCR_DUTY_2, .dmaen = true};

    return i2c_config(I2C_ID_1, &cfg);
}

/* Average the gyro at rest; starts over as long as the robot moves. */
static int app_imu_calibrate(void)
{
    mpu6050_sample_t sample;
    float sum  = 0.0f;
    uint32_t n = 0U;

    while (n < IMU_CALIB_SAMPLES)
    {
        int ret = mpu6050_read(&g_imu, &sample);

        if (ret != 0)
        {
            return ret;
        }

        if (fabsf(sample.gy) > IMU_CALIB_MOTION_MAX)
        {
            sum = 0.0f;
            n   = 0U;
            OSTimeDly(MS_TO_TICKS(IMU_CALIB_RETRY_MS));
            continue;
        }
        sum += sample.gy;
        n++;
        OSTimeDly(1U);
    }

    attitude_init(&g_attitude, sum / (float)IMU_CALIB_SAMPLES, &sample);
    return 0;
}

/* Polling transfers: the control period is not running yet. */
static int app_imu_init(void)
{
    const mpu6050_cfg_t cfg = {
        .dlpf = IMU_DLPF, .gyro = MPU6050_GYRO_500DPS, .accel = MPU6050_ACCEL_2G};

    /* Also frees the bus from a slave cut off in the middle of a byte by a reset. */
    int ret = app_i2c_config();

    if (ret == 0)
    {
        ret = mpu6050_probe(&g_imu, I2C_ID_1, MPU6050_ADDR);
    }
    if (ret == 0)
    {
        ret = mpu6050_reset(&g_imu);
        OSTimeDly(MS_TO_TICKS(MPU6050_STARTUP_MS));
    }
    if (ret == 0)
    {
        ret = mpu6050_config(&g_imu, &cfg);
        OSTimeDly(MS_TO_TICKS(MPU6050_STARTUP_MS));
    }
    if (ret == 0)
    {
        ret = app_imu_calibrate();
    }
    return ret;
}

/* LED on during an attempt (keep the robot still), blinking between two attempts. */
static void app_imu_wait(void)
{
    /* The MCU starts before the MPU and its supply have settled. */
    OSTimeDly(MS_TO_TICKS(MPU6050_STARTUP_MS));

    for (;;)
    {
        app_led_set(true);
        if (app_imu_init() == 0)
        {
            app_led_set(false);
            return;
        }
        for (uint32_t i = 0; i < IMU_RETRY_BLINKS; i++)
        {
            gpio_toggle(BOARD_LED);
            OSTimeDly(MS_TO_TICKS(IMU_BLINK_MS));
        }
    }
}

/* Read one sample, sleeping during the transfer. On an error the sample is skipped and the wheels
 * keep their speed; the bus is set up again when it no longer accepts a transfer. */
static bool app_imu_read(mpu6050_sample_t *sample)
{
    INT8U err;

    OSSemSet(g_imu_sem, 0U, &err); /* a callback may have come right after the last timeout */

    if (mpu6050_read_start(&g_imu, app_imu_cb, NULL) != 0)
    {
        g_imu_errors++;
        (void)app_i2c_config();
        return false;
    }

    OSSemPend(g_imu_sem, IMU_TIMEOUT_TICKS, &err);
    if (err != OS_ERR_NONE)
    {
        g_imu_errors++;
        i2c_stop(I2C_ID_1);
        return false;
    }
    if (g_imu_ret != 0)
    {
        g_imu_errors++;
        return false;
    }
    mpu6050_get_sample(&g_imu, sample);
    return true;
}

static void app_control_start(void)
{
    const tim_cfg_t cfg = {.psc  = (tim_get_clk(TIM_ID_4) / CONTROL_TIM_HZ) - 1U,
                           .arr  = (CONTROL_TIM_HZ / CONTROL_HZ) - 1U,
                           .dir  = TIM_CR1_DIR_UP,
                           .cms  = TIM_CR1_CMS_EDGE,
                           .ckd  = TIM_CR1_CKD_DIV1,
                           .arpe = true};

    tim_config(TIM_ID_4, &cfg);
    (void)tim_attach(TIM_ID_4, TIM_EVT_UPDATE, app_control_cb, NULL);
    tim_start(TIM_ID_4);
}

/* [rad] tilt from upright, without its sign */
static float app_get_tilt(float imu_angle)
{
    return fabsf(imu_angle + PITCH_OFFSET);
}

static void app_balance_start(void)
{
    stepper_set_position(&g_motor_left, 0);
    stepper_set_position(&g_motor_right, 0);
    balance_reset(&g_balance);
    g_attitude.ax_comp = 0.0f;
    gpio_write(BOARD_MOTOR_EN, false);
    g_state = APP_STATE_BALANCING;
}

static void app_balance_stop(void)
{
    app_set_wheel_speed(0.0f);
    gpio_write(BOARD_MOTOR_EN, true);
    g_attitude.ax_comp = 0.0f;
    g_fall_time        = OSTimeGet();
    g_state            = APP_STATE_FALLEN;
}

static void app_balance_step(void)
{
    if (app_get_tilt(g_attitude.angle) > FALL_ANGLE)
    {
        app_balance_stop();
        return;
    }

    int32_t steps =
        (stepper_get_position(&g_motor_left) + stepper_get_position(&g_motor_right)) / 2;

    app_set_wheel_speed(balance_update(&g_balance, g_attitude.angle, g_attitude.gy, steps));

    /* Speeding up toward +x reads on the accelerometer like leaning back. */
    g_attitude.ax_comp = IMU_ACCEL_COMP * PITCH_SIGN * g_balance.accel / UTIL_G;
}

static void app_step(void)
{
    switch (g_state)
    {
    case APP_STATE_WAIT_UPRIGHT:
        if ((app_get_tilt(g_attitude.accel_angle) < START_ANGLE) &&
            (fabsf(g_attitude.gy) <= START_GYRO_MAX))
        {
            app_balance_start();
        }
        break;

    case APP_STATE_BALANCING:
        app_balance_step();
        break;

    case APP_STATE_FALLEN:
        if ((OSTimeGet() - g_fall_time) >= MS_TO_TICKS(RESTART_DELAY_MS))
        {
            g_state = APP_STATE_WAIT_UPRIGHT;
        }
        break;

    default:
        break;
    }
}

static void app_control_task(void *arg)
{
    mpu6050_sample_t sample;
    INT8U err;

    (void)arg;

    /* The tick may start only once the kernel runs. */
    OS_CPU_SysTickInitFreq(clock_get_hclk());

    app_motors_init();
    balance_init(&g_balance);
    app_imu_wait();
    g_state = APP_STATE_WAIT_UPRIGHT;
    app_control_start();

    for (;;)
    {
        OSSemPend(g_control_sem, 0U, &err);
        OSSemSet(g_control_sem, 0U, &err); /* skip missed periods instead of catching up */

        if (app_imu_read(&sample))
        {
            attitude_update(&g_attitude, &sample, CONTROL_DT);
            app_step();
        }
    }
}

void app_get_status(app_status_t *status)
{
    /* Only the control task writes these, so keeping it from running is enough; interrupts, and
     * the step pulses with them, go on. */
    OSSchedLock();

    bool measured  = g_state != APP_STATE_IMU_SETUP;
    bool balancing = g_state == APP_STATE_BALANCING;

    status->state      = g_state;
    status->imu_errors = g_imu_errors;

    /* From the filter: g_balance is updated only while balancing. */
    status->pitch      = measured ? (PITCH_SIGN * (g_attitude.angle + PITCH_OFFSET)) : 0.0f;
    status->pitch_rate = measured ? (PITCH_SIGN * g_attitude.gy * UTIL_DEG2RAD) : 0.0f;

    status->pitch_sp    = balancing ? g_balance.pitch_sp : 0.0f;
    status->vel         = balancing ? g_balance.vel : 0.0f;
    status->vel_sp      = balancing ? g_balance.vel_sp : 0.0f;
    status->pos         = balancing ? g_balance.pos : 0.0f;
    status->wheel_speed = balancing ? g_balance.wheel_speed : 0.0f;

    OSSchedUnlock();
}

void app_init(void)
{
    g_control_sem = OSSemCreate(0U);
    g_imu_sem     = OSSemCreate(0U);

    (void)OSTaskCreateExt(app_control_task, NULL, &g_control_stk[CONTROL_TASK_STK_WORDS - 1U],
                          CONTROL_TASK_PRIO, CONTROL_TASK_PRIO, &g_control_stk[0],
                          CONTROL_TASK_STK_WORDS, NULL, OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);
}
