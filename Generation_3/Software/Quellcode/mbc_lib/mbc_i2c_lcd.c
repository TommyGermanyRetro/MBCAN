//*******************************************************************************
//* LCD-Display																	*
//* Ansteuerung eines LCD-Displays über einen PCF8574(A)						*
//* 4-Bit-Datenbreite															*
//* P0	/Enable																	*
//* P1	RW -> Write (0) oder Read (1)											*
//* P2	RS -> Instruktion (0) oder Daten (1)									*
//* P3	Backlight																*
//* P4	D0																		*
//* P5	D1																		*
//* P6	D2																		*
//* P7	D3																		*
//*******************************************************************************

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "clib.h"

#include "mbc_i2c_lcd.h"

//*******************************************************************************
//*  LCD-Parameter																*
//*******************************************************************************

static unsigned char LCD_NR;										// Displaynummer

struct DISPLAY {  	unsigned char ANZAHL;
							unsigned char PCFADRESS;
               		unsigned char DISPLAYMODE;
               		unsigned char BACKLIGHT;
               		unsigned char ZEILEN;
               		unsigned char ZEICHEN;
 					};

struct DISPLAY LCD[16];

//******************************************************************************
//* Deklaration interne Funktionen													       *
//******************************************************************************

unsigned char mbc_i2c_lcd_sel(unsigned char lcd_nr_sel);
unsigned char mbc_i2c_lcd_busy(void);
unsigned char mbc_i2c_lcd_wbyte(unsigned char regdir,unsigned char data);
unsigned char mbc_i2c_lcd_rbyte(unsigned char regdir,unsigned char *data);

//******************************************************************************
//*  externe Funktionen																	       *
//******************************************************************************

//******************************************************************************
//* Neues LCD-Display einrichten														       *
//* *bezeichnung:	Bezeichner des LCD												       *
//* zeilen:			Anzahl der Zeilen des Displays								       *
//* zeichen:		Anzahl der Zeichen des Displays								       *
//* pcf_typ:		0 = PCF8574	, 1 = PCF8574A	 		  							       *
//* pcf_adr:		Bausteinnummer 0...7			 		  							       *
//* Rueckgabe:    LCD-NR wenn erfolgreich, sonst 0                             *
//******************************************************************************

unsigned char mbc_i2c_lcd_new(unsigned char zeilen,unsigned char zeichen,unsigned char pcf_typ, unsigned char pcf_adr)
{	unsigned char aktDisplay;
	unsigned char typadr;

	aktDisplay=LCD[0].ANZAHL+1;

	if (aktDisplay<9)
	{	LCD[0].ANZAHL=aktDisplay;

   	// Festlegung, über welchen PCF8574-Typ das Display
      // angesteuert wird
      // PCF8574   =   64
      // PCF8574A  =   112

		if (pcf_typ)
 		{ typadr=112;
 		}
 		else
 		{ typadr=64;
 		}

      // Die LCD-Struktur wird gefüllt

      LCD_NR						= aktDisplay;
 		LCD[LCD_NR].PCFADRESS	= typadr + (pcf_adr*2);
      LCD[LCD_NR].ZEILEN 		= zeilen;
      LCD[LCD_NR].ZEICHEN 		= zeichen;

      // Backlight aus

      mbc_i2c_lcd_backlight(LCD_NR,LCD_BL_OFF);

      // Gebe Init-Kommandos an den Display-Controller

      mbc_i2c_lcd_wbyte(LCD_IR,0x33);
   	mbc_i2c_lcd_wbyte(LCD_IR,0x32);

 		// 4 BIT-Mode , 2 Zeilen

		mbc_i2c_lcd_wbyte(LCD_IR,0x28);

		// LCD_Off

		mbc_i2c_lcd_wbyte(LCD_IR,0x08);

		// LCD_Clear

		mbc_i2c_lcd_wbyte(LCD_IR,0x01);

		// Cursor an 1. Stelle

		mbc_i2c_lcd_wbyte(LCD_IR,0x02);

		// Cursor Richtung +1

		mbc_i2c_lcd_wbyte(LCD_IR,0x06);

		// Display an, Cursor an, Blinken

      LCD[LCD_NR].DISPLAYMODE = 0x0f;
      mbc_i2c_lcd_wbyte(LCD_IR,0x0f);

   	// Backlight an

   	mbc_i2c_lcd_backlight(LCD_NR,LCD_BL_ON);

		return (LCD_NR);
	}
	else
	{
   	return (0);
	}
}

