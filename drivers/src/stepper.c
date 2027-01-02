/* drivers/src/stepper.c */

#include <stdbool.h>
#include <stdint.h>

#include "arch/critical.h"
#include "chip/gpio.h"
#include "chip/tim.h"
#include "drivers/stepper.h"

#define STEPPER_TICK_HZ     1000000UL /* 1 MHz: one tick is 1 us */
#define STEPPER_PULSE_TICKS 10U       /* A4988 needs 1 us */
#define STEPPER_IDLE_TICKS  1000U     /* period while stopped: longest wait for the first step */
#define STEPPER_PERIOD_MAX  0xFFFFUL

/* Earliest end of a shortened period, counted from now: covers the code between reading CNT and
 * writing ARR, and the DIR setup time (A4988: 200 ns). */
#define STEPPER_MARGIN_TICKS 4U

/* End the current period at the given count instead of at the next update event. At low speed a
 * period lasts up to 65 ms; waiting for it makes the wheel lag the command, then jump. UG is no
 * alternative: it would raise STEP right after DIR changed. Call with interrupts masked. */
static void stepper_reload(const stepper_t *motor, uint32_t period)
{
    uint32_t earliest = tim_get_cnt(motor->cfg.tim) + STEPPER_MARGIN_TICKS;

    if (earliest > STEPPER_PERIOD_MAX)
    {
        return; /* ends within the margin anyway */
    }
    tim_set_arr_now(motor->cfg.tim, (period < earliest) ? earliest : period);
}

static void stepper_set_dir(stepper_t *motor, int32_t dir)
{
    gpio_write(motor->cfg.dir, (dir > 0) != motor->cfg.dir_reverse);
    motor->dir = dir;
}

/* ARR and CCR are preloaded: values written here apply from the next update event, and the pulse
 * going out now was armed by the previous call. */
static void stepper_update_cb(tim_id_t id, tim_evt_t evt, void *arg)
{
    stepper_t *motor = arg;

    (void)evt;

    if (motor->armed)
    {
        motor->position += motor->dir;
    }

    if (motor->running)
    {
        tim_set_arr(id, motor->period);
        tim_set_ccr(id, motor->cfg.ch, STEPPER_PULSE_TICKS);
        motor->armed = true;
    }
    else
    {
        motor->armed = false;
    }
}

void stepper_init(stepper_t *motor, const stepper_cfg_t *cfg)
{
    motor->cfg      = *cfg;
    motor->position = 0;
    motor->period   = STEPPER_IDLE_TICKS;
    motor->running  = false;
    motor->armed    = false;

    gpio_config(cfg->dir);
    stepper_set_dir(motor, 1);

    const tim_cfg_t tim   = {.psc  = (tim_get_clk(cfg->tim) / STEPPER_TICK_HZ) - 1U,
                             .arr  = STEPPER_IDLE_TICKS,
                             .dir  = TIM_CR1_DIR_UP,
                             .cms  = TIM_CR1_CMS_EDGE,
                             .ckd  = TIM_CR1_CKD_DIV1,
                             .arpe = true};
    const tim_oc_cfg_t oc = {.ocm = TIM_CCMR1_OCM_PWM1, .ccr = 0U, .ocpe = true};

    tim_config(cfg->tim, &tim);
    tim_oc_config(cfg->tim, cfg->ch, &oc);
    (void)tim_attach(cfg->tim, TIM_EVT_UPDATE, stepper_update_cb, motor);
    tim_start(cfg->tim);
}

void stepper_set_rate(stepper_t *motor, float rate)
{
    float abs_rate  = (rate < 0.0f) ? -rate : rate;
    bool run        = abs_rate >= STEPPER_RATE_MIN;
    uint32_t period = run ? (uint32_t)((float)STEPPER_TICK_HZ / abs_rate) : STEPPER_IDLE_TICKS;

    /* PRIMASK, not the OS lock: also keeps the margin of stepper_reload() free of interrupts. */
    uint32_t primask = critical_enter();

    if (run)
    {
        motor->period = period;
        stepper_set_dir(motor, (rate > 0.0f) ? 1 : -1);
        motor->running = true;

        /* From a stop, the callback arms the first pulse within STEPPER_IDLE_TICKS. */
        if (motor->armed)
        {
            stepper_reload(motor, period);
        }
    }
    else if (motor->running)
    {
        motor->running = false;
        motor->armed   = false;
        tim_set_ccr(motor->cfg.tim, motor->cfg.ch, 0U);
        stepper_reload(motor, period);
    }
    critical_exit(primask);
}

int32_t stepper_get_position(const stepper_t *motor)
{
    return motor->position;
}

void stepper_set_position(stepper_t *motor, int32_t position)
{
    uint32_t primask = critical_enter();

    motor->position = position;
    critical_exit(primask);
}
