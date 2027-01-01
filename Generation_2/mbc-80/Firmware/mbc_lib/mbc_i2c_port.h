//*******************************************************************************
//* I2C-Port-Funktionen													   		*
//* fuer I2C-Interface bei Atmel-Controllern									*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_i2c_port.h											*
//* Erstelldatum:		03.09.2007												*
//* Aenderungen:		---														*
//*******************************************************************************

#ifndef _mbc_i2c_port_h_
#define _mbc_i2c_port_h_   1

#include <avr/io.h>

//*******************************************************************************
//* Definiert die Basisadressen fuer die Bausteine 8574 und 8574A		  	    *
//*******************************************************************************

#define PCF8574_TX	64		// PCF8574 Adresse default
#define PCF8574_RX	65
#define PCF8574A_TX	112		// PCF8574A Adresse default
#define PCF8574A_RX	113

//*******************************************************************************
//* Definiert die externen Funktionen											*
//*******************************************************************************

unsigned char mbc_i2c_init (unsigned long takt); 
unsigned char mbc_i2c_deinit (void);
unsigned char mbc_i2c_start(void);
unsigned char mbc_i2c_stop(void); 
unsigned char mbc_i2c_scan (unsigned char addr);
unsigned char mbc_i2c_send_byte (unsigned char byte); 
unsigned char mbc_i2c_read_byte (unsigned char ack);
unsigned char mbc_i2c_read_byte_packet (unsigned char *byte,unsigned char index);
unsigned char mbc_i2c_send_byte_packet (unsigned char *byte,unsigned char index);
unsigned char mbc_i2c_8574(unsigned char typ, unsigned char *data,unsigned char adr,unsigned char dir);
unsigned char mbc_i2c_8574out(unsigned char typ, unsigned char data, unsigned char adr);
unsigned char mbc_i2c_8574in(unsigned char typ, unsigned char *data,unsigned char adr);

  
#endif



