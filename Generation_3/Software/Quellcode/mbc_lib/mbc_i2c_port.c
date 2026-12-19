//*******************************************************************************
//* I2C-Port-Funktionen															*
//* fuer I2C-Interface bei Atmel-Controllern						       		*
//*******************************************************************************
//* Version:			V1.0									  				*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_i2c_port.c											*
//* Erstelldatum:		03.09.2007												*
//* Aenderungen:		24.11.2015 - LCD DEM 16481 ergaenzt						*
//*                     12.02.2023 - AS5600 ergaenzt                            *
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_i2c_port.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Allgemein																	+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von externen Funktionen										    =
//===============================================================================

//*******************************************************************************
//* Setze I2C-Bus auf Slave													    *
//* addr:		I2C-Empfangsadresse												*
//*******************************************************************************

void mbc_i2c_set_slave (uint8_t flag, uint8_t addr)
{
	f_i2c.slave = flag;
	TWAR = addr;
	TWCR |= ( 1 << TWEA ) | ( 1 << TWEN ) | ( 1 << TWIE );
}

//*******************************************************************************
//* Start einer Transaktion auf dem I2C-Bus = Startbit senden				    *
//* Return:		0 = Nicht erfolgreich											*
//*				1 = I2C-Bus im START-Status										*
//*******************************************************************************

uint8_t mbc_i2c_start(void)
{	
	if ( !f_i2c.init ) return (0);
	
	TWCR &= ~((1 << TWSTO) | (1 << TWEN));
	
	TWCR = (1 << TWINT) | (1 << TWSTA) | (1<<TWEN);
	while (!(TWCR & (1<<TWINT)));
	
	if (((TWSR & 0xf8) == 0x08) | ((TWSR & 0xf8) == 0x10)) 
	{	
		f_i2c.busy = 1;
		
		return (1);
	}

	f_i2c.busy = 0;
	
	return (0);
}

//*******************************************************************************
//* Stop einer Transaktion auf dem I2C-Bus = Stopbit senden						*
//* Return:		0 = I2C nicht initialisiert										*
//*				1 = I2C gestoppt												*
//*******************************************************************************

uint8_t mbc_i2c_stop(void)
{		
	if ( !f_i2c.init ) return (0);
	
	TWCR = (1 << TWINT) | (1 << TWSTO) | (1<<TWEN) | ( f_i2c.slave << TWEA );
	
	f_i2c.busy = 0;
	
	return (1);
}

//*******************************************************************************
//*  Initialisiere I2C-Bus													    *
//*  takt:	Frequenz in kHz														*
//*******************************************************************************

void mbc_i2c_init (uint32_t takt)
{	uint8_t faktor,teiler;
	
	teiler = 1;
	faktor = (uint8_t) ( ((F_CPU / (takt*1000UL)) - 16UL) / ( 2UL * 4UL^teiler ) ); 
	
	TWBR = faktor;
	TWSR = 0;
	TWCR = 0;
	
	f_i2c.init = 1;
	f_i2c.busy = 0;
	f_i2c.slave = 0;
}

//*******************************************************************************
//*  Deinitialisiere I2C-Bus					    							*
//*******************************************************************************

void mbc_i2c_deinit ( void )
{	
	f_i2c.init = 0;
	f_i2c.busy = 0;
}

//*******************************************************************************
//* Senden eines Byte auf dem I2C-Bus und erwarten eines ACK vom Slave			*
//* byte:		Byte, dass auf dem I2C-Bus gesendet werden soll					*
//* Return:		0 = Kein ACK empfangen											*
//*				1 = ACK empfangen												*
//*******************************************************************************

uint8_t mbc_i2c_send_byte (uint8_t byte)
{	uint8_t ack;
	uint8_t status;	


	if ( !f_i2c.init ) return (0);
	
	TWDR = byte;
	
	TWCR = (1 << TWINT) | (1 << TWEN);
	while (!(TWCR & (1<<TWINT)));
	
	_delay_us(10);

	status = TWSR & 0xf8; 

	if ( (status == 0x18) | (status == 0x28) | (status == 0x40) | (status == 0x50) )
	{	ack = 1;
	}
	else
	{	ack = 0;
	}

	return (ack);
}

//*******************************************************************************
//* Empfangen eines Bytes auf dem I2C-Bus										*
//* ack:		1 = Acknowledge senden											*
//*	Return:		Empfangenes Datenbyte											*	
//*******************************************************************************

uint8_t mbc_i2c_read_byte (uint8_t ack)
{	uint8_t daten;
	
	if ( !f_i2c.init ) return (0);
	
	if (ack)
	{	
		TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA) ;
		while (!(TWCR & (1<<TWINT)));
	}
	else
	{
		TWCR =  (1 << TWINT) | (1 << TWEN);
		while (!(TWCR & (1<<TWINT)));
	}
	
	daten = TWDR;

	return(daten);
}

//*******************************************************************************
//* I2C-Bausteine scannen 														*
//* addr:		Adresse auf dem I2C-Bus											*
//* Return:		0 = Baustein nicht ansprechbar									*
//*				1 = Baustein vorhanden											*
//*******************************************************************************

uint8_t mbc_i2c_scan (uint8_t addr)
{	uint8_t ack;

	if ( !f_i2c.init ) return (0);
	
	mbc_i2c_start();

	_delay_us(10);
	
	ack = mbc_i2c_send_byte(addr);

	_delay_us(10);

	mbc_i2c_stop();

	_delay_us(10);

	return (ack);
}

//*******************************************************************************
//* Lesen eines Byte-Pakets vom I2C-Bus 									    *
//* *byte:		Array mit den zu lesenden Bytes									*
//* index:		Anzahl der zu lesenden Bytes									*
//* Return:		0 = I2C nicht initialisiert										*
//*				1 = Erfolg														*
//*******************************************************************************

uint8_t mbc_i2c_read_byte_packet (uint8_t *byte,uint8_t index)
{ 	uint8_t i;
	uint8_t ack=1;

   	if ( !f_i2c.init ) return (0);
	
	if (index>0)
   	{
		for (i=1;i<=index;i++)
   		{  	
			if (i==index) ack=0;
   			byte[i-1] = mbc_i2c_read_byte(ack);
   		}
   	}

   	return (1);
}

//*******************************************************************************
//* Senden eines Byte-Pakets auf dem I2C-Bus 									*
//* *byte: Array mit den zu schreibenden Bytes									*
//* index: Anzahl der zu schreibenden Bytes										*
//* Return:		0 = I2C nicht initialisiert										*
//*				1 = Erfolg														*
//*******************************************************************************

uint8_t mbc_i2c_send_byte_packet (uint8_t *byte,uint8_t index)
{ 	uint8_t i;

	if ( !f_i2c.init ) return (0);
	
	for (i=1;i<=index;i++)
   	{	
		mbc_i2c_send_byte(byte[i-1]);
   	}

   	return (1);
}

//*******************************************************************************
//* Starten einer Transaktion mit dem Chip "chip_adr"                           *
//* chip_adr: Adresse des Chips mit Richtungsangabe Read/Write                  *
//* Return:		0 = Kein Erfolg         										*
//*				1 = Erfolg														*
//*******************************************************************************

uint8_t mbc_i2c_start_wait(uint8_t chip_adr)
{
	mbc_i2c_start();

	if (!mbc_i2c_send_byte(chip_adr))
	{
		mbc_i2c_stop();

		return(0);
	}
	
	return(1);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE Allgemein																+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ PCF8574(A)																	+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* PCF8574(A) - Schreiben                     									*
//* typ:		PCF8574/PCF8574A												*
//* data:		Daten															*
//* adr:		Bausteinnummer 0...7											*
//* Return:		0 = Kein Erfolg													*
//*				1 = Erfolg														*
//*******************************************************************************

uint8_t mbc_i2c_8574out(uint8_t typ, uint8_t data, uint8_t adr)
{
  	int typadr;
 	
	if ( !f_i2c.init ) return (0);
	
	if (typ == PCF8574A)
 	{	
		typadr=PCF8574A_BASE_ADDRESS;
 	}
 	else
 	{	
		typadr=PCF8574_BASE_ADDRESS;
 	}
 	
	mbc_i2c_start();

	if (!mbc_i2c_send_byte(typadr + (adr * 2) + I2C_WRITE)) 
	{
		mbc_i2c_stop();

		return(0);
	}

 	mbc_i2c_send_byte(data);

	mbc_i2c_stop();
 	 	
	return (1);
}

//*******************************************************************************
//* PCF8574(A) - Lesen		                   									*
//* typ:		0 = PCF8574	, 1 = PCF8574A										*
//* data:		Daten															*
//* adr:		Bausteinnummer 0...7											*
//* dir:		1 = Lesen , 0 = Schreiben										*
//* Return:		0 = Kein Erfolg													*
//*				1 = Erfolg														*
//*******************************************************************************

uint8_t mbc_i2c_8574in(uint8_t typ, uint8_t *data,uint8_t adr)
{
  	int typadr;
 	
	if ( !f_i2c.init ) return (0);
	
	if (typ == PCF8574A)
	{
		typadr=PCF8574A_BASE_ADDRESS;
	}
	else
	{
		typadr=PCF8574_BASE_ADDRESS;
	}
 	
	mbc_i2c_start();

	if (!mbc_i2c_send_byte(typadr + (adr * 2) + I2C_READ)) 
	{
		mbc_i2c_stop();

		return(0);
	}

	*data = mbc_i2c_read_byte(0);

	mbc_i2c_stop();
 	 	
	return (1);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE PCF8574(A)																+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ PCF8575  																	+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* PCF8575 - Schreiben                     									*
//* *data:		Daten															*
//* adr:		Bausteinnummer 0...7											*
//* Return:		0 = Kein Erfolg													*
//*				1 = Erfolg														*
//*******************************************************************************

uint8_t mbc_i2c_8575out(uint8_t adr, uint8_t *data)
{
	if ( !f_i2c.init ) return (0);
 	
	mbc_i2c_start();

	if (!mbc_i2c_send_byte(PCF8575_BASE_ADDRESS + (adr * 2) + I2C_WRITE)) 
	{
		mbc_i2c_stop();

		return(0);
	}

 	mbc_i2c_send_byte(*data);
	mbc_i2c_send_byte(*(data+1));

	mbc_i2c_stop();
 	 	
	return (1);
}

//*******************************************************************************
//* PCF8575 - Lesen		                   	    								*
//* *data:		Daten															*
//* adr:		Bausteinnummer 0...7											*
//* Return:		0 = Kein Erfolg													*
//*				1 = Erfolg														*
//*******************************************************************************

uint8_t mbc_i2c_8575in(uint8_t adr, uint8_t *data)
{
	if ( !f_i2c.init ) return (0);
	
	mbc_i2c_start();

	if (!mbc_i2c_send_byte(PCF8575_BASE_ADDRESS + (adr * 2) + I2C_READ)) 
	{
		mbc_i2c_stop();

		return(0);
	}

	*data = mbc_i2c_read_byte(1);
	*(data+1) = mbc_i2c_read_byte(0);

	mbc_i2c_stop();
 	 	
	return (1);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE PCF8575																+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ SSD1306      																+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

static uint8_t oled_x = 0, oled_y = 0, font_size = 0;

const uint8_t oled_ssd1306_init_cmd [] PROGMEM = {
	OLED_SSD1306_SET_DISPLAY_OFF,
	OLED_SSD1306_COMMAND_NO_OPERATION,
	OLED_SSD1306_SET_MEMORY_ADDR_MODE, OLED_SSD1306_HORIZONTAL_ADDRESSING_MODE,
	OLED_SSD1306_SET_PAGE_START,
	OLED_SSD1306_SET_COM_OUTPUT_REMAPPED,
	OLED_SSD1306_SET_LOWER_COLUMN,
	OLED_SSD1306_SET_HIGHER_COLUMN,
	OLED_SSD1306_SET_DISPLAY_START_LINE,
	OLED_SSD1306_ENTIRE_DISPLAY_ON,
	OLED_SSD1306_SET_SEGMENT_REMAP_O2,
	OLED_SSD1306_SET_DISPLAY_NORMAL,
	OLED_SSD1306_SET_CONTRAST_CONTROL,	0xFF,
	OLED_SSD1306_SET_MULTIPLEX_RATIO,	0x3F,
	OLED_SSD1306_SET_DISPLAY_OFFSET,	0x00,
	OLED_SSD1306_SET_DISPLAY_CLOCK,		0xF0,
	OLED_SSD1306_SET_PRECHARGE_PERIOD,	0x22,
	OLED_SSD1306_SET_COM_PINS,			0x12,
	OLED_SSD1306_SET_VCOMH_DESELECT,	0x20,
	OLED_SSD1306_CHARGE_BUMB_SETTING,	0x14,
	OLED_SSD1306_SET_DISPLAY_ON };

//*******************************************************************************
//* SSD1306 - Init			                   									*
//* Return:		0 = Kein Erfolg													*
//*				1 = Erfolg														*
//*******************************************************************************

uint8_t mbc_i2c_oled_SSD1306_init (void)
{
	if ( !f_i2c.init ) return(0);
	
	mbc_i2c_start();
	
	if (!mbc_i2c_send_byte(OLED_SSD1306_I2C_ADDR))
	{
		mbc_i2c_stop();
		return(0);
	}
	
	mbc_i2c_send_byte(OLED_SSD1306_I2C_COMMAND);
	
	for (uint8_t tmp = 0; tmp< sizeof(oled_ssd1306_init_cmd); tmp++) 
	{	
		mbc_i2c_send_byte(pgm_read_byte(&oled_ssd1306_init_cmd[tmp]));
	}
	
	mbc_i2c_stop();
	
    mbc_i2c_oled_SSD1306_clear_screen();
	
	return(1);
}

//*******************************************************************************
//* SSD1306 - Clear Screen	                   									*
//* Return:		0 = Kein Erfolg													*
//*				1 = Erfolg														*
//*******************************************************************************

uint8_t mbc_i2c_oled_SSD1306_clear_screen (void)
{
	if ( !f_i2c.init ) return(0);
	
	mbc_i2c_oled_SSD1306_gotoxy(0,0);
	
	mbc_i2c_start();
	
	if (!mbc_i2c_send_byte(OLED_SSD1306_I2C_ADDR))
	{
		mbc_i2c_stop();

		return(0);
	}
	
	mbc_i2c_send_byte(OLED_SSD1306_I2C_DATA);
   
    for (uint16_t i = 0; i < 128<<4 ; i++) {	// 128 * (64 / Byte) 
        mbc_i2c_send_byte(0);	
    }
	
    mbc_i2c_stop();
	
	mbc_i2c_oled_SSD1306_gotoxy(0,0);
	
	return(1);
}

//*******************************************************************************
//* SSD1306 - Setze Cursor auf Koordinate x,y  									*
//* x:			x-Position														*
//* y:			y-Position														*
//* Return:		0 = Kein Erfolg													*
//*				1 = Erfolg														*
//*******************************************************************************

uint8_t mbc_i2c_oled_SSD1306_gotoxy (uint8_t x, uint8_t y)
{
	if ( !f_i2c.init ) return(0);
	
	oled_x = x;
	oled_y = y;
	
	mbc_i2c_start();
	
	if (!mbc_i2c_send_byte(OLED_SSD1306_I2C_ADDR))
	{
	   mbc_i2c_stop();

	   return(0);
	}		
    
	mbc_i2c_send_byte(OLED_SSD1306_I2C_COMMAND);
    
	mbc_i2c_send_byte(OLED_SSD1306_SET_PAGE_START|y);
	
	mbc_i2c_send_byte(OLED_SSD1306_SET_COLUMN_ADDRESS);
    
	mbc_i2c_send_byte(x * 8);
	
	mbc_i2c_send_byte(OLED_SSD1306_SET_DISPLAY_START_LINE|0x3F);
    
	mbc_i2c_stop();		
	
	return(1);	
}

//*******************************************************************************
//* SSD1306 - Groesse der Zeichen setzen       									*
//* byte:       Groesse des Zeichen												*
//*******************************************************************************

void mbc_i2c_oled_SSD1306_font_size (uint8_t byte)
{
	font_size = byte;
}

//*******************************************************************************
//* SSD1306 - Schreibe Zeichen                 									*
//* c:          Zeichen als ASCII-Byte											*
//* Return:		0 = Kein Erfolg													*
//*				1 = Erfolg														*
//*******************************************************************************

uint8_t mbc_i2c_oled_SSD1306_write_char (char c)
{
	if ( !f_i2c.init ) return(0);
	
	if(font_size != 0)
	{		
		uint8_t tmp = 0;
	
		mbc_i2c_oled_SSD1306_gotoxy(oled_x,oled_y);
	
		mbc_i2c_start();
	
		if (!mbc_i2c_send_byte(OLED_SSD1306_I2C_ADDR))
		{
			mbc_i2c_stop();

			return(0);
		}
	
		mbc_i2c_send_byte(OLED_SSD1306_I2C_DATA);
	
		for (uint8_t count = 0; count < 8; count++)
		{
			tmp = pgm_read_byte(&font[(unsigned char)c][count]);
			tmp = tmp & 0x0f;
			tmp = ((tmp&0x01)*3)+(((tmp&0x02)<<1)*3)+(((tmp&0x04)<<2)*3)+(((tmp&0x08)<<3)*3);
		
			mbc_i2c_send_byte(tmp);
		
			mbc_i2c_send_byte(tmp);
		}
		
		mbc_i2c_stop();
		
		mbc_i2c_oled_SSD1306_gotoxy(oled_x,oled_y + 1);
		
		mbc_i2c_start();
		
		if (!mbc_i2c_send_byte(OLED_SSD1306_I2C_ADDR))
		{
			mbc_i2c_stop();

			return(0);
		}
		
		mbc_i2c_send_byte(OLED_SSD1306_I2C_DATA);
		
		for (uint8_t count = 0; count < 8; count++)
		{
			tmp = pgm_read_byte(&font[(unsigned char)c][count]);
			tmp = (tmp & 0xf0)>>4;
			tmp = ((tmp&0x01)*3)+(((tmp&0x02)<<1)*3)+(((tmp&0x04)<<2)*3)+(((tmp&0x08)<<3)*3);
		
			mbc_i2c_send_byte(tmp);
		
			mbc_i2c_send_byte(tmp);
		}
		
		mbc_i2c_stop();
		
		oled_x +=2;
		
		oled_y -=1;
	}
	else
	{
		mbc_i2c_oled_SSD1306_gotoxy(oled_x,oled_y);
	
		mbc_i2c_start();
	
		if (!mbc_i2c_send_byte(OLED_SSD1306_I2C_ADDR))
		{
			mbc_i2c_stop();

			return(0);
		}
	
		mbc_i2c_send_byte(OLED_SSD1306_I2C_DATA);
	
		for (uint8_t count = 0; count < 8; count++)
		{
			mbc_i2c_send_byte(pgm_read_byte(&font[(unsigned char)c][count]));
		}
		
		mbc_i2c_stop();
		
		oled_x +=1;
	}
	
	return(1);
}

//*******************************************************************************
//* SSD1306 - Schreibe String                  									*
//* *str:		Pointer auf String												*
//*******************************************************************************

void mbc_i2c_oled_SSD1306_write_str (char* str)
{
    while (*str) 
	{
        mbc_i2c_oled_SSD1306_write_char(*str++);
    }
}

//*******************************************************************************
//* SSD1306 - Schreibe beliebige Zeichenkette  									*
//* *Buffer:	Pointer auf Zeichenkette										*
//*******************************************************************************

void mbc_i2c_oled_SSD1306_write_P (const char *Buffer,...)
{
	va_list ap;
	va_start (ap, Buffer);	
	
	int format_flag;
	char str_buffer[10];
	char str_null_buffer[10];
	char move = 0;
	char Base = 0;
	int tmp = 0;
	char by;
	char *ptr;
		
	//Ausgabe der Zeichen
    
	for(;;)
	{
		by = pgm_read_byte(Buffer++);
	
		if(by==0) break; // end of format string
            
		if (by == '%')
		{
            by = pgm_read_byte(Buffer++);
			
			if (isdigit(by)>0)
			{                   
 				str_null_buffer[0] = by;
				str_null_buffer[1] = '\0';
				move = atoi(str_null_buffer);
                by = pgm_read_byte(Buffer++);
			}

			switch (by)
			{
                case 's':
                    ptr = va_arg(ap,char *);
                    while(*ptr) { mbc_i2c_oled_SSD1306_write_char(*ptr++); }
                    break;
				case 'b':
					Base = 2;
					goto ConversionLoop;
				case 'c':
					//Int to char
					format_flag = va_arg(ap,int);
					mbc_i2c_oled_SSD1306_write_char (format_flag++);
					break;
				case 'i':
					Base = 10;
					goto ConversionLoop;
				case 'o':
					Base = 8;
					goto ConversionLoop;
				case 'x':
					Base = 16;
					//****************************
					ConversionLoop:
					//****************************
					itoa(va_arg(ap,int),str_buffer,Base);
					int b=0;
					while (str_buffer[b++] != 0){};
					b--;
					if (b<move){
						move -=b;
						for (tmp = 0;tmp<move;tmp++){
							str_null_buffer[tmp] = '0';
							}
						//tmp ++;
						str_null_buffer[tmp] = '\0';
						strcat(str_null_buffer,str_buffer);
						strcpy(str_buffer,str_null_buffer);
						}
					mbc_i2c_oled_SSD1306_write_str (str_buffer);
					move =0;
					break;
			}
		}
		else
		{
			mbc_i2c_oled_SSD1306_write_char (by);	
		}
	}
	
	va_end(ap);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE SSD1306  																+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START AS5600-Sensor															+
//+ (c) 2022 by Christian Laguigner												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von internen Funktionen										    =
//===============================================================================

uint16_t mbc_i2c_AS5600_read (uint8_t in_adr_hi, uint8_t in_adr_lo);

//*******************************************************************************
//* AS5600 auslesen																*
//* in_adr_hi:		HIGH-Byte Register Winkel									*
//* in_adr_low:		LOW-Byte-Register Winkel									*
//* Rueckgabe:		Rohdaten Winkel 12-Bit 0...4095								*
//*******************************************************************************

uint16_t mbc_i2c_AS5600_read (uint8_t in_adr_hi, uint8_t in_adr_lo)
{
	int typadr = AS5600_addr << 1;
	uint16_t low;
	uint16_t high ;

	if ( !f_i2c.init )
	return (0);
	
	// Read high Byte

	mbc_i2c_start();									 
	if (!mbc_i2c_send_byte( typadr + AS5600_I2C_WRITE )) 
	{ mbc_i2c_stop();
	return(0);}
	
	if (!mbc_i2c_send_byte(in_adr_hi))
	{ mbc_i2c_stop();
	return(0);}
	
	mbc_i2c_start();                                       
	if (!mbc_i2c_send_byte( typadr + AS5600_I2C_READ )) 
	{mbc_i2c_stop();
	return(0);}
	
	high = (((uint16_t) (mbc_i2c_read_byte(0)) << 8 ) & 0xf00);
	mbc_i2c_stop();
	
	// Read low Byte
	
	mbc_i2c_start();									 
	if (!mbc_i2c_send_byte(typadr + AS5600_I2C_WRITE ))
	{	mbc_i2c_stop();
	return(0);}

	mbc_i2c_start();
	if (!mbc_i2c_send_byte(typadr + AS5600_I2C_READ ))
	{ mbc_i2c_stop();
	return(0);}
	
	low = (uint16_t) (mbc_i2c_read_byte(0));
	mbc_i2c_stop();
	
	return (high | low);
}

//===============================================================================
//= Definition von externen Funktionen										    =
//===============================================================================

//*******************************************************************************
//* AS5600 Initialisieren														*
//*******************************************************************************

void mbc_i2c_AS5600_init(void)
{
	
}

//*******************************************************************************
//* Rohdaten zum Winkel auslesen												*
//* Rueckgabe:		Rohdaten Winkel 12-Bit 0...4095								*
//*******************************************************************************

uint16_t mbc_i2c_AS5600_getRawAngle()
{
	return mbc_i2c_AS5600_read (AS5600_raw_ang_hi,AS5600_raw_ang_lo);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE AS5600-Sensor															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START MCP23017  															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* MCP23017 Initialisieren														*
//* chip:	Struktur des Baustein               							    *
//* adr:    Nummer des Bausteins von 0 bis 7									*
//* dir_a:	0 = Ausgang, 1 = Eingang											*
//* io_a:   Ausgabewert															*
//* dir_b:	0 = Ausgang, 1 = Eingang											*
//* io_b:   Ausgabewert															*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

uint8_t mbc_i2c_mcp23017_init( mcp23017_t *chip , uint8_t adr, uint8_t dir_a, uint8_t io_a, uint8_t dir_b, uint8_t io_b )
{
	if ( adr < 8 )
	{
		chip->adr = MCP23017_BASE_ADDRESS + ( adr * 2 );
		
		chip->reg_adr = MCP23017_0_IODIRA;
		chip->reg_data = dir_a; 
		if (!mbc_i2c_mcp23017_write_reg(chip)) return (0);
		
		chip->reg_adr = MCP23017_0_IODIRB;
		chip->reg_data = dir_b;
		if (!mbc_i2c_mcp23017_write_reg(chip)) return (0);
		
		chip->reg_adr = MCP23017_0_GPIOA;
		chip->reg_data = io_a;
		if (!mbc_i2c_mcp23017_write_reg(chip)) return (0);
		
		chip->reg_adr = MCP23017_0_GPIOB;
		chip->reg_data = io_b;
		if (!mbc_i2c_mcp23017_write_reg(chip)) return (0);
	}
	else
	{
		chip->error = 1;
		return (0);
	}
	
	return (1);
}

//*******************************************************************************
//* MCP23017 Schreibe Register 8 Bit											*
//* chip:   Struktur zum Baustein                								*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

uint8_t mbc_i2c_mcp23017_write_reg( mcp23017_t *chip )
{
	if (mbc_i2c_start_wait(chip->adr))
	{
		mbc_i2c_send_byte( chip->reg_adr );
		mbc_i2c_send_byte( chip->reg_data );
		mbc_i2c_stop();
	}
	else
	{
		chip->error = 1;
		return (0);
	}
	
	return (1);
}

//*******************************************************************************
//* MCP23017 Lese Register 8 Bit												*
//* chip:   Struktur zum Baustein                								*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

uint8_t mbc_i2c_mcp23017_read_reg( mcp23017_t *chip )
{
	if (mbc_i2c_start_wait(chip->adr + I2C_WRITE))
	{
		mbc_i2c_send_byte( chip->reg_adr );
			
		if (mbc_i2c_start_wait(chip->adr + I2C_READ))
		{
			chip->reg_data = mbc_i2c_read_byte(0);
			mbc_i2c_stop();
		}
		else
		{
			chip->error = 1;
			return (0);
		}
	}
	else
	{
		chip->error = 1;
		return (0);
	}
	
	return (1);
}

//*******************************************************************************
//* MCP23017 Schreibe GPIO 16 Bit												*
//* chip:   Strktur zum Baustein                								*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

uint8_t mbc_i2c_mcp23017_write_gpio( mcp23017_t *chip )
{
	chip->reg_adr = MCP23017_0_GPIOA;
	chip->reg_data = chip->gpioa;
	if (!mbc_i2c_mcp23017_write_reg(chip)) return (0);
	
	chip->reg_adr = MCP23017_0_GPIOB;
	chip->reg_data = chip->gpiob;
	if (!mbc_i2c_mcp23017_write_reg(chip)) return (0);	
	
	return (1);
}

//*******************************************************************************
//* MCP23017 Lese GPIO 16 Bit													*
//* chip:   Struktur zum Baustein                								*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

uint8_t mbc_i2c_mcp23017_read_gpio( mcp23017_t *chip )
{
	chip->reg_adr = MCP23017_0_GPIOA;
	if (!mbc_i2c_mcp23017_read_reg(chip)) return (0);
	chip->gpioa = chip->reg_data;
		
	chip->reg_adr = MCP23017_0_GPIOB;
	if (!mbc_i2c_mcp23017_read_reg(chip)) return (0);
	chip->gpiob = chip->reg_data;		
	
	return (1);
}

//*******************************************************************************
//* MCP23017 Schreibe GPIOA         											*
//* chip:   Strktur zum Baustein                								*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

uint8_t mbc_i2c_mcp23017_write_gpioa( mcp23017_t *chip )
{
	chip->reg_adr = MCP23017_0_GPIOA;
	chip->reg_data = chip->gpioa;
	if (!mbc_i2c_mcp23017_write_reg(chip)) return (0);
	
	return (1);
}

//*******************************************************************************
//* MCP23017 Schreibe GPIOA Block      											*
//* chip:   Struktur zum Baustein                								*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

uint8_t mbc_i2c_mcp23017_write_gpioa_packet( mcp23017_t *chip )
{
	uint8_t index;
	
	for (index = 0; index < chip->gpioa_packet_len; index++ )
	{
		if (mbc_i2c_start_wait(chip->adr))
		{
			mbc_i2c_send_byte( MCP23017_0_GPIOA );
			mbc_i2c_send_byte( chip->gpioa_packet[index] );
			mbc_i2c_stop();
		}
		else
		{
			chip->error = 1;
			return (0);
		}
	}
	
	return (1);
}

//*******************************************************************************
//* MCP23017 Lese GPIOA     													*
//* chip:   Struktur zum Baustein                								*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

uint8_t mbc_i2c_mcp23017_read_gpioa( mcp23017_t *chip )
{
	chip->reg_adr = MCP23017_0_GPIOA;
	if (!mbc_i2c_mcp23017_read_reg(chip)) return (0);
	chip->gpioa = chip->reg_data;
	
	return (1);
}

//*******************************************************************************
//* MCP23017 Schreibe GPIOB     												*
//* chip:   Strktur zum Baustein                								*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

uint8_t mbc_i2c_mcp23017_write_gpiob( mcp23017_t *chip )
{
	chip->reg_adr = MCP23017_0_GPIOB;
	chip->reg_data = chip->gpiob;
	if (!mbc_i2c_mcp23017_write_reg(chip)) return (0);
	
	return (1);
}

//*******************************************************************************
//* MCP23017 Schreibe GPIOB Block      											*
//* chip:   Struktur zum Baustein                								*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

uint8_t mbc_i2c_mcp23017_write_gpiob_packet( mcp23017_t *chip )
{
	uint8_t index;
	
	for (index = 0; index < chip->gpiob_packet_len; index++ )
	{
		if (mbc_i2c_start_wait(chip->adr))
		{
			mbc_i2c_send_byte( MCP23017_0_GPIOB );
			mbc_i2c_send_byte( chip->gpiob_packet[index] );
			mbc_i2c_stop();
		}
		else
		{
			chip->error = 1;
			return (0);
		}
	}
	
	return (1);
}

//*******************************************************************************
//* MCP23017 Lese GPIOB     													*
//* chip:   Struktur zum Baustein                								*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

uint8_t mbc_i2c_mcp23017_read_gpiob( mcp23017_t *chip )
{
	chip->reg_adr = MCP23017_0_GPIOB;
	if (!mbc_i2c_mcp23017_read_reg(chip)) return (0);
	chip->gpiob = chip->reg_data;	
	
	return (1);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE MCP23017  			     												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START PCF8583	 															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* interne Funktionen														    *
//*******************************************************************************

unsigned char mbc_i2c_pcf8583_bcd(unsigned char *data);

//*******************************************************************************
//* Macht aus einer Zahl eine Zahl im BCD-Code			    					*
//* *data:	Zahl																*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

unsigned char mbc_i2c_pcf8583_bcd(unsigned char *data)
{	unsigned char a,b;
	char c;
	a = *data;
	b = 0;
	do
	{	c=a-10;
   		if (c>=0)
		{	b++;
		}
		a=c;
	} while (c>=0);
	*data=((c+10)+b*16);
	return (1);
}

//*******************************************************************************
//*  externe Funktionen															*
//*******************************************************************************

//*******************************************************************************
//* Initialisiere Uhrzeit und Datum									    		*
//* *t:		Struktur _dos_time													*
//* *d:		Struktur _dos_date													*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

unsigned char mbc_i2c_pcf8583_clock_set(time_t *t,date_t *d)
{	unsigned char temp1,temp2,temp;
	unsigned char i2c_data[40];

	// Select control/status-Register
 	i2c_data[0]=0x0;

	// Schreibe control/status-Register
 	i2c_data[1]=0x0;

	// Schreibe hundredth of seconds
 	i2c_data[2]=0x0;

	// Schreibe seconds
 	temp=t->second;
	mbc_i2c_pcf8583_bcd(&temp);
 	i2c_data[3]=temp;

	// Schreibe minutes
	temp=t->minute;
	mbc_i2c_pcf8583_bcd(&temp);
 	i2c_data[4]=temp;

	// Schreibe hours
	temp=t->hour;
	mbc_i2c_pcf8583_bcd(&temp);
 	i2c_data[5]=temp;

	// Schreibe year/date
	temp=d->day;
	mbc_i2c_pcf8583_bcd(&temp);
 	i2c_data[6]=temp;

	// Schreibe weekday/month
	temp1=d->month;
	mbc_i2c_pcf8583_bcd(&temp1);
	temp2=d->dayofweek;
	temp2=temp2<<5;
	temp1=temp1+temp2;
 	i2c_data[7]=temp1;

	// Schreibe timer
 	i2c_data[8]=0x0;

	// Schreibe alarm-control-Register
 	i2c_data[9]=0x0;
	 
	if (mbc_i2c_start_wait(PCF8583 + I2C_WRITE))
	{ 
		mbc_i2c_send_byte_packet(i2c_data,10);
	}
	else
	{
		return (0);
	}

	mbc_i2c_stop();

	// Select year-RAM
 	i2c_data[0]=0x10;
	temp=d->year-2000;
	i2c_data[1]=temp;

	if (mbc_i2c_start_wait(PCF8583 + I2C_WRITE))
	{
		mbc_i2c_send_byte_packet(i2c_data,2);
	}
	else
	{
		return (0);
	}

	mbc_i2c_stop();

 	return (1);
}

//*******************************************************************************
//* Lese Uhrzeit und Datum       									    		*
//* *t:		Struktur _dos_time													*
//* *d:		Struktur _dos_date													*
//* Return:	0 = Kein Erfolg														*
//*			1 = Erfolg															*
//*******************************************************************************

unsigned char mbc_i2c_pcf8583_clock_get(time_t *t,date_t *d)
{	
	unsigned char temp1,temp2;
	unsigned char i2c_data[40];

   	if (mbc_i2c_start_wait(PCF8583 + I2C_WRITE))
   	{
	   	mbc_i2c_send_byte(0x02);
   	}
   	else
   	{
	   	return (0);
   	}

   	mbc_i2c_stop();
   
 	if (mbc_i2c_start_wait(PCF8583 + I2C_READ))
	{
	   mbc_i2c_read_byte_packet(i2c_data,5);
	}
	else
	{
	   return (0);
	}

	mbc_i2c_stop();

   	if (mbc_i2c_start_wait(PCF8583 + I2C_WRITE))
   	{
	   	mbc_i2c_send_byte(0x10);
   	}
   	else
   	{
	   	return (0);
   	}

   	mbc_i2c_stop();
	   
	if (mbc_i2c_start_wait(PCF8583 + I2C_READ))
	{
	   i2c_data[5] = mbc_i2c_read_byte(0);
	}
	else
	{
	   return (0);
	}

	mbc_i2c_stop();

    t->second=(i2c_data[0]>>4)*10+(i2c_data[0]&0x0f);
	t->minute=(i2c_data[1]>>4)*10+(i2c_data[1]&0x0f);
	temp1=i2c_data[2]&0x3f;
	t->hour=(temp1>>4)*10+(temp1&0xf);

	temp2=i2c_data[3]&0xc0;
	temp2=temp2>>6;
	temp1=i2c_data[3]&0x3f;
	d->day=(temp1>>4)*10+(temp1&0xf);
	d->year=2000+temp2;

	temp2=i2c_data[4]&0xe0;
	temp2=temp2>>5;
	temp1=i2c_data[4]&0x1f;
	d->month=(temp1>>4)*10+(temp1&0xf);
	d->dayofweek=temp2;

	d->year=i2c_data[5]+d->year;

	return (1);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE PCF8583  			     												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------