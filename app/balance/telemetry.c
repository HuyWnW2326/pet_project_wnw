/* app/balance/telemetry.c */

#include <stddef.h>
#include <stdint.h>

#include <ucos_ii.h>

#include "app.h"
#include "chip/usart.h"
#include "config.h"
#include "telemetry.h"
#include "util.h"

#define TELEMETRY_TASK_PRIO      10U /* below the control task */
#define TELEMETRY_TASK_STK_WORDS 256U

#define TELEMETRY_PERIOD_TICKS (OS_TICKS_PER_SEC / TELEMETRY_HZ)

#define TELEMETRY_FIELDS    10U
#define TELEMETRY_FIELD_MAX 12U                                             /* -2147483648, */
#define TELEMETRY_LINE_MAX  ((TELEMETRY_FIELDS * TELEMETRY_FIELD_MAX) + 1U) /* and CR LF */

#define CENTI_DEG_PER_RAD (100.0f / UTIL_DEG2RAD)
#define DECI_DEG_PER_RAD  (10.0f / UTIL_DEG2RAD)
#define MM_PER_M          1000.0f

static OS_STK g_telemetry_stk[TELEMETRY_TASK_STK_WORDS];
static OS_EVENT *g_tx_sem; /* 1 while g_line is free */
static char g_line[TELEMETRY_LINE_MAX];

static void telemetry_tx_cb(usart_id_t id, usart_evt_t evt, void *arg)
{
    (void)id;
    (void)evt;
    (void)arg;
    (void)OSSemPost(g_tx_sem);
}

static int32_t telemetry_scale(float val, float scale)
{
    float scaled = val * scale;

    return (int32_t)(scaled + ((scaled < 0.0f) ? -0.5f : 0.5f));
}

/* Decimal number at dst; returns the end. There is no libc, hence no printf. */
static char *telemetry_put_int(char *dst, int32_t val)
{
    char digits[10];
    uint32_t n   = 0U;
    uint32_t mag = (val < 0) ? (0U - (uint32_t)val) : (uint32_t)val;

    if (val < 0)
    {
        *dst++ = '-';
    }
    do
    {
        digits[n++] = (char)('0' + (mag % 10U));
        mag /= 10U;
    } while (mag != 0U);

    while (n > 0U)
    {
        *dst++ = digits[--n];
    }
    return dst;
}

static size_t telemetry_format(char *line, uint32_t time_ms, const app_status_t *status)
{
    const int32_t fields[TELEMETRY_FIELDS] = {
        (int32_t)time_ms,
        (int32_t)status->state,
        telemetry_scale(status->pitch, CENTI_DEG_PER_RAD),
        telemetry_scale(status->pitch_sp, CENTI_DEG_PER_RAD),
        telemetry_scale(status->pitch_rate, DECI_DEG_PER_RAD),
        telemetry_scale(status->vel, MM_PER_M),
        telemetry_scale(status->vel_sp, MM_PER_M),
        telemetry_scale(status->pos, MM_PER_M),
        telemetry_scale(status->wheel_speed, 100.0f),
        (int32_t)status->imu_errors,
    };
    char *end = line;

    for (uint32_t i = 0; i < TELEMETRY_FIELDS; i++)
    {
        if (i != 0U)
        {
            *end++ = ',';
        }
        end = telemetry_put_int(end, fields[i]);
    }
    *end++ = '\r';
    *end++ = '\n';
    return (size_t)(end - line);
}

static void telemetry_task(void *arg)
{
    const usart_cfg_t cfg = {.baud = TELEMETRY_BAUD,
                             .m    = USART_CR1_M_8BIT,
                             .stop = USART_CR2_STOP_1,
                             .te   = true,
                             .dmat = true};
    app_status_t status;
    INT8U err;

    (void)arg;

    (void)usart_config(USART_ID_1, &cfg);
    (void)usart_attach(USART_ID_1, USART_EVT_TX, telemetry_tx_cb, NULL);

    for (;;)
    {
        OSTimeDly(TELEMETRY_PERIOD_TICKS);

        /* The previous line is normally long gone; on a slow link this lowers the rate. */
        OSSemPend(g_tx_sem, 0U, &err);

        app_get_status(&status);
        size_t len = telemetry_format(g_line, OSTimeGet() * (1000U / OS_TICKS_PER_SEC), &status);

        if (usart_tx_start(USART_ID_1, g_line, len) != 0)
        {
            (void)OSSemPost(g_tx_sem); /* no callback will come */
        }
    }
}

void telemetry_init(void)
{
    g_tx_sem = OSSemCreate(1U);

    (void)OSTaskCreateExt(telemetry_task, NULL, &g_telemetry_stk[TELEMETRY_TASK_STK_WORDS - 1U],
                          TELEMETRY_TASK_PRIO, TELEMETRY_TASK_PRIO, &g_telemetry_stk[0],
                          TELEMETRY_TASK_STK_WORDS, NULL,
                          OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);
}
