//*******************************************************************************
//* I2C-LCD/Keyboard-Funktionen mbc-94											*
//* fuer I2C-Interface bei Atmel-Controllern						       		*
//*******************************************************************************
//* Version:			V1.0									  				*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_94.c												*
//* Erstelldatum:		25.02.2023												*
//* Aenderungen:																*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_94.h"
#include "mbc_i2c_port.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Modulweite Variablen														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

mcp23017_t	mcp;				// LCD-/Keyboard-Baustein MCP23017
uint8_t		lcd_displaymode;	// Displaymode des LCD
uint8_t		lcd_backlight;		// Status Backlight des LCD

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ Benutzerdefinierte Zeichen fuer das Display									+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	// Gleissperrsignal ROT

	const uint8_t sig_rot[8] = {
		0b00000,
		0b00000,
		0b11011,
		0b11011,
		0b00000,
		0b00000,
		0b00000,
		0b00000
	};
	
	// Gleissperrsignal GRUEN
	
	const uint8_t sig_grn[8] = {
		0b00000,
		0b00000,
		0b00011,
		0b00011,
		0b11000,
		0b11000,
		0b00000,
		0b00000
	};
	
	// Leuchte an Kabine AN
	
	const uint8_t lp_an[8] =	{
		0b00000,
		0b11111,
		0b01110,
		0b00000,
		0b10101,
		0b10101,
		0b10101,
		0b00000
	};
	
	// Leuchte an Kabine AUS
	
	const uint8_t lp_aus[8] =	{
		0b00000,
		0b11111,
		0b01110,
		0b00000,
		0b00000,
		0b00000,
		0b00000,
		0b00000
	};
	
	// (c)-Zeichen
	
	const uint8_t copy[8] =	{
		0b01110,
		0b10001,
		0b10101,
		0b11001,
		0b11001,
		0b10101,
		0b10001,
		0b01110
	};

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Start LCD-DISPLAY DEM 16481													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* LCD-Display																	*
//* Ansteuerung eines LCD-Displays über einen PCF8574(A)						*
//* 4-Bit-Datenbreite															*
//* P0	/Enable																	*
//* P1	RW -> Write (0) oder Read (1)											*
//* P2	RS -> Instruktion (0) oder Daten (1)									*
//* P3	Backlight (LOW aktiv)													*
//* P4	D0																		*
//* P5	D1																		*
//* P6	D2																		*
//* P7	D3																		*
//*******************************************************************************

//*******************************************************************************
//* DEM16481-Parameter															*
//*******************************************************************************

#define DEM16481_LCD_IR	   				0x00			// Instruction Register
#define DEM16481_LCD_DR	   				0x01		  	// Data Register
#define DEM16481_LCD_ZEICHEN			0x10			// 16 Zeichen
#define DEM16481_LCD_ZEILEN				0x04			// 4 Zeilen

//*******************************************************************************
//* Deklaration interne Funktionen												*
//*******************************************************************************

void	mbc_94_lcd_new( void );
uint8_t mbc_94_lcd_busy(void);
uint8_t mbc_94_lcd_wbyte(uint8_t regdir,uint8_t data);
uint8_t mbc_94_lcd_backlight(uint8_t bl_cmd);

//*******************************************************************************
//*  interne Funktionen															*
//*******************************************************************************

//*******************************************************************************
//*  Schickt ein Datum zum Display												*
//*******************************************************************************

