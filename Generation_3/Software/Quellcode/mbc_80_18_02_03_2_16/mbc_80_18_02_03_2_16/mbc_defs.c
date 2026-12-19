//*******************************************************************************
//* Definitionen zu den mbc-Modulen mbc80								   		*
//*******************************************************************************
//* Version:			V2.16													*
//* Hardware:			18.02.03												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.c												*
//* Erstelldatum:		03.08.2017				  								*
//* Aenderungen:		05.03.2017 - Baudraten BT und RS  						*
//*                     03.02.2018 - Neue Hardwareversion                       *
//*						29.01.2020 - CS3-Funktionalitaet als LinkS88 ergaenzt	*
//*						22.12.2020 - L88-SW-Version aenderbar                   *
//*                     15.10.2021 - Protokollverbesserungen					*
//*						16.01.2022 - Rueckmeldeprozess optimiert				*
//*						04.02.2022 - Zentralenerkennung                         *
//*                     17.10.2022 - DS18B20 integriert                         *
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_pc.h"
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

static uint8_t    EEPROM ee_bt_password[MBC_80_L_BT_PW];  // Passwort des Moduls
static uint8_t    EEPROM ee_bt_name[MBC_80_L_BT_NAME];	  // Name des Adapters
static uint8_t    EEPROM ee_l88_sw[MBC_80_L_L88_SW];	  // L88-SW-Version

//*******************************************************************************
//* Parameterdaten aus dem EEPROM lesen 									    *
//*******************************************************************************

void mbc_eeprom_read_para ( void )
{
	uint16_t index;
	uint8_t *ptr;
		
	// Password des BT-Moduls
	
	ptr = &MBC_80_BT_PW;
	
	for ( index = 0; index < MBC_80_L_BT_PW; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_bt_password[index] );
	}
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fuer das BT-Passwort fest
	// und speichere in im EEPROM
	// Ansonsten speichere den EEPROM-Inhalt in der Zeichenfolge fuer das BT-Passwort
	
	if ( *(ptr) == 0xff ) 
	{
		*( ptr ) = BT_PWD_0;
		*( ptr + 1 ) = BT_PWD_1;
		*( ptr + 2 ) = BT_PWD_2;
		*( ptr + 3 ) = BT_PWD_3;
				
		for ( index = 0; index < MBC_80_L_BT_PW; index++ )
		{
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_bt_password[index],*( ptr + index ));
		}
	}
	
	// Name des BT-Moduls
	
	ptr = &MBC_80_BT_NAME;
	
	for ( index = 0; index < MBC_80_L_BT_NAME; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_bt_name[index] );
	}
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fuer den BT-Namen fest
	// und speichere in im EEPROM
	// Ansonsten speichere den EEPROM-Inhalt in der Zeichenfolge fuer den BT-Modulnamen
	
	if ( *(ptr) == 0xff )
	{
		*( ptr ) = BT_NAME_0;
		*( ptr + 1 ) = BT_NAME_1;
		*( ptr + 2 ) = BT_NAME_2;
		*( ptr + 3 ) = BT_NAME_3;
		*( ptr + 4 ) = BT_NAME_4;
		
		for ( index = 0; index < MBC_80_L_BT_NAME; index++ )
		{
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_bt_name[index],*( ptr + index ));
		}
	}
	
	// Softwareversion des L88

	ptr = &MBC_80_L88_SW_1;

	for ( index = 0; index < MBC_80_L_L88_SW; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_l88_sw[index] );
	}

	// Wenn das Modul neu programmiert wurde dann lege Initialwert fuer die Softwareversion des L88 fest
	// und speichere sie im EEPROM

	if ( *(ptr) == 0xff )
	{
		*( ptr ) = 1;
		*( ptr + 1 ) = 1;
		
		for ( index = 0; index < MBC_80_L_L88_SW; index++ )
		{
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_l88_sw[index],*( ptr + index ));
		}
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
		case EE_BT_Passwort:
		
			ptr = &MBC_80_BT_PW;
	
			// BT-Passwort speichern
			
			for ( index = 0; index < MBC_80_L_BT_PW; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_bt_password[index],*( ptr + index ));	
			}
			
		break;
		
		case EE_BT_Name:
		
			ptr = &MBC_80_BT_NAME;
		
			// BT-Name speichern
		
			for ( index = 0; index < MBC_80_L_BT_NAME; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_bt_name[index],*( ptr + index ));
			}
		
		break;

		case EE_L88_SW:
		
			ptr = &MBC_80_L88_SW_1;
		
			// Softwareversion speichern
		
			for ( index = 0; index < MBC_80_L_L88_SW; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_l88_sw[index],*( ptr + index ));
			}
		
		break;
	
	}
	
}

//*******************************************************************************
//* Parameterdaten im EEPROM loeschen									        *
//*******************************************************************************

void mbc_eeprom_erase_para ( void )
{
	uint16_t index;

	// BT-Passwort loeschen
	
	for ( index = 0; index < MBC_80_L_BT_PW; index++ )
	{
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_bt_password[index],0xff);
	}
	
	// BT-Name loeschen
	
	for ( index = 0; index < MBC_80_L_BT_NAME; index++ )
	{
		while (!eeprom_is_ready());
		eeprom_write_byte (&ee_bt_name[index],0xff);
	}
	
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
	can_msg[CAN_MSG_CS2_0x30_R][D4] = MBC_80_L88_SW_1;
	can_msg[CAN_MSG_CS2_0x30_R][D5] = MBC_80_L88_SW_2;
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