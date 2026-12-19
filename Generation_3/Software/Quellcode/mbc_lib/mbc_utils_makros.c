//*******************************************************************************
//* Hardware-Funktionen												   			*
//* Hilfsfunktionen																*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_utils_makros.c										*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		-/-														*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_utils_makros.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Allgemeine Funktionen der Datenverarbeitung									+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Wandle Hex in Dezimalnummer um       										*
//* *ascii:		Buffer mit ASCII-Werten											*
//* Return:		Umgewandelter Wert auf Dezimalbasis								*
//*******************************************************************************

uint16_t mbc_hex2num (const uint8_t *ascii, uint8_t num)
{
	uint8_t  i;
	uint16_t val = 0;

	for (i=0; i<num; i++)
	{
		uint8_t c = ascii[i];
		
		/* Hex-Ziffer auf ihren Wert abbilden */

		if (c >= '0' && c <= '9')            c -= '0';
		else if (c >= 'A' && c <= 'F')       c -= 'A' - 10;
		else if (c >= 'a' && c <= 'f')       c -= 'a' - 10;
		
		val = 16 * val + c;
	}
	
	return val;
}

//*******************************************************************************
//* Wandle Nummer in HEX-String um 												*
//* num:		Umzuwandelnder Wert												*
//* stellen:    Anzahl der HEX-Nibble											*
//* Return:		Umgewandelter Wert als String-Pointer							*
//*******************************************************************************

char* mbc_num2hexstring (uint16_t num, uint8_t stellen)
{
	uint8_t  i;
	
	if ( stellen == 2 )
	{
		static char ascii[2];
		
		i = (uint8_t) (num & 0x000f);
		ascii[1] = mbc_hex2ascii(i);
		
		i = (uint8_t) ((num & 0x00f0) >> 4);
		ascii[0] = mbc_hex2ascii(i);
			return ascii;
	}
	else	
	if ( stellen == 3 )
	{
		static char ascii[3];
		
		i = (uint8_t) (num & 0x000f);
		ascii[2] = mbc_hex2ascii(i);
		
		i = (uint8_t) ((num & 0x00f0) >> 4);
		ascii[1] = mbc_hex2ascii(i);
		
		i = (uint8_t) ((num & 0x0f00) >> 8);
		ascii[0] = mbc_hex2ascii(i);
			return ascii;
	}	
	else
	if ( stellen == 4 )
	{
		static char ascii[4];
			
		i = (uint8_t) (num & 0x000f);
		ascii[3] = mbc_hex2ascii(i);
			
		i = (uint8_t) ((num & 0x00f0) >> 4);
		ascii[2] = mbc_hex2ascii(i);
			
		i = (uint8_t) ((num & 0x0f00) >> 8);
		ascii[1] = mbc_hex2ascii(i);
			
		i = (uint8_t) ((num & 0xf000) >> 12);
		ascii[0] = mbc_hex2ascii(i);
			
		return ascii;
	}
	else
	{
	    static char ascii[0];
	  	return ascii;
	}	
}

//*******************************************************************************
//* Wandle Nummer String um 												    *
//* num:		Umzuwandelnder Wert												*
//* Return:		Umgewandelter Wert als String-Pointer							*
//*******************************************************************************

char* mbc_num2string (uint16_t num)
{
	uint16_t stelle;
	
	if (num < 1000)
	{
		static char ascii[4];
		ascii[3] = 0;
		if ( num < 10 )
		{
			ascii[0] = 0x20;
			ascii[1] = 0x20;
			ascii[2] = 0x30 + (uint8_t) num;
		}
		else if ( num < 100 )
		{
			ascii[0] = 0x20;
			stelle = num / 10;
			ascii[1] = 0x30 + (uint8_t) stelle;
			stelle *= 10;
			stelle = num - stelle;
			ascii[2] = 0x30 + (uint8_t) stelle;
		}
		else
		{
			stelle = num / 100;
			ascii[0] = 0x30 + (uint8_t) stelle;
			stelle *= 100;
			num = num - stelle;
			stelle = num / 10;
			ascii[1] = 0x30 + (uint8_t) stelle;
			stelle *= 10;
			stelle = num - stelle;
			ascii[2] = 0x30 + (uint8_t) stelle;
		}
		return ascii;
	
	}
	else
	{
		static char ascii[1];
		ascii[0] = 0;
		return ascii;
	}
}

//*******************************************************************************
//* Wandle 4-Bit-HEX-Wert in ASCII um       								    *
//* digit:		4-Bit-Wert auf HEX-Basis 0x0...0xf								*
//* Return:		Umgewandelter Wert als ASCII (0...9 und A...F)					*
//*******************************************************************************

uint8_t mbc_hex2ascii(uint8_t digit)
{
	if (digit < 10)
	{	
		return(0x30 + digit);
	}
	else
	{	
		return(0x37 + digit); 
	}
}

//*******************************************************************************
//* Wandle ASCII in 4-Bit-HEX-Wert um       								    *
//* digit:		ASCII (0...9 und A...F)											*
//* Return:		Umgewandelter Wert auf HEX-Basis 0x0...0xf						*
//*******************************************************************************

uint8_t mbc_ascii2hex(uint8_t digit)
{
	if (digit < 0x3a)
	{	
		return(digit - 0x30);
	}
	else
	{	
		return(digit - 0x37); 
	}
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE Allgemeine Funktionen der Datenverarbeitung							+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------