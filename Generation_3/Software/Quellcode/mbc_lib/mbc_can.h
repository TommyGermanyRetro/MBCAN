//*******************************************************************************
//* HEADER																		*
//* MCP2515-CAN-Funktionen														*
//* fuer CAN-Interface beim ATMega644-Controller fuer MBCAN			       		*
//* Extended Frame und Maerklin-CAN-Header implementiert						*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_can.h												*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		-/-				  										*
//*******************************************************************************

#ifndef _mbc_can_h_

	#define _mbc_can_h_  1

	#include <stdint.h>
	#include <stdbool.h>
	#include <inttypes.h>
	#include <util/delay.h>
	#include <avr/io.h>

	//---------------------------------------------------------------------------

	//===========================================================================
	//= Zuweisen der Indexnummern des Nachrichtenarrays zu Klartext				=
	//= und Indexregister der vordefinierten CAN-Nachrichten					=
	//===========================================================================
	
	#define CAN_MSG                 13
	#define PRIO					0
	#define CAN_ID					1
	#define HASH_H					2
	#define HASH_L					3
	#define DLC						4
	#define D0						5
	#define D1						6
	#define D2						7
	#define D3						8
	#define D4						9
	#define D5						10
	#define D6						11
	#define D7						12
	
	//---------------------------------------------------------------------------

	//===========================================================================
	//= Deklaration der externen Funktionen										=
	//===========================================================================

	//***************************************************************************
	//* Initialisiere MCP2515													*
	//* channel:		CAN-Kanal												*
	//*	Falls nicht erfolgreich zeigt das Board dies ueber die Status-LED an	*
	//***************************************************************************

	void mbc_can_init(uint8_t channel);

	//***************************************************************************
	//* Sende CAN-Nachricht ueber den MCP2515									*
	//* msg:   			Datenstruktur mit der CAN-Nachricht						*
	//* channel:		CAN-Kanal												*
	//* Return:			0 = fehlgeschlagen										*
	//*					1 = erfolgreich											*
	//***************************************************************************

	uint8_t mbc_can_send_message(uint8_t *msg, uint8_t channel);

	//***************************************************************************
	//* Hole CAN-Nachricht vom MCP2515 ab (Polling-Betrieb)						*
	//* msg:   			Datenstruktur mit der CAN-Nachricht						*
	//* channel:		CAN-Kanal												*
	//* Return:			0 = fehlgeschlagen										*
	//*					1 = erfolgreich											*
	//***************************************************************************

	uint8_t mbc_can_get_message(uint8_t *msg, uint8_t channel);
	
#endif  /* _mbc_can_h_ */
