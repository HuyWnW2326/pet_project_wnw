# drivers/drivers.mk - device drivers on top of the BSP, independent of the OS
#
# Included by the app.mk of each app that uses them.

INCLUDES += -I. # "drivers/mpu6050.h"

SRCS += $(addprefix drivers/src/, \
          mpu6050.c \
          stepper.c)
