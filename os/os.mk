# os/os.mk - uC/OS-II kernel, its ARMv7-M port and our configuration
#
# Included by the app.mk of each app that runs on the OS.

UCOS2_DIR   := third_party/uC-OS2
UCOS2_PORT  := $(UCOS2_DIR)/Ports/ARM-Cortex-M/ARMv7-M

INCLUDES += -I. # "os/irq.h"
INCLUDES += -Ios/cfg
INCLUDES += -I$(UCOS2_DIR)/Source
INCLUDES += -I$(UCOS2_PORT)/GNU

# ucos_ii.c includes every other kernel .c file; adding them here would define everything twice.
SRCS += $(UCOS2_DIR)/Source/ucos_ii.c \
        $(UCOS2_PORT)/os_cpu_c.c \
        $(UCOS2_PORT)/GNU/os_dbg.c \
        os/app_hooks.c \
        os/os_irq.c

ASM_SRCS += $(UCOS2_PORT)/GNU/os_cpu_a.S

# Rename the port handlers to the names the vector table expects (bsp/chip/src/vectors.c).
CFLAGS  += -DOS_CPU_SysTickHandler=SysTick_Handler
ASFLAGS += -DOS_CPU_PendSVHandler=PendSV_Handler
