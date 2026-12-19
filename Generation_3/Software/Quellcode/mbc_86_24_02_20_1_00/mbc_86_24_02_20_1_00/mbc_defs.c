//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc86											*
//*******************************************************************************
//* Version:			V1.00													*
//* Hardware:			24.02.20												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			defs.c											        *
//* Erstelldatum:		31.07.2022												*
//* Aenderungen:		-/-										 				*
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

static uint8_t    EEPROM ee_86_addr[2];						// Moduladresse
static uint8_t    EEPROM ee_86_timing[16];					// Integrationszeit
static uint8_t    EEPROM ee_86_dcclok;						// DCC-Lok-Adresse

//*******************************************************************************
//* Parameterdaten aus dem EEPROM lesen 									    *
//*******************************************************************************

void mbc_eeprom_read_para ( void )
{
	uint16_t index;
	uint8_t *ptr;
	
	// -------------------------------------------------------------------------
	
	// S88Addr
	// Wenn noch keine Adresse zugewiesen wurde dann
	// setze die S88Addr auf 0x0001
	
	ptr = &MBC_86_S88_H;
	
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_86_addr[0] );
		
	while (!eeprom_is_ready());
	*( ptr + 1 ) = (uint8_t) eeprom_read_byte ( &ee_86_addr[1] );
	
	if ( *(ptr) == 0xff)
	{
		*( ptr ) = 0x00;
		*( ptr + 1 ) = 0x01;
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_86_addr[0],*( ptr ));
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_86_addr[1],*( ptr + 1 ));
	}
	
	// -------------------------------------------------------------------------
	
	// Timing
	// Wenn das Timing noch nicht zugewiesen wurde dann
	// setze alle Werte auf 1, entspricht 10 ms Integrationszeit
	
	ptr = &MBC_86_INTS88;
	
	for ( index = 0; index < MBC_86_L_INTS88; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_86_timing[index] );
		
		// Wenn das Modul neu programmiert wurde dann lege Initialwert fest
		// und speichere ihn im EEPROM
		// Startwert ist 10
		
		if (*( ptr + index ) == 0xff) 
		{
			*( ptr + index ) = 10;
			
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_86_timing[index],*( ptr + index ));
		}
	}
	
	// -------------------------------------------------------------------------
	
	// DCC-Lok-Adresse
	// Wenn noch nicht gesetzt dann setze Adresse auf 1
	
	ptr = &MBC_86_DCCLOK;
		
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_86_dcclok );
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fest
	// und speichere ihn im EEPROM
	// Startadresse ist 01
		
	if ( *(ptr) == 0xff)
	{
		*( ptr ) = 0x01;
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_86_dcclok,*( ptr ));
	}
	
	// -------------------------------------------------------------------------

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
		// Modulnummer S88-Modul
		
		case EE_86_S88Addr:

			// S88-Modul
	
			ptr = &MBC_86_S88_H;
	
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_86_addr[0],*( ptr ));
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_86_addr[1],*( ptr + 1 ));
	
		break;
		
		// Integrationszeit Eingaenge
		
		case EE_86_S88Timing:

			// Integrationszeit
		
			ptr = &MBC_86_INTS88;
		
			for ( index = 0; index < MBC_86_L_INTS88; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_86_timing[index],*( ptr + index ));
			}
		
		break;
		
		// DCC-Lok-Adresse
		
		case EE_86_LOK:

			// DCC-Lok-Addr
		
			ptr = &MBC_86_DCCLOK;
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_86_dcclok,*( ptr ));
		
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
// uint8_t can_msg_xx[13]    = {0x00,0x0C,0x03,0x00,0x06,0x00,0x00,0xC0,0x00,0x00,0x00,0x00,0x00};

uint8_t can_msg_fx[13]    = {0x00,0x0C,0x03,0x00,0x06,0x00,0x00,0xC0,0x00,0x00,0x00,0x00,0x00};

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
	can_msg_fx[HASH_H] = can_msg[0][HASH_H];
	can_msg_fx[HASH_L] = can_msg[0][HASH_L];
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