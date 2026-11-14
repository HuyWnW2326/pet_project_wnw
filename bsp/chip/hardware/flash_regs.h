/* bsp/chip/hardware/flash_regs.h */

#ifndef CHIP_HARDWARE_FLASH_REGS_H
#define CHIP_HARDWARE_FLASH_REGS_H

#include <stdint.h>

#include "chip/memmap.h"

/* 32-bit access only; always clocked. */

typedef struct
{
    volatile uint32_t ACR;     /* 0x00 */
    volatile uint32_t KEYR;    /* 0x04, write-only */
    volatile uint32_t OPTKEYR; /* 0x08, write-only */
    volatile uint32_t SR;      /* 0x0C */
    volatile uint32_t CR;      /* 0x10 */
    volatile uint32_t AR;      /* 0x14, write-only */
    uint32_t RESERVED0;        /* 0x18 */
    volatile uint32_t OBR;     /* 0x1C, read-only */
    volatile uint32_t WRPR;    /* 0x20, read-only */
} flash_regs_t;

#define FLASH ((flash_regs_t *)FLASH_BASE)

/* FLASH_ACR */

#define FLASH_ACR_LATENCY_POS 0U
#define FLASH_ACR_LATENCY_MSK (0x7UL << FLASH_ACR_LATENCY_POS)
#define FLASH_ACR_LATENCY_WS0 0UL /* 0 < SYSCLK <= 24 MHz */
#define FLASH_ACR_LATENCY_WS1 1UL /* 24 MHz < SYSCLK <= 48 MHz */
#define FLASH_ACR_LATENCY_WS2 2UL /* 48 MHz < SYSCLK <= 72 MHz */

#define FLASH_ACR_HLFCYA_POS 3U /* SYSCLK < 8 MHz from HSI or HSE, AHB prescaler 1 only */
#define FLASH_ACR_HLFCYA_MSK (1UL << FLASH_ACR_HLFCYA_POS)
#define FLASH_ACR_PRFTBE_POS 4U
#define FLASH_ACR_PRFTBE_MSK (1UL << FLASH_ACR_PRFTBE_POS)
#define FLASH_ACR_PRFTBS_POS 5U /* r */
#define FLASH_ACR_PRFTBS_MSK (1UL << FLASH_ACR_PRFTBS_POS)

/* FLASH_KEYR */

#define FLASH_KEYR_FKEYR_POS 0U
#define FLASH_KEYR_FKEYR_MSK (0xFFFFFFFFUL << FLASH_KEYR_FKEYR_POS)
#define FLASH_KEYR_KEY1      0x45670123UL /* KEY1 then KEY2; a wrong key locks CR until reset */
#define FLASH_KEYR_KEY2      0xCDEF89ABUL

/* FLASH_OPTKEYR */

#define FLASH_OPTKEYR_OPTKEYR_POS 0U /* only once CR is unlocked; sets CR.OPTWRE */
#define FLASH_OPTKEYR_OPTKEYR_MSK (0xFFFFFFFFUL << FLASH_OPTKEYR_OPTKEYR_POS)
#define FLASH_OPTKEYR_KEY1        FLASH_KEYR_KEY1 /* same key sequence as KEYR */
#define FLASH_OPTKEYR_KEY2        FLASH_KEYR_KEY2

/* FLASH_SR */

#define FLASH_SR_BSY_POS      0U /* read-only; set one cycle after STRT (erratum) */
#define FLASH_SR_BSY_MSK      (1UL << FLASH_SR_BSY_POS)
#define FLASH_SR_PGERR_POS    2U /* rc_w1; target half-word was not 0xFFFF */
#define FLASH_SR_PGERR_MSK    (1UL << FLASH_SR_PGERR_POS)
#define FLASH_SR_WRPRTERR_POS 4U /* rc_w1; target page is write-protected */
#define FLASH_SR_WRPRTERR_MSK (1UL << FLASH_SR_WRPRTERR_POS)
#define FLASH_SR_EOP_POS      5U /* rc_w1; set on success only */
#define FLASH_SR_EOP_MSK      (1UL << FLASH_SR_EOP_POS)

/* FLASH_CR */

