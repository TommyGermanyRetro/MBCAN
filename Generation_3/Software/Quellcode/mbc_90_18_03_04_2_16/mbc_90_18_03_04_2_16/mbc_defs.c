//*******************************************************************************
//* Definitionen zu den mbc-Modulen mbc90								   		*
//*******************************************************************************
//* Version:			V2.16													*
//* Hardware:			04.03.2018												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.c												*
//* Erstelldatum:		03.08.2017				  								*
//* Aenderungen:		26.03.2018 - Aktualisierung auf ParaCenter 				*
//* 					29.01.2020 - Vorbereitung auf CS3-Kommunikation			*
//*						29.01.2021 - Bus 1 bis 3 Funktion						*
//*						11.07.2021 - BUS 0 Funktion								*
//*						05.02.2022 - CAN-Empfindlichlichkeit angepasst          *
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_defs.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START																		+
//+ EEPROM-Daten und Funktionen fuer modulspezifische Parameterdaten			+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von internen EEPROM-Variable										=
//===============================================================================

// static uint8_t    EEPROM xxx

static uint8_t    EEPROM ee_90_addr[2];						// Moduladresse
static uint8_t    EEPROM ee_90_timing[8];					// Integrationszeit

//*******************************************************************************
//* Parameterdaten aus dem EEPROM lesen 									    *
//*******************************************************************************

void mbc_eeprom_read_para ( void )
{
	uint16_t index;
	uint8_t *ptr;
	
	// S88Addr
	// Wenn noch keine Adresse zugewiesen wurde dann
	// setze die S88Addr auf 0x0001
	
	ptr = &MBC_90_S88_H;
	
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_90_addr[0] );
		
	while (!eeprom_is_ready());
	*( ptr + 1 ) = (uint8_t) eeprom_read_byte ( &ee_90_addr[1] );
	
	if ( *(ptr) == 0xff)
	{
		*( ptr ) = 0x00;
		*( ptr + 1 ) = 0x01;
	}
	
	// Timing
	// Wenn das Timing noch nicht zugewiesen wurde dann
	// setze alle Werte auf 1, entspricht 10 ms Integrationszeit
	
	ptr = &MBC_90_INTS88;
	
	for ( index = 0; index < MBC_90_L_INTS88; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_90_timing[index] );
		if (*( ptr + index ) == 0xff) *( ptr + index ) = 1;
	}
	
}

//*******************************************************************************
//* Parameterdaten in das EEPROM schreiben									    *
//*******************************************************************************

void mbc_eeprom_write_para ( uint8_t block )
{
	uint16_t index;
	uint8_t *ptr;
	
	switch(block)
	{
		case EE_90_S88Addr:

			// MMAddr
	
			ptr = &MBC_90_S88_H;
	
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_90_addr[0],*( ptr ));
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_90_addr[1],*( ptr + 1 ));
	
		break;
		
		case EE_90_S88Timing:

			// Integrationszeit
		
			ptr = &MBC_90_INTS88;
		
			for ( index = 0; index < MBC_90_L_INTS88; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_90_timing[index],*( ptr + index ));
			}
		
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