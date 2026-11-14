/* bsp/chip/flash.h */

#ifndef CHIP_FLASH_H
#define CHIP_FLASH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "chip/hardware/flash_regs.h"
#include "chip/memmap.h"

/* Read access (ACR). latency: FLASH_ACR_LATENCY_WS*. Raise the latency before raising SYSCLK,
 * lower it after lowering SYSCLK. */
void flash_set_latency(uint32_t latency);
uint32_t flash_get_latency(void);

/* Switch only while SYSCLK <= 24 MHz and HCLK = SYSCLK; keep on while the AHB prescaler is
 * not 1. */
void flash_enable_prefetch(void);
void flash_disable_prefetch(void);
bool flash_get_prefetch_status(void);

/* Program and erase of the main memory, page by page. Mechanism only: which page holds what is
 * the caller's choice.
 *
 * Every call unlocks the FPEC, works, then locks it again. While it runs, any Flash read stalls
 * the CPU: code and vectors live in Flash, so interrupts are held off for up to about 40 ms per
 * page erase and 70 us per half-word. Never call from an ISR, never from two contexts at once
 * (an RTOS wraps these calls in a mutex), and never on the pages holding the running code. HSI
 * must be on; clock_init() leaves it on. */

#define FLASH_PAGE_SIZE   1024U
#define FLASH_NPAGES      (FLASH_MEM_SIZE / FLASH_PAGE_SIZE)
#define FLASH_ERASE_VALUE 0xFFU /* every byte of an erased page */

/* Page geometry. page: 0 .. flash_get_npages() - 1; addr: inside the main memory. */
uint32_t flash_get_npages(void);
uint32_t flash_get_page(uint32_t addr);
uint32_t flash_get_page_addr(uint32_t page);

/* Erase one page to FLASH_ERASE_VALUE, then read it back. */
int flash_erase_page(uint32_t page); /* -ERR_TIMEOUT, -ERR_IO if protected or not erased */

bool flash_is_page_erased(uint32_t page);

/* Program len bytes at addr, then read them back. addr and len are even; data may have any
 * alignment. Each target half-word must be erased (0xFFFF) unless it is written with 0x0000;
 * the call stops at the first half-word that fails. */
int flash_program(uint32_t addr, const void *data, size_t len); /* -ERR_TIMEOUT, -ERR_IO */

#endif /* CHIP_FLASH_H */
