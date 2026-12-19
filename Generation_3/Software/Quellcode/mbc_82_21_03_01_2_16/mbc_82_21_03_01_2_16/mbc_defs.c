//*******************************************************************************
//* Definitionen zu den mbc-Modulen mbc82								   		*
//*******************************************************************************
//* Hier werden modulspezifische Parameter und Funktionen definiert             *
//*******************************************************************************
//* Version:			V2.11													*
//* Hardware:			20.11.01												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.h												*
//* Erstelldatum:		01.11.2020											    *
//* Aenderungen:		23.11.2021 - Anpassungen bei der Kommunikation  		*
//*                     05.02.2022 - CAN-Empfindlichkeit angepasst				*
//*						18.10.2022 - DS 18B20 adaptiert							*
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

static uint8_t    EEPROM ee_82_sw[MBC_82_L_SW];		// SW-Version GFP
static uint8_t    EEPROM ee_82_sh;					// Kurzschlusslatenzzeit

//===============================================================================
//= Definition der Funktionen													=
//===============================================================================

//*******************************************************************************
//* Parameterdaten aus dem EEPROM lesen 										*
//*******************************************************************************
//* Routine zum Lesen der modulspezifischen EEPROM-Daten						*
//*******************************************************************************

void mbc_eeprom_read_para ( void )
{
	uint8_t *ptr;
	uint8_t index;
	
	// Softwareversion des GFP/Booster

	ptr = &MBC_82_SW_1;

	for ( index = 0; index < MBC_82_L_SW; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_82_sw[index] );
	}
	
	// Wenn das Modul neu programmiert wurde dann lege Initialwert fuer die Softwareversion des GFP/Booster fest
	// und speichere sie im EEPROM

	if ( *(ptr) == 0xff )
	{
		*( ptr ) = 3;
		*( ptr + 1 ) = 81;
		
		for ( index = 0; index < MBC_82_L_SW; index++ )
		{
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_82_sw[index],*( ptr + index ));
		}
	}

	// Latenzzeit zur Kurzschlusserkennung

	while (!eeprom_is_ready());
	MBC_82_SH = (uint8_t) eeprom_read_byte ( &ee_82_sh );
	
	// Nach Neuprogrammierung setze die Kurzschlaenge auf 50 ms -> MBC_82_SH = 0
	
	if (MBC_82_SH > 100) MBC_82_SH = 0;
	
	// GUI-Array mit den modulspezifischen Daten fuellen
	
	cs2_index_ex[INDEX_2_1_EXA][INDEX_2_1_EXA_KSLAT]	= MBC_82_SH + 1;
}

//*******************************************************************************
//* Parameterdaten in das EEPROM schreiben										*
//* block: Identifier des zu schreibenden Blocks								*
//*******************************************************************************
//* Routine zum Schreiben der modulspezifischen EEPROM-Daten					*
//*******************************************************************************
	
void mbc_eeprom_write_para ( uint8_t block )
{
	uint8_t *ptr;
	uint8_t index;
	
	switch(block)
	{
		case EE_82_SW:
		
			ptr = &MBC_82_SW_1;
		
			// Softwareversion speichern
		
			for ( index = 0; index < MBC_82_L_SW; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_82_sw[index],*( ptr + index ));
			}
		
		break;
		
		case EE_82_SH:
		
			// Latenzzeit zur Kurzschlusserkennung speichern
		
			while (!eeprom_is_ready());
			eeprom_write_byte (&ee_82_sh,MBC_82_SH);
			
			// GUI-Array mit den modulspezifischen Daten fuellen
			
			cs2_index_ex[INDEX_2_1_EXA][INDEX_2_1_EXA_KSLAT] = MBC_82_SH + 1;
		
		break;
		
		default:
		
		break;
	}
}

//*******************************************************************************	
//* Parameterdaten im EEPROM loeschen											*
//*******************************************************************************
//* Routine zum Loeschen der modulspezifischen EEPROM-Daten						*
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