//******************************************************************************
//* Schreibt ein Zeichen auf das aktuelle Display 								       *
//* lcdnrsel:		Displaynummer																 *
//* zeile:			Zeile des Displays												       *
//* adr:				Zeichen 1...n der Zeile										          *
//* data:			Zeichen																       *
//* Rueckgabe:    1 = erfolgreich, 0 = fehlerhaft                              *
//******************************************************************************

unsigned char mbc_i2c_lcd_wchr(unsigned char lcdnrsel,unsigned char zeile,unsigned char adr,unsigned char data)
{	unsigned char zeichen;

   // Teste, ob ein bereits installiertes Display angesprochen wird
   // Wenn nein, beende Funktion mit Rückgabe FALSE

   if (mbc_i2c_lcd_sel(lcdnrsel))
	{
      zeichen = LCD[LCD_NR].ZEICHEN;

      // Teste, ob die Adresse größer als die maximale Zeilenlänge ist
      // Wenn ja, beende Funktion mit Rückgabe FALSE

   	if (adr>zeichen)
   	{ return (0);
   	}

      // Teste, ob die Adresse = 0 ist
      // Wenn ja, beende Funktion mit Rückgabe FALSE

   	if (adr==0)
   	{ return (0);
   	}

      // Teste, ob die Zeile = 0 ist
      // Wenn ja, beende Funktion mit Rückgabe FALSE

   	if (zeile==0)
   	{ return (0);
   	}

      // Setze Daten-RAM-Adresse gemäß der Zeile

   	if (zeile==1)
   	{	mbc_i2c_lcd_wbyte(LCD_IR, 0x80 + adr - 1);
   	}
   	else
   	{  mbc_i2c_lcd_wbyte(LCD_IR, 0x80 + 0x40 + adr - 1);
   	}

      // Gebe Daten auf dem Display aus. Wenn letzte Adresse der Zeile erreicht
      // ist, gehe mit Cursor auf die vorletzte Adresse zurück, da ansonsten
      // ein interner LCD-Controller-Error auftritt und das Display nicht
      // mehr antwortet

		if (adr==zeichen)
   	{ 	mbc_i2c_lcd_wbyte(LCD_IR,0x4);
   		mbc_i2c_lcd_wbyte(LCD_DR,data);
        	mbc_i2c_lcd_wbyte(LCD_IR,0x6);
      }
      else
      {	mbc_i2c_lcd_wbyte(LCD_DR,data);
      }

		return (1);
   }
   else
   {
   	return (0);
   }
}

//******************************************************************************
//* Schreibt ein String auf das aktuelle Display 								       *
//* Was nicht in eine Zeile passt wird abgeschnitten.  						       *
//* lcdnrsel:		Displaynummer																 *
//* zeile:			Zeile des Displays												       *
//* adr:				Zeichen 1...n der Zeile										          *
//* *data:			String																       *
//* Rueckgabe:    1 = erfolgreich, 0 = fehlerhaft                              *
//******************************************************************************

