# Command-line build of the modbus-sw firmware (STM32F030F4P6).
# Needs the GNU Arm toolchain (arm-none-eabi-gcc) and make, or Docker:
#   make            build build/modbus-sw.elf, .hex and .bin
#   make docker     the same in a Debian container (no local toolchain needed)
#   make flash      flash with st-flash (ST-Link on the SWD header P1)
#   make clean

TARGET  = modbus-sw
BUILD   = build
PREFIX ?= arm-none-eabi-
CC      = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
SIZE    = $(PREFIX)size

C_SOURCES = \
	$(wildcard src/*.c) \
	$(wildcard libs/stm32f0xx_ll/src/*.c) \
	libs/freemodbus/src/mb.c \
	$(wildcard libs/freemodbus/src/functions/*.c) \
	$(wildcard libs/freemodbus/src/rtu/*.c) \
	$(wildcard libs/freemodbus/src/port/*.c)
ASM_SOURCES = src/startup_stm32f030x6.S
LDSCRIPT    = ldscripts/STM32F030F4Px_FLASH.ld

MCU     = -mcpu=cortex-m0 -mthumb
DEFS    = -DSTM32F030x6 -DUSE_FULL_LL_DRIVER -DHSE_VALUE=8000000 -DHSI_VALUE=8000000 \
          -DLSE_VALUE=32768 -DLSI_VALUE=40000 -DHSE_STARTUP_TIMEOUT=100 \
          -DLSE_STARTUP_TIMEOUT=5000 -DVDD_VALUE=3300 -DPREFETCH_ENABLE=1
INCLUDES = -Iinclude -Isrc -Ilibs/cmsis -Ilibs/stm32f0xx_ll/include -Ilibs/freemodbus/include \
          -Ilibs/freemodbus/src/rtu -Ilibs/freemodbus/src/ascii -Ilibs/freemodbus/src/tcp
CFLAGS  = $(MCU) $(DEFS) $(INCLUDES) -std=gnu11 -Os -g -Wall \
          -ffunction-sections -fdata-sections -MMD -MP
CFLAGS += $(EXTRA_CFLAGS)   # e.g. make EXTRA_CFLAGS=-DENABLE_MEASUREMENT
LDFLAGS = $(MCU) -T$(LDSCRIPT) --specs=nano.specs -Wl,--gc-sections \
          -Wl,-Map=$(BUILD)/$(TARGET).map -Wl,--print-memory-usage

OBJECTS = $(addprefix $(BUILD)/,$(C_SOURCES:.c=.o) $(ASM_SOURCES:.S=.o))

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).bin
	$(SIZE) $(BUILD)/$(TARGET).elf

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) -c $(CFLAGS) $< -o $@

$(BUILD)/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) -c $(MCU) -x assembler-with-cpp $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

$(BUILD)/%.hex: $(BUILD)/%.elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) -O binary $< $@

docker:
	docker build -t modbus-sw-build -f Dockerfile .
	docker run --rm -u $$(id -u):$$(id -g) -v "$(CURDIR)":/fw:z -w /fw modbus-sw-build make

flash: $(BUILD)/$(TARGET).bin
	st-flash --reset write $< 0x8000000

clean:
	rm -rf $(BUILD)

.PHONY: all docker flash clean
-include $(OBJECTS:.o=.d)