uint8_t can_msg_booster_stop[17]            = {0x00,0x00,0x03,0x00,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x08,0x00,0x00};
uint8_t can_msg_booster_stop_response[17]   = {0x00,0x01,0x03,0x00,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x09,0x00,0x01};
uint8_t can_msg_booster_go_response[17]     = {0x00,0x01,0x03,0x00,0x05,0x00,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0x09,0x00,0x01};
uint8_t can_msg_time[17]					= {0x00,0x16,0x03,0x00,0x08,0x00,0x00,0x18,0xff,0x00,0x00,0x00,0x00,0x00,0xaa,0x0b,0x00};
uint8_t can_msg_konfig_ok[17]				= {0x00,0x01,0x03,0x00,0x07,0x00,0x00,0x00,0x00,0x0b,0x00,0x01,0x00,0x00,0x09,0x00,0x01};
	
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
	
	can_msg_konfig_ok[D0] = MBC_CS2_GER;
	can_msg_konfig_ok[D1] = MBC_UiD_2;
	can_msg_konfig_ok[D2] = MBC_UiD_3;
	can_msg_konfig_ok[D3] = MBC_UiD_4;
	
	// Trage HASH ein
		
	can_msg_booster_stop_response[HASH_H] = can_msg[0][HASH_H];
	can_msg_booster_stop_response[HASH_L] = can_msg[0][HASH_L];
				
	can_msg_booster_go_response[HASH_H] = can_msg[0][HASH_H];
	can_msg_booster_go_response[HASH_L] = can_msg[0][HASH_L];
		
	can_msg_booster_stop[HASH_H] = can_msg[0][HASH_H];
	can_msg_booster_stop[HASH_L] = can_msg[0][HASH_L];
	
	can_msg_konfig_ok[HASH_H] = can_msg[0][HASH_H];
	can_msg_konfig_ok[HASH_L] = can_msg[0][HASH_L];
	
	can_msg_time[HASH_H] = can_msg[0][HASH_H];
	can_msg_time[HASH_L] = can_msg[0][HASH_L];
	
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
	can_msg[CAN_MSG_CS2_0x30_R][D4] = MBC_82_SW_1;
	can_msg[CAN_MSG_CS2_0x30_R][D5] = MBC_82_SW_2;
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

 uint8_t cs2_index_ex[ANZMESSWERTEMODUL+ANZKONFIGMODUL][CS2PAKETEMODUL*8] =
 {
	 // INDEX_ALLG 1.EX.1 - Erster externer Messwert - Status Booster ON/OFF

	 {
		 INDEX_1_1_EX,	// Index-Nummer 1
		 0x00,			// Potenz des Messwertes
		 0x30,			// Farbe Bereich 1	GRAU
		 0x30,			// Farbe Bereich 2	GRAU
		 0x30,			// Farbe Bereich 3	GRAU
		 0x30,			// Farbe Bereich 4	GRUEN
		 0x00,			// Nullpunkt High
		 0x00,			// Nullpunkt Low
		 0x00,			// Bereich 1 High
		 0x00,			// Bereich 1 Low
		 0x00,			// Bereich 2 High
		 0x00,			// Bereich 2 Low
		 0x00,			// Bereich 3 High
		 0x00,			// Bereich 3 Low
		 0x00,			// Bereich 4 High
		 0x01,          // Bereich 4 Low
		 'O',			// Messwertbezeichnung "O"
		 'N',			// Messwertbezeichnung "N"
		 ' ',			// Messwertbezeichnung " "
		 'T',			// Messwertbezeichnung "T"
		 'r',			// Messwertbezeichnung "r"
		 'a',			// Messwertbezeichnung "a"
		 'c',			// Messwertbezeichnung "c"
		 'k',			// Messwertbezeichnung "k"		 
		 0x00,			// Stringabschluss
		 '0',			// Bezeichnung Start   "0"
		 0x00,			// Stringabschluss
		 '1',			// Bezeichnung Ende    "1"
		 0x00,			// Stringabschluss
		 '#',			// Einheit             "#"
		 0x00,			// Stringabschluss
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00			// reserviert
	 },
	 
	 // INDEX_ALLG 1.EX.2 - Zweiter externer Messwert - Status Booster SHORT

	 {
		 INDEX_1_2_EX,	// Index-Nummer 2
		 0x00,			// Potenz des Messwertes
		 0xc0,			// Farbe Bereich 1	GRAU
		 0xc0,			// Farbe Bereich 2	GRAU
		 0xc0,			// Farbe Bereich 3	GRAU
		 0xc0,			// Farbe Bereich 4	ROT
		 0x00,			// Nullpunkt High
		 0x00,			// Nullpunkt Low
		 0x00,			// Bereich 1 High
		 0x00,			// Bereich 1 Low
		 0x00,			// Bereich 2 High
		 0x00,			// Bereich 2 Low
		 0x00,			// Bereich 3 High
		 0x00,			// Bereich 3 Low
		 0x00,			// Bereich 4 High
		 0x01,          // Bereich 4 Low
		 'K',			// Messwertbezeichnung "K"
		 'u',			// Messwertbezeichnung "u"
		 'r',			// Messwertbezeichnung "r"
		 'z',			// Messwertbezeichnung "z"
		 's',			// Messwertbezeichnung "s"
		 'c',			// Messwertbezeichnung "c"
		 'h',			// Messwertbezeichnung "h"
		 'l',			// Messwertbezeichnung "l"
		 'u',			// Messwertbezeichnung "u"
		 's',			// Messwertbezeichnung "s"
		 's',			// Messwertbezeichnung "s"
		 0x00,			// Stringabschluss
		 '0',			// Bezeichnung Start   "0"
		 0x00,			// Stringabschluss
		 '1',			// Bezeichnung Ende    "1"
		 0x00,			// Stringabschluss
		 '#',			// Einheit             "#"
		 0x00,			// Stringabschluss
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00			// reserviert
	 },
	 
	 // INDEX_CTRL 2.EX.1 - Latenzzeit Kurzschlusserkennung

	 {
		 INDEX_2_1_EX,	// Konfigkanalnummer 1 - Latenzzeit Kurzschlusserkennung
		 0x02,			// Kenner Analogwert
		 0x00,			// Unterer Wert High
		 0x01,          // Unterer Wert Low
		 0x00,          // Oberer Wert High
		 0x14,   		// Oberer Wert Low
		 0x00,			// Aktueller Wert High
		 0x00,			// Aktueller Wert Low
		 'K',  			// Auswahlbezeichnung
		 'S',  			// Auswahlbezeichnung
		 ' ',			// Auswahlbezeichnung
		 'x',			// Auswahlbezeichnung
		 ' ',			// Auswahlbezeichnung
		 '5',			// Auswahlbezeichnung
		 '0',			// Auswahlbezeichnung
		 ' ',			// Auswahlbezeichnung
		 'm',			// Auswahlbezeichnung
		 's',			// Auswahlbezeichnung
		 ':',           // Auswahlbezeichnung
		 0x00,          // Stringabschluss
		 '1',			// Bezeichnung Start
		 0x00,    		// Stringabschluss
		 '2',			// Bezeichnung Ende
		 '0',   		// Bezeichnung Ende
		 0x00,			// Stringabschluss
		 '#',			// Einheit
		 0x00,			// Stringabschluss
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00,			// reserviert
		 0x00			// reserviert
	 } 
 };
 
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
	switch(kanal)
	{
		case INDEX_1_1_EX:
 				 
			// Status "ON TRACK" formatieren und eintragen
 							
 			can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D5] = INDEX_1_1_EX;
 			can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D6] = 0;
			
			if (MBC_82_STATUS & 0b0100000)  // Entspricht ON_OK_STATUS
			{
				can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D7] = 1;
			}
			else
			{
				can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D7] = 0;
			}
 				 							
 			// Nachricht senden
							 
			 #ifdef _mbc_80_
				 mbc_ser_add(can_msg[CAN_MSG_CS2_0x00_R_8_0x0B]);
				 mbc_can_send_message(can_msg[CAN_MSG_CS2_0x00_R_8_0x0B],CAN_CS2);
			 #else
				 mbc_can_send_message(can_msg[CAN_MSG_CS2_0x00_R_8_0x0B],CAN_MBCAN);
			 #endif

		break;
		
		case INDEX_1_2_EX:

			// Status "SHORT" formatieren und eintragen

			can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D5] = INDEX_1_2_EX;
			can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D6] = 0;

			if (MBC_82_STATUS & 0b0010000)  // Entspricht OFF_SHORT_STATUS
			{
				can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D7] = 1;
			}
			else
			{
				can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D7] = 0;
			}

			// Nachricht senden

			#ifdef _mbc_80_
				mbc_ser_add(can_msg[CAN_MSG_CS2_0x00_R_8_0x0B]);
				mbc_can_send_message(can_msg[CAN_MSG_CS2_0x00_R_8_0x0B],CAN_CS2);
			#else
				mbc_can_send_message(can_msg[CAN_MSG_CS2_0x00_R_8_0x0B],CAN_MBCAN);
			#endif

		break;
	}
	
 }
 
