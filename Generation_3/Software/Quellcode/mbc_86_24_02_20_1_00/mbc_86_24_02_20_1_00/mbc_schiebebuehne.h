//*******************************************************************************
//* Drehscheiben-Funktionen													    *
//* ATMega644P-Controller fuer MBCAN	   										*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_schiebebuehne.h									    *
//* Erstelldatum:		27.12.2022												*
//* Aenderungen:		---								  						*
//*******************************************************************************


#ifndef MBC_SCHIEBEBUEHNE_H_

	#define MBC_SCHIEBEBUEHNE_H_   1

	//---------------------------------------------------------------------------

	//*******************************************************************************
	//* Definition der CAN-Nachrichten zur Loksteuerung								*
	//*******************************************************************************

	#define BUEHNE_FX				0x0C
	#define BUEHNE_F_GLEIS_0    	0
	#define BUEHNE_F_GLEIS_1    	1
	#define BUEHNE_F_GLEIS_2    	2
	#define BUEHNE_F_GLEIS_3    	3
	#define BUEHNE_F_GLEIS_4    	4
	#define BUEHNE_F_GLEIS_5    	5
	#define BUEHNE_F_GLEIS_6    	6
	#define BUEHNE_F_GLEIS_7    	7
	#define BUEHNE_F_GLEIS_8    	8
	#define BUEHNE_F_STOP			9

	#define OFF						0
	#define ON						1
	#define TOGGLE                  2

	#define BUEHNE_S_AN		    	0
	#define BUEHNE_S_AUS    		1
	#define BUEHNE_S_VOR			3
	#define BUEHNE_S_ZURUECK		2

	
	//*******************************************************************************
	//* Buehnenparameter															*
	//*******************************************************************************

	// Automatensteps

	#define STEP_AUS				0
	#define STEP_BUEHNE_START		1
	#define STEP_BUEHNE_FAHRT		10
	#define STEP_BUEHNE_STOPP		40
	#define STEP_BUEHNE_ZIEL		41


	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ externe Variablen													    +
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	//===========================================================================
	//= Struct zum Modul initialisieren											=
	//===========================================================================
		
	typedef struct
	{
		uint8_t buehne_automat;				// Automat zur Ablaufsteuerung
		uint8_t buehne_busy;				// Buehne dreht sich
		uint8_t gleis_pos_icon;				// Zaehler fuer ICON-Blinken in GUI
		uint8_t gleis_des;					// Zielposition
		uint8_t gleis_pos;					// Letzte / aktuelle Position
		uint8_t gleis_next;                 // Naechstes Gleis
		uint8_t gleis_dir;                  // Richtung
	} sb_t;
	
	extern sb_t sb;	
	
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ externe Funktionen													    +
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	//===========================================================================
	//= Deklaration von externen Funktionen										=
	//===========================================================================
	
	//***************************************************************************
	//* Schiebebuehnenstatus initialisieren										*
	//***************************************************************************

	void mbc_schiebebuehne_init();

	//***************************************************************************
	//* Pruefung auf Lok-Befehle und Automatenstand								*
	//* *msg:	CAN-Nachricht vom Bus											*
	//***************************************************************************

	void mbc_schiebebuehne_can( uint8_t *msg );
	
	//***************************************************************************
	//* Pruefe den Schaltzustand des Automaten									*
	//***************************************************************************
	
	void mbc_schiebebuehne_automat(void);
	
	//*******************************************************************************
	//* Position an GUI senden											            *
	//*******************************************************************************

	void mbc_schiebebuehne_position(void);
	
#endif /* mbc_schiebebuehne_H_ */