uint8_t mbc_94_lcd_wbyte(uint8_t regdir, uint8_t data)
{	uint8_t temp_h,temp_l;
	uint8_t i2c_data[40];

   // Teste, ob Display BUSY
   // Wenn ja, beende Funktion mit Rückgabe FALSE

	if(!mbc_94_lcd_busy())
	{
		// Zerlege Byte in zwei Nibble

		temp_h = data >> 4;
		temp_h = temp_h * 16;
		temp_l = data & 0xf;
		temp_l = temp_l * 16;

		// Füge Backlight-Status hinzu

		if (lcd_backlight==1)
		{	temp_h = temp_h + 0x08;
      		temp_l = temp_l + 0x08;
		}

		// Setze Enable

		temp_h = temp_h & 0xfe; 		//  P0 auf 0, Enable
		temp_l = temp_l & 0xfe;

		// Wähle Daten- oder Instruktiosregister aus

		if (regdir==DEM16481_LCD_DR)
		{	temp_h = temp_h | 0x4;		//  P2 auf 1, Daten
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
		
		// Sende Daten auf dem I2C-Bus an den adressierten MCP23017

		mcp.gpioa_packet = &i2c_data[0];
		mcp.gpioa_packet_len = 5;
		
		mbc_i2c_mcp23017_write_gpioa_packet( &mcp );

      return (1);

	}
	else
	{
		return (0);
	}
}

//*******************************************************************************
//* Holt ein Datum vom Display											        *
//* regdir:  DEM16481_LCD_IR oder DEM16481_LCD_DR							    *
//* *data:   Zeiger auf den Rueckgabewert									    *
//* Rueckgabe:		1 = erfolgreich, 0 = fehlerhaft                             *
//*******************************************************************************

uint8_t mbc_94_lcd_rbyte(uint8_t regdir,uint8_t *data)
{	
	uint8_t temp_h, temp_l;
	uint8_t ctrl;
	uint8_t i2c_data[2];

    // Teste, ob Display BUSY
    // Wenn ja, beende Funktion mit Rückgabe FALSE

	if(!mbc_94_lcd_busy())
	{
		// Setze Read

		ctrl  = 0x02;

		// Füge Backlight-Status hinzu

		if (lcd_backlight==1)
		{
			ctrl |= 0x08;
		}

		// Umstellen auf Input D4 - D7

		mcp.reg_adr = MCP23017_0_IODIRA;
		mcp.reg_data = 0xf0;

		mbc_i2c_mcp23017_write_reg( &mcp );

		// Wähle Daten- oder Instruktiosregister aus

     	if (regdir == DEM16481_LCD_IR)
		{	
			ctrl &= 0x0b;
		}
		else
		{	
			ctrl |= 0x04 ;
		}
		
		// Bereite /CS-Steuerung vor
			
		i2c_data[0] = ctrl;			// EN = low, BAcklight entsprechen vorherigem Zustand
		i2c_data[1] = ctrl | 0x01;	// EN = high

		// Hole Nibble 1

		mcp.gpioa_packet = &i2c_data[0];
		mcp.gpioa_packet_len = 2;
		
		mbc_i2c_mcp23017_write_gpioa_packet( &mcp );
		
		// Lese Nibble 1 vom adressierten MCP23017
		
		mbc_i2c_mcp23017_read_gpioa( &mcp );
		
		temp_h = mcp.gpioa;
		temp_h = temp_h & 0xf0;
		
		// Hole Nibble 2

		mcp.gpioa_packet = &i2c_data[0];
		mcp.gpioa_packet_len = 2;
		
		mbc_i2c_mcp23017_write_gpioa_packet( &mcp );
		
		// Lese Nibble 2 vom adressierten MCP23017
		
		mbc_i2c_mcp23017_read_gpioa(&mcp);
		
		temp_l = mcp.gpioa;
		temp_l = temp_l >> 4;

		// Nehme /CS des LCD zurueck

		mcp.gpioa = i2c_data[0];
		
		mbc_i2c_mcp23017_write_gpioa(&mcp);
		
		// Umstellen auf Output D0 - D7

		mcp.reg_adr = MCP23017_0_IODIRA;
		mcp.reg_data = 0x00;

		mbc_i2c_mcp23017_write_reg( &mcp );

		// Setze Byte aus den beiden Nibbles zusammen

		*data = temp_h + temp_l;

		return (1);
	}
	else
	{
   		return (0);
	}
}

//*******************************************************************************
//*  Testet ob Display Busy ist , 1 = Busy , 0 OK								*
//*******************************************************************************

uint8_t mbc_94_lcd_busy(void)
{	
	uint8_t time_cnt,temp_h;
	uint8_t ctrl;
	uint16_t time_out;
	uint8_t i2c_data[2];
	
	time_out = 1000; 	// 1000x Testen
	time_cnt = 0;

	// Setze READ

	ctrl = 0x02;

	// Füge Backlight-Status hinzu

	if ( lcd_backlight == 1 )
	{	
		ctrl |= 0x08;
	}
	
	// Umstellen auf Input D4 - D7
	
	mcp.reg_adr = MCP23017_0_IODIRA;
	mcp.reg_data = 0xf0;
	
	mbc_i2c_mcp23017_write_reg( &mcp );
	
	// Bereite /CS-Steuerung vor
	
	i2c_data[0] = ctrl;			// EN = low, BAcklight entsprechen vorherigem Zustand
	i2c_data[1] = ctrl | 0x01;	// EN = high

	// Lese das BUSY-Flag vom Display aus
	// Durchlaufe Schleife bis nicht mehr BUSY oder TimeOut

	do
	{	time_cnt++;

		// Hole Nibble 1

		mcp.gpioa_packet = &i2c_data[0];
		mcp.gpioa_packet_len = 2;
		
		mbc_i2c_mcp23017_write_gpioa_packet( &mcp );
		
		// Lese Nibble 1 vom adressierten MCP23017
		
		mbc_i2c_mcp23017_read_gpioa( &mcp );
		
		temp_h = mcp.gpioa;
		temp_h = temp_h & 0xf0;
		
		// Hole Nibble 2

		mcp.gpioa_packet = &i2c_data[0];
		mcp.gpioa_packet_len = 2;
		
		mbc_i2c_mcp23017_write_gpioa_packet( &mcp );
		
		// Lese Nibble 2 vom adressierten MCP23017
		// Wert wird nicht weiter verwendet
		
		mbc_i2c_mcp23017_read_gpioa(&mcp);
		
		// Nehme /CS des LCD zurueck

		mcp.gpioa = i2c_data[0];
		
		mbc_i2c_mcp23017_write_gpioa(&mcp);
		
		// LCD noch busy?
		// Wenn nein, dann beende Schleife
		// Stelle alle Pins des MCP23017 wieder auf Ausgang
		
    	if (( temp_h & 0x80) != 0x80 ) 
		{
			// Stelle wieder auf Ausgang
			
			mcp.reg_adr = MCP23017_0_IODIRA;
			mcp.reg_data = 0x00;
				
			mbc_i2c_mcp23017_write_reg( &mcp );
						
			return(0);
		}
		
	}while ((time_cnt < time_out));
	
	// Stelle wieder auf Ausgang
	
	mcp.reg_adr = MCP23017_0_IODIRA;
	mcp.reg_data = 0x00;
			
	mbc_i2c_mcp23017_write_reg( &mcp );

	return (1);
}

//*******************************************************************************
//* Neues LCD-Display einrichten												*
//*******************************************************************************

void mbc_94_lcd_new( void )
{	
	// Backlight aus

	mbc_94_lcd_backlight(MBC94_LCD_BL_OFF);
	
	// Gebe Init-Kommandos an den Display-Controller

	mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x33);
	
   	mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x32);
	   
 	// 4 BIT-Mode , 2 Zeilen

	mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x28);
	
	// LCD_Off

	mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x08);

	// LCD_Clear

	mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x01);

	// Cursor an 1. Stelle

	mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x02);

	// Cursor Richtung +1

	mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x06);
		
	// Display an, Cursor an, Blinken

	lcd_displaymode = 0x0f;
	mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x0f);

   	// Backlight an

   	mbc_94_lcd_backlight(MBC94_LCD_BL_ON);
}

