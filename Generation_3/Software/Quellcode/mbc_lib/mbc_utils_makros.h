//*******************************************************************************
//* HEADER																		*
//* Hardware-Funktionen												   			*
//* Hilfsfunktionen																*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_utils_makros.h										*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		-/-														*
//*******************************************************************************

#ifndef _mbc_utils_makros_h_

	#define _mbc_utils_makros_h_   1

	//---------------------------------------------------------------------------
	
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ Allgemein																+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	//===========================================================================
	//= Hilfsvariablen BOOLEAN													=
	//===========================================================================
		
	#define TRUE				1
	#define FALSE				0
	
	//===========================================================================
	//= Hilfsfunktionen fuer Datenrichtungen der Ports 							=
	//===========================================================================

	// Jeweils zwei Preprozessordurchlaeufe notwendig, da x in der Regel ein 
	// Argumentepaar Port,Pin ist, was aber erst beim zweiten Durchlauf erkannt 
	// wird. Dadurch wird sowohl der Port als auch dessen Pin je nach 
	// Prozessortyp einfach anpassbar
	// Beispiel:  LED ist definert als B,1  ->  x = B,1   ->   PORTB und Pin 1

	#define	SET_OUTPUT(x)				SET_OUTPUT2(x)
	#define	SET_OUTPUT2(x,y)			DDR(x) |= (1<<y)
	#define	SET_INPUT(x)				SET_INPUT2(x)
	#define	SET_INPUT2(x,y)				DDR(x) &= ~(1<<y)
	#define	DDR(x)						_ddr2(x)
	#define	_ddr2(x)					DDR ## x

	//===========================================================================
	//= Hilfsfunktionen zum Setzen/Ruecksetzen/Lesen von Pins					=
	//===========================================================================

	// Jeweils zwei Preprozessordurchlaeufe notwendig, da x in der Regel ein 
	// Argumentepaar Port,Pin ist, was aber erst beim zweiten Durchlauf erkannt 
	// wird. Dadurch wird sowohl der Port als auch dessen Pin je nach 
	// Prozessortyp einfach anpassbar.
	// Beispiel:  LED ist definiert als B,1  ->  x = B,1   ->   PORTB und Pin 1

	#define	RESET(x)					RESET2(x)
	#define	RESET2(x,y)					PORT(x) &= ~(1<<y)
	#define	SET(x)						SET2(x)
	#define	SET2(x,y)					PORT(x) |= (1<<y)
	#define GET(x)						GET2(x)
	#define GET2(x,y)					( ( PIN(x) & (1<<y) ) >> y )
	#define PIN(x)						_pin2(x)
	#define _pin2(x)					PIN ## x
	#define PORT(x)						_port2(x)
	#define	_port2(x)					PORT ## x

	//===========================================================================
	//= Hilfsfunktionen zu Bits in Ganzzahlen									=
	//===========================================================================

	#define	BitIsSet(zahl, bit)			(zahl & (1<<bit))
	#define	BitIsClear(zahl, bit)		(!(zahl & (1<<bit)))
	#define BitSet(zahl, bit)           (zahl|=(1<<bit))
	#define BitClear(zahl, bit)         (zahl&=~(1<<bit))
	
	//***************************************************************************
	//* Wandle Hex in Dezimalnummer um       									*
	//* *ascii:		Buffer mit ASCII-Werten										*
	//* Return:		Umgewandelter Wert auf Dezimalbasis							*
	//***************************************************************************

	uint16_t mbc_hex2num (const uint8_t *ascii, uint8_t num);
	
	//***************************************************************************
	//* Wandle Nummer in HEX-String um 											*
	//* num:		Umzuwandelnder Wert											*
	//* stellen:    Anzahl der HEX-Nibble										*
	//* Return:		Umgewandelter Wert als String-Pointer						*
	//***************************************************************************
	
	char* mbc_num2string (uint16_t num);
	
	//***************************************************************************
	//* Wandle Nummer String um 											    *
	//* num:		Umzuwandelnder Wert											*
	//* Return:		Umgewandelter Wert als String-Pointer						*
	//***************************************************************************
	
	char* mbc_num2string (uint16_t num);

	//***************************************************************************
	//* Wandle Hex in String um       											*
	//* num:		Umzuwandelnder Wert											*
	//* stellen:    Anzahl der HEX-Nibble										*
	//* Return:		Umgewandelter Wert als String-Pointer						*
	//***************************************************************************

	char* mbc_num2hexstring (uint16_t num, uint8_t stellen);

	//***************************************************************************
	//* Wandle 4-Bit-HEX-Wert in ASCII um       								*
	//* digit:		4-Bit-Wert auf HEX-Basis 0x0...0xf							*
	//* Return:		Umgewandelter Wert als ASCII (0...9 und A...F)				*
	//***************************************************************************

	uint8_t mbc_hex2ascii(uint8_t digit);

	//***************************************************************************
	//* Wandle ASCII in 4-Bit-HEX-Wert um       								*
	//* digit:		ASCII (0...9 und A...F)										*
	//* Return:		Umgewandelter Wert auf HEX-Basis 0x0...0xf					*
	//***************************************************************************

	uint8_t mbc_ascii2hex(uint8_t digit);
	
	//---------------------------------------------------------------------------

#endif /* _mbc_utils_makros_h_ */
