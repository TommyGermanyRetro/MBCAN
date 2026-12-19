//******************************************************************************
//* LCD-Funktionen																			    *
//* fuer I2C-Interface 														       			 *
//******************************************************************************
//* Version:			V1.0																		 *
//* Autor:				Dr.-Ing. Thomas Wiesner												 *
//* Dateiname:			mbc_i2c_lcd.h															 *
//* Erstelldatum: 	03.09.2007																 *
//* Aenderungen:		---																		 *
//******************************************************************************

#ifndef _mbc_i2c_lcd_h_
#define _mbc_i2c_lcd_h_

#include "mbc_i2c_port.h"

//***** Hilfskonstanten ********************************************************

#define LCD_IR	   				0x00			// Instruction Register
#define LCD_DR	   				0x01		  	// Data Register
#define LCD_BL_ON 				0x01		  	// Backlight on
#define LCD_BL_OFF   			0x00		  	// Backlight off
#define LCD_CURSOR_ON			0x01			// Cursor On
#define LCD_CURSOR_OFF			0x02			// Cursor Off
#define LCD_CURSOR_BLINK		0x04			// Cursor Blink
#define LCD_CURSOR_NORM			0x08			// Cursor Normal
#define LCD_CURSOR_HOME    	0x10			// Cursor Home
#define LCD_DISPLAY_ON			0x20			// Display Off
#define LCD_DISPLAY_OFF	 		0x40			// Display On
#define LCD_DISPLAY_CLR			0x80			// Display Clear

//******************************************************************************
//* Neues LCD-Display einrichten														       *
//* *bezeichnung:	Bezeichner des LCD												       *
//* zeilen:			Anzahl der Zeilen des Displays								       *
//* zeichen:		Anzahl der Zeichen des Displays								       *
//* pcf_typ:		0 = PCF8574	, 1 = PCF8574A	 		  							       *
//* pcf_adr:		Bausteinnummer 0...7			 		  							       *
//* Rueckgabe:    LCD-NR wenn erfolgreich, sonst 0                             *
//******************************************************************************

unsigned char mbc_i2c_lcd_new(unsigned char zeilen,unsigned char zeichen,unsigned char pcf_typ, unsigned char pcf_adr);

//******************************************************************************
//* Bewegt den Cursor auf die entsprechende Adresse im Display				       *
//* lcdnrsel:		Displaynummer																 *
//* zeile:			Zeile des Displays												       *
//* adr:				Zeichen 1...n der Zeile										          *
//* Rueckgabe:    1 = erfolgreich, 0 = fehlerhaft                              *
//******************************************************************************

unsigned char mbc_i2c_lcd_gotoxy(unsigned char lcdnrsel,unsigned char zeile, unsigned char adr);

//******************************************************************************
//* Schreibt ein Zeichen auf das aktuelle Display 								       *
//* lcdnrsel:		Displaynummer																 *
//* zeile:			Zeile des Displays												       *
//* adr:				Zeichen 1...n der Zeile										          *
//* data:			Zeichen																       *
//* Rueckgabe:    1 = erfolgreich, 0 = fehlerhaft                              *
//******************************************************************************

unsigned char mbc_i2c_lcd_wchr(unsigned char lcdnrsel,unsigned char zeile,unsigned char adr,unsigned char data);

//******************************************************************************
//* Schreibt ein String auf das aktuelle Display 								       *
//* Was nicht in eine Zeile passt wird abgeschnitten.  						       *
//* lcdnrsel:		Displaynummer																 *
//* zeile:			Zeile des Displays												       *
//* adr:				Zeichen 1...n der Zeile										          *
//* *data:			String																       *
//* Rueckgabe:    1 = erfolgreich, 0 = fehlerhaft                              *
//******************************************************************************

unsigned char mbc_i2c_lcd_wstr(unsigned char lcdnrsel,unsigned char zeile,unsigned char adr,char *data);

//******************************************************************************
//* Liest einen String vom LCD-Display												       *
//* Es wird nur bis zum Zeilenende ausgelesen										    *
//* lcdnrsel:		Displaynummer																 *
//* zeile:			Zeile des Displays												       *
//* adr:				Zeichen 1...n der Zeile										          *
//* *data:			String																       *
//* laenge:			zu lesende Blocklaenge											       *
//* Rueckgabe:    1 = erfolgreich, 0 = fehlerhaft                              *
//******************************************************************************

unsigned char mbc_i2c_lcd_rstr(unsigned char lcdnrsel,unsigned char zeile,unsigned char adr,char *data, unsigned char laenge);

//******************************************************************************
//* Schaltet Beleuchtung ein / aus													       *
//* lcdnrsel:		Displaynummer																 *
//* LCD_BL_ON 		0x01		  	Backlight on                                     *
//* LCD_BL_OFF   	0x00		  	Backlight off                                    *
//* Rueckgabe:    1 = erfolgreich, 0 = fehlerhaft                              *
//******************************************************************************

unsigned char mbc_i2c_lcd_backlight(unsigned char lcdnrsel,unsigned char bl_cmd);

//******************************************************************************
//* Display-Kommandos																	       *
//* lcdnrsel:				Displaynummer										 				 *
//* LCD_CURSOR_ON			0x01			Cursor On                                  *
//* LCD_CURSOR_OFF		0x02			Cursor Off                                 *
//* LCD_CURSOR_BLINK		0x04			Cursor Blink                               *
//* LCD_CURSOR_NORM		0x08			Cursor Normal     				   			 *
//* LCD_CURSOR_HOME    	0x10			Cursor Home		                            *
//* LCD_DISPLAY_ON		0x20			Display On							   			 *
//* LCD_DISPLAY_OFF	 	0x40			Display Off                                *
//* LCD_DISPLAY_CLR		0x80			Display Clear                              *
//* Rueckgabe:    1 = erfolgreich,  0 = fehlerhaft                             *
//******************************************************************************

unsigned char mbc_i2c_lcd_command(unsigned char lcdnrsel,unsigned char command);

#endif



