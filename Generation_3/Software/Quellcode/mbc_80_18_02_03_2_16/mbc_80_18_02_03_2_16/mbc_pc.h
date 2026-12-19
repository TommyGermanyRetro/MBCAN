//*******************************************************************************
//* HEADER																		*
//* RS232- und Bluetooth-Funktionen												*
//* fuer PC-Interface beim ATMega644-Controller fuer MBCAN			       		*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_pc.h												*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		17.01.2017 - Bluetooth ergaenzt							*
//*******************************************************************************

#ifndef _mbc_pc_h_

	#define _mbc_pc_h_  1

	#include <stdint.h>
	#include <stdbool.h>
	#include <inttypes.h>
	#include <util/delay.h>
	#include <avr/io.h>
	#include "mbc_utils_makros.h"

	//---------------------------------------------------------------------------

	//===========================================================================
	//= Serielle Schnittstellen	RS232 und Bluetooth								=
	//===========================================================================

	// Nachrichtenringspeicher
	
	#define TX_MAX			15				// Schreib-Ringspeichertiefe
	#define RX_MAX			15				// Lese-Ringspeichertiefe
	
	// BT-Name

	#define BT_NAME_0		'M'
	#define BT_NAME_1		'B'
	#define BT_NAME_2		'C'
	#define BT_NAME_3		'A'
	#define BT_NAME_4		'N'

	// BT-Passwort

	#define BT_PWD_0		'1'
	#define BT_PWD_1		'2'
	#define BT_PWD_2		'3'
	#define BT_PWD_3		'4'

	//---------------------------------------------------------------------------

	//===========================================================================
	//= Deklaration von externen Funktionen										=
	//===========================================================================

	//***************************************************************************
	//* Initialisiere CAN-to-PC-Schnittstelle RS232				       			*
	//***************************************************************************

	void mbc_rs232_init( void );

	//***************************************************************************
	//* Initialisiere CAN-to-PC-Schnittstelle Bluetooth	(BT)	       			*
	//* btrenew: Neuinitialisierung nach Parameteranpassung						*
	//***************************************************************************

	void mbc_bt_init( uint8_t btrenew );

	//***************************************************************************
	//* Initiiere die Sendung von RS232-Nachrichten				       			*
	//* msg:	Nachrichtenarray												*
	//* Return:	0 = Keine Nachricht												*
	//*			1 = Nachricht liegt vor											*
	//***************************************************************************

	uint8_t mbc_rs232_check(uint8_t *msg);

	//***************************************************************************
	//* Initiiere die Sendung von BT-Nachrichten				       			*
	//* msg:	Nachrichtenarray												*
	//* Return:	0 = Keine Nachricht												*
	//*			1 = Nachricht liegt vor											*
	//***************************************************************************

	uint8_t mbc_bt_check(uint8_t *msg);

	//***************************************************************************
	//* Formatiere RS232-BT--Nachricht und fuege sie in Queue ein   			*
	//* Die Uebertragung ist genauso wie das UDP-Telegramm formatiert			*
	//* msg:  Nachrichtenarray													*
	//***************************************************************************

	void mbc_ser_add(uint8_t *msg);

#endif /* _mbc_pc_h_ */
