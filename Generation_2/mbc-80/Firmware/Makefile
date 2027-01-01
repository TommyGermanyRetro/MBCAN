# mbc-80 Interface, 2. Generation (ATmega8, 16 MHz)
PROJECT = mbc_s88can
MCU     = atmega8
CC      = avr-gcc
OBJCOPY = avr-objcopy

CFLAGS  = -mmcu=$(MCU) -DF_CPU=16000000UL -std=gnu99 -Os -Wall
CFLAGS += -funsigned-char -funsigned-bitfields -fpack-struct -fshort-enums
# Alte Interrupt-Namen (SIG_...) auch mit neueren Compilern zulassen
CFLAGS += -D__AVR_LIBC_DEPRECATED_ENABLE__
CFLAGS += -I. -Imbc_lib

SOURCES = mbc_s88can.c mbc_lib/mbc_mcp2515.c mbc_lib/mbc_hw_intern.c mbc_lib/mbc_cs2_connect.c

all: $(PROJECT).hex

$(PROJECT).elf: $(SOURCES)
	$(CC) $(CFLAGS) -o $@ $(SOURCES)

$(PROJECT).hex: $(PROJECT).elf
	$(OBJCOPY) -O ihex -R .eeprom -R .fuse -R .lock -R .signature $< $@
