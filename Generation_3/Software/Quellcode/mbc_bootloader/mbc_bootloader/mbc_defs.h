//*******************************************************************************
//* HEADER																		*
//* Definitionen zu den mbc-Modulen mit BOOT-LOADER						   		*
//*******************************************************************************
//* Version:			V1.00													*
//* Hardware:			01.04.2015												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.h												*
//* Erstelldatum:		01.04.2015				  								*
//*	Aenderungen:		03.02.2018 - Erweitert fuer alle Module					*
//*******************************************************************************

#ifndef _mbc_8n_
	
	#define _mbc_8n_   1
	
	//===========================================================================
	//= Pinbelegungen fuer Ansteuerung der MCP2515-Bausteine					=
	//===========================================================================

	#define	MCP_CS_CH0			B,4				// PORT,PIN
	#define	SPI_MOSI			B,5				// PORT,PIN
	#define	SPI_MISO			B,6				// PORT,PIN
	#define	SPI_SCK				B,7				// PORT,PIN
	
	//===========================================================================
	//= Pinbelegungen zum Ruecksetzen des Moduls								=
	//===========================================================================
	
	#define MBC_RESET			A,3				// PORT,PIN

	//===========================================================================
	//= Pinbelegungen zum BOOT-EEPROM											=
	//===========================================================================
		
	#define MCP_CS_BOOT			A,2				// PORT,PIN

	//===========================================================================
	//= Deklaration zur Status-LEDS												=
	//===========================================================================

	#define LEDPORTHOST			PORTB			// Port der StatusLED
	#define LEDPORT				B				// Portbuchstabe der StatusLED
	#define LEDPINGRN			1				// PIN der gruenen StatusLED
	#define LEDPINROT			3				// PIN der roten StatusLED
	
	//-------------------------------------------------------------------------------


#endif  /* _mbc_8n_h_ */