#define FLASH_CR_PG_POS     0U /* half-word writes to main memory program it */
#define FLASH_CR_PG_MSK     (1UL << FLASH_CR_PG_POS)
#define FLASH_CR_PER_POS    1U
#define FLASH_CR_PER_MSK    (1UL << FLASH_CR_PER_POS)
#define FLASH_CR_MER_POS    2U /* every main memory page; option bytes untouched */
#define FLASH_CR_MER_MSK    (1UL << FLASH_CR_MER_POS)
#define FLASH_CR_OPTPG_POS  4U /* needs OPTWRE; half-word writes to option bytes program them */
#define FLASH_CR_OPTPG_MSK  (1UL << FLASH_CR_OPTPG_POS)
#define FLASH_CR_OPTER_POS  5U /* needs OPTWRE; erases all option bytes, RDP becomes protected */
#define FLASH_CR_OPTER_MSK  (1UL << FLASH_CR_OPTER_POS)
#define FLASH_CR_STRT_POS   6U /* starts PER, MER or OPTER; cleared by hardware with BSY */
#define FLASH_CR_STRT_MSK   (1UL << FLASH_CR_STRT_POS)
#define FLASH_CR_LOCK_POS   7U /* write 1 to lock; cleared only by the KEYR sequence */
#define FLASH_CR_LOCK_MSK   (1UL << FLASH_CR_LOCK_POS)
#define FLASH_CR_OPTWRE_POS 9U /* set by the OPTKEYR sequence; write 0 to clear */
#define FLASH_CR_OPTWRE_MSK (1UL << FLASH_CR_OPTWRE_POS)
#define FLASH_CR_ERRIE_POS  10U /* interrupt on PGERR or WRPRTERR */
#define FLASH_CR_ERRIE_MSK  (1UL << FLASH_CR_ERRIE_POS)
#define FLASH_CR_EOPIE_POS  12U /* interrupt on EOP */
#define FLASH_CR_EOPIE_MSK  (1UL << FLASH_CR_EOPIE_POS)

/* FLASH_AR */

#define FLASH_AR_FAR_POS 0U /* any address inside the page to erase; ignored while BSY */
#define FLASH_AR_FAR_MSK (0xFFFFFFFFUL << FLASH_AR_FAR_POS)

/* FLASH_OBR */

/* Loaded from the option bytes at reset; a byte that does not match its complement reads as
 * 0xFF and sets OPTERR. */

#define FLASH_OBR_OPTERR_POS     0U
#define FLASH_OBR_OPTERR_MSK     (1UL << FLASH_OBR_OPTERR_POS)
#define FLASH_OBR_RDPRT_POS      1U /* 1 = read protection active */
#define FLASH_OBR_RDPRT_MSK      (1UL << FLASH_OBR_RDPRT_POS)
#define FLASH_OBR_USER_POS       2U
#define FLASH_OBR_USER_MSK       (0xFFUL << FLASH_OBR_USER_POS)
#define FLASH_OBR_WDG_SW_POS     2U /* part of USER: 0 = hardware watchdog, 1 = software */
#define FLASH_OBR_WDG_SW_MSK     (1UL << FLASH_OBR_WDG_SW_POS)
#define FLASH_OBR_NRST_STOP_POS  3U /* part of USER: 0 = reset on Stop entry, 1 = no reset */
#define FLASH_OBR_NRST_STOP_MSK  (1UL << FLASH_OBR_NRST_STOP_POS)
#define FLASH_OBR_NRST_STDBY_POS 4U /* part of USER: 0 = reset on Standby entry, 1 = no reset */
#define FLASH_OBR_NRST_STDBY_MSK (1UL << FLASH_OBR_NRST_STDBY_POS)
#define FLASH_OBR_DATA0_POS      10U
#define FLASH_OBR_DATA0_MSK      (0xFFUL << FLASH_OBR_DATA0_POS)
#define FLASH_OBR_DATA1_POS      18U
#define FLASH_OBR_DATA1_MSK      (0xFFUL << FLASH_OBR_DATA1_POS)

/* FLASH_WRPR */

#define FLASH_WRPR_WRP_POS 0U /* bit n covers pages 4n..4n+3, 0 = protected; loaded at reset */
#define FLASH_WRPR_WRP_MSK (0xFFFFFFFFUL << FLASH_WRPR_WRP_POS)

#endif /* CHIP_HARDWARE_FLASH_REGS_H */
