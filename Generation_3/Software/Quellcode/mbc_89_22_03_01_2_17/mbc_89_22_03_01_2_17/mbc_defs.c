//*******************************************************************************
//* Definitionen zu den mbc-Modulen mbc-89								   		*
//*******************************************************************************
//* Version:			V2.17													*
//* Hardware:			22.03.01												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			defs.c													*
//* Erstelldatum:		02.04.2018				  								*
//* Aenderungen:		09.11.2021 - Neue Hardwareversion						*
//*                     20.08.2022 - Korrektur I2C-Kommunikation				*
//*						04.09.2022 - Veraenderbare I2C-Frequenz eingefuegt		*
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*                     01.01.2027 - Decoder 80 am Gleis korrigiert             *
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

static uint8_t    EEPROM ee_6021_sw[MBC_89_L_6021_SW];		// L88-SW-Version
static uint8_t    EEPROM ee_MM_DCC[MBC_89_L_MAGNET];		// Protokoll Magnetartikel
static uint8_t    EEPROM ee_ZENTRALE;						// Angabe zur Zentrale
static uint8_t    EEPROM ee_BASIS;							// Angabe zur Basis x von 4
static uint8_t    EEPROM ee_I2C;							// Angabe zur I2C-Frequenz

//*******************************************************************************
//* Parameterdaten aus dem EEPROM lesen 									    *
//*******************************************************************************

void mbc_eeprom_read_para ( void )
{
	uint16_t index;
	uint8_t *ptr;
	
	// Softwareversion des L88

	ptr = &MBC_89_6021_SW_1;

	for ( index = 0; index < MBC_89_L_6021_SW; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_6021_sw[index] );
	}
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fuer die Softwareversion des L88 fest
	// und speichere sie im EEPROM

	if ( *(ptr) == 0xff )
	{
		*( ptr ) = 1;
		*( ptr + 1 ) = 0;
		
		for ( index = 0; index < MBC_89_L_6021_SW; index++ )
		{
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_6021_sw[index],*( ptr + index ));
		}
	}
	
	// Protokollversion MM/DCC fuer Keyboard

	ptr = &MBC_89_MAGNET;

	for ( index = 0; index < MBC_89_L_MAGNET; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_MM_DCC[index] );
	}
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwerte MM fuer das Protokoll
	// und speichere sie im EEPROM

	if ( *(ptr) == 0xff )
	{
		for ( index = 0; index < MBC_89_L_MAGNET; index++ )
		{
			*( ptr + index ) = 0;
			
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_MM_DCC[index],*( ptr + index ));
		}
	}
	
	// Angabe zur Zentrale
	
	ptr = &MBC_89_ZENTRALE;
	
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_ZENTRALE );
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fest
	// und speichere ihn im EEPROM
	
	if ( *(ptr) == 0xff ) 
	{
		*(ptr) = 0;
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_ZENTRALE,*( ptr ));
	}
	
	// Angabe zur Basis x von 4
	
	ptr = &MBC_89_BASIS;
	
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_BASIS );
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fest
	// und speichere ihn im EEPROM
	
	if ( *(ptr) == 0xff )
	{
		*(ptr) = 1;
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_BASIS,*( ptr ));
	}
	
	// Angabe zur I2C-Frequenz
	
	ptr = &MBC_89_I2C;
	
	while (!eeprom_is_ready());
	*( ptr ) = (uint8_t) eeprom_read_byte ( &ee_I2C );
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fest
	// und speichere ihn im EEPROM
	
	if ( *(ptr) == 0xff )
	{
		*(ptr) = 40;
		
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_I2C,*( ptr ));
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

		// Softwareversion des L88

		case EE_6021_SW:
	
			ptr = &MBC_89_6021_SW_1;
	
			// Softwareversion speichern
	
			for ( index = 0; index < MBC_89_L_6021_SW; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_6021_sw[index],*( ptr + index ));
			}
	
			// Aktualisiere die SW-Version in den CSx-Nachrichten zur Geraetekennung
	
			mbc_interface_sw_init_extern();
	
		break;
		
		// Protokollversion MM/DCC fuer Keyboard
		
		case EE_MM_DCC:
		
			ptr = &MBC_89_MAGNET;
		
			// Protokollversion speichern
		
			for ( index = 0; index < MBC_89_L_MAGNET; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_MM_DCC[index],*( ptr + index ));
			}
	
		break;
		
		// Angabe zur Zentrale
		
		case EE_ZENTRALE:
		
			ptr = &MBC_89_ZENTRALE;
		
			// Angabe zur Zentrale speichern
			
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_ZENTRALE,*( ptr ));
			
		break;
		
		// Angabe zur Basis x von 4
		
		case EE_BASIS:
		
			ptr = &MBC_89_BASIS;
		
			// Angabe zur Zentrale speichern
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_BASIS,*( ptr ));
		
		break;
		
		// Angabe zur I2C-Frequenz
		
		case EE_I2C:
		
			ptr = &MBC_89_I2C;
		
			// Angabe zur Zentrale speichern
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_I2C,*( ptr ));
		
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

// PRIO,CAN_ID,HASH_H,HASH_L,DLC,D0,D1,D2,D3,D4,D5,D6,D7

uint8_t can_msg_booster_stop[13]            = {0x00,0x00,0x03,0x00,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
uint8_t can_msg_booster_stop_response[13]   = {0x00,0x01,0x03,0x00,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
uint8_t can_msg_booster_go[13]              = {0x00,0x00,0x03,0x00,0x05,0x00,0x00,0x00,0x00,0x01,0x00,0x00,0x00};
uint8_t can_msg_booster_go_response[13]     = {0x00,0x01,0x03,0x00,0x05,0x00,0x00,0x00,0x00,0x01,0x00,0x00,0x00};
	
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
	// Trage GUiD ein
	
	can_msg_booster_stop_response[D0] = MBC_CS2_GER;
	can_msg_booster_stop_response[D1] = MBC_UiD_2;
	can_msg_booster_stop_response[D2] = MBC_UiD_3;
	can_msg_booster_stop_response[D3] = MBC_UiD_4;
	
	can_msg_booster_go_response[D0] = MBC_CS2_GER;
	can_msg_booster_go_response[D1] = MBC_UiD_2;
	can_msg_booster_go_response[D2] = MBC_UiD_3;
	can_msg_booster_go_response[D3] = MBC_UiD_4;
	
	// Trage HASH ein
	
	can_msg_booster_stop_response[HASH_H] = can_msg[0][HASH_H];
	can_msg_booster_stop_response[HASH_L] = can_msg[0][HASH_L];
	
	can_msg_booster_go_response[HASH_H] = can_msg[0][HASH_H];
	can_msg_booster_go_response[HASH_L] = can_msg[0][HASH_L];
	
	can_msg_booster_stop[HASH_H] = can_msg[0][HASH_H];
	can_msg_booster_stop[HASH_L] = can_msg[0][HASH_L];
	
	can_msg_booster_go[HASH_H] = can_msg[0][HASH_H];
	can_msg_booster_go[HASH_L] = can_msg[0][HASH_L];
	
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
	can_msg[CAN_MSG_CS2_0x30_R][D4] = MBC_89_6021_SW_1;
	can_msg[CAN_MSG_CS2_0x30_R][D5] = MBC_89_6021_SW_2;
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