unsigned char mbc_i2c_lcd_wstr(unsigned char lcdnrsel,unsigned char zeile,unsigned char adr,char *data)
{	unsigned char laenge,i,base,zeichen;

   // Teste, ob ein bereits installiertes Display angesprochen wird
   // Wenn nein, beende Funktion mit Rückgabe FALSE

   if (mbc_i2c_lcd_sel(lcdnrsel))
	{
   	laenge = strlen((char*)data);
      zeichen = LCD[LCD_NR].ZEICHEN;

      // Teste, ob die Adresse größer als die maximale Zeilenlänge ist
      // Wenn ja, beende Funktion mit Rückgabe FALSE

   	if (adr>zeichen)
   	{ return (0);
   	}

      // Teste, ob die Adresse = 0 ist
      // Wenn ja, beende Funktion mit Rückgabe FALSE

   	if (adr==0)
   	{ return (0);
   	}

    	// Teste, ob die Zeile = 0 ist
      // Wenn ja, beende Funktion mit Rückgabe FALSE

   	if (zeile==0)
   	{ return (0);
   	}

      // Beschränke Ausgabelänge des string auf die maximal in der Zeile
      // mögliche

   	if ((adr+laenge-1)>zeichen)
   	{	laenge = zeichen - adr+1;
   	}

      // Setze Daten-RAM-Adresse gemäß der Zeile

   	if (zeile==1)
   	{	mbc_i2c_lcd_wbyte(LCD_IR, 0x80 + adr - 1);
   	}
   	else
   	{  mbc_i2c_lcd_wbyte(LCD_IR, 0x80 + 0x40 + adr - 1);
   	}

      // Gebe Daten auf dem Display aus. Wenn letzte Adresse der Zeile erreicht
      // ist, gehe mit Cursor auf die vorletzte Adresse zurück, da ansonsten
      // ein interner LCD-Controller-Error auftritt und das Display nicht
      // mehr antwortet

   	base = adr;

   	for (i=0;i<laenge;i++)
   	{  if (base==zeichen)
   		{ 	mbc_i2c_lcd_wbyte(LCD_IR,0x4);
   			mbc_i2c_lcd_wbyte(LCD_DR,data[i]);
         	mbc_i2c_lcd_wbyte(LCD_IR,0x6);
      	}
      	else
      	{	mbc_i2c_lcd_wbyte(LCD_DR,data[i]);
      	}
      	base++;
   	}

		return (1);
   }
   else
   {
   	return (0);
   }
}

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

unsigned char mbc_i2c_lcd_rstr(unsigned char lcdnrsel,unsigned char zeile,unsigned char adr,char *data, unsigned char laenge)
{	unsigned char i,base,zeichen;
	unsigned char *string;

   // Teste, ob ein bereits installiertes Display angesprochen wird
   // Wenn nein, beende Funktion mit Rückgabe FALSE

  	if (mbc_i2c_lcd_sel(lcdnrsel))
	{
      zeichen = LCD[LCD_NR].ZEICHEN;

      // Teste, ob die Adresse größer als die maximale Zeilenlänge ist
      // Wenn ja, beende Funktion mit Rückgabe FALSE

   	if (adr>zeichen)
   	{ return (0);
   	}

      // Teste, ob die Adresse = 0 ist
      // Wenn ja, beende Funktion mit Rückgabe FALSE

   	if (adr==0)
   	{ return (0);
   	}

      // Teste, ob die Zeile = 0 ist
      // Wenn ja, beende Funktion mit Rückgabe FALSE

   	if (zeile==0)
   	{ return (0);
   	}

      // Beschränke Einleselänge des string auf die maximal in der Zeile
      // mögliche

   	if ((adr+laenge-1)>zeichen)
   	{	laenge = zeichen - adr+1;
   	}

      // Initialisiere string-pointer entsprechend dem Rückgabepuffer

   	string = (unsigned char*) calloc ((laenge+1),sizeof(unsigned char));

      // Setze Daten-RAM-Adresse gemäß der Zeile

   	if (zeile==1)
   	{	mbc_i2c_lcd_wbyte(LCD_IR, 0x80 + adr - 1);
   	}
   	else
   	{  mbc_i2c_lcd_wbyte(LCD_IR, 0x80 + 0x40 + adr - 1);
   	}

      // Lese Daten vom Display aus. Wenn letzte Adresse der Zeile erreicht
      // ist, gehe mit Cursor auf die vorletzte Adresse zurück, da ansonsten
      // ein interner LCD-Controller-Error auftritt und das Display nicht
      // mehr antwortet

   	base = adr;

   	for (i=0;i<laenge;i++)
   	{  if (base==zeichen)
   		{ 	mbc_i2c_lcd_wbyte(LCD_IR,0x4);
   			mbc_i2c_lcd_rbyte(LCD_DR,string);
         	mbc_i2c_lcd_wbyte(LCD_IR,0x6);
      	}
      	else
      	{	mbc_i2c_lcd_rbyte(LCD_DR,string);
      	}
      	base++;
      	string++;
   	}

      // Kopiere string in Rückgabepuffer

   	string=string-laenge;

   	strcpy ((char*)data,(char*)string);

      // Gebe string-pointer wieder frei

   	free(string);

		return (1);
   }
   else
   {
   	return (0);
   }
}

