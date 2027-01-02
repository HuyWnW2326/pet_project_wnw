/* app/balance/telemetry.h */

#ifndef BALANCE_TELEMETRY_H
#define BALANCE_TELEMETRY_H

/* Low-priority task that sends the robot status over USART1, one line per sample, integers only:
 *   time [ms], state, pitch [0.01 deg], pitch_sp [0.01 deg], pitch_rate [0.1 deg/s], vel [mm/s],
 *   vel_sp [mm/s], pos [mm], wheel_speed [0.01 rad/s], imu_errors
 * state is app_state_t: 0 IMU setup, 1 wait upright, 2 balancing, 3 fallen. */

/* Create the task. Call between OSInit() and OSStart(). */
void telemetry_init(void);

#endif /* BALANCE_TELEMETRY_H */
