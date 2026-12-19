//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc85											*
//*******************************************************************************
//* Version:			V1.00													*
//* Hardware:			31.07.2022												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			defs.c											        *
//* Erstelldatum:		31.07.2022												*
//* Aenderungen:		-/-										 				*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_defs.h"
#include "mbc_drehscheibe.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START																		+
//+ EEPROM-Daten und Funktionen fuer modulspezifische Parameterdaten			+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von internen EEPROM-Variable										=
//===============================================================================

// static uint8_t    EEPROM xxx

static uint8_t    EEPROM ee_85_addr[2];						// Moduladresse
static uint8_t    EEPROM ee_85_timing[16];					// Integrationszeit
static uint8_t    EEPROM ee_85_mmlok;						// MM-Lok-Adresse
static uint8_t    EEPROM ee_85_mmlok_g;						// MM-Lok-Geschwindigkeit
static uint8_t    EEPROM ee_85_pos;							// Drehscheibenposition
static uint8_t    EEPROM ee_85_offset[2];					// Offset Magnetwinkel
static uint8_t    EEPROM ee_85_winkel[32];					// Zielwinkel
static uint8_t    EEPROM ee_85_istgleis[2];					// Gleis vorhanden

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
	
	ptr = &MBC_85_S88_H;
	
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_85_addr[0] );
		
	while (!eeprom_is_ready());
	*( ptr + 1 ) = (uint8_t) eeprom_read_byte ( &ee_85_addr[1] );
	
	if ( *(ptr) == 0xff)
	{
		*( ptr ) = 0x00;
		*( ptr + 1 ) = 0x01;
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_85_addr[0],*( ptr ));
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_85_addr[1],*( ptr + 1 ));
	}
	
	// -------------------------------------------------------------------------
	
	// Timing
	// Wenn das Timing noch nicht zugewiesen wurde dann
	// setze alle Werte auf 1, entspricht 10 ms Integrationszeit
	
	ptr = &MBC_85_INTS88;
	
	for ( index = 0; index < MBC_85_L_INTS88; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_85_timing[index] );
		
		// Wenn das Modul neu programmiert wurde dann lege Initialwert fest
		// und speichere ihn im EEPROM
		// Startwert ist 1
		
		if (*( ptr + index ) == 0xff) 
		{
			*( ptr + index ) = 1;
			
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_85_timing[index],*( ptr + index ));
		}
	}
	
	// -------------------------------------------------------------------------
	
	// MM-Lok-Adresse
	// Wenn noch nicht gesetzt dann setze Adresse auf 80
	
	ptr = &MBC_85_MMLOK;
		
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_85_mmlok );
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fest
	// und speichere ihn im EEPROM
	// Startadresse ist 00
		
	if ( *(ptr) == 0xff)
	{
		*( ptr ) = 0x00;
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_85_mmlok,*( ptr ));
	}
	
	// -------------------------------------------------------------------------
	
	// MM-Lok-Geschwindigkeit
	// Wenn noch nicht gesetzt dann setze auf Stand
	
	ptr = &MBC_85_MMLOK_G;
	
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_85_mmlok_g );
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fest
	// und speichere ihn im EEPROM
	// Maximale Geschwindigkeit ist 0x96
	
	if ( *(ptr) == 0xff)
	{
		*( ptr ) = 0x96;
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_85_mmlok_g,*( ptr ));
	}
	
	// -------------------------------------------------------------------------
	
	// Angabe zur Drehscheibenposition
		
	ptr = &MBC_85_POS;
		
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_85_pos );
		
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fest
	// und speichere ihn im EEPROM
	// Startposition ist 1
		
	if ( *(ptr) == 0xff )
	{
		*(ptr) = 1;
			
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_85_pos,*( ptr ));
	}
	
	// -------------------------------------------------------------------------
	
	// Angabe zum Offset der Magnetposition
	
	ptr = &MBC_85_OFFSET_H;
	
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_85_offset[0] );

	while (!eeprom_is_ready());
	*( ptr + 1 ) = (uint8_t) eeprom_read_byte ( &ee_85_offset[1] );
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fest
	// und speichere ihn im EEPROM
	// Startposition ist 1

	if ( *(ptr) == 0xff)
	{
		*( ptr ) = 0x00;
		*( ptr + 1 ) = 0x00;
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_85_offset[0],*( ptr ));
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_85_offset[1],*( ptr + 1 ));
	}
	
	// -------------------------------------------------------------------------
	
	// Zielwinkel
	// Wenn Zielwinkel noch nicht zugewiesen wurden dann
	// setze Werte auf #define-Werte
	
	ptr = &MBC_85_ANG;
	
	for ( index = 0; index < MBC_85_L_ANG; index+=2 )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_85_winkel[index] );
		
		while (!eeprom_is_ready());
		*( ptr + index + 1 ) = (uint8_t) eeprom_read_byte ( &ee_85_winkel[index+1] );
	}
	
	// -------------------------------------------------------------------------
	
	// Angabe zu vorhandenen Gleisen
	
	ptr = &MBC_85_ISTGLEIS_H;
	
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_85_istgleis[0] );

	while (!eeprom_is_ready());
	*( ptr + 1 ) = (uint8_t) eeprom_read_byte ( &ee_85_istgleis[1] );
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fest
	// und speichere ihn im EEPROM
	// Initial sind alle 10 Gleise befahrbar

	if ( *(ptr) == 0xff )
	{
		*( ptr ) = 0x7f;
		*( ptr + 1 ) = 0xa1;
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_85_istgleis[0],*( ptr ));
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_85_istgleis[1],*( ptr + 1 ));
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
		
		case EE_85_S88Addr:

			// S88-Modul
	
			ptr = &MBC_85_S88_H;
	
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_85_addr[0],*( ptr ));
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_85_addr[1],*( ptr + 1 ));
	
		break;
		
		// Integrationszeit Eingaenge
		
		case EE_85_S88Timing:

			// Integrationszeit
		
			ptr = &MBC_85_INTS88;
		
			for ( index = 0; index < MBC_85_L_INTS88; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_85_timing[index],*( ptr + index ));
			}
		
		break;
		
		// MM-Lok-Adresse
		
		case EE_85_MM_LOK:

			// MM-Lok-Addr
		
			ptr = &MBC_85_MMLOK;
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_85_mmlok,*( ptr ));
		
		break;
		
		// MM-Lok-Geschwindigkeit
		
		case EE_85_MM_LOK_G:

			// MM-Lok-Geschwindigkeit
		
			ptr = &MBC_85_MMLOK_G;
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_85_mmlok_g,*( ptr ));
		
		break;
		
		// Angabe zur Drehscheibenposition
		
		case EE_85_POS:
		
			ptr = &MBC_85_POS;
		
			// Angabe zur Zentrale speichern
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_85_pos,*( ptr ));
		
		break;
		
		// Angabe zum Magnetoffset
		
		case EE_85_OFFSET:
		
			ptr = &MBC_85_OFFSET_H;
		
			// Angabe zum Offset speichern 
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_85_offset[0],*( ptr ));
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_85_offset[1],*( ptr + 1 ));
		
		break;
		
		// Angabe zu den Zielwinkeln
		
		case EE_85_WINKEL:
		
			ptr = &MBC_85_ANG;
		
			// Angabe zu den Zielwinkel speichern
			
			for (index = 0; index < 32 ; index++)
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_85_winkel[index],*( ptr + index ));
			}
			
		break;
		
		// Angabe ob Gleis vorhanden
				
		case EE_85_ISTGLEIS:
				
			ptr = &MBC_85_ISTGLEIS_H;
				
			// Angabe zum Offset speichern
				
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_85_istgleis[0],*( ptr ));
				
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_85_istgleis[1],*( ptr + 1 ));
			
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