//*******************************************************************************
//* Schaltet Beleuchtung ein / aus												*
//* LCD_BL_ON 		0x01		  	Backlight on                                *
//* LCD_BL_OFF   	0x00		  	Backlight off                               *
//* Rueckgabe:    1 = erfolgreich, 0 = fehlerhaft								*
//*******************************************************************************

uint8_t mbc_94_lcd_backlight(uint8_t bl_cmd)
{
	mcp.gpioa = 0x08*bl_cmd;
		
	mbc_i2c_mcp23017_write_gpioa(&mcp);
		
   	lcd_backlight=bl_cmd;

   	return (1);
}

//*******************************************************************************
//*  externe Funktionen															*
//*******************************************************************************

//*******************************************************************************
//* Schreibt ein Zeichen auf das aktuelle Display 								*
//* zeile:			Zeile des Displays											*
//* adr:			Zeichen 1...n der Zeile										*
//* data:			Zeichen														*
//* Rueckgabe:		1 = erfolgreich, 0 = fehlerhaft								*
//*******************************************************************************

uint8_t mbc_94_lcd_wchr(uint8_t zeile,uint8_t adr,char data)
{	
	// Teste, ob die Adresse größer als die maximale Zeilenlänge ist
	// Wenn ja, beende Funktion mit Rückgabe FALSE

	if ( adr > DEM16481_LCD_ZEICHEN )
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
	{
		mbc_94_lcd_wbyte(DEM16481_LCD_IR, 0x80 + adr - 1);
	}
	else if (zeile==2)
	{
		mbc_94_lcd_wbyte(DEM16481_LCD_IR, 0x80 + 0x40 + adr - 1);
	}
	else if (zeile==3)
	{
		mbc_94_lcd_wbyte(DEM16481_LCD_IR, 0x80 + 0x10 + adr - 1);
	}
	else if (zeile==4)
	{
		mbc_94_lcd_wbyte(DEM16481_LCD_IR, 0x80 + 0x50 + adr - 1);
	}

	// Gebe Daten auf dem Display aus. Wenn letzte Adresse der Zeile erreicht
	// ist, gehe mit Cursor auf die vorletzte Adresse zurück, da ansonsten
	// ein interner LCD-Controller-Error auftritt und das Display nicht
	// mehr antwortet

	if ( adr == DEM16481_LCD_ZEICHEN )
	{ 	mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x4);
		mbc_94_lcd_wbyte(DEM16481_LCD_DR,data);
		mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x6);
	}
	else
	{	mbc_94_lcd_wbyte(DEM16481_LCD_DR,data);
	}

	return(1);
}

//*******************************************************************************
//* Schreibt ein String auf das aktuelle Display 								*
//* Was nicht in eine Zeile passt wird abgeschnitten.  						    *
//* zeile:			Zeile des Displays											*
//* adr:			Zeichen 1...n der Zeile										*
//* *data:			String														*
//* Rueckgabe:		1 = erfolgreich, 0 = fehlerhaft								*
//*******************************************************************************

uint8_t mbc_94_lcd_wstr(uint8_t zeile,uint8_t adr,char *data)
{	
	uint8_t laenge = 0,i,base;
	char *ptr;
	
	ptr = data;

	while(*ptr !='\0') 
	{ laenge++;
	  ptr++;
	}

	// Teste, ob die Adresse größer als die maximale Zeilenlänge ist
	// Wenn ja, beende Funktion mit Rückgabe FALSE

	if ( adr > DEM16481_LCD_ZEICHEN )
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

	if ((adr+laenge-1)>DEM16481_LCD_ZEICHEN)
	{	laenge = DEM16481_LCD_ZEICHEN - adr+1;
	}

	// Setze Daten-RAM-Adresse gemäß der Zeile

   	if (zeile==1)
   	{
		mbc_94_lcd_wbyte(DEM16481_LCD_IR, 0x80 + adr - 1);
   	}
   	else if (zeile==2)
   	{
		mbc_94_lcd_wbyte(DEM16481_LCD_IR, 0x80 + 0x40 + adr - 1);
   	}
	else if (zeile==3)
	{
	    mbc_94_lcd_wbyte(DEM16481_LCD_IR, 0x80 + 0x10 + adr - 1);
	}
	else if (zeile==4)
	{
		mbc_94_lcd_wbyte(DEM16481_LCD_IR, 0x80 + 0x50 + adr - 1);
	}

	// Gebe Daten auf dem Display aus. Wenn letzte Adresse der Zeile erreicht
	// ist, gehe mit Cursor auf die vorletzte Adresse zurück, da ansonsten
	// ein interner LCD-Controller-Error auftritt und das Display nicht
	// mehr antwortet

   	base = adr;

   	for (i=0;i<laenge;i++)
   	{  
		if ( base == DEM16481_LCD_ZEICHEN )
   		{ 	mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x4);
   			mbc_94_lcd_wbyte(DEM16481_LCD_DR,data[i]);
       		mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x6);
    	}
    	else
    	{	mbc_94_lcd_wbyte(DEM16481_LCD_DR,data[i]);
    	}
    	base++;
   }

	return (1);
}

