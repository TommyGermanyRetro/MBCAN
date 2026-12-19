//*******************************************************************************
//* Definitionen zu den mbc-Modulen mbc-83								   		*
//*******************************************************************************
//* Version:			V2.17													*
//* Hardware:			20.01.2018												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.c												*
//* Erstelldatum:		20.01.2018				  								*
//* Aenderungen:		01.12.2019 - mbc-92-Funktionalitaet ergaenzt			*
//*						29.01.2020 - Vorbereitung auf CS3-Kommunikation			*
//*						02.01.2021 - Rueckmeldung verbessert					*
//*                     23.11.2021 - Kommunikationsfunktionen angepasst         *
//*                     30.12.2021 - Rueckmeldung optimiert                     *
//*						05.02.2022 - CAN-Baustein Empfindlichkeit angepasst     *
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*						28.07.2024 - Dimmfunktion ueberarbeitet                 *
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_defs.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Parameter-Funktionen														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

static uint8_t    EEPROM ee_io_time[MBC_83_L_ZEIT];	 // EEPROM-Ablage Spulenzeit
static uint8_t    EEPROM ee_dimm;					 // EEPROM-Ablage Dimmer StartUp
static uint8_t    EEPROM ee_aus;					 // EEPROM-Ablage Auto-Aus
static uint8_t    EEPROM ee_rueck;					 // EEPROM-Ablage Zwangsrueckmeldung
static uint8_t    EEPROM ee_mm_addr[2];				 // EEPROM-Ablage Moduladressen
static uint8_t    EEPROM ee_mm_art;					 // EEPROM-Ablage Ausgangsart

//*******************************************************************************
//* Parameterdaten aus dem EEPROM lesen 									    *
//*******************************************************************************

void mbc_eeprom_read_para ( void )
{
	uint16_t index;
	uint8_t *ptr;
	
	// An-Zeit fuer Spulenantriebe
	// Wenn noch keine An-Zeiten zugewiesen wurden dann
	// setze die Maximalzeit auf 20 ms
	
	ptr = &MBC_83_TIO;
	
	for ( index = 0; index < MBC_83_L_ZEIT; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_io_time[index] );
		if (*( ptr + index ) == 0xff) *( ptr + index ) = 20;
	}
	
	// Dimmerstellung StartUp
	// Wenn noch kein Dimmerwert festgelegt wurde
	// dann setze diesen auf 0 = deaktiviert
		
	while (!eeprom_is_ready());
	MBC_83_DIMM = (uint8_t) eeprom_read_byte (&ee_dimm);
	if (MBC_83_DIMM == 0xff) MBC_83_DIMM = 0;

	// Art der Aktoren
	// Wenn noch keine Nutzungsart festgelegt wurde
	// dann ist der Defaultwert 0xff = deaktiviert

	while (!eeprom_is_ready());
	MBC_83_MM_ART = (uint8_t) eeprom_read_byte (&ee_mm_art);
	
	// Auto-Aus
	// Wenn noch keine Auto-Aus-Zeit vergeben wurde dann
	// setze diese auf 1s (10ms-Timer)
	
	while (!eeprom_is_ready());
	MBC_83_AUS = (uint8_t) eeprom_read_byte (&ee_aus);
	if (MBC_83_AUS == 0xff) MBC_83_AUS = 100;
	
	// Zwangsrueckmeldung
	// Wenn noch kein Rueckmeldezyklus festgelegt wurde
	// dann setze diesen auf 0 = deaktiviert
	
	while (!eeprom_is_ready());
	MBC_83_RUECK = (uint8_t) eeprom_read_byte (&ee_rueck);
	if (MBC_83_RUECK == 0xff) MBC_83_RUECK = 0;
	
	// MMAddr
	// Wenn noch keine Adresse zugewiesen wurde dann
	// setze die MMAddr auf 0x3000
	
	ptr = &MBC_83_MM_H;
	
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_mm_addr[0] );
		
	while (!eeprom_is_ready());
	*( ptr + 1 ) = (uint8_t) eeprom_read_byte ( &ee_mm_addr[1] );
	
	if ( *(ptr) == 0xff)
	{
		*( ptr ) = 0x30;
		*( ptr + 1 ) = 0x00;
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
		case EE_83_MM_TIMING:
	
			// An-Zeit fuer Spulenantriebe
	
			ptr = &MBC_83_TIO;
	
			for ( index = 0; index < MBC_83_L_ZEIT; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_io_time[index],*( ptr + index ));
			}
	
		break;

		case EE_83_MM_ART:
		
			// Nutzungsart Ausgaenge
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_mm_art,MBC_83_MM_ART);
		
		break;
	
		case EE_83_DIMM:
	
			// Dimmer-Einstellung StartUp
	
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_dimm,MBC_83_DIMM);
	
		break;
		
		case EE_83_AUS:
		
			// Auto-Aus
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_aus,MBC_83_AUS);
		
		break;

		case EE_83_RUECK:
		
			// Zwangsrueckmeldung
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_rueck,MBC_83_RUECK);
		
		break;
	
		case EE_83_MMAddr:

			// MMAddr
	
			ptr = &MBC_83_MM_H;
	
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