//******************************************************************************
//* Schaltet Beleuchtung ein / aus													       *
//* lcdnrsel:		Displaynummer																 *
//* LCD_BL_ON 		0x01		  	Backlight on                                     *
//* LCD_BL_OFF   	0x00		  	Backlight off                                    *
//* Rueckgabe:    1 = erfolgreich, 0 = fehlerhaft                              *
//******************************************************************************

unsigned char mbc_i2c_lcd_backlight(unsigned char lcdnrsel,unsigned char bl_cmd)
{
   // Teste, ob ein bereits installiertes Display angesprochen wird
   // Wenn nein, beende Funktion mit Rückgabe FALSE

	if (mbc_i2c_lcd_sel(lcdnrsel))
	{
      I2C_transmit_char(LCD[LCD_NR].PCFADRESS,0x08*bl_cmd);
      I2C_release();

   	LCD[LCD_NR].BACKLIGHT=bl_cmd;

   	return (1);
   }
   else
   {
   	return (0);
   }
}

//******************************************************************************
//* Bewegt den Cursor auf die entsprechende Adresse im Display				       *
//* lcdnrsel:		Displaynummer																 *
//* zeile:			Zeile des Displays												       *
//* adr:				Zeichen 1...n der Zeile										          *
//* Rueckgabe:    1 = erfolgreich, 0 = fehlerhaft                              *
//******************************************************************************

unsigned char mbc_i2c_lcd_gotoxy(unsigned char lcdnrsel,unsigned char zeile, unsigned char adr)
{  unsigned char zeichen;

   // Teste, ob ein bereits installiertes Display angesprochen wird
   // Wenn nein, beende Funktion mit Rückgabe FALSE

	if (mbc_i2c_lcd_sel(lcdnrsel))
	{
      zeichen = LCD[LCD_NR].ZEICHEN;

      // Teste, ob die Adresse größer als die maximale Zeilenlänge ist
      // Wenn ja, beende Funktion mit Rückgabe FALSE

   	if (adr>zeichen)
   	{ return (0);
   	}

      // Teste, ob die Adresse = 0 ist
      // Wenn ja, beende Funktion mit Rückgabe FALSE

   	if (adr==0)
   	{ return (0);
   	}

      // Teste, ob die Zeile = 0 ist
      // Wenn ja, beende Funktion mit Rückgabe FALSE

   	if (zeile==0)
   	{ return (0);
   	}

      // Setze Daten-RAM-Adresse gemäß der Zeile

   	if (zeile==1)
   	{	mbc_i2c_lcd_wbyte(LCD_IR, 0x80 + adr - 1);
   	}
   	else
   	{  mbc_i2c_lcd_wbyte(LCD_IR, 0x80 + 0x40 + adr - 1);
   	}

   	return (1);
   }
   else
   {
   	return (0);
   }
}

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

