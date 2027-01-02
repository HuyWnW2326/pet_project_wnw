# ---------------------------------------------------------------------------
# Tools
# ---------------------------------------------------------------------------

CROSS   ?= arm-none-eabi-
CC       = $(CROSS)gcc
OBJCOPY  = $(CROSS)objcopy
SIZE     = $(CROSS)size

ST_FLASH ?= st-flash

# ---------------------------------------------------------------------------
# Directories
# ---------------------------------------------------------------------------

BUILD_DIR = build

APP ?= balance

# ---------------------------------------------------------------------------
# Flags
# ---------------------------------------------------------------------------

ARCH_FLAGS = -mcpu=cortex-m3 -mthumb
OPT_FLAGS  = -Og -g3
WARN_FLAGS = -Wall -Wextra -Wundef -Werror

CFLAGS  = $(ARCH_FLAGS) $(OPT_FLAGS) $(WARN_FLAGS)
CFLAGS += -std=gnu11
CFLAGS += -ffreestanding -fno-common
CFLAGS += -ffunction-sections -fdata-sections
CFLAGS += -MMD -MP

ASFLAGS = $(ARCH_FLAGS) -g3 -MMD -MP

LDFLAGS  = $(ARCH_FLAGS) -nostdlib -T $(LDSCRIPT)
LDFLAGS += -Wl,--gc-sections -Wl,--print-memory-usage
LDLIBS   = -lm -lgcc

# ---------------------------------------------------------------------------
# Sources
# ---------------------------------------------------------------------------

INCLUDES :=
SRCS     :=
ASM_SRCS :=

include bsp/bsp.mk

APP_MK = app/$(APP)/app.mk
ifeq ($(wildcard $(APP_MK)),)
$(error unknown APP '$(APP)': no $(APP_MK))
endif
include $(APP_MK)

OBJS  = $(SRCS:%.c=$(BUILD_DIR)/%.o)
OBJS += $(ASM_SRCS:%.S=$(BUILD_DIR)/%.o)
DEPS = $(OBJS:.o=.d)

ELF = $(BUILD_DIR)/$(APP).elf
BIN = $(BUILD_DIR)/$(APP).bin

# ---------------------------------------------------------------------------
# Rules
# ---------------------------------------------------------------------------

.PHONY: all clean flash erase

all: $(BIN)
	$(SIZE) $(ELF)

$(ELF): $(OBJS) $(LDSCRIPT)
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) $(INCLUDES) -c $< -o $@

flash: $(BIN)
	$(ST_FLASH) --reset write $(BIN) $(FLASH_ORIGIN)

erase:
	$(ST_FLASH) erase

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPS)