//*******************************************************************************
//* I2C-Port-Funktionen															*
//* fuer I2C-Interface bei Atmel-Controllern						       		*
//*******************************************************************************
//* Version:			V1.0									  				*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_i2c_port.c											*
//* Erstelldatum:		03.09.2007												*
//* Aenderungen:		---														*
//*******************************************************************************

#include "mbc_lib.h"

// Systemflags

flag_t f_i2c;

//*******************************************************************************
//* externe Funktionen															*
//*******************************************************************************

//*******************************************************************************
//*  Start einer Transaktion auf dem I2C-Bus = Startbit senden				    *
//*  Rückgabe 1, wenn I2C-Bus im START-Status									*
//*******************************************************************************

unsigned char mbc_i2c_start(void)
{	
	if ( !f_i2c.init ) return (0);
	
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
//*  Stop einer Transaktion auf dem I2C-Bus = Stopbit senden					*
//*  Rückgabe immer 1.															*
//*******************************************************************************

unsigned char mbc_i2c_stop(void)
{		
	if ( !f_i2c.init ) return (0);
	
	TWCR = (1 << TWINT) | (1 << TWSTO) | (1<<TWEN);
	
	f_i2c.busy = 0;
	
	return (1);
}

//*******************************************************************************
//*  Initialisiere I2C-Bus													    *
//* 																			*
//*  takt:	Frequenz in kHz														*
//*******************************************************************************

unsigned char mbc_i2c_init (unsigned long takt)
{	unsigned char faktor,teiler;
	
	teiler = 1;
	faktor = (unsigned char) ( ((F_CPU / (takt*1000UL)) - 16UL) / ( 2UL * 4UL^teiler ) ); 
	
	TWBR = faktor;
	TWSR = 0;

	f_i2c.init = 1;
	f_i2c.busy = 0;
	
	return (1);
}

//*******************************************************************************
//*  Deinitialisiere I2C-Bus					    							*
//*******************************************************************************

unsigned char mbc_i2c_deinit (void)
{	
	f_i2c.init = 0;
	f_i2c.busy = 0;
	
	return (1);
}

//*******************************************************************************
//*  Senden eines Byte auf dem I2C-Bus											*
//*  Es wird ein Byte ueber den I2C-Bus gesendet								*
//*  und anschliessend ein ACK vom SLAVE erwartet.							    *
//*  Wird ein ACK empfangen, dann wird 1 zurueckgegeben, ansonsten 0			*
//* 																			*
//*  byte:	Byte, dass auf dem I2C-Bus gesendet werden soll						*
//*******************************************************************************

unsigned char mbc_i2c_send_byte (unsigned char byte)
{	unsigned char ack;
	unsigned char status;	


	if ( !f_i2c.init ) return (0);
	
	TWDR = byte;
	
	TWCR = (1 << TWINT) | (1 << TWEN);
	while (!(TWCR & (1<<TWINT)));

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
//*  Empfangen eines Byte auf dem I2C-Bus										*
//*  Es wird ein Byte über den I2C-Bus eingelesen.								*
//*  Rueckgabe des empfangenen Bytes. Wenn ACK = 1 wird abschliessend		    *
//*  ein ACK gesendet.															*
//* 																			*
//*  ack:   1 = Acknowledge senden												*
//*******************************************************************************

unsigned char mbc_i2c_read_byte (unsigned char ack)
{	unsigned char daten;
	
	if ( !f_i2c.init ) return (0);
	
	TWCR = (1 << TWINT) | (1 << TWEN);
	while (!(TWCR & (1<<TWINT)));

	daten = TWDR;

	if (ack)
	{	
		TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA) ;
		while (!(TWCR & (1<<TWINT)));
	}

	return(daten);
}

//*******************************************************************************
//*  I2C-Bausteine scannen 														*
//*  Es wird versucht, einen Baustein ueber die Adresse anzusprechen			*
//*  Dazu wird ein Leseversuch ueber die Adresse des Bausteins unternommen		*
//*  Kommt kein ACK, ist der Baustein nicht im System oder betriebsbereit		*
//* 																			*
//*  addr: Adresse auf dem I2C-Bus												*
//*******************************************************************************

unsigned char mbc_i2c_scan (unsigned char addr)
{	unsigned char ack;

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
//*  Lesen eines Byte-Pakets vom I2C-Bus 									    *
//* 																			*
//*  *byte: Array mit den zu lesenden Bytes										*
//*  index: Anzahl der zu lesenden Bytes										*
//*******************************************************************************

unsigned char mbc_i2c_read_byte_packet (unsigned char *byte,unsigned char index)
{ 	unsigned char i;
	unsigned char ack=1;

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
//*  Senden eines Byte-Pakets auf dem I2C-Bus 									*
//* 																			*
//*  *byte: Array mit den zu schreibenden Bytes									*
//*  index: Anzahl der zu schreibenden Bytes									*
//*******************************************************************************

unsigned char mbc_i2c_send_byte_packet (unsigned char *byte,unsigned char index)
{ 	unsigned char i;

	if ( !f_i2c.init ) return (0);
	
	for (i=1;i<=index;i++)
   	{	
		mbc_i2c_send_byte(byte[i-1]);
   	}

   	return (1);
}

//*******************************************************************************
//* PCF8574(A)		                        									*
//* typ:	0 = PCF8574	, 1 = PCF8574A											*
//* data:	Daten																*
//* adr:	Bausteinnummer 0...7												*
//* dir:    1 = Lesen , 0 = Schreiben											*
//*******************************************************************************

unsigned char mbc_i2c_8574(unsigned char typ, unsigned char *data,unsigned char adr,unsigned char dir)
{
  	if ( !f_i2c.init ) return (0);
	
	int typadr;
 	
	if (typ)
 	{	
		typadr=PCF8574A_TX;
 	}
 	else
 	{	
		typadr=PCF8574_TX;
 	}
 	
	mbc_i2c_start();

	if (!mbc_i2c_send_byte(typadr + (adr*2) + dir)) 
	{
		mbc_i2c_stop();

		return(0);
	}

	switch(dir)
	{
		case 0: 	mbc_i2c_send_byte(*data);

					break;

		case 1:		*data = mbc_i2c_read_byte(0);

					break;

	}
	
	mbc_i2c_stop();

	_delay_us(10);
 	 	
	return (1);
}

//*******************************************************************************
//* PCF8574(A) - Schreiben                     									*
//* typ:	0 = PCF8574	, 1 = PCF8574A											*
//* data:	Daten																*
//* adr:	Bausteinnummer 0...7												*
//*******************************************************************************

unsigned char mbc_i2c_8574out(unsigned char typ, unsigned char data, unsigned char adr)
{
  	int typadr;
 	
	if ( !f_i2c.init ) return (0);
	
	if (typ)
 	{	
		typadr=PCF8574A_TX;
 	}
 	else
 	{	
		typadr=PCF8574_TX;
 	}
 	
	mbc_i2c_start();

	if (!mbc_i2c_send_byte(typadr + (adr*2))) 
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
//* typ:	0 = PCF8574	, 1 = PCF8574A											*
//* data:	Daten																*
//* adr:	Bausteinnummer 0...7												*
//* dir:    1 = Lesen , 0 = Schreiben											*
//*******************************************************************************

unsigned char mbc_i2c_8574in(unsigned char typ, unsigned char *data,unsigned char adr)
{
  	int typadr;
 	
	if ( !f_i2c.init ) return (0);
	
	if (typ)
 	{	
		typadr=PCF8574A_TX;
 	}
 	else
 	{	
		typadr=PCF8574_TX;
 	}
 	
	mbc_i2c_start();

	if (!mbc_i2c_send_byte(typadr + (adr*2) + 0x01)) 
	{
		mbc_i2c_stop();

		return(0);
	}

	*data = mbc_i2c_read_byte(0);

	mbc_i2c_stop();
 	 	
	return (1);
}