//*******************************************************************************
//* Bewegt den Cursor auf die entsprechende Adresse im Display				    *
//* zeile:			Zeile des Displays											*
//* adr:			Zeichen 1...n der Zeile										*
//* Rueckgabe:    1 = erfolgreich, 0 = fehlerhaft								*
//*******************************************************************************

uint8_t mbc_94_lcd_gotoxy(uint8_t zeile, uint8_t adr)
{  
	// Teste, ob die Adresse größer als die maximale Zeilenlänge ist
	// Wenn ja, beende Funktion mit Rückgabe FALSE

	if ( adr > DEM16481_LCD_ZEICHEN )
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
	{
		mbc_94_lcd_wbyte(DEM16481_LCD_IR, 0x80 + adr - 1);
	}
	else if (zeile==2)
	{
		mbc_94_lcd_wbyte(DEM16481_LCD_IR, 0x80 + 0x40 + adr - 1);
	}
	else if (zeile==3)
	{
		mbc_94_lcd_wbyte(DEM16481_LCD_IR, 0x80 + 0x10 + adr - 1);
	}
	else if (zeile==4)
	{
		mbc_94_lcd_wbyte(DEM16481_LCD_IR, 0x80 + 0x50 + adr - 1);
	}

	return (1);

}

//*******************************************************************************
//* Display-Kommandos															*
//* LCD_CURSOR_BLOCK	0x01			Cursor Position On                      *
//* LCD_CURSOR_OFF		0x02			Cursor Off                              *
//* LCD_CURSOR_BLINK	0x04			Cursor Blink                            *
//* LCD_CURSOR_NORM		0x08			Cursor Normal     				   		*
//* LCD_CURSOR_HOME    	0x10			Cursor Home		                        *
//* LCD_DISPLAY_ON		0x20			Display On							   	*
//* LCD_DISPLAY_OFF	 	0x40			Display Off                             *
//* LCD_DISPLAY_CLR		0x80			Display Clear                           *
//* Rueckgabe:    1 = erfolgreich,  0 = fehlerhaft								*
//*******************************************************************************