unsigned char mbc_i2c_lcd_command(unsigned char lcdnrsel,unsigned char command)
{  unsigned char DISPLAYMODE;
	unsigned char change=0;

   // Teste, ob ein bereits installiertes Display angesprochen wird
   // Wenn nein, beende Funktion mit Rückgabe FALSE

	if (mbc_i2c_lcd_sel(lcdnrsel))
	{
   	DISPLAYMODE = LCD[LCD_NR].DISPLAYMODE;

     	if ((command&LCD_CURSOR_ON)==LCD_CURSOR_ON)
		{  DISPLAYMODE=DISPLAYMODE | 0x02;
      	change=1;
    	}

   	if ((command&LCD_CURSOR_OFF)==LCD_CURSOR_OFF)
		{  DISPLAYMODE=DISPLAYMODE & 0x0d;
	      change=1;
   	}

   	if ((command&LCD_CURSOR_BLINK)==LCD_CURSOR_BLINK)
		{  DISPLAYMODE=DISPLAYMODE | 0x01;
      	change=1;
    	}

   	if ((command&LCD_CURSOR_NORM)==LCD_CURSOR_NORM)
		{  DISPLAYMODE=DISPLAYMODE & 0x0e;
      	change=1;
    	}

      if ((command&LCD_DISPLAY_OFF)==LCD_DISPLAY_OFF)
		{  DISPLAYMODE=DISPLAYMODE & 0xfb;
      	change=1;
  		}

		if ((command&LCD_DISPLAY_ON)==LCD_DISPLAY_ON)
		{  DISPLAYMODE=DISPLAYMODE | 0x04;
      	change=1;
    	}

   	if ((command&LCD_DISPLAY_CLR)==LCD_DISPLAY_CLR)
		{  mbc_i2c_lcd_wbyte(LCD_IR,0x01);
   	}

   	if ((command&LCD_CURSOR_HOME)==LCD_CURSOR_HOME)
		{  mbc_i2c_lcd_wbyte(LCD_IR,0x02);
   	}

   	if (change)
      {	mbc_i2c_lcd_wbyte(LCD_IR,DISPLAYMODE);
         LCD[LCD_NR].DISPLAYMODE=DISPLAYMODE;
      }

		return (1);
   }
   else
   {
     	return (0);
   }
}

//******************************************************************************
//*  interne Funktionen																	       *
//******************************************************************************

//******************************************************************************
//*  Auswahl des aktuellen LCD-Displays												    *
//******************************************************************************

unsigned char mbc_i2c_lcd_sel(unsigned char lcdnrsel)
{
	if (lcdnrsel==0)
   {	return (0);
   }

   if (lcdnrsel>8)
   {	return (0);
   }

	if (LCD[0].ANZAHL==0)
	{  return (0);
   }

	if (lcdnrsel<(LCD[0].ANZAHL+1))
	{  LCD_NR				=	lcdnrsel;
	  	return (1);
	}
	else
	{ 	return (0);
	}
}

//******************************************************************************
//*  Schickt ein Datum zum Display												          *
//******************************************************************************

unsigned char mbc_i2c_lcd_wbyte(unsigned char regdir, unsigned char data)
{	unsigned char temp_h,temp_l;
	char i2c_data[40];

   // Teste, ob Display BUSY
   // Wenn ja, beende Funktion mit Rückgabe FALSE

	if(!mbc_i2c_lcd_busy())
	{
      // Zerlege Byte in zwei Nibble

   	temp_h = data >> 4;
      temp_h = temp_h * 16;
      temp_l = data & 0xf;
      temp_l = temp_l * 16;

      // Füge Backlight-Status hinzu

		if (LCD[LCD_NR].BACKLIGHT==1)
		{	temp_h = temp_h + 0x08;
      	temp_l = temp_l + 0x08;
		}

      // Setze Enable

		temp_h = temp_h & 0xfe; 		//  P0 auf 0, Enable
		temp_l = temp_l & 0xfe;

      // Wähle Daten- oder Instruktiosregister aus

      if (regdir==LCD_DR)
		{  temp_h = temp_h | 0x4;		//  P2 auf 1, Daten
	      temp_l = temp_l | 0x4;
      }
      else
      {	temp_h = temp_h & 0xfb;		//  P2 auf 0, Instruction
			temp_l = temp_l & 0xfb;
      }

      // Setze Write

		temp_h = temp_h & 0xfc;			//  P1 auf 0, schreiben
		temp_l = temp_l & 0xfc;

      // Gebe Nibbles aus

      temp_h = temp_h | 0x01;
      i2c_data[0] = temp_h;

      temp_h = temp_h & 0xfe;
		i2c_data[1] = temp_h;

      i2c_data[2] = temp_l;

		temp_l = temp_l | 0x01;
      i2c_data[3] = temp_l;

		temp_l = temp_l & 0xfe;
      i2c_data[4] = temp_l;

      I2C_transmit_block(LCD[LCD_NR].PCFADRESS,i2c_data,5);
      I2C_release();

      return (1);

	}
   else
   {
		return (0);
	}
}

