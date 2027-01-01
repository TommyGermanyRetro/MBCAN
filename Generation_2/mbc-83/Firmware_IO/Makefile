# mbc-83, 2. Generation, zweiter Controller fuer Relais und Rueckmeldung (ATmega8, 8 MHz)
PROJECT = mbc_i2c_avr_xd
MCU     = atmega8
CC      = avr-gcc
OBJCOPY = avr-objcopy

CFLAGS  = -mmcu=$(MCU) -DF_CPU=8000000UL -std=gnu99 -Os -Wall
CFLAGS += -funsigned-char -funsigned-bitfields -fpack-struct -fshort-enums
# Alte Interrupt-Namen (SIG_...) auch mit neueren Compilern zulassen
CFLAGS += -D__AVR_LIBC_DEPRECATED_ENABLE__

SOURCES = $(PROJECT).c

all: $(PROJECT).hex

$(PROJECT).elf: $(SOURCES)
	$(CC) $(CFLAGS) -o $@ $(SOURCES)

$(PROJECT).hex: $(PROJECT).elf
	$(OBJCOPY) -O ihex -R .eeprom -R .fuse -R .lock -R .signature $< $@
