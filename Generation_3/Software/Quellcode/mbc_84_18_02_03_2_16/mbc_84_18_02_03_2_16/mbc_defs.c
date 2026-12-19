//*******************************************************************************
//* Definitionen zu den mbc-Modulen mbc84								   		*
//*******************************************************************************
//* Version:			V2.16													*
//* Hardware:			18.02.03											    *
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.c												*
//* Erstelldatum:		01.01.2015				  								*
//* Aenderungen:		03.07.2017 - Servowege optimiert  						*
//*						29.01.2020 - Vorbereitung auf CS3-Kommunikation			*
//*						21.12.2020 - Rueckmeldung und Start optimiert           *
//*						23.11.2021 - Kommunikationsfunktionen angepasst         *
//*						02.01.2022 - Rueckmeldung auf LinkS88 ausgelagert       *
//*						05.02.2022 - CAN-Empfindlichkeit eingestellt			*
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_defs.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Parameter-Funktionen														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

static uint8_t    EEPROM ee_84_aktor;				 // Aktorstellung
static uint8_t    EEPROM ee_84_mm_addr[2];			 // Moduladressen
static uint8_t    EEPROM ee_84_rueck;				 // EEPROM-Ablage Zwangsrueckmeldung
static uint8_t    EEPROM ee_84_svmax[MBC_84_L_SVMAX];// Servoanschlaege
static uint8_t    EEPROM ee_84_svweg[MBC_84_L_SVWEG];// Servowege

//*******************************************************************************
//* Parameterdaten aus dem EEPROM lesen 									    *
//*******************************************************************************

void mbc_eeprom_read_para ( void )
{
	uint16_t index;
	uint8_t *ptr;
	
	// Servoanschlaege
	// Wenn die Anschlaege noch nicht zugewiesen wurde dann
	// setze die Endanschlaege auf die Mittelstellung des Servos
	
	ptr = &MBC_84_SVMAX;
	
	for ( index = 0; index < MBC_84_L_SVMAX; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_84_svmax[index] );
		if (*( ptr + index ) == 0xff) *( ptr + index ) = 0;
	}
	
	// Aktor-Stellung
	// Wenn die Stellung noch nicht zugewiesen wurde dann
	// setze die Stellung auf rechts
		
	while (!eeprom_is_ready());
	MBC_84_MM = (uint8_t) eeprom_read_byte (&ee_84_aktor);
	if (MBC_84_MM == 0xff)  MBC_84_MM = 0;
	
	for (uint8_t servo = 0; servo < 4; servo++)
	{
		if ( ( ( MBC_84_MM & ( 0x03 << (servo * 2) ) ) >> (servo * 2) ) == 0x00 ) MBC_84_MM |= ( 0x01 << (servo * 2) );
	}
	
	mbc_eeprom_write_para(EE_84_AKTOR);
	
	// MMAddr
	// Wenn noch keine Adresse zugewiesen wurde dann
	// setze die MMAddr auf 0x33fc
	
	ptr = &MBC_84_MM_H;
	
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_84_mm_addr[0] );
		
	while (!eeprom_is_ready());
	*( ptr + 1 ) = (uint8_t) eeprom_read_byte ( &ee_84_mm_addr[1] );
	
	if ( *(ptr) == 0xff)
	{
		*( ptr ) = 0x30;
		*( ptr + 1 ) = 0x00;
	}
	
	// Zwangsrueckmeldung
	// Wenn noch kein Rueckmeldezyklus festgelegt wurde
	// dann setze diesen auf 0 = deaktiviert
	
	while (!eeprom_is_ready());
	MBC_84_RUECK = (uint8_t) eeprom_read_byte (&ee_84_rueck);
	if (MBC_84_RUECK == 0xff) MBC_84_RUECK = 0;
	
	// Servowegdiagramme
	// Wenn der Servoweg noch nicht zugewiesen wurde dann
	// setze alle Werte auf 0
	
	ptr = &MBC_84_SVWEG;
	
	for ( index = 0; index < MBC_84_L_SVWEG; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_84_svweg[index] );
		if (*( ptr + index ) == 0xff) *( ptr + index ) = 0;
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
		case EE_84_SERVOSMAX:

			// Servoanschlaege

			ptr = &MBC_84_SVMAX;

			for ( index = 0; index < MBC_84_L_SVMAX; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_84_svmax[index],*( ptr + index ));
			}

		break;
	
		case EE_84_AKTOR:
	
			// Aktor-Stellung
	
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_84_aktor,MBC_84_MM);
	
		break;
	
		case EE_84_MMAddr:

			// MMAddr
	
			ptr = &MBC_84_MM_H;
	
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_84_mm_addr[0],*( ptr ));
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_84_mm_addr[1],*( ptr + 1 ));
	
		break;
		
		case EE_84_RUECK:
		
			// Zwangsrueckmeldung
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_84_rueck,MBC_84_RUECK);
		
		break;
		
		case EE_84_SERVOSWEG:

			// Servowegdiagramm
		
			ptr = &MBC_84_SVWEG;
		
			for ( index = 0; index < MBC_84_L_SVWEG; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_84_svweg[index],*( ptr + index ));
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
