//*******************************************************************************
//* HEADER																		*
//* I2C-LCD/Keyboard-Funktionen mbc-94											*
//* fuer I2C-Interface bei Atmel-Controllern									*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_94.h												*
//* Erstelldatum:		25.02.2023												*
//* Aenderungen:																*
//*******************************************************************************

#ifndef _mbc_94_h_
#define _mbc_94_h_   1

#include <avr/io.h>
#include <avr/pgmspace.h>
#include <inttypes.h>
#include <stdlib.h>
#include <stdarg.h>
#include <ctype.h>
#include <string.h>
#include <util/delay.h>
#include "mbc_i2c_port.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START LCD-DISPLAY DEM16481													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

#define MBC94_LCD_BL_ON 				0x00		  	// Backlight on
#define MBC94_LCD_BL_OFF   				0x01		  	// Backlight off
#define MBC94_LCD_CURSOR_ON				0x01			// Cursor On
#define MBC94_LCD_CURSOR_OFF			0x02			// Cursor Off
#define MBC94_LCD_CURSOR_BLINK			0x04			// Cursor Blink
#define MBC94_LCD_CURSOR_NORM			0x08			// Cursor Normal
#define MBC94_LCD_CURSOR_HOME			0x10			// Cursor Home
#define MBC94_LCD_DISPLAY_ON			0x20			// Display Off
#define MBC94_LCD_DISPLAY_OFF	 		0x40			// Display On
#define MBC94_LCD_DISPLAY_CLR			0x80			// Display Clear
#define MBC94_LCD_GC_CHAR0				0
#define MBC94_LCD_GC_CHAR1				1
#define MBC94_LCD_GC_CHAR2				2
#define MBC94_LCD_GC_CHAR3				3
#define MBC94_LCD_GC_CHAR4				4
#define MBC94_LCD_GC_CHAR5				5
#define MBC94_LCD_GC_CHAR6				6
#define MBC94_LCD_GC_CHAR7				7

//*******************************************************************************
//* Bewegt den Cursor auf die entsprechende Adresse im Display				    *
//* zeile:			Zeile des Displays											*
//* adr:			Zeichen 1...n der Zeile										*
//* Rueckgabe:		1 = erfolgreich, 0 = fehlerhaft                             *
//*******************************************************************************

uint8_t mbc_94_lcd_gotoxy(uint8_t zeile, uint8_t adr);

//*******************************************************************************
//* Schreibt ein Zeichen auf das aktuelle Display 								*
//* zeile:			Zeile des Displays											*
//* adr:			Zeichen 1...n der Zeile										*
//* data:			Zeichen														*
//* Rueckgabe:		1 = erfolgreich, 0 = fehlerhaft                             *
//*******************************************************************************

uint8_t mbc_94_lcd_wchr(uint8_t zeile,uint8_t adr,char data);

//*******************************************************************************
//* Holt ein Datum vom Display											        *
//* regdir:  DEM16481_LCD_IR oder DEM16481_LCD_DR							    *
//* *data:   Zeiger auf den Rueckgabewert									    *
//* Rueckgabe:		1 = erfolgreich, 0 = fehlerhaft                             *
//*******************************************************************************

uint8_t mbc_94_lcd_rbyte(uint8_t regdir,uint8_t *data);

//*******************************************************************************
//* Schreibt ein String auf das aktuelle Display 								*
//* Was nicht in eine Zeile passt wird abgeschnitten.  						    *
//* zeile:			Zeile des Displays											*
//* adr:			Zeichen 1...n der Zeile										*
//* *data:			String														*
//* Rueckgabe:		1 = erfolgreich, 0 = fehlerhaft                             *
//*******************************************************************************

uint8_t mbc_94_lcd_wstr(uint8_t zeile,uint8_t adr,char *data);

//*******************************************************************************
//* Display-Kommandos															*
//* LCD_CURSOR_ON		0x01			Cursor On								*
//* LCD_CURSOR_OFF		0x02			Cursor Off                              *
//* LCD_CURSOR_BLINK	0x04			Cursor Blink							*
//* LCD_CURSOR_NORM		0x08			Cursor Normal     				   		*
//* LCD_CURSOR_HOME    	0x10			Cursor Home		                        *
//* LCD_DISPLAY_ON		0x20			Display On							   	*
//* LCD_DISPLAY_OFF	 	0x40			Display Off                             *
//* LCD_DISPLAY_CLR		0x80			Display Clear                           *
//* Rueckgabe:			1 = erfolgreich,  0 = fehlerhaft                        *
//*******************************************************************************

uint8_t mbc_94_lcd_command(uint8_t command);

//*******************************************************************************
//* Schreibt ein Zeichen in den Character Generator RAM							*
//* startadresse: 0 - 7 im CGADR-RAM						                    *
//* *data: Array mit Zeichencode												*
//*******************************************************************************

void mbc_94_lcd_generatechar( uint8_t startadresse, const uint8_t *data );

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE LCD-DISPLAY DEM 16481													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START 8-Tasten-Keyboard														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//*  KEYBOARD-Parameter															*
//*******************************************************************************

#define MBC94_KB_TASTE_1		1
#define MBC94_KB_TASTE_2		2
#define MBC94_KB_TASTE_3		3
#define MBC94_KB_TASTE_4		4
#define MBC94_KB_TASTE_5		5
#define MBC94_KB_TASTE_6		6
#define MBC94_KB_TASTE_7		7
#define MBC94_KB_TASTE_8		8
#define MBC94_KB_TASTE_NONE		0

//*******************************************************************************
//* Tastatur lesen																*
//* Rueckgabe:		gedrueckte Taste 1...8										*
//*******************************************************************************

uint8_t mbc_94_kb_read( void );

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE 8-Tasten-Keyboard														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START mbc-94																+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* mbc-94 initialisieren														*
//* mcpadress:	Bausteinnummer 0...7 des MCP23017							    *
//*******************************************************************************

void mbc_94_init(uint8_t mcpadress);

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE mbc-94          														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------
  
#endif // _mbc_94_h_



