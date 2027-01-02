/* drivers/stepper.h */

#ifndef DRIVERS_STEPPER_H
#define DRIVERS_STEPPER_H

#include <stdbool.h>
#include <stdint.h>

#include "chip/tim.h"

/* Step/direction driver such as the A4988. The timer channel sends one STEP pulse per period, so
 * the edges come from hardware; the update interrupt only loads the next period and counts steps.
 * The instance belongs to one motor. Enable, reset and microstep pins belong to the caller. */

#define STEPPER_RATE_MIN 16.0f /* [step/s] slower than this is a stop: the 16-bit period ends */

typedef struct
{
    tim_id_t tim;
    tim_ch_t ch;
    uint32_t dir;     /* cfgset of the DIR pin */
    bool dir_reverse; /* DIR low for positive rates */
} stepper_cfg_t;

typedef struct
{
    stepper_cfg_t cfg;
    volatile int32_t position; /* [step] pulses sent, signed */
    volatile int32_t dir;      /* 1 or -1 */
    volatile uint32_t period;  /* [us] */
    volatile bool running;
    volatile bool armed; /* a pulse goes out at the next update event */
} stepper_t;

/* Configure DIR and the timer, and start it without pulses. */
void stepper_init(stepper_t *motor, const stepper_cfg_t *cfg);

/* Signed rate [step/s], effective in the current period. No ramp: the caller limits rate and
 * acceleration. Call from one context only. */
void stepper_set_rate(stepper_t *motor, float rate);

int32_t stepper_get_position(const stepper_t *motor);
void stepper_set_position(stepper_t *motor, int32_t position);

#endif /* DRIVERS_STEPPER_H */
