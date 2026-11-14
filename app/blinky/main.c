/* app/blinky/main.c */

#include <stdint.h>

#include "arch/irq.h"
#include "arch/nvic.h"
#include "arch/systick.h"
#include "board/board.h"
#include "chip/afio.h"
#include "chip/clock.h"
#include "chip/exti.h"
#include "chip/gpio.h"

#define BLINKY_TICK_HZ 1000U
#define BLINKY_HALF_MS 500U

int main(void)
{
    uint32_t ms = 0U;

    /* On failure the chip stays on HSI 8 MHz; the SysTick reload follows the real clock. */
    (void)clock_init();
    afio_init();
    nvic_init();
    irq_init();
    exti_init();

    gpio_config(BOARD_LED);

    (void)systick_init(clock_get_hclk(), BLINKY_TICK_HZ);
    systick_enable();

    for (;;)
    {
        if (systick_get_flag())
        {
            ms++;
            if (ms >= BLINKY_HALF_MS)
            {
                ms = 0U;
                gpio_toggle(BOARD_LED);
            }
        }
    }
}
