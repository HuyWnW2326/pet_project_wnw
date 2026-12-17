/* os/irq.h */

#ifndef OS_IRQ_H
#define OS_IRQ_H

/* Give every external interrupt the highest level that may call the OS. Needed because
 * irq_common_handler() enters the kernel for all of them, and reset leaves them at level 0, which
 * OS_ENTER_CRITICAL() does not mask. Call once, after nvic_init() and before any driver enables an
 * interrupt; an application may then lower single interrupts, never raise them. */
void os_irq_init(void);

#endif /* OS_IRQ_H */