//******************************************************************************
//*  Holt ein Datum vom Display												   	       *
//******************************************************************************

unsigned char mbc_i2c_lcd_rbyte(unsigned char regdir,unsigned char *data)
{	unsigned char temp_h,temp_l,temp;
	char i2c_data[40];

   // Teste, ob Display BUSY
   // Wenn ja, beende Funktion mit Rückgabe FALSE

	if(!mbc_i2c_lcd_busy())
	{
   	// Setze Read und Enable

   	temp  = 0xf2;

      // Füge Backlight-Status hinzu

		if (LCD[LCD_NR].BACKLIGHT==1)
		{	temp = temp + 0x08;
		}

      // Wähle Daten- oder Instruktiosregister aus

     	if (regdir == LCD_IR)
	   {	temp = temp & 0xfb;
	   }
	   else
	   {	temp = temp | 0x04 ;
	   }

      // Gebe Nibbles ein

      i2c_data[0]=temp;
		temp = temp | 0x01;
		i2c_data[1]=temp;

      I2C_transmit_block(LCD[LCD_NR].PCFADRESS,i2c_data,2);
      I2C_release();

      I2C_receive_char(LCD[LCD_NR].PCFADRESS,&i2c_data[0],0);
      temp_h = i2c_data[0];
      temp_h = temp_h & 0xf0;

      temp = temp & 0xfe;
   	i2c_data[0]=temp;
      temp = temp | 0x01;
		i2c_data[1]=temp;

      I2C_transmit_block(LCD[LCD_NR].PCFADRESS,i2c_data,2);
      I2C_release();


      I2C_receive_char(LCD[LCD_NR].PCFADRESS,&i2c_data[0],0);

      temp_l = i2c_data[0];

      temp_l = temp_l >> 4;

      temp = temp & 0xfe;

   	I2C_transmit_char(LCD[LCD_NR].PCFADRESS,temp);
      I2C_release();

      // Setze Byte aus den beiden Nibbles zusammen

      *data = temp_h + temp_l;

      return (1);

	}
   else
   {
   	return (0);
   }
}

//******************************************************************************
//*  Testet ob Display Busy ist , 1 = Busy , 0 OK								       *
//******************************************************************************

unsigned char mbc_i2c_lcd_busy(void)
{	unsigned char busy,time_cnt,time_out,instr,temp_h,temp;
   char i2c_data[40];
	time_out = 1000; 	// 1000x Testen
	time_cnt = 0;

   // BUSY ist zunächst TRUE

	busy=1;

   // Setze Read und Enable

   instr  = 0xf2;

	// Füge Backlight-Status hinzu

	if (LCD[LCD_NR].BACKLIGHT==1)
	{	instr = instr + 0x08;
	}

   // Lese das BUSY-Flag vom Display aus

   do
	{	time_cnt++;

      temp = instr;
      i2c_data[0]=temp;
		temp = temp | 0x01;
		i2c_data[1]=temp;

      I2C_transmit_block(LCD[LCD_NR].PCFADRESS,i2c_data,2);
      I2C_release();

      I2C_receive_char(LCD[LCD_NR].PCFADRESS,&i2c_data[0],0);

      temp_h = i2c_data[0];
      temp_h = temp_h & 0xf0;

      temp = temp & 0xfe;
   	i2c_data[0]=temp;
      temp = temp | 0x01;
		i2c_data[1]=temp;

      I2C_transmit_block(LCD[LCD_NR].PCFADRESS,i2c_data,2);
      I2C_release();

      I2C_receive_char(LCD[LCD_NR].PCFADRESS,&i2c_data[0],0);

      temp = temp & 0xfe;

     	I2C_transmit_char(LCD[LCD_NR].PCFADRESS,temp);
      I2C_release();

    	if ((temp_h & 0x80)==0x80)
		{
      	busy=1;
		}
      else
		{
      	busy=0;
			break;
		}
	} while ((time_cnt < time_out));

	return (busy);
}


