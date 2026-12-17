/* os/os_irq.c */

#include <stdint.h>

#include <ucos_ii.h>

#include "arch/irq.h"
#include "arch/nvic.h"
#include "chip/chip.h"
#include "os/irq.h"

#define OS_IRQ_PRIO ((uint8_t)(CPU_CFG_KA_IPL_BOUNDARY << (8U - CPU_CFG_NVIC_PRIO_BITS)))

void os_irq_init(void)
{
    for (uint32_t i = 0; i < CHIP_NIRQS; i++)
    {
        nvic_set_priority((int)i, OS_IRQ_PRIO);
    }
}

/* Replace the weak hooks of arch/irq.c. OSIntEnter() must run with kernel interrupts masked;
 * OSIntExit() masks them itself. */
void irq_enter_hook(void)
{
    OS_CPU_SR cpu_sr;

    OS_ENTER_CRITICAL();
    OSIntEnter();
    OS_EXIT_CRITICAL();
}

void irq_exit_hook(void)
{
    OSIntExit();
}
