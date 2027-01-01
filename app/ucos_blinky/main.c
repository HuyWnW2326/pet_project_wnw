/* app/ucos_blinky/main.c */

#include <stddef.h>
#include <stdint.h>

#include <ucos_ii.h>

#include "arch/irq.h"
#include "arch/nvic.h"
#include "board/board.h"
#include "chip/afio.h"
#include "chip/clock.h"
#include "chip/gpio.h"
#include "os/irq.h"

#define BLINKY_HALF_TICKS (OS_TICKS_PER_SEC / 2U) /* 500 ms */

#define LED_TASK_PRIO      5U
#define LED_TASK_STK_WORDS 128U

static OS_STK g_led_stk[LED_TASK_STK_WORDS];

static void led_task(void *arg)
{
    (void)arg;

    /* The tick may start only once the kernel runs, so the first task starts it. */
    OS_CPU_SysTickInitFreq(clock_get_hclk());

    for (;;)
    {
        gpio_toggle(BOARD_LED);
        OSTimeDly(BLINKY_HALF_TICKS);
    }
}

int main(void)
{
    /* On failure the chip stays on HSI 8 MHz; the tick reload follows the real clock. */
    (void)clock_init();
    afio_init();
    nvic_init();
    irq_init();
    os_irq_init();

    gpio_config(BOARD_LED);

    OSInit();

    (void)OSTaskCreateExt(led_task, NULL, &g_led_stk[LED_TASK_STK_WORDS - 1U], LED_TASK_PRIO,
                          LED_TASK_PRIO, &g_led_stk[0], LED_TASK_STK_WORDS, NULL,
                          OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);

    OSStart(); /* does not return */

    for (;;)
    {
    }
}
