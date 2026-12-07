CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE = arm-none-eabi-size

TARGET = $(notdir $(CURDIR))
BUILD = build

REF = $(HOME)/development/systems-embedded/references/STM32CubeC0

CMSIS = $(REF)/Drivers/CMSIS
DEVICE = $(CMSIS)/Device/ST/STM32C0xx

LINKER = linker/STM32C031C6TX_FLASH.ld

CFLAGS = -mcpu=cortex-m0plus -mthumb \
         -O0 -g3 -Wall -Wextra \
         -DSTM32C031xx \
         -Iinclude \
         -I$(CMSIS)/Include \
         -I$(DEVICE)/Include \
         -ffunction-sections -fdata-sections

LDFLAGS = -T $(LINKER) \
          -nostdlib \
          -Wl,--gc-sections \
          -Wl,-Map=$(BUILD)/$(TARGET).map

SOURCES = $(wildcard app/*.c) \
          $(wildcard bsp/*.c) \
          $(wildcard drivers/*.c) \
          $(wildcard startup/*.c) \
          startup/startup_stm32c031c6tx.s

HEADERS = $(wildcard include/*.h)

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/$(TARGET).elf: $(SOURCES) $(HEADERS) $(LINKER) | $(BUILD)
	$(CC) $(CFLAGS) $(SOURCES) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

clean:
	rm -rf $(BUILD)

.PHONY: all clean
