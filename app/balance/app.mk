# app/balance/app.mk - two-wheeled balancing robot on uC/OS-II

include os/os.mk
include drivers/drivers.mk

SRCS += $(addprefix app/balance/, \
          main.c \
          app.c \
          attitude.c \
          balance.c \
          lpf.c \
          telemetry.c \
          util.c)
