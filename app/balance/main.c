/* app/balance/main.c */

#include <stdint.h>

#include <ucos_ii.h>

#include "app.h"
#include "arch/irq.h"
#include "arch/nvic.h"
#include "board/board.h"
#include "chip/afio.h"
#include "chip/clock.h"
#include "chip/gpio.h"
#include "chip/irq.h"
#include "os/irq.h"
#include "telemetry.h"

/* One level below the highest the OS allows, which os_irq_init() gives to TIM2 and TIM3: a step
 * must be counted and the next one loaded before the period ends. */
#define IRQ_PRIO_LOW ((uint8_t)((CPU_CFG_KA_IPL_BOUNDARY + 1U) << (8U - CPU_CFG_NVIC_PRIO_BITS)))

static void irq_set_priorities(void)
{
    nvic_set_priority(IRQ_TIM4, IRQ_PRIO_LOW);
    nvic_set_priority(IRQ_I2C1_EV, IRQ_PRIO_LOW);
    nvic_set_priority(IRQ_I2C1_ER, IRQ_PRIO_LOW);
    nvic_set_priority(IRQ_DMA1_CHANNEL7, IRQ_PRIO_LOW); /* I2C1 RX */
    nvic_set_priority(IRQ_USART1, IRQ_PRIO_LOW);
    nvic_set_priority(IRQ_DMA1_CHANNEL4, IRQ_PRIO_LOW); /* USART1 TX */
}

int main(void)
{
    /* Before anything else: the PCB pulls EN low, so the motors are on until this. */
    gpio_config(BOARD_MOTOR_EN);

    /* On failure the chip stays on HSI 8 MHz; every rate follows the real clock. */
    (void)clock_init();
    afio_init();
    nvic_init();
    irq_init();
    os_irq_init();
    irq_set_priorities();

    gpio_config(BOARD_LED);
    gpio_config(BOARD_MOTOR_MS1);
    gpio_config(BOARD_MOTOR_MS2);
    gpio_config(BOARD_MOTOR_MS3);
    gpio_config(BOARD_MOTOR_RST);

    OSInit();
    app_init();
    telemetry_init();
    OSStart(); /* does not return */

    for (;;)
    {
    }
}
