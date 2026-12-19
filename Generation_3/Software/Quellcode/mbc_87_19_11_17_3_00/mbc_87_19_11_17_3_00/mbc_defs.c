//*******************************************************************************
//* Definitionen zu den mbc-Modulen mbc-87								   		*
//*******************************************************************************
//* Version:			V3.00													*
//* Hardware:			19.11.17												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.c												*
//* Erstelldatum:		17.11.2019				  								*
//* Aenderungen:		29.01.2020 - Vorbereitung auf CS3-Kommunikation			*
//*						29.11.2021 - Kommunikationsfunktionen verbessert        *
//*						05.02.2022 - CAN-Empfindlichkeit angepasst				*
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*                     18.02.2024 - Umstellung auf Funktionsdecoder            *
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_defs.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Parameter-Variablen 														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

static uint8_t    EEPROM ee_mm_addr[2];		// EEPROM-Ablage Moduladressen

//*******************************************************************************
//* Parameterdaten aus dem EEPROM lesen 									    *
//*******************************************************************************

void mbc_eeprom_read_para ( void )
{
	uint8_t *ptr;
	
	// MMAddr
	// Wenn noch keine Adresse zugewiesen wurde dann
	// setze die MMAddr auf 0x0033
	
	ptr = &MBC_87_MM_H;
	
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_mm_addr[0] );
		
	while (!eeprom_is_ready());
	*( ptr + 1 ) = (uint8_t) eeprom_read_byte ( &ee_mm_addr[1] );
	
	if ( *(ptr) == 0xff)
	{
		*( ptr ) = 0x00;
		*( ptr + 1 ) = 0x33;
	}
}

//*******************************************************************************
//* Parameterdaten in das EEPROM schreiben									    *
//*******************************************************************************

void mbc_eeprom_write_para ( uint8_t block )
{
	uint8_t *ptr;
	
	switch(block)
	{
		case EE_87_MMAddr:

			// MMAddr
	
			ptr = &MBC_87_MM_H;
	
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_mm_addr[0],*( ptr ));
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_mm_addr[1],*( ptr + 1 ));
	
		break;

	}
	
}

//*******************************************************************************
//* Parameterdaten im EEPROM loeschen									        *
//*******************************************************************************

void mbc_eeprom_erase_para ( void )
{
	
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE																		+
//+ EEPROM-Daten für modulspezifische Parameterdaten							+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Start																		+
//+ Modulspezifische CAN-Nachrichten											+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von Variablen													=
//===============================================================================

//*******************************************************************************
//* Erweiterung der CAN-Nachrichten											    *
//*******************************************************************************

// PRIO,CAN_ID,HASH_H,HASH_L,DLC,D0,D1,D2,D3,D4,D5,D6,D7,ID_1,ID_2,COMMAND,RESPONSE

uint8_t can_msg_7051[13] = {0x00,0x0C,0x00,0x00,0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};

//===============================================================================
//= Definition der Funktionen													=
//===============================================================================

//*******************************************************************************
//* CAN-Parameter HASH und GUiD initialisieren fuer externe CAN-MSG				*
//* Diese Funktion wird in mbc_com.c benoetigt									*
//*******************************************************************************
//* Wenn es zusaetzliche CAN-Nachrichten gibt die GUiD und HASH benoetigen		*
//* dann uebernehme diese														*
//*******************************************************************************
	
void mbc_interface_hash_init_extern( void )
{
	// Trage HASH ein
	
	can_msg_7051[HASH_H] = can_msg[0][HASH_H];
	can_msg_7051[HASH_L] = can_msg[0][HASH_L];	
}

//*******************************************************************************
//* Softwareversion fuer Maerklin-spezifische Module (z.B. Booster, L88)		*
//* Diese Funktion wird in mbc_com.c benoetigt									*
//*******************************************************************************
//* Maerklin-spezifische Module wie L88 und Booster muessen simulierte			*
//* Softwareversionen erhalten um die Updateanforderungen der CSx zu     		*
//* umgehen																		*
//*******************************************************************************
	
void mbc_interface_sw_init_extern( void )
{

}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE																		+
//+ Modulspezifische CAN-Nachrichten											+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START																		+
//+ Modulspezifische CSx-GUI-Parameter											+
//+ Diese werden in mbc_com.c und .h benoetigt									+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von externen Variablen											=
//===============================================================================
	
//*******************************************************************************
//* Modulspezifische Parameter zur Anzeige und Verwaltung in der CSx-GUI		*
//*******************************************************************************

uint8_t cs2_index_ex[ANZMESSWERTEMODUL+ANZKONFIGMODUL][CS2PAKETEMODUL*8];
 
//===============================================================================
//= Definition von externen Funktionen											=
//===============================================================================
 
//*******************************************************************************
//* Funktion zur Beantwortung der Anfragen der CSx zu modulspezifischen			*
//* Messwerten zur Anzeige und Verwaltung in der CSx-GUI						*
//* kanal:  Messkanalnummer														*
//*******************************************************************************
 
void mbc_cs2_index_messwerte_extern(uint8_t kanal)
{

}
 
//*******************************************************************************
//* Funktion zur Beantwortung der Anfragen der CSx zu modulspezifischen			*
//* Parametern zur Anzeige und Verwaltung in der CSx-GUI						*
//* *msg:  CAN-Nachricht														*
//*******************************************************************************	
	
void mbc_cs2_index_parameter_extern(uint8_t *msg)
{
 
}
 
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE																		+
//+ Modulspezifische CSx-GUI-Parameter											+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 
//-------------------------------------------------------------------------------


//-------------------------------------------------------------------------------