//*******************************************************************************
//* Funktion zur Beantwortung der Anfragen der CSx zu modulspezifischen			*
//* Parametern zur Anzeige und Verwaltung in der CSx-GUI						*
//* *msg:  CAN-Nachricht														*
//*******************************************************************************	
	
 void mbc_cs2_index_parameter_extern(uint8_t *msg)
 {
 
	 uint8_t kanal = msg[D5];
	 
	 switch(kanal)
	 {
		 // Latenzzeit Kurzschlusserkennung
		 
		 case INDEX_2_1_EX:
		 
			// Dem Systemarray zuordnen und im EEPROm sichern
		 
			MBC_82_SH = msg[D7] - 1;	
			
			mbc_eeprom_write_para(EE_82_SH); 
			
			// Der CSx die Uebergabe bestaetigen
			
			can_msg_konfig_ok[D5] = INDEX_2_1_EX;

			// Bestaetigungsnachricht senden

			#ifdef _mbc_80_
				mbc_ser_add(can_msg_konfig_ok);
				mbc_can_send_message(can_msg_konfig_ok,CAN_CS2);
			#else
				mbc_can_send_message(can_msg_konfig_ok,CAN_MBCAN);
			#endif
				
		 break;
	 }
 
 }
 
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE																		+
//+ Modulspezifische CSx-GUI-Parameter											+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 
//-------------------------------------------------------------------------------