uint8_t mbc_94_lcd_command(uint8_t command)
{  
	uint8_t DISPLAYMODE;
	uint8_t change = FALSE;

   	DISPLAYMODE = lcd_displaymode;
				
	switch(command)
	{
		case MBC94_LCD_CURSOR_ON:
			
			DISPLAYMODE = 0x0f;
			change = TRUE;
				
		break;
			
		case MBC94_LCD_CURSOR_OFF:
			
			DISPLAYMODE = 0x0c;
			change = TRUE;
			
		break;
			
		case MBC94_LCD_CURSOR_BLINK:
			
			DISPLAYMODE = 0x0d;
			change = TRUE;
			
		break;
			
		case MBC94_LCD_CURSOR_NORM:
						
			DISPLAYMODE = 0x0e;
			change = TRUE;
						
		break;
		
		case MBC94_LCD_CURSOR_HOME:
				
			mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x02);
			return (1);
				
		break;
		
		case MBC94_LCD_DISPLAY_ON:
		
			DISPLAYMODE |= 0x04;
			change = TRUE;
		
		break;
		
		case MBC94_LCD_DISPLAY_OFF:
		
			DISPLAYMODE &= 0xfb;
			change = TRUE;
		
		break;		
			
		case MBC94_LCD_DISPLAY_CLR:
				
			mbc_94_lcd_wbyte(DEM16481_LCD_IR,0x01);
			return (1);
			
		break; 
	}
	
	// Wenn das Statusregister des LCD-Displays angepasst wurde dann uebernehme
	// neuen Status und sende Info
		
	if (change)	
	{
		mbc_94_lcd_wbyte(DEM16481_LCD_IR,DISPLAYMODE);
		
		lcd_displaymode = DISPLAYMODE;
	}
	
	return (1);

}

//*******************************************************************************
//* Schreibt ein Zeichen in den Character Generator RAM							*
//* startadresse: 0 - 7 im CGADR-RAM						                    *
//* *data: Array mit Zeichencode												*
//*******************************************************************************

#define LCD_SET_CGADR           0x40
#define LCD_SET_DDADR           0x80

void mbc_94_lcd_generatechar( uint8_t startadresse, const uint8_t *data )
{
	// Startposition des Zeichens einstellen
	
	mbc_94_lcd_wbyte(DEM16481_LCD_IR,LCD_SET_CGADR | (startadresse<<3));
	
	// Bitmuster übertragen
	
	for ( uint8_t i=0; i<8; i++ )
	{
		mbc_94_lcd_wbyte(DEM16481_LCD_DR,data[i]);
	}
	
	// Startposition Zeile 1, Spalte 1
	
	mbc_94_lcd_wbyte(DEM16481_LCD_IR,LCD_SET_DDADR);
	
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE LCD-DISPLAY DEM 16481													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START 8-Tasten-Keyboard 													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//*  externe Funktionen															*
//*******************************************************************************

//*******************************************************************************
//* Tastatur lesen																*
//* Rueckgabe:		gedrueckte Taste 1...8 oder 0 fuer keine Taste/Aenderung    *
//*******************************************************************************

uint8_t mbc_94_kb_read( void )
{
	static uint8_t i_taste_1 = 1;
	static uint8_t i_taste_2 = 1;
	static uint8_t i_taste_3 = 1;
	static uint8_t i_taste_4 = 1;
	static uint8_t i_taste_5 = 1;
	static uint8_t i_taste_6 = 1;
	static uint8_t i_taste_7 = 1;
	static uint8_t i_taste_8 = 1;
	
	// Hole Tastenvektor
	
	mbc_i2c_mcp23017_read_gpiob(&mcp);
	
	// Melde gedrueckte Taste zurueck
	// Nutze dazu den Integrator
	
	switch(mcp.gpiob)
	{
		case 0xfe:
			if ( i_taste_1 == 10 )
			{
				i_taste_1++;
				return(MBC94_KB_TASTE_1);
			}
			else
			{
				if ( i_taste_1 < 11 ) i_taste_1++;
				return(MBC94_KB_TASTE_NONE);
			}
		break;
		
		case 0xfd:
			if ( i_taste_2 == 10 )
			{
				i_taste_2++;
				return(MBC94_KB_TASTE_2);
			}
			else
			{
				if ( i_taste_2 < 11 ) i_taste_2++;
				return(MBC94_KB_TASTE_NONE);
			}
		break;
		
		case 0xfb:
			if ( i_taste_3 == 10 )
			{
				i_taste_3++;
				return(MBC94_KB_TASTE_3);
			}
			else
			{
				if ( i_taste_3 < 11 ) i_taste_3++;
				return(MBC94_KB_TASTE_NONE);
			}
		break;
		
		case 0xf7:
			if ( i_taste_4 == 10 )
			{
				i_taste_4++;
				return(MBC94_KB_TASTE_4);
			}
			else
			{
				if ( i_taste_4 < 11 ) i_taste_4++;
				return(MBC94_KB_TASTE_NONE);
			}
		break;
		
		case 0xef:
			if ( i_taste_5 == 10 )
			{
				i_taste_5++;
				return(MBC94_KB_TASTE_5);
			}
			else
			{
				if ( i_taste_5 < 11 ) i_taste_5++;
				return(MBC94_KB_TASTE_NONE);
			}
		break;
		
		case 0xdf:
			if ( i_taste_6 == 10 )
			{
				i_taste_6++;
				return(MBC94_KB_TASTE_6);
			}
			else
			{
				if ( i_taste_6 < 11 ) i_taste_6++;
				return(MBC94_KB_TASTE_NONE);
			}
		break;
		
		case 0xbf:
			if ( i_taste_7 == 10 )
			{
				i_taste_7++;
				return(MBC94_KB_TASTE_7);
			}
			else
			{
				if ( i_taste_7 < 11 ) i_taste_7++;
				return(MBC94_KB_TASTE_NONE);
			}
		break;
		
		case 0x7f:
			if ( i_taste_8 == 10 )
			{
				i_taste_8++;
				return(MBC94_KB_TASTE_8);
			}
			else
			{
				if ( i_taste_8 < 11 ) i_taste_8++;
				return(MBC94_KB_TASTE_NONE);
			}
		break;
		
	}
	
	// Integrator entladen um einen Step
	
	if (--i_taste_1 == 0) i_taste_1 = 1;
	if (--i_taste_2 == 0) i_taste_2 = 1;
	if (--i_taste_3 == 0) i_taste_3 = 1;
	if (--i_taste_4 == 0) i_taste_4 = 1;
	if (--i_taste_5 == 0) i_taste_5 = 1;
	if (--i_taste_6 == 0) i_taste_6 = 1;
	if (--i_taste_7 == 0) i_taste_7 = 1;
	if (--i_taste_8 == 0) i_taste_8 = 1;
	
	return(0);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE 8-Tasten-Keyboard mit PCF8574											+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START mbc-94-Funktionen														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* mbc-94 initialisieren														*
//* mcpadress:	Bausteinnummer 0...7 des MCP23017							    *
//*******************************************************************************

void mbc_94_init(uint8_t mcpadress)
{
	mcp.adr =  MCP23017_BASE_ADDRESS + ( mcpadress * 2 );
	
	// GPIOA als Output
	// PullUp ON
	// Alle Pins auf LOW bis auf Backlight
	
	mcp.reg_adr = MCP23017_0_IODIRA;
	mcp.reg_data = 0x00;
	mbc_i2c_mcp23017_write_reg(&mcp);
	
	mcp.reg_adr = MCP23017_0_GPPUA;
	mcp.reg_data = 0xff;
	mbc_i2c_mcp23017_write_reg(&mcp);
		
	mcp.reg_adr = MCP23017_0_GPIOA;
	mcp.reg_data = 0x08;
	mbc_i2c_mcp23017_write_reg(&mcp);
	
	// GPIOA als Input
	// PullUp extern
	
	mcp.reg_adr = MCP23017_0_IODIRB;
	mcp.reg_data = 0xff;
	mbc_i2c_mcp23017_write_reg(&mcp);
	
	// LCD initialisieren
	
	mbc_94_lcd_new();
	
	// Zeichen definieren
	
	mbc_94_lcd_generatechar(0x0,&sig_rot[0]);
	mbc_94_lcd_generatechar(0x1,&sig_grn[0]);
	mbc_94_lcd_generatechar(0x2,&lp_an[0]);
	mbc_94_lcd_generatechar(0x3,&lp_aus[0]);
	mbc_94_lcd_generatechar(0x4,&copy[0]);
	
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE mbc-94-Funktionen														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------