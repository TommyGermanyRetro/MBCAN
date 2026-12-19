//*******************************************************************************
//* Drehscheiben-Funktionen													    *
//* ATMega644P-Controller fuer MBCAN	   										*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_drehscheibe.h									    *
//* Erstelldatum:		27.12.2022												*
//* Aenderungen:		---								  						*
//*******************************************************************************


#ifndef MBC_DREHSCHEIBE_H_
#define MBC_DREHSCHEIBE_H_   1

//---------------------------------------------------------------------------

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ externe Variablen													    +
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	//===========================================================================
	//= Struct zum Modul initialisieren											=
	//===========================================================================
		
	typedef struct
	{
		uint8_t	buehne_dir;					// Drehrichtung Buehne fuer CAN-Nachricht
		uint8_t buehne_automat;				// Automat zur Ablaufsteuerung
		uint8_t buehne_manuell;				// CSx/MSx hat das Kommando
		uint8_t buehne_licht;				// Licht der Buehne an/aus
		uint8_t buehne_busy;				// Buehne dreht sich
		uint8_t *gleis_befahrbar;			// befahrbare Gleise
		uint8_t gleis_pos_icon;				// Zaehler fuer ICON-Blinken in GUI
		uint8_t gleis_des;					// Zielposition
		uint8_t gleis_pos;					// Letzte / aktuelle Position
		uint8_t gleis_pos_next;				// naechste Position
		uint16_t gleis_des_ang;				// Winkel der Zielposition
		uint16_t gleis_ang;					// Aktueller Winkel
		uint16_t gleis_offset;				// Offset zur Magnetparametrierung
		uint16_t *gleis_winkel;				// Array mit Zielwinkeln aller Gleisanschluesse
	} ds_t;
	
	extern ds_t ds;	
	
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ externe Funktionen													    +
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	//===========================================================================
	//= Deklaration von externen Funktionen										=
	//===========================================================================
	
	//***************************************************************************
	//* Drehscheibenstatus initialisieren										*
	//***************************************************************************

	void mbc_drehscheibe_init();

	//***************************************************************************
	//* Pruefung auf Lok-Befehle und Automatenstand								*
	//* *msg:	CAN-Nachricht vom Bus											*
	//***************************************************************************

	void mbc_drehscheibe_can( uint8_t *msg );
	
	//***************************************************************************
	//* Keyboard auswerten														*
	//* kb_taste: Gedrueckte Taste auf dem Keyboard								*
	//***************************************************************************
	
	void mbc_drehscheibe_keyboard();
	
	//***************************************************************************
	//* Pruefe den Schaltzustand des Automaten									*
	//***************************************************************************
	
	void mbc_drehscheibe_automat(void);
	
#endif /* MBC_DREHSCHEIBE_H_ */