# mbc-84, 2. Generation (ATmega168, 16 MHz)
PROJECT = mbc84v0_6
MCU     = atmega168
CC      = avr-gcc
OBJCOPY = avr-objcopy

CFLAGS  = -mmcu=$(MCU) -DF_CPU=16000000UL -std=gnu99 -Os -Wall
CFLAGS += -funsigned-char -funsigned-bitfields -fpack-struct -fshort-enums
# Alte Interrupt-Namen (SIG_...) auch mit neueren Compilern zulassen
CFLAGS += -D__AVR_LIBC_DEPRECATED_ENABLE__
CFLAGS += -I. -Imbc_lib

SOURCES = $(PROJECT).c $(wildcard mbc_lib/*.c)

all: $(PROJECT).hex

$(PROJECT).elf: $(SOURCES)
	$(CC) $(CFLAGS) -o $@ $(SOURCES)

$(PROJECT).hex: $(PROJECT).elf
	$(OBJCOPY) -O ihex -R .eeprom -R .fuse -R .lock -R .signature $< $@
