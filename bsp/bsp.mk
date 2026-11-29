# bsp/bsp.mk - Cortex-M3 core and STM32F103 chip support
#
# The only include root is bsp/, so headers read as "arch/nvic.h" and "chip/gpio.h".

INCLUDES += -Ibsp

SRCS += $(addprefix bsp/arch/src/, \
          critical.c \
          irq.c \
          nvic.c \
          scb.c \
          systick.c)

SRCS += $(addprefix bsp/chip/src/, \
          startup.c \
          vectors.c \
          rcc.c \
          clock.c \
          flash.c \
          gpio.c \
          afio.c \
          exti.c \
          usart.c \
          tim.c \
          i2c.c \
          dma.c)

LDSCRIPT := bsp/chip/ld/stm32f103c8.ld

FLASH_ORIGIN := 0x08000000
