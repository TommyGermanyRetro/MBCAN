//*******************************************************************************
//* HEADER																		*
//* TRACK-Funktionen															*
//* fuer Gleis-Interface mit ATMega644P-Controller fuer MBCAN	   				*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_gleis.h											    *
//* Erstelldatum:		22.12.2013												*
//* Aenderungen:		---								  						*
//*******************************************************************************

#ifndef _mbc_gleis_h_

#define _mbc_gleis_h_   1

	//---------------------------------------------------------------------------

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ externe Variablen													    +
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	//===========================================================================
	//= Struct CU zum Modul initialisieren										=
	//===========================================================================
		
	typedef struct
	{
		uint8_t is_present;
	} infra_t;
		
	extern infra_t infra;
	
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ externe Funktionen													    +
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	//===========================================================================
	//= Deklaration von externen Funktionen										=
	//===========================================================================

	//***************************************************************************
	//*  Initialisiere UART1 und TIMER1 zur Kommunikation mit dem Gleis			*
	//***************************************************************************

	void mbc_track_init( void );

	//***************************************************************************
	//* Auswerten des ueber UART1 empfangenen Bytes vom Gleis					*
	//* Pruefe, ob es sich um einen Signalanteil eines Magentartikels oder einer*
	//* Lokomotive handelt. Rufe dann die jeweiligen Automaten auf.             *
	//* Bei gueltigem Befehl sende die entsprechende Nachricht auf dem CAN-Bus  *
	//***************************************************************************

	void mbc_track_check( void );

#endif