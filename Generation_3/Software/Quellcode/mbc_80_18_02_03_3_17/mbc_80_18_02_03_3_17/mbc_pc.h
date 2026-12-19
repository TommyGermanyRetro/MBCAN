//***********************************************************************************
//* HEADER																			*
//* RS232-Funktionen																*
//* fuer PC-Interface beim ATMega644-Controller fuer MBCAN			       			*
//***********************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner										*
//* Dateiname:			mbc_pc.h													*
//* Erstelldatum:		01.10.2021													*
//* Aenderungen:		-/-															*
//***********************************************************************************

#ifndef _mbc_pc_h_

	#define _mbc_pc_h_  1

	#include <stdint.h>
	#include <stdbool.h>
	#include <inttypes.h>
	#include <util/delay.h>
	#include <avr/io.h>

	//-------------------------------------------------------------------------------
	
	extern volatile uint8_t    ip_buffer[15];
	extern volatile uint8_t    ip_received;

	//===============================================================================
	//= Deklaration von externen Funktionen											=
	//===============================================================================

	//*******************************************************************************
	//* Initialisiere CAN-to-PC-Schnittstelle WLAN				       				*
	//*******************************************************************************

	void mbc_wlan_init( void );

	//*******************************************************************************
	//* Pruefe anliegende oder zu sendende WLAN-Nachrichten 	       				*
	//* msg:			Nachrichtenarray											*
	//* Return:			0 = Keine Nachricht											*
	//*					1 = Nachricht liegt vor										*
	//*******************************************************************************

	uint8_t mbc_wlan_check(uint8_t *msg);

	//*******************************************************************************
	//*  Formatiere RS232-Nachricht und fuege sie in den TX-Ringspeicher ein		*
	//*  Die Uebertragung ist genauso wie das UDP-Telegramm formatiert,             *
	//*  es wird allerdings ein Terminal-konformes ASCII-FRAME-Format verwendet.    *
	//*  Das ASCII-FRAME entspricht den 13 UDP-Bytes des Maerklin-UDP-Protokolls:	*
	//*  13 Bytes UDP = 26 ASCII-Bytes + \r + \n									*
	//*  msg:  Nachrichtenarray														*
	//*******************************************************************************

	void mbc_ser_add(uint8_t *msg);

	//-------------------------------------------------------------------------------

#endif /* _mbc_pc_h_ */
