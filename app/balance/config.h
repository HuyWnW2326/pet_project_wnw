/* app/balance/config.h */

#ifndef BALANCE_CONFIG_H
#define BALANCE_CONFIG_H

#include "util.h"

/* Robot parameters: PCB v3, NEMA 17 motors, 3S battery. Tuned on the robot. */

/* Timing */
#define CONTROL_HZ 250UL                      /* TIM4 update rate */
#define CONTROL_DT (1.0f / (float)CONTROL_HZ) /* [s] */

/* Mechanics */
#define WHEEL_RADIUS  0.0325f                          /* [m] */
#define STEPS_PER_REV 1600.0f                          /* 200 full steps x 1/8 */
#define RAD_PER_STEP  (2.0f * UTIL_PI / STEPS_PER_REV) /* [rad/step] */
#define M_PER_STEP    (RAD_PER_STEP * WHEEL_RADIUS)    /* [m/step] */

/* Motors */
#define WHEEL_SPEED_MAX         15.0f /* [rad/s] 0.49 m/s; margin for a weak battery */
#define MOTOR_LEFT_DIR_REVERSE  true
#define MOTOR_RIGHT_DIR_REVERSE false

/* IMU */
#define IMU_DLPF             MPU6050_DLPF_44HZ /* below the 125 Hz Nyquist of 250 Hz sampling */
#define IMU_COMP_ALPHA       0.99f             /* complementary filter, gyro weight */
#define IMU_ACCEL_COMP       1.0f              /* remove the robot's acceleration: 1 on, 0 off */
#define IMU_CALIB_SAMPLES    100U
#define IMU_CALIB_MOTION_MAX 8.0f /* [deg/s] calibration starts over above this */
#define IMU_CALIB_RETRY_MS   1000U
#define IMU_RETRY_BLINKS     5U /* LED toggles between two attempts to find the IMU */
#define IMU_BLINK_MS         100U

/* Controller. Gains are output per unit of error; tune from the inside out. */
#define PITCH_SIGN   (-1.0f)               /* MPU Y axis against the wheel +x direction */
#define PITCH_OFFSET (1.7f * UTIL_DEG2RAD) /* [rad] mounting offset */

#define BAL_KP_ANGLE 0.1f   /* [m/s per step / rad] must be > g * dt = 0.039 */
#define BAL_KD_ANGLE 0.006f /* [m/s per step / (rad/s)] */
#define BAL_KP_SPEED 0.08f  /* [rad / (m/s)] */
#define BAL_KP_POS   0.4f   /* [(m/s) / m] */
#define BAL_KI_POS   0.0f   /* [(m/s) / (m*s)] only if a fixed offset remains: 0.05 */

#define BAL_PITCH_RATE_LPF 0.4f /* tau 6 ms, gyro noise into kd */
#define BAL_VEL_LPF        0.3f /* tau 9 ms, kd jitter into the speed loop */
#define BAL_ACCEL_LPF      0.2f /* tau 16 ms, acceleration used by IMU_ACCEL_COMP */

#define BAL_POS_ERR_MAX  0.35f /* [m] */
#define BAL_VEL_SP_MAX   0.2f  /* [m/s] leaves about 0.3 m/s of WHEEL_SPEED_MAX to balance */
#define BAL_PITCH_SP_MAX 0.1f  /* [rad] about 6 deg */
#define BAL_DV_MAX       0.04f /* [m/s] per step = 10 m/s^2 */

/* Safety */
#define FALL_ANGLE       0.5f  /* [rad] motors off above this tilt */
#define START_ANGLE      0.1f  /* [rad] start below this tilt */
#define START_GYRO_MAX   15.0f /* [deg/s] the robot must be still to start */
#define RESTART_DELAY_MS 1000U /* after a fall */

/* Telemetry: HC-05 on USART1. A line is about 50 bytes, and 9600 baud carries 960 bytes/s; after
 * AT+UART=115200,0,0 on the module use 115200 and 50 Hz. */
#define TELEMETRY_BAUD 9600U
#define TELEMETRY_HZ   10U

#endif /* BALANCE_CONFIG_H */
