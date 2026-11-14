/* bsp/chip/src/flash.c */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arch/err.h"
#include "arch/reg.h"
#include "chip/clock.h"
#include "chip/flash.h"
#include "chip/hardware/flash_regs.h"
#include "chip/memmap.h"
#include "chip/rcc.h"

/* Worst-case durations from the datasheet, doubled in the polling bounds. A poll iteration takes
 * at least one HCLK cycle, so HCLK in MHz times microseconds bounds the iteration count. */
#define FLASH_PROG_MAX_US  70UL
#define FLASH_ERASE_MAX_US 40000UL
#define FLASH_WAIT_MARGIN  2UL

#define FLASH_SR_ERRORS (FLASH_SR_PGERR_MSK | FLASH_SR_WRPRTERR_MSK)
#define FLASH_SR_DONE   (FLASH_SR_EOP_MSK | FLASH_SR_ERRORS)
#define FLASH_ERASED_16 0xFFFFU
#define FLASH_ERASED_32 0xFFFFFFFFUL

/* Private helpers */

static uint32_t flash_wait_bound(uint32_t max_us)
{
    return (clock_get_hclk() / 1000000UL) * max_us * FLASH_WAIT_MARGIN;
}

/* Writing the keys while already unlocked is a wrong sequence and locks CR until reset. */
static void flash_unlock(void)
{
    if ((reg_read32(&FLASH->CR) & FLASH_CR_LOCK_MSK) != 0U)
    {
        reg_write32(&FLASH->KEYR, FLASH_KEYR_KEY1);
        reg_write32(&FLASH->KEYR, FLASH_KEYR_KEY2);
    }
}

static void flash_lock(void)
{
    reg_set_bits32(&FLASH->CR, FLASH_CR_LOCK_MSK);
}

/* CR is not writable while BSY is set, and a program must not start while STRT is still set
 * from an erase. */
static int flash_wait_idle(void)
{
    uint32_t bound = flash_wait_bound(FLASH_ERASE_MAX_US);

    for (uint32_t i = 0; i < bound; i++)
    {
        if ((reg_read32(&FLASH->SR) & FLASH_SR_BSY_MSK) == 0U)
        {
            /* rc_w1: write only the flags to clear. */
            reg_write32(&FLASH->SR, FLASH_SR_DONE);
            return 0;
        }
    }
    return -ERR_TIMEOUT;
}

/* BSY falls on success and on error alike, and rises one cycle late: wait for BSY clear with a
 * result flag set, then tell EOP from the error flags. */
static int flash_wait_done(uint32_t max_us)
{
    uint32_t bound = flash_wait_bound(max_us);

    for (uint32_t i = 0; i < bound; i++)
    {
        uint32_t sr = reg_read32(&FLASH->SR);

        if (((sr & FLASH_SR_BSY_MSK) == 0U) && ((sr & FLASH_SR_DONE) != 0U))
        {
            reg_write32(&FLASH->SR, sr & FLASH_SR_DONE);
            return ((sr & FLASH_SR_ERRORS) != 0U) ? -ERR_IO : 0;
        }
    }
    return -ERR_TIMEOUT;
}

/* Read access */

void flash_set_latency(uint32_t latency)
{
    reg_modify32(&FLASH->ACR, FLASH_ACR_LATENCY_MSK, latency << FLASH_ACR_LATENCY_POS);
}

uint32_t flash_get_latency(void)
{
    return (reg_read32(&FLASH->ACR) & FLASH_ACR_LATENCY_MSK) >> FLASH_ACR_LATENCY_POS;
}

void flash_enable_prefetch(void)
{
    reg_set_bits32(&FLASH->ACR, FLASH_ACR_PRFTBE_MSK);
}

void flash_disable_prefetch(void)
{
    reg_clear_bits32(&FLASH->ACR, FLASH_ACR_PRFTBE_MSK);
}

bool flash_get_prefetch_status(void)
{
    return (reg_read32(&FLASH->ACR) & FLASH_ACR_PRFTBS_MSK) != 0U;
}

/* Page geometry */

uint32_t flash_get_npages(void)
{
    return FLASH_NPAGES;
}

uint32_t flash_get_page(uint32_t addr)
{
    return (addr - FLASH_MEM_BASE) / FLASH_PAGE_SIZE;
}

uint32_t flash_get_page_addr(uint32_t page)
{
    return FLASH_MEM_BASE + (page * FLASH_PAGE_SIZE);
}

/* Program and erase */

bool flash_is_page_erased(uint32_t page)
{
    const volatile uint32_t *word = (const volatile uint32_t *)flash_get_page_addr(page);

    for (uint32_t i = 0; i < FLASH_PAGE_SIZE / sizeof(uint32_t); i++)
    {
        if (word[i] != FLASH_ERASED_32)
        {
            return false;
        }
    }
    return true;
}

int flash_erase_page(uint32_t page)
{
    uint32_t addr = flash_get_page_addr(page);

    flash_unlock();

    int ret = flash_wait_idle();

    if (ret == 0)
    {
        reg_set_bits32(&FLASH->CR, FLASH_CR_PER_MSK);
        reg_write32(&FLASH->AR, addr);
        reg_set_bits32(&FLASH->CR, FLASH_CR_STRT_MSK);
        ret = flash_wait_done(FLASH_ERASE_MAX_US);
        reg_clear_bits32(&FLASH->CR, FLASH_CR_PER_MSK);
    }

    flash_lock();

    if ((ret == 0) && !flash_is_page_erased(page))
    {
        ret = -ERR_IO;
    }
    return ret;
}

int flash_program(uint32_t addr, const void *data, size_t len)
{
    const uint8_t *src = data;

    if (len == 0U)
    {
        return 0;
    }

    flash_unlock();

    int ret = flash_wait_idle();

    if (ret == 0)
    {
        reg_set_bits32(&FLASH->CR, FLASH_CR_PG_MSK);

        for (size_t i = 0; (i < len) && (ret == 0); i += 2U)
        {
            /* Main memory, not a register: a 16-bit store is what starts the program. */
            volatile uint16_t *dst = (volatile uint16_t *)(addr + i);
            uint16_t value         = (uint16_t)(src[i] | ((uint16_t)src[i + 1U] << 8));

            *dst = value;
            ret  = flash_wait_done(FLASH_PROG_MAX_US);

            if ((ret == 0) && (*dst != value))
            {
                ret = -ERR_IO;
            }
        }

        reg_clear_bits32(&FLASH->CR, FLASH_CR_PG_MSK);
    }

    flash_lock();
    return ret;
}
