//*******************************************************************************
//* s88-Funktionen																*
//* ATMega644P-Controller fuer MBCAN	   										*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_s88.h												*
//* Erstelldatum:		27.12.2022												*
//* Aenderungen:		---								  						*
//*******************************************************************************

#ifndef MBC_S88_H_
#define MBC_S88_H_   1

//---------------------------------------------------------------------------

	// Binde mbc_i2c_port.h fuer den Anzeigebaustein MCP23017 ein
	
	#include "mbc_i2c_port.h"
	
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ externe Variablen													    +
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	//===========================================================================
	//= Struct zur s88-Funktionalitaet initialisieren							=
	//===========================================================================
		
	typedef struct
	{
		uint16_t	baseaddress;		// s88 Basisadresse
		uint16_t	parameter[16][4];	// Array mit Pin-Infos
										// [x][] = Eingang 0 bis 15
										// [][0] = Stellung
										// [][1] = Starttimerstand Integrationszeit 
										//		   bei Eintreten eines Ereignisses
										// [][2] = Integrationszeitvorgaben
										// [][3] = Zeit seit letztem Statuswechsel 
										//         fuer Meldung an die CS2
		uint16_t    bus_basis;			// Bus 1 = 1000, Bus 2 = 2000
		uint16_t	counter;			// Zaehlvariable fuer Eventzeit
		mcp23017_t	mcp;				// Anzeigenbaustein MCP23017

	} s88_t;

	extern s88_t		s88;			// s88-Funktionalitaet extern verfuegbar
		
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ externe Funktionen													    +
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	//===========================================================================
	//= Deklaration von externen Funktionen										=
	//===========================================================================
	
	//***************************************************************************
	//* Funktion zum initialisieren der s88-Rueckmeldepins						*
	//***************************************************************************
	
	void        mbc_s88_init ( void );
	
	//***************************************************************************
	//*	Rueckmelder einlesen													*
	//***************************************************************************
	
	void		mbc_s88_pins_check( void );
	
	//***************************************************************************
	//* Funktion zur Auswertung der CS2-Anfrage zum s88-Automatikmodus			*
	//* *msg:  Nachricht der CS2												*
	//***************************************************************************
	
	uint8_t		mbc_s88_cs2_check( uint8_t *msg );
	
#endif /* MBC_S88_H_ */