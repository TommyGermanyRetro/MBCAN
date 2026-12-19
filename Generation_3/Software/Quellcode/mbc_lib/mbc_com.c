//*******************************************************************************
//* PC-/CS2-Kommunikations-Funktionen											*
//* fuer Interface beim ATMega644-Controller fuer MBCAN		       				*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_com.c												*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		02.02.2017 - CS2-Kenner-Nachricht ergaenzt				*
//*						02.08.2017 - Upgrade-Funktion implementiert				*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_com.h"
#include "mbc_utils.h"

//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von Variablen												    =
//===============================================================================

config_t com;

uint8_t can_msg[CAN_MSG_ANZAHL][CAN_MSG_LAENGE] =
{
	// PRIO,CAN_ID,HASH_H,HASH_L,DLC,D0,D1,D2,D3,D4,D5,D6,D7 
	
	// CAN_MSG_UV = 0x00
	// Ein-/Ausgabenachricht universal
	   {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},	
	// CAN_MSG_INFO = 0x01	
	// Infoblock				
	   {0x00,CAN_ID_ZUBEHOER_SCHALTEN,0x03,0x00,0x08,0x00,0x00,CAN_LOCID_MBCAN,MD_NEU_DATA,0x00,0x00,0x00,0x00},
	// CAN_MSG_ACK_MODUL = 0x02
	// Bestaetigung Modul					
	   {0x00,CAN_ID_ZUBEHOER_SCHALTEN,0x03,0x00,0x08,0x00,0x00,CAN_LOCID_MBCAN,MD_ALIVE,0x00,0x00,0x00,0x00},
	// CAN_MSG_ACK_IOREQUEST = 0x03	
	// Bestaetigung Refresh		
	   {0x00,CAN_ID_ZUBEHOER_SCHALTEN,0x03,0x00,0x08,0x00,0x00,CAN_LOCID_MBCAN,MD_ARRAY,0x00,0x00,0x00,0x00},
	// CAN_MSG_ACK_IOACT = 0x04
	// Bestaetigung Datentransfer		
	   {0x00,CAN_ID_ZUBEHOER_SCHALTEN,0x03,0x00,0x08,0x00,0x00,CAN_LOCID_MBCAN,MD_ARRAY_DATA,0x00,0x00,0x00,0x00},
	// CAN_MSG_ACK_UPREQUEST = 0x05
	// Bestaetigung Refresh
	   {0x00,CAN_ID_ZUBEHOER_SCHALTEN,0x03,0x00,0x08,0x00,0x00,CAN_LOCID_MBCAN,MD_UPGRADE,0x00,0x00,0x00,0x00},
	// CAN_MSG_ACK_IOACT = 0x06
	// Bestaetigung Datentransfer
	   {0x00,CAN_ID_ZUBEHOER_SCHALTEN,0x03,0x00,0x08,0x00,0x00,CAN_LOCID_MBCAN,MD_UPGRADE_DATA,0x00,0x00,0x00,0x00},
	// CAN_MSG_S88 = 0x07
	// Kontaktmeldung S88
	   {0x00,CAN_ID_ZUBEHOER_SCHALTEN,0x03,0x00,0x08,0x00,0x00,CAN_LOCID_MBCAN,MD_S88,0x00,0x00,0x00,0x00},
	// CAN_MSG_ZYKLUS = 0x08
	// Aufforderung zur Stellungsrueckmeldung an die Schaltdecoder
	   {0x00,CAN_ID_ZUBEHOER_SCHALTEN,0x03,0x00,0x08,0x00,0x00,CAN_LOCID_MBCAN,MD_ZYKLUS,0x00,0x00,0x00,0x00},
	// CAN_MSG_CS2_0x00_5_0x0C = 0x09
	// Geraetekennung
	   {0x00,CAN_ID_SYSTEM_BEFEHLE,0x03,0x00,0x05,0x00,0x00,0x00,0x00,CAN_ID_SYSTEM_BEFEHLE_SUB_KN,0x00,0x00,0x00},
	// CAN_MSG_CS2_0x00_R_7_0x0C = 0x0A
	// Geraetekennung Antwort
	   {0x00,CAN_ID_SYSTEM_BEFEHLE_RESPONSE,0x03,0x00,0x07,0x00,0x00,0x00,0x00,CAN_ID_SYSTEM_BEFEHLE_SUB_KN,0x00,0x00,0x00},
	// CAN_MSG_CS2_0x00_R_8_0x0B = 0x0B
	// Messwerte an CS2
	   {0x00,CAN_ID_SYSTEM_BEFEHLE_RESPONSE,0x03,0x00,0x08,0x00,0x00,0x00,0x00,CAN_ID_SYSTEM_BEFEHLE_SUB_MW,0x00,0x00,0x00},	
	// CAN_MSG_CS2_0x00_R_7_0x0B = 0x0C
	// True/False Konfigwert
	   {0x00,CAN_ID_SYSTEM_BEFEHLE_RESPONSE,0x03,0x00,0x07,0x00,0x00,0x00,0x00,CAN_ID_SYSTEM_BEFEHLE_SUB_MW,0x00,0x01,0x00},
	// CAN_MSG_CS2_0x16 = 0x0D
	// Schaltbefehl an die CS2
	   {0x00,CAN_ID_ZUBEHOER_SCHALTEN,0x03,0x00,0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
	// CAN_MSG_CS2_0x22_R = 0x0E
	// S88 an CS2
	   {0x00,CAN_ID_S88_EVENT_RESPONSE,0x03,0x00,0x08,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
	// CAN_MSG_CS2_0x30_R = 0x0F
	// Alive an CS2
	   {0x00,CAN_ID_PING_RESPONSE,0x03,0x00,0x08,0x00,0x00,0x00,0x00,0x00,0x00,0xaa,0xaa},
	// CAN_MSG_CS2_0x3A_R_8 = 0x10
	// Konfigdaten an CS2			
	   {0x00,CAN_ID_KONFIG_RESPONSE,0x03,0x00,0x08,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
	// CAN_MSG_CS2_0x3A_R_6 = 0x11
	// Acknowledge Konfigdaten an CS2
	   {0x00,CAN_ID_KONFIG_RESPONSE,0x03,0x00,0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}
};

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ CS2-Verbindung Messwerte und Konfigurationen vorbereiten	                +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

uint8_t cs2_index[ANZMESSWERTE+ANZKONFIG+1][CS2PAKETE*8] =
{
	// INDEX 0 - Allgemeine Angaben zum angeschlossenen Geraet
	
	{	ANZMWGESAMT,	// Anzahl Messwertkanaele gesamt
		ANZKONFGESAMT,	// Anzahl Konfigurationskanaele gesamt
		0x00,			// Frei
		0x00,			// Frei
		0x00,			// Seriennummer 4 (Prog-Eintrag)
		0x00,			// Seriennummer 3 (Prog-Eintrag)
		0x00,			// Seriennummer 2 (Prog-Eintrag)
		0x00,    		// Seriennummer 1 (Prog-Eintrag)
		'M',			// "M"
		'B',			// "B"
		'C',			// "C"
		0x00,			// Artikelnummer 4 (Prog-Eintrag)
		0x00,			// Artikelnummer 3 (Prog-Eintrag)
		0x00, 			// Artikrlnummer 2 (Prog-Eintrag)
		0x00, 			// Artikelnummer 1 (Prog-Eintrag)
		' ',       		// " "
		'M',			// "M"
		'B',			// "B"
		'C',			// "C"
		'A',			// "A"
		'N',			// "N"
		' ',			// " "
		'm',			// "m"
		'b',			// "b"
		'c',			// "c"
		'-',			// "-"
		0x00,			// Modultyp 10er (Prog-Eintrag)
		0x00,			// Modultyp 1er (Prog-Eintrag)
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
		0x00			// reserviert
	},
	
	// INDEX_ALLG 1.1 - Erster Messwert - Spannungsangabe

	{
		INDEX_1_1,		// Index-Nummer 1
		0x00,			// Potenz des Messwertes
		0xc0,			// Farbe Bereich 1	ROT
		0x08,			// Farbe Bereich 2	GELB
		0x30,			// Farbe Bereich 3	GRUEN
		0xc0,			// Farbe Bereich 4	ROT
		0x00,			// Nullpunkt High	10.00 V
		0x00,			// Nullpunkt Low
		0x01,			// Bereich 1 High	18.00 V
		0x90,			// Bereich 1 Low
		0x01,			// Bereich 2 High	19.00 V
		0xc2,			// Bereich 2 Low
		0x02,			// Bereich 3 High	24.00 V
		0xbc,			// Bereich 3 Low
		0x03,			// Bereich 4 High	27.00 V
		0x52,           // Bereich 4 Low
		'V',			// Messwertbezeichnung "V"
		'O',			// Messwertbezeichnung "O"
		'L',			// Messwertbezeichnung "L"
		'T',			// Messwertbezeichnung "T"
		0x00,			// Stringabschluss
		'1',			// Bezeichnung Start   "1"
		'0',			// Bezeichnung Start   "0"
		'.',			// Bezeichnung Start   "."
		'0',			// Bezeichnung Start   "0"
		'0',			// Bezeichnung Start   "0"
		0x00,			// Stringabschluss
		'2',			// Bezeichnung Ende    "2"
		'7',			// Bezeichnung Ende    "7"
		'.',			// Bezeichnung Ende    "."
		'0',			// Bezeichnung Ende    "0"
		'0',			// Bezeichnung Ende    "0"
		0x00,			// Stringabschluss
		'V',			// Einheit             "V"
		0x00,			// Stringabschluss
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00			// reserviert
	},
	
	// INDEX_ALLG 1.2 - Zweiter Messwert - Temperaturangabe
	
	{
		INDEX_1_2,		// Index-Nummer 2
		0x00,			// Potenz des Messwertes
		0x0c,			// Farbe Bereich 1	BLAU
		0x08,			// Farbe Bereich 2	GELB
		0xf0,           // Farbe Bereich 3	ORANGE
		0xc0,			// Farbe Bereich 4	ROT
		0x00,			// Nullpunkt High	0.0 C
		0x00,			// Nullpunkt Low
		0x00,			// Bereich 1 High	50.0 C
		0x7D,			// Bereich 1 Low
		0x00,			// Bereich 2 High	60.0 C
		0x96,			// Bereich 2 Low
		0x00,			// Bereich 3 High	70.0 C
		0xaf,			// Bereich 3 Low
		0x00,			// Bereich 4 High	80.0 C
		0xc8,           // Bereich 4 Low
		'T',			// Messwertbezeichnung "T"
		'E',			// Messwertbezeichnung "e"
		'M',			// Messwertbezeichnung "m"
		'P',    		// Messwertbezeichnung "p"
		0x00,			// Stringabschluss
		'0',			// Bezeichnung Start   "0"
		'.',			// Bezeichnung Start   "."
		'0',			// Bezeichnung Start   "0"
		0x00,			// Stringabschluss
		'8',			// Bezeichnung Ende    "8"
		'0',			// Bezeichnung Ende    "0"
		'.',			// Bezeichnung Ende    "."
		'0',			// Bezeichnung Ende    "0"
		0x00,			// Stringabschluss
		'C',			// Bezeichnung Ende    "C"
		0x00,			// Stringabschluss
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00			// reserviert
	},
	
	// INDEX_CTRL 2.1 - Seriennummer aus dem Dallas-Chip

	{
		INDEX_2_1_IN,	// Konfigkanalnummer 1 - Seriennummer
		0x01,			// Kenner Auswahlliste = diskret
		0x01,			// Anzahl der Auswahlpunkte
		0x00,          	// default = Wert 1
		0x00,           // reserviert
		0x00,   		// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		'S',  			// Auswahlbezeichnung "S"
		'/',  			// Auswahlbezeichnung "/"
		'N',			// Auswahlbezeichnung "N"
		':',            // Auswahlbezeichnung ":"
		0x00,           // Stringabschluss
		'0',            // Bezeichnung Ende   "0"
		'x',            // Bezeichnung Ende   "x"
		0x00,           // Prog-Eintrag
		0x00,           // Prog-Eintrag
		0x00,           // Prog-Eintrag
		0x00,			// Prog-Eintrag
		0x00,    		// Prog-Eintrag
		0x00,           // Prog-Eintrag
		0x00,   		// Prog-Eintrag
		0x00,			// Prog-Eintrag
		0x00,			// Prog-Eintrag
		0x00,			// Prog-Eintrag
		0x00,			// Prog-Eintrag
		0x00,			// Prog-Eintrag
		0x00,			// Prog-Eintrag
		0x00,			// Prog-Eintrag
		0x00,			// Prog-Eintrag
		0x00,			// Prog-Eintrag
		0x00,			// Stringabschluss
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00			// reserviert
	},
	
	// INDEX_CTRL 2.2 - GUiD

	{
		INDEX_2_2_IN,	// Konfigkanalnummer 2
		0x01,			// Kenner Auswahlliste = diskret
		0x01,			// Anzahl der Auswahlpunkte
		0x00,          	// default = Wert 1
		0x00,           // reserviert
		0x00,   		// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		'G',  			// Auswahlbezeichnung "G"
		'U',  			// Auswahlbezeichnung "U"
		'i',			// Auswahlbezeichnung "i"
		'D',			// Auswahlbezeichnung "D"
		':',            // Auswahlbezeichnung ":"
		0x00,           // Stringabschluss
		'#',			// "#"
		0x00,           // Prog-Eintrag
		'-',            // "-"
		0x00,           // Prog-Eintrag
		0x00,           // Prog-Eintrag
		'-',            // "-"
		'0',	 		// "0"
		'x',    		// "x"
		0x00,           // Prog-Eintrag
		0x00,   		// Prog-Eintrag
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
		0x00,			// reserviert
		0x00,			// reserviert
		0x00			// reserviert
	},
	
	// INDEX_CTRL 2.3 - Firmware

	{
		INDEX_2_3_IN,	// Konfigkanalnummer 3
		0x01,			// Kenner Auswahlliste = diskret
		0x01,			// Anzahl der Auswahlpunkte
		0x00,          	// default = Wert 1
		0x00,           // reserviert
		0x00,   		// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		'F',  			// Auswahlbezeichnung "F"
		'W',  			// Auswahlbezeichnung "W"
		':',			// Auswahlbezeichnung ":"
		0x00,           // Stringabschluss
		'#',			// "#"
		0x00,           // Prog-Eintrag
		'.',           // "."
		0x00,           // Prog-Eintrag
		0x00,           // Prog-Eintrag
		0x00,           // Stringabschluss
		0x00,			// reserviert
		0x00,    		// reserviert
		0x00,           // reserviert
		0x00,   		// reserviert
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
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00			// reserviert
},

	// INDEX_CTRL 2.4 - Hardware

	{
		INDEX_2_4_IN,	// Konfigkanalnummer 4
		0x01,			// Kenner Auswahlliste = diskret
		0x01,			// Anzahl der Auswahlpunkte
		0x00,          	// default = Wert 1
		0x00,           // reserviert
		0x00,   		// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		'H',  			// Auswahlbezeichnung
		'W',  			// Auswahlbezeichnung
		':',			// Auswahlbezeichnung
		0x00,           // Stringabschluss
		'#',			// "#"
		0x00,           // Prog-Eintrag
		0x00,           // Prog-Eintrag
		'.',            // "."
		0x00,           // Prog-Eintrag
		0x00,           // Prog-Eintrag
		'.',			// "."
		0x00,    		// Prog-Eintrag
		0x00,           // Prog-Eintrag
		0x00,   		// Stringabschluss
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
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00,			// reserviert
		0x00			// reserviert
	}
};

// Array mit den Infos zum jeweils abzurufenden Parameterarray intern oder extern
// intern = cs2_index
// extern = cs2_index_ex

uint8_t cs2_index_array[MARK4][2];

//===============================================================================
//= Deklaration von internen Funktionen										    =
//===============================================================================

static void mbc_interface_send_message( uint8_t *msg );
static void mbc_interface_guid_init( void );
static void mbc_interface_hash_init( void );
static void mbc_interface_cs2_index_array_init( void );
static void mbc_modul_blank( void );
static void mbc_modul_flags_reset ( void );

//===============================================================================
//= Definition von internen Funktionen										    =
//===============================================================================

//*******************************************************************************
//* Loesche alle Flags															*
//*******************************************************************************

static void mbc_modul_flags_reset ( void )
{
	com.init.f_init = 0;			
	com.init.f_new = 0;	
	com.init.step = 0;
	com.init.sysindex = 0;
	com.init.f_startup = 0;
	com.cs.f_auto = 0;	
	com.cs.f_init = 0;
	com.cs.f_startup = 1;
	com.cs.f_s88_startup = 0;
	com.cs.f_connect = 0;
	com.cs.f_cs_mbcan = 0;
	com.cs.f_auto_rec = 0;
	com.cs.auto_cnt = 0;		
	com.db.f_DB_h = 0;			
	com.db.f_DB_m = 0;			
	com.db.f_DB_l = 0;			
	com.db.f_DB = 0;	
	com.io.f_transfer = 0;		
	com.io.f_write = 0;	
	com.io.f_read = 0;		
	com.io.block = 0;		

}

//*******************************************************************************
//* Loesche alle Modulkennzeichen DB und GUiD									*
//*******************************************************************************

static void mbc_modul_blank( void )
{
	uint8_t *ptr;
	uint8_t index;
	
	// Loesche die Datenbank aus dem Speicher

	ptr = &MBC_DB;

	for (index=0;index<12;index++)
	{
		com.db.DB[index] = 0;
		*( ptr + index ) = 0x30;
	}

	// Sichere leere DB im EEPROM

	mbc_eeprom_write(EE_DB);

	// Setze GUiD zurueck

	ptr = &MBC_UiD_1;

	for (index=0;index<4;index++)
	{
		*( ptr + index ) = 0xff;
	}

	// Sichere leere GUiD im EEPROM

	mbc_eeprom_write(EE_GUID);

	// Setze alle Statusflags zurueck

	mbc_modul_flags_reset();
}

//*******************************************************************************
//* Interne Sendefunktion fuer die PC-Kommunikation							    *
//* msg:    Nachrichtenarray													*
//*******************************************************************************

static void mbc_interface_send_message( uint8_t *msg )
{
	// Wenn das aufrufende Modul ein PC-Interface ist, dann route die Nachricht ueber 
	// die RS232+BT und an die CS2 (CAN-LAN-Gateway), ansonsten nur ueber den CAN-Bus
	
	#ifdef _mbc_80_
		mbc_ser_add(msg);
		mbc_can_send_message(msg,1);
	#else
	    mbc_can_send_message(msg,0);
	#endif
}

//*******************************************************************************
//* HASH-Wert fuer die CS2-Kommunikation berechnen und zuweisen 			    *
//* Dabei werden auch die anderen Modulparameter eingetragen					*
//*******************************************************************************

static void mbc_interface_hash_init( void )
{
	uint16_t UiDL, UiDH, UiDHashG, UiDHashH, UiDHashL, UiDHash;
	uint8_t index;
	uint16_t sernum;
	
	// Modulnummer fuer CS2-Meldung ablegen
	// Diese entspricht der Modulnummer aus der PC-Konfiguration
	// Beispiel:  GUID = "m" "8" "3" #1  -> Modulnummer = #1

	sernum = ((uint16_t) modul.sys_array[MBC_S_GUID+3]) + 1;
	cs2_index[0][INDEX_0_SERNR+2] = (uint8_t) ( (sernum & 0xff00) >> 8 );
	cs2_index[0][INDEX_0_SERNR+3] = (uint8_t) ( (sernum & 0xff) );
	
	// HASH-Wert berechnen fuer die CS2-Kommunikation
	
	UiDH = ((uint16_t) ( MBC_CS2_GER << 8)) | (uint16_t) MBC_UiD_2;
	UiDL = ((uint16_t) ( MBC_UiD_3 << 8)) | (uint16_t) MBC_UiD_4;
	UiDHashG = (UiDH ^ UiDL);
	UiDHashH = ((UiDHashG >> 8) & 0x00ff);
	UiDHashL = ((UiDHashG & 0x00ff) << 8);
	UiDHash  = ((UiDHashL | UiDHashH) | 0x0300);
	
	// Hashwerte eintragen in CS2-Kommunikation
	
	for (index=0;index<CAN_MSG_ANZAHL;index++)
	{
		can_msg[index][HASH_H]=(uint8_t) ( ( UiDHash & 0xff00 ) >> 8 );
		can_msg[index][HASH_L]=(uint8_t) ( UiDHash & 0x00ff );
	}
	
	// Kommando: Softwarestand Anfrage / Teilnehmer Ping  0x30_R
	
	can_msg[CAN_MSG_CS2_0x30_R][D0] = MBC_CS2_GER;
	can_msg[CAN_MSG_CS2_0x30_R][D1] = MBC_UiD_2;
	can_msg[CAN_MSG_CS2_0x30_R][D2] = MBC_UiD_3;
	can_msg[CAN_MSG_CS2_0x30_R][D3] = MBC_UiD_4;
	
	// Softwareversion eintragen
		
	can_msg[CAN_MSG_CS2_0x30_R][D4] = SW_1  - 0x30;
	can_msg[CAN_MSG_CS2_0x30_R][D5] = (SW_2 - 0x30) * 10 + (SW_3 - 0x30);
	
	// Softwareversion eintragen falls es sich um Maerklin-spezifische Module wie
	// Booster oder L88 handelt
	
	mbc_interface_sw_init_extern();
	
	// Hardwareversion eintragen
	
	cs2_index[INDEX_2_4][INDEX_2_4_HW_1] = HW_1;
	cs2_index[INDEX_2_4][INDEX_2_4_HW_2] = HW_2;
	cs2_index[INDEX_2_4][INDEX_2_4_HW_3] = HW_3;
	cs2_index[INDEX_2_4][INDEX_2_4_HW_4] = HW_4;
	cs2_index[INDEX_2_4][INDEX_2_4_HW_5] = HW_5;
	cs2_index[INDEX_2_4][INDEX_2_4_HW_6] = HW_6;
	
	// Kenner eintragen
	
	#ifdef _mbc_80_
	
		// Fuer die Automatik-Geraete gibt Maerklin den Kenner 0x0040 L88 vor
		// Pruefe daher, ob es sich bei dem Modul um ein mbc-80 handelt.
	
		MBC_KN_H = 0x00;
		MBC_KN_L = 0x40;
		
	#endif
	
	#ifdef _mbc_82_
	
		// Fuer die Booster gibt Maerklin den Kenner 0x0000 GFP vor
		// Pruefe daher, ob es sich bei dem Modul um ein mbc-82 handelt.

		MBC_KN_H = 0x00;
		MBC_KN_L = 0x00;

	#endif
	
	#ifdef _mbc_93_
		
		// Fuer die Booster gibt Maerklin den Kenner 0x0000 GFP vor
		// Pruefe daher, ob es sich bei dem Modul um ein mbc-93 handelt.

		MBC_KN_H = 0x00;
		MBC_KN_L = 0x00;

	#endif
	
	#ifdef _mbc_89_
	
		// Fuer die Connect6021 gibt Maerklin den Kenner 0x0020 vor
		// Pruefe daher, ob es sich bei dem Modul um ein mbc-89 handelt.

		MBC_KN_H = 0x00;
		MBC_KN_L = 0x20;

	#endif
	
	can_msg[CAN_MSG_CS2_0x30_R][D6] = MBC_KN_H;
	can_msg[CAN_MSG_CS2_0x30_R][D7] = MBC_KN_L;
	
	// Kommando: Statusdaten Konfiguration 0x3A_R_6
	
	can_msg[CAN_MSG_CS2_0x3A_R_6][D0] = MBC_CS2_GER;
	can_msg[CAN_MSG_CS2_0x3A_R_6][D1] = MBC_UiD_2;
	can_msg[CAN_MSG_CS2_0x3A_R_6][D2] = MBC_UiD_3;
	can_msg[CAN_MSG_CS2_0x3A_R_6][D3] = MBC_UiD_4;
	
	// Kommando: Status/Messwerte 0x00_R_8_0x0B
		
	can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D0] = MBC_CS2_GER;
	can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D1] = MBC_UiD_2;
	can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D2] = MBC_UiD_3;
	can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D3] = MBC_UiD_4;
	
	// Kommando: Bestaetigung Konfigdaten 0x00_R_7_0x0B
	
	can_msg[CAN_MSG_CS2_0x00_R_7_0x0B][D0] = MBC_CS2_GER;
	can_msg[CAN_MSG_CS2_0x00_R_7_0x0B][D1] = MBC_UiD_2;
	can_msg[CAN_MSG_CS2_0x00_R_7_0x0B][D2] = MBC_UiD_3;
	can_msg[CAN_MSG_CS2_0x00_R_7_0x0B][D3] = MBC_UiD_4;

	// Kommando: Geraetekennung Anfrage 0x00_5_0x0C
	
	can_msg[CAN_MSG_CS2_0x00_5_0x0C][D0] = MBC_CS2_GER;
	can_msg[CAN_MSG_CS2_0x00_5_0x0C][D1] = MBC_UiD_2;
	can_msg[CAN_MSG_CS2_0x00_5_0x0C][D2] = MBC_UiD_3;
	can_msg[CAN_MSG_CS2_0x00_5_0x0C][D3] = MBC_UiD_4;
	
	// Kommando: Bestaetigung Geraetekennung 0x00_R_7_0x0C
	
	can_msg[CAN_MSG_CS2_0x00_R_7_0x0C][D0] = MBC_CS2_GER;
	can_msg[CAN_MSG_CS2_0x00_R_7_0x0C][D1] = MBC_UiD_2;
	can_msg[CAN_MSG_CS2_0x00_R_7_0x0C][D2] = MBC_UiD_3;
	can_msg[CAN_MSG_CS2_0x00_R_7_0x0C][D3] = MBC_UiD_4;
	
	// Kommando: S88-Stellung 0x22_R
	
	// Kommando: Stellungsaenderung 0x16
	
	// GUiD in Konfigurationstabelle fuer CS2 sichern
	
	cs2_index[INDEX_2_2][INDEX_2_2_GU_1] = MBC_UiD_1;
	cs2_index[INDEX_2_2][INDEX_2_2_GU_2] = MBC_UiD_2;
	cs2_index[INDEX_2_2][INDEX_2_2_GU_3] = MBC_UiD_3;
	cs2_index[INDEX_2_2][INDEX_2_2_GU_4] = mbc_hex2ascii ((MBC_UiD_4 & 0xf0)>>4);
	cs2_index[INDEX_2_2][INDEX_2_2_GU_4+1] = mbc_hex2ascii ((MBC_UiD_4 & 0x0f));
	
	// GUiD und HASH fuer zusaetzliche CAN-MSG sichern
	
	mbc_interface_hash_init_extern();
	
}

//*******************************************************************************
//* Zustaendige Arrays fuer GUI-Nachrichten festlegen							*
//* Da es ueber den Standard hinaus weitere Kanaele oder Messwerte je Modul     *
//* geben kann, wird hier ein Laufindex-Array definiert und gefuellt            *
//*******************************************************************************

static void mbc_interface_cs2_index_array_init( void )
{
	uint8_t index;
	uint8_t lfd_nr_intern = 0; // cs2_index fuer alle Module
	uint8_t lfd_nr_extern = 0; // cs2_index_ex modulspezifisch
	
	for (index=0;index<MARK1;index++)
	{
		cs2_index_array[index][0] = 0;
		cs2_index_array[index][1] = lfd_nr_intern;
		lfd_nr_intern++;
	}
	
	for (index=MARK1;index<MARK2;index++)
	{
		cs2_index_array[index][0] = 1;
		cs2_index_array[index][1] = lfd_nr_extern;
		lfd_nr_extern++;
	}

	
	for (index=MARK2;index<MARK3;index++)
	{
		cs2_index_array[index][0] = 0;
		cs2_index_array[index][1] = lfd_nr_intern;
		lfd_nr_intern++;
	}
	

	for (index=MARK3;index<MARK4;index++)
	{
		cs2_index_array[index][0] = 1;
		cs2_index_array[index][1] = lfd_nr_extern;
		lfd_nr_extern++;
	}	

}
	

//*******************************************************************************
//* GUiD-Wert fuer die PC-Kommunikation zuweisen 								*
//*******************************************************************************

static void mbc_interface_guid_init( void )
{
	can_msg[CAN_MSG_ACK_MODUL][D4] = MBC_UiD_1;
	can_msg[CAN_MSG_ACK_MODUL][D5] = MBC_UiD_2;
	can_msg[CAN_MSG_ACK_MODUL][D6] = MBC_UiD_3;
	can_msg[CAN_MSG_ACK_MODUL][D7] = MBC_UiD_4;

	can_msg[CAN_MSG_ACK_IOREQUEST][D4] = MBC_UiD_1;
	can_msg[CAN_MSG_ACK_IOREQUEST][D5] = MBC_UiD_2;
	can_msg[CAN_MSG_ACK_IOREQUEST][D6] = MBC_UiD_3;
	can_msg[CAN_MSG_ACK_IOREQUEST][D7] = MBC_UiD_4;

	can_msg[CAN_MSG_ACK_UPREQUEST][D4] = MBC_UiD_1;
	can_msg[CAN_MSG_ACK_UPREQUEST][D5] = MBC_UiD_2;
	can_msg[CAN_MSG_ACK_UPREQUEST][D6] = MBC_UiD_3;
	can_msg[CAN_MSG_ACK_UPREQUEST][D7] = MBC_UiD_4;
}

//===============================================================================
//= Definition von externen Funktionen										    =
//===============================================================================

//*******************************************************************************
//* Kommunikation vorbereiten												    *
//* Dazu gehoert die Flags zu setzen sowie die HASH-Werte, wenn das Modul       *
//* eine gueltige GUiD hat														*
//*******************************************************************************

void mbc_connect_init( void )
{
	uint8_t index;
	
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ PC-/CS-Verbindung vorbereiten									+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ 
	
	// Flags initialisieren
	
	mbc_modul_flags_reset();
	
	// GUI-Pointerarray festlegen
	
	mbc_interface_cs2_index_array_init();
	
	// Hatte das Modul schon eine gueltige GUiD?
	// Dann ist das Modul fuer eine CS2-Kommunikation vorbereitet
	// und die HASH-Werte koennen fuer die CS2-CAN-Nachrichten
	// initialisiert werden 
	
	if ( MBC_UiD_1 != 0xff)
	{
		mbc_interface_guid_init();
		mbc_interface_hash_init();
		
		com.init.f_init = 1;
		com.init.f_startup = 1;
		com.cs.f_auto = 0;
	}
	else
	{
		// Hilfs-Hashwerte fuer m80#1 (PC) eintragen in CS2-Kommunikation
			
		for (index=1;index<=5;index++)
		{
			can_msg[index][HASH_H]=0x5f;
			can_msg[index][HASH_L]=0x38;
		}
		
		can_msg[CAN_MSG_CS2_0x16][HASH_H]=0x5f;
		can_msg[CAN_MSG_CS2_0x16][HASH_L]=0x38;
		
		// Modul-Flag zuruecksetzen
		
		com.init.f_init = 0;
		
	}
	
	// Seriennummer im Index_0 speichern
		
	for (index=0;index<4;index++)
	{
		cs2_index[0][INDEX_0_ART_NR+index] = modul.sys_array[MBC_S_ART+index];
	}
	
	// Artikelnummer im Index_0 speichern
	
	for (index=0;index<4;index++)
	{
		cs2_index[0][INDEX_0_ART_NR+index] = modul.sys_array[MBC_S_ART+index];
	}
	
	// Modultyp in Index_0 speichern
	
	for (index=0;index<2;index++)
	{
		cs2_index[0][INDEX_0_TYP+index] = modul.sys_array[MBC_S_ART+index];
	}
	
	// Seriennummer in Index_2_1 speichern
		
	for (index=0;index<8;index++)
	{
		cs2_index[INDEX_2_1][INDEX_2_1_SERNRDS+(2*index)] = mbc_hex2ascii((modul.sys_array[MBC_S_SNR+index]&0xf0)>>4);
		cs2_index[INDEX_2_1][INDEX_2_1_SERNRDS+(2*index)+1] = mbc_hex2ascii(modul.sys_array[MBC_S_SNR+index]&0x0f);
	}
	
	// Firmwarenummer in Index_2_3 speichern
		
	cs2_index[INDEX_2_3][INDEX_2_3_FW_1] = mbc_hex2ascii(MBC_SW_1 - 0x30);
	cs2_index[INDEX_2_3][INDEX_2_3_FW_2] = mbc_hex2ascii(MBC_SW_2 - 0x30);
	cs2_index[INDEX_2_3][INDEX_2_3_FW_3] = mbc_hex2ascii(MBC_SW_3 - 0x30);
	
}

//*******************************************************************************
//*  Kommuniziere mit dem PC und der CS2										*
//*  msg:   	Datenstruktur mit der empfangenen CAN-Nachricht					*
//*******************************************************************************

void mbc_connect_check(uint8_t *msg )
{
	uint16_t index;						// Universal 16-Bit-Variable
	uint8_t IsPCGUiD = 0;				// gueltige PC-GUiD
	uint8_t IsCS2GUiD = 0;				// gueltige CS-GUiD
	uint8_t *ptr;						// Pointer auf das sys_array
	uint16_t page;						// PAGE im BOOT-EEPROM
		
	// GUiD erhalten fuer PC-Verbindung?
	// Pruefe ob die GUiD fuer PC-Verbindung aufgerufen wird
	// Bei Nachrichten die keine GUiD enthalten wird dies innerhalb der Funktion entsprechend beruecksichtigt und
	// ausgeblendet
				
	if ( (msg[D4]==MBC_UiD_1) && (msg[D5]==MBC_UiD_2) && (msg[D6]==MBC_UiD_3) && (msg[D7]==MBC_UiD_4)  )
	{
		IsPCGUiD = 1;
	}
		
	// GUiD erhalten fuer CS2-Verbindung?
	// Pruefe ob die GUiD fuer CS2-Verbindung aufgerufen wird
	// Bei Nachrichten die keine GUiD enthalten wird dies innerhalb der Funktion entsprechend beruecksichtigt und
	// ausgeblendet
		
	if ( (msg[D0]==MBC_UiD_1) && (msg[D1]==MBC_UiD_2) && (msg[D2]==MBC_UiD_3) && (msg[D3]==MBC_UiD_4)  )
	{
		IsCS2GUiD = 1;
	}

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ PC-Verbindung																	+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	if ( msg[CAN_ID] == CAN_ID_ZUBEHOER_SCHALTEN )
	{
		// Werte die Nachricht aus, ob es sich um ein Schaltkommando handelt
		// Bei der PC-Kommunikation laeuft alles ueber Schaltkommandos ab der Loc-ID 0x1800

		// Wenn der Adressraum 0x18xx und es keine Antwort eines anderen Moduls ist 
		// dann handelt es sich um ein Kommando vom PC
			
		if ( msg[D2] == CAN_LOCID_MBCAN ) 
		{
			// Pruefe zunaechst, ob drei gueltige Datenbanknummern vom PC erhalten wurden
			// Werte nun aus, ob die im Modul gespeicherte Datenbank mit der des
			// steuernden PCs uebereinstimmt
			// Dies ist erforderlich, wenn Module an anderen Datenbanken
			// angemeldet waren oder die Steuerdatenbank erneuert wurde
				
			if ( com.db.f_DB_h && com.db.f_DB_m && com.db.f_DB_l )
			{
				// Pruefe ob sich die Datenbank geaendert hat
				// Wenn ja, dann sichere Datenbanknummer in Systemarray
					
				ptr = &MBC_DB;
					
				// Setze Flag fuer eine gueltige Datenbanknummer, und pruefe dann 
				// ob es sich bei der empfangenen Datenbanknummer um eine neue Nummer handelt
					
				com.db.f_DB = 1;
										
				for (index=0;index<12;index++)
				{
					if ( *( ptr + index ) != com.db.DB[index] )
					{
						// Empfangene Datenbanknummer stimmt nicht mit der
						// im Modul gespeicherten Datenbanknummer ueberein
							
						com.db.f_DB = 0;
							
						// Speichere den neuen Teil der Datenbanknummer
						// Im Systemarray ab
							
						*( ptr + index ) = com.db.DB[index];
					}
				}
					
				// Modul ist bereits angemeldet und Datenbank hat sich geaendert
				// dann setze alle Flags zurueck
					
				if ( com.init.f_init && !com.db.f_DB )
				{
						
					// Setze GUiD zurueck
						
					MBC_UiD_1 = 0xff;
					MBC_UiD_2 = 0xff;
					MBC_UiD_3 = 0xff;
					MBC_UiD_4 = 0xff;
						
					// Setze alle Statusflags zurueck
						
					com.init.f_new  = 0;
					com.io.f_transfer = 0;
					com.io.f_write = 0;
					com.io.f_read = 0;
					com.init.f_init = 0;
					com.cs.f_auto = 0;
						
				}
					
				// Setze Zustandsflags zur Datenbanknummer zurueck
					
				com.db.f_DB_h = 0;
				com.db.f_DB_m = 0;
				com.db.f_DB_l = 0;
					
				// Signalisiere, dass es eine gueltige Datenbanknummer gibt
					
				com.db.f_DB = 1;
			}
				
			// Werte jetzt die Befehlsmeldungen des PC aus
				
			switch(msg[D3])
			{
				// Werte Befehlsmeldung PC_Kenner aus -> Neue Infos zu Kenner und Identifier
				// Antwort: Keine
										
				case PC_KENNER:
										
					if ( msg[D5] != MBC_CS2_GER )
					{
						MBC_CS2_GER = msg[D5];
						mbc_interface_hash_init();
					}
								
					#ifdef _mbc_80_
										
						// Fuer die Automatik-Geraete gibt Maerklin den Kenner 0x0040 L88 vor
						// Pruefe daher, ob es sich bei dem Modul um ein mbc-80 handelt.
							
						if ( MBC_KN_L != 0x40 )
						{
							MBC_KN_H = 0x00;
							MBC_KN_L = 0x40;
							mbc_interface_hash_init();
						}	
					
					#else
					
						#ifdef _mbc_82_
					
							// Fuer die Booster gibt Maerklin den Kenner 0x0000 GFP vor
							// Pruefe daher, ob es sich bei dem Modul um ein mbc-82 handelt.
					
							if ( (MBC_KN_H != 0x00) || (MBC_KN_L != 0x00) )
							{
								MBC_KN_H = 0x00;
								MBC_KN_L = 0x00;
								mbc_interface_hash_init();
							}

						#else
						
							#ifdef _mbc_89_
						
								// Fuer das Connect6021 gibt Maerklin den Kenner 0x0020 vor
								// Pruefe daher, ob es sich bei dem Modul um ein mbc-89 handelt.
						
								if ( MBC_KN_L != 0x20 )
								{
									MBC_KN_H = 0x00;
									MBC_KN_L = 0x20;
									mbc_interface_hash_init();
								}

							#else
							
								#ifdef _mbc_93_
														
									// Fuer die Booster gibt Maerklin den Kenner 0x0000 GFP vor
									// Pruefe daher, ob es sich bei dem Modul um ein mbc-93 handelt.
							
									if ( (MBC_KN_H != 0x00) || (MBC_KN_L != 0x00) )
									{
										MBC_KN_H = 0x00;
										MBC_KN_L = 0x00;
										mbc_interface_hash_init();
									}

								#else
													
									// Wenn es weder ein mbc-80 noch ein mbc-82 ist
									// dann nehme Kenner vom Parametriercenter
							
									uint16_t CS2Kenner = ( ( (uint16_t) MBC_KN_H ) << 8) | (uint16_t) MBC_KN_L;
									uint16_t CS2KennerCAN = ( ( (uint16_t) msg[D6]) << 8) | (uint16_t) msg[D7];
												
									if ( CS2Kenner != CS2KennerCAN )
									{
										MBC_KN_H = msg[D6];
										MBC_KN_L = msg[D7];
										mbc_interface_hash_init();
									}
									
								#endif
							
							#endif
							
						#endif
	
					#endif
										
				break;
				
				
				// PC-Meldung enthaelt 1. Teil der Datenbanknummer?
				// Dann speichere Inhalt zwischen und setze das korrespondierende Flag
				// Antwort: Keine
					
				case PC_DB_H:
					
					for (index=0;index<4;index++)
					{
						com.db.DB[index] = msg[D4+index];
					}
					
					com.db.f_DB_h = 1;
					
				break;
					
				// PC-Meldung enthaelt 2. Teil der Datenbanknummer?
				// Dann speichere Inhalt zwischen und setze das korrespondierende Flag
				// Antwort: Keine
					
				case PC_DB_M:
					
					for (index=4;index<8;index++)
					{
						com.db.DB[index] = msg[D4+index-4];
					}
					
					com.db.f_DB_m = 1;
					
				break;
					
				// PC-Meldung enthaelt 3. Teil der Datenbanknummer?
				// Dann speichere Inhalt zwischen und setze das korrespondierende Flag
				// Antwort: Keine
					
				case PC_DB_L:
					
					for (index=8;index<12;index++)
					{
						com.db.DB[index] = msg[D4+index-8];
					}
					
					com.db.f_DB_l = 1;
					
				break;
					
				// PC-Meldung enthaelt Befehlsmeldung PC_NEU -> zyklische Neuanmeldeaufforderung
				// Antwort: Moduldaten initial
					
				case PC_NEU:
					
					// Nach einem Reset oder Neuprogrammierung des Moduls muss es sich neu an dem PC anmelden
					// und erhaelt eine neue GUiD vom PC
					// Dies geschieht aber erst, nachdem eine gueltige Datenbanknummer vorliegt
					
					if ( !com.init.f_init && ( msg[D7] == 0 ) && com.db.f_DB )
					{
						com.init.f_new = 1;
						com.init.step = 1;
						com.init.sysindex = MBC_INFO_START;

						// Sende ersten Wert des Infoblocks über den Sendekanal 0x1801
						// Der Infoblock startet beim Index MBC_STARTINFO
						
						can_msg[CAN_MSG_INFO][D6] = com.init.step;
						can_msg[CAN_MSG_INFO][D7] = modul.sys_array[com.init.sysindex];
						
						mbc_interface_send_message(can_msg[CAN_MSG_INFO]);
						
					}
									
				break;

				// PC-Meldung enthaelt Befehlsmeldung PC_NEU_DATA -> Meldung im Rahmen Neuanmeldung
				// Antwort: Moduldaten fortlaufend
					
				case PC_NEU_DATA:
					
					// Die Anmeldung eines Moduls erfolgt in Form eines Automaten
					// Das  Modul hat sich auf einer Abfrage beim PC zur Neuanmeldung mit dem ersten Teil seiner
					// Seriennummer gemeldet. Diese steht am Anfang des Infoblocks zum Modul. Bekommt des Modul diesen Wert
					// vom PC mit dem aktuellen Infoblockindex zurueckgespielt geht das Modul im Infoblock einen Step weiter 
					// und sendet den naechsten Infoblockwert. Dies geschieht solange bis der Infoblock erfolgreich gesendet
					// und als Echo vom PC wieder empfangen wurde.
					// Beim letzten Echo des PC wird im Wert D5 die zugewiesene Indexnummer des Moduls uebermittelt
					// Je nach Art des Moduls sind jeweils 256 Module moeglich ausser beim Modul mbc80 (Interface).
					// Davon wird nur ein Modul je Datenbank unterstuetzt.
					// Zum Abschluss werden die entsprechenden Meldenachrichten mit der gueltigen Modul-GUiD initalisiert und
					// die Flags zur Neuanmeldesteuerung zurueckgesetzt, das Flag com.f_init gesetzt.
					// Damit kann das Modul sich nun an der CS2 anmelden, da die Basisinformationen im Modul vorliegen.
					// Erkennt das Modul eine Antwort des PC, der nicht ein gueltiges Echo entspricht, wird der Automat
					// gestoppt und alle Flags zur Neuanmeldung zurueckgesetzt. 
						
					// Der Infoblock enthaelt folgende Werte:
					//	Seriennummer = 8 Byte
					//	Artikelnummer = 4 Byte
					//	Softwareversion = 3 Byte
					//	Hardwareversion = 6 Byte
					//	Modulname = 20 Byte
									
					// Folgende Flags des Modul werden ausgewertet: 
					//  Modul noch nicht angemeldet (com.f_init = 0)
					//	Neuanmeldung initiiert (com.f_new = 1)
					
					if ( !com.init.f_init && com.init.f_new )
					{
						// Pruefe ob Nachricht der Zentrale ( Anmeldestep = D6 , Wert = D7 )
						// mit dem Automatenstand des Moduls uebereinstimmen
						
						if ( (com.init.step == msg[D6]) && (modul.sys_array[com.init.sysindex] == msg[D7]) )
						{
							// Ja???
							// Dann mache mit naechsten Step im Anmeldeautomaten weiter

							if ( com.init.sysindex <= MBC_INFO_ENDE )
							{
								// Naechster Step im Infoblock
								
								com.init.step++;
								com.init.sysindex++;
								can_msg[CAN_MSG_INFO][D6] = com.init.step;
								can_msg[CAN_MSG_INFO][D7] = modul.sys_array[com.init.sysindex];

								mbc_interface_send_message(can_msg[CAN_MSG_INFO]);
								
							}
							else
							{
								// Infoblock komplett, Modul ist angemeldet
								// Lese noch den Modulindex aus und weise die
								// GUiD zu. Der Modulindex ist in der 
								// letzten NAchricht des PC enthalten
							
								MBC_UiD_1 = MBC_CS2_GER;
								MBC_UiD_2 = MBC_ART_1;
								MBC_UiD_3 = MBC_ART_2;
								MBC_UiD_4 = msg[D5];
								
							    mbc_interface_guid_init();
								
								// Schreibe GUiD in das EEPROM
								
								mbc_eeprom_write(EE_GUID);
									
								// Sichere DB unter der das Modul angemldet ist im EEPROM
															
								mbc_eeprom_write(EE_DB);
								
								// Setze alle Flags zurueck und signalisiere,
								// dass das Modul am PC angemeldet ist mit com.init.f_init = 1
								// Setze die Zaehlvariablen des Automaten zurueck
								
								com.init.f_init = 1;
								com.init.f_startup = 1;
								com.init.f_new = 0;
																		
								// Mit gueltiger GUiD kann das Modul sich auch an
								// der CS2 anmelden
								// Hierzu ist noch der HASH zu initialisieren
															
								mbc_interface_hash_init();
									
								// Signalisiere erfolgreiche Anmeldung an den PC
								
								mbc_event_led_toggle_on(LED_PC_OK);
							}
						}
						else
						{
							// Nein???
							// Dann stoppe Anmeldeautomaten des Moduls
							// Setze alle Flags zurueck 
							
							com.init.f_init  = 0;
							com.init.f_new  = 0;
							com.io.f_transfer = 0;
							com.io.f_write = 0;
							com.io.f_read = 0;
							com.cs.f_auto = 0;
								
							// Setze die Zaehlvariablen des Automaten zurueck
								
							com.init.step = 0;
							com.init.sysindex = 0;
								
						}
					}

				break;
					
			} // Ende switch(msg[D3])
				
			// Nachrichtenkanaele, wenn das Modul angemeldet ist
				
			if ( com.init.f_init )
			{
				// Modulbezogene Aktionen auswerten, d.h. Befehle die speziell an das Modul
				// der berechneten GUiD gerichtet sind 
				// Dies gilt fuer die Befehle PC_RESET, PC_MD_DEL, PC_ALIVE und PC_ARRAY
				
				if ( IsPCGUiD )
				{
					switch(msg[D3])
					{
						// Werte Befehlsmeldung PC_RESET aus -> Modul reset
						// Antwort: Keine
						
						case PC_RESET:
						
							// Flags initialisieren
							
							mbc_modul_flags_reset();
						
							// Aktiviere RESET-Steuerungspin und loese dann RESET aus
							SET_INPUT(MBC_RESET);
							SET(MBC_RESET);
							SET_OUTPUT(MBC_RESET);
							RESET(MBC_RESET);
								
							while(1);
							
						break;
							
						// Werte Befehlsmeldung PC_MD_DEL -> Modul aus Datenbank geloescht
						// Antwort: Keine
													
						case PC_MD_DEL:

							// Loesche Modulkennzeichen DB und GUiD
									
							mbc_modul_blank();
								
						break;
													
						// Werte Befehlsmeldung PC_ALIVE aus -> Alive-Meldung
						// Antwort: Acknoledge
							
						case PC_ALIVE:
							
							// Empfang quittieren mit GuiD und Nachricht PC_ALIVE
							
							mbc_interface_send_message(can_msg[CAN_MSG_ACK_MODUL]);
						
						break;
						
						// Werte Befehlsmeldung PC_ARRAY aus -> Anfrage Datenuebertragung
						// Antwort: Transferfreigabe
							
						case PC_ARRAY:
							
							// Empfang quittieren mit GuiD und Nachricht PC_ARRAY
							
							mbc_interface_send_message(can_msg[CAN_MSG_ACK_IOREQUEST]);
							
							// Busy-Flag fuer Datentransfer setzen
							
							com.io.f_transfer = 1;
							
						break;

						// Werte Befehlsmeldung PC_UPGRADE aus -> Anfrage Datenuebertragung
						// Antwort: Transferfreigabe
							
						case PC_UPGRADE:
							
							// Empfang quittieren mit GuiD und Nachricht PC_ARRAY
							
							mbc_interface_send_message(can_msg[CAN_MSG_ACK_UPREQUEST]);
							
							// Busy-Flag fuer Datentransfer setzen
																
							com.io.f_transfer = 1;
							
						break;

						// Werte Befehlsmeldung PC_BOOT aus -> Anfrage Datenuebertragung
						// Antwort: Transferfreigabe

						case PC_BOOT:

							// Setze PAGE 0 zusammen um dem Bootloader zu signalisieren
							// dass eine neue Firmware bereitsteht

							ptr = &MBC_BOOT_ARRAY + 2;

							for (uint16_t count = 0 ; count < MBC_BOOT_PGSZ; count++)
							{
								*(ptr + count) = 0xaa;
							}

							// Beschreibe PAGE 0

							mbc_boot_write(ptr,0);

							_delay_ms(10);

							// Loesche Modulkennzeichen DB und GUiD
																
							mbc_modul_blank();

							// Sperre Interrupts
								
							cli();

							// Starte BOOT-Loader
							// Aktiviere RESET-Steuerungspin und loese dann RESET aus

							SET_INPUT(MBC_RESET);
							SET(MBC_RESET);
							SET_OUTPUT(MBC_RESET);
							RESET(MBC_RESET);
								
							while(1);

						break;

							
					}	// Ende switch(msg[D3])
						
				} // Ende if ( IsPCGUiD )

				// Wenn ein Datentransfer freigegeben ist muss geprueft werden, ob es sich bei der empfangenen
				// Nachricht um eine gueltige Sendung zum Datentransfer (com.f_transfer = 1) handelt oder ob ein 
				// anderes Modul angefragt wurde.
				// Letzteres kann passieren, wenn die Kommunikation zwischendurch abgebrochen wurde und die Anfrage
				// damit mit dem Ruecksetzen des Flags com.f_transfer nicht abgeschlossen wurde.
				// Erstes Indiz dafuer ist, dass die berechnete GUiD nicht mit der Modul-GUiD uebereinstimmt
				// Daher hier eine ELSE-Anweisung zu if (IsPCGUiD) um diesen Schritt abfangen zu koennen
				// Notwendig ist das aber nur, wenn der Datentransfer vorher fuer das Modul
				// mit com.f_transfer = 1 freigegeben wurde 					
						
				else if (com.io.f_transfer)
				{
					switch(msg[D3])
					{
						// Werte Befehlsmeldung PC_ARRAY aus -> Anfrage Datenuebertragung an anderes Modul und damit
						// beenden der Transferfreigabe
						// Antwort: Keine
						
						case PC_ARRAY:
						
							// Flags zuruecksetzen, da ein anderes Modul angefragt wurde
						
							com.io.f_transfer = 0;
							com.io.f_write = 0;
							com.io.f_read = 0;
							
						break;

						// Werte Befehlsmeldung PC_UPGRADE aus -> Anfrage Datenuebertragung an anderes Modul und damit
						// beenden der Transferfreigabe
						// Antwort: Keine
							
						case PC_UPGRADE:
							
							// Flags zuruecksetzen, da ein anderes Modul angefragt wurde
							
							com.io.f_transfer = 0;
							com.io.f_write = 0;
							com.io.f_read = 0;								
							
						break;
							
						// Werte Befehlsmeldung PC_ARRAY_DATA aus -> Ausfuehrung Datenuebertragung
						// Antwort: Moduldaten zum angefragten Index
							
						case PC_ARRAY_DATA:
							
							// D4 = 1 -> Schreiben
							// D5 + D6 = Systemarray-Index
							// D7 = Wert

							// Acknowledge vorbereiten als Nachricht PC_ARRAY_DATA
																
							can_msg[CAN_MSG_ACK_IOACT][D4] = msg[D4];
							can_msg[CAN_MSG_ACK_IOACT][D5] = msg[D5];
							can_msg[CAN_MSG_ACK_IOACT][D6] = msg[D6];
							can_msg[CAN_MSG_ACK_IOACT][D7] = msg[D7];
							
							// Systemarrayindex bestimmen
							
							index = ((( (uint16_t) msg[D5] ) << 8) | ( (uint16_t) msg[D6]));
							
							// Wenn die Maximalgrenze des Systemarrays nicht ueberschritten ist
								
							if ( index < MBC_ARRAY_ENDE )
							{
								if ( msg[D4] == 1 )
								{
									// Wert aus Nachricht in Systemarray uebernehmen wenn Schreibbefehl
										
									modul.sys_array[index] = msg[D7];
								}
								else
								{
									// Wert aus Systemarray in Nachricht uebernehmen wenn Lesebefehl
										
									can_msg[CAN_MSG_ACK_IOACT][D7] = modul.sys_array[index];
								}									
							}
							
							// Sonderkommandos werden mit einem Indexwert groesser als die
							// Maximalgrenze uebersandt
							
							// INDEX = MBC_WRITE -> Updateanzeige fuer Parameter
							
							if ( index == MBC_WRITE )
							{
								if ( msg[D7] == 1 )
								{
									// Wert aus Nachricht ist Updateanzeige
									// Setze das Update-Flag
									
									com.io.f_write = 1;
							
								}
								else
								{
									// Wert aus Nachricht ist Updatefreigabe
				 				    // Setze das Update-Flag zurueck
										
									com.io.f_write = 0;
									com.io.f_transfer = 0;
						
								}
							}
								
							// INDEX = MBC_READ -> Leseanzeige fuer Parameter
								
							if ( index == MBC_READ )
							{
								if ( msg[D7] == 1 )
								{
									// Wert aus Nachricht ist Leseanzeige
									// Setze das Lese-Flag
									
									com.io.f_read = 1;
									
								}
								else
								{
									// Wert aus Nachricht ist Lesefreigabe
									// Setze das Lese-Flag zurueck
									
									com.io.f_read = 0;
									com.io.f_transfer = 0;
																					
								}
							}
								
							// INDEX = MBC_EEPROM -> Parameter in EEPROM schreiben
								
							if ( index == MBC_EEPROM )
							{
								// Teste jetzt auf die Blocknummer
									
								// Wenn sie <10 ist dann beschreibe das EEPROM direkt
								// da es sich um allgemeine Einstellungen fuer alle Module handelt
								// Wenn nicht, dann speichere die Blocknummer in ein Register
								// fuer externe Auswertungen
									
								if (msg[D7]<10)
								{
									mbc_eeprom_write(msg[D7]);
								}
								else
								{
									mbc_eeprom_write_para ( msg[D7] );
									com.io.block = msg[D7];
								}

								// Signalisiere das Ende des Zugriffs
																			
								mbc_event_led_toggle_on(LED_IO_OK);

							}
								
							// Acknowledge senden als Nachricht PC_ARRAY_DATA
							
							mbc_interface_send_message(can_msg[CAN_MSG_ACK_IOACT]);
							
						break;

						// Werte Befehlsmeldung PC_UPGRADE_DATA aus -> Ausfuehrung Datenuebertragung
						// Antwort: Moduldaten zum angefragten Index
							
						case PC_UPGRADE_DATA:
							
							// Setze den Zeiger auf das BOOT-Array im System-Array

							ptr = &MBC_BOOT_ARRAY;

							// Systemarrayindex bestimmen

							uint16_t bootindex =  ( ( (uint16_t) ( msg[HASH_H] - 0x03 ) << 6 ) | (uint16_t) msg[HASH_L] ) - 0x0001; 
								
							// Weise Werte dem Systemarray zu
							
							if (bootindex == MBC_BOOT_PGMAX )
							{
								*(ptr + ( 4 * bootindex ) ) = msg[D4];
								*(ptr + ( 4 * bootindex ) + 1) = msg[D5];

								// Bestimme zu schreibende PAGE des BOOT-EEPROMS

								page = ((uint16_t) (*ptr) << 8) | (uint16_t) (*(ptr+1));

								// Beschreibe BOOT-EEPROM

								mbc_boot_write( ptr+2, page );

								// Beende Upgradezugriff

								com.io.f_transfer = 0;
							}
							else
							{
								*( ptr + ( 4 * bootindex ) ) = msg[D4];
								*( ptr + ( 4 * bootindex ) + 1 ) = msg[D5];
								*( ptr + ( 4 * bootindex ) + 2 ) = msg[D6];
								*( ptr + ( 4 * bootindex ) + 3 ) = msg[D7];
							}

							// Acknowledge vorbereiten als Nachricht PC_ARRAY_DATA
																
							can_msg[CAN_MSG_ACK_UPACT][D4] = msg[D4];
							can_msg[CAN_MSG_ACK_UPACT][D5] = msg[D5];
							can_msg[CAN_MSG_ACK_UPACT][D6] = msg[D6];
							can_msg[CAN_MSG_ACK_UPACT][D7] = msg[D7];

							// Acknowledge senden als Nachricht PC_ARRAY_DATA
														
							mbc_interface_send_message(can_msg[CAN_MSG_ACK_UPACT]);
							
						break;
							
					}	// Ende switch(msg[D3])
						
				}	// Ende else if ( com.f_transfer )
					
			}	// Ende if ( com.f_init )
				
		}	// Ende if ( ( msg[D2] == 0x18 ) && ( msg[RESPONSE] == 0x00 ) )
			
	}   // Ende if ( msg[COMMAND] == 0x0b )
		
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ CS2-Verbindung																	+
	//+ Wenn die Nachrichtenkanaele fuer die CS2 initialisiert sind dann werte			+
	//+ CS2-Nachrichten fuer die Geraeteinfo aus (com.f_init = 1) wenn es sich     	+
	//+ nicht um die Antwort eines anderen Moduls handelt (msg[RESPONSE] == 0x00 )		+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	if ( com.init.f_init && ( ( msg[CAN_ID] & 0x01 ) == 0x00 ) )
	{

		switch(msg[CAN_ID])
		{
			// CS2-Verbindung testen auf Kommando: Softwarestand Anfrage / Teilnehmer Ping (0x18)
			// Ist eine Broadcast-Abfrage, daher wird die Anfrage OHNE GUiD gesendet wird
				
			case CAN_ID_PING:
	
				mbc_interface_send_message(can_msg[CAN_MSG_CS2_0x30_R]);
				
				// Anmeldeflag setzen

				com.cs.f_connect = 1;
			
			break;
			
			// CS2-Verbindung testen auf Kommando: Statusdaten Konfiguration (0x1D)
			// Anfrage beantworten, wenn es exakt um dieses Modul ueber die GUiD adressiert handelt
			
			case CAN_ID_KONFIG:
				
				if ( IsCS2GUiD ) 
				{
					uint8_t i,j;
					uint8_t id_nr;
					uint8_t *array;
					
					// Meldekanal feststellen
				
					id_nr = msg[D4];
					
					if (id_nr >= MARK4) break;
					
					// Richtiges Array auswaehlen
					// 0 = cs2_index (intern fuer alle Module)
					// 1 = cs2_index_ex (extern je Modul)
					
					if(cs2_index_array[id_nr][0] == 0)
					{
						array = cs2_index[cs2_index_array[id_nr][1]];
					}
					else
					{
						array = cs2_index_ex[cs2_index_array[id_nr][1]];
					}
					
					// Indexblock als Pakete verschicken

					for ( j=0; j<CS2PAKETE; j++ )
					{
						for ( i=0; i<8; i++ )
						{
							can_msg[CAN_MSG_CS2_0x3A_R_8][D0+i] = array[i+(j*8)];
						}
					
						// Paketnummer im HASH anzeigen
					
						can_msg[CAN_MSG_CS2_0x3A_R_8][HASH_H] = 0x03;
						can_msg[CAN_MSG_CS2_0x3A_R_8][HASH_L] = j+1;
					
						// Nachricht senden
					
						mbc_interface_send_message(can_msg[CAN_MSG_CS2_0x3A_R_8]);
					
						// Warte 1000us um der CS2 die Zeit zu geben die Infos zu verarbeiten
					
						_delay_us(1000);

					}
				
					// Abschlussnachricht an CS2 senden

					can_msg[CAN_MSG_CS2_0x3A_R_6][D4] = id_nr;
					can_msg[CAN_MSG_CS2_0x3A_R_6][D5] = CS2PAKETE;
			
					mbc_interface_send_message(can_msg[CAN_MSG_CS2_0x3A_R_6]);
				
					// Anmeldung an CS2 signalisieren
				
					mbc_event_led_toggle_on(LED_CS2_OK);

					// Anmeldeflag setzen

					com.cs.f_init = 1;
					com.cs.f_startup = 1;
							
					// Automatisierungsflag zuruecksetzen
			
					com.cs.f_auto = 0;
			
				}
				
			break;
			
			// CS2-Verbindung testen auf Kommando: Status/Messwerte 0x00_0B
			// Anfrage beantworten, wenn es exakt um dieses Modul ueber die GUiD adressiert handelt
			
			case CAN_ID_SYSTEM_BEFEHLE:
			
				// Wenn die CS2 den Status der Messwerte (0x0B) abfragt antworte mit Statusarrays je nach Index
				// oder uebernehme die Einstellungen aus der CS2

				if ( IsCS2GUiD && ( msg[D4] == CAN_ID_SYSTEM_BEFEHLE_SUB_MW ) ) 
				{
					// Neuer Parameterwert von CS2 empfangen wenn DLC = 8
					// Werte uebernehmen und ggue. der CS2 bestaetigen
					
					if ( msg[DLC] == 8 )
					{
						// Im Standard gibt es keine parametrierbaren Werte, daher
						// Abfrage/Uebergabe modulspezifischer Parameter
						
						mbc_cs2_index_parameter_extern(msg);
					}
					
					// Abfrage der Messwerte von der CS2 empfangen wenn DLC = 6

					if ( msg[DLC] == 6 )
					{
						switch(msg[D5])
						{
							// Messwerte fuer alle Module senden
												
							case 1:
						
								// Spannungswert formatieren und eintragen
							
								index = ((uint16_t) ( MBC_SPG_1 - 0x30 )) * 1000 + ((uint16_t)( MBC_SPG_2 - 0x30 )) * 100 + (uint16_t)( MBC_SPG_3 - 0x30 ) * 10;
								index = (index - 1000)/2;
							
								can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D5] = INDEX_1_1;
								can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D6] = (uint8_t) ((index & 0xff00) >> 8);
								can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D7] = (uint8_t) ((index & 0x00ff));
							
								// Nachricht senden
							
								mbc_interface_send_message(can_msg[CAN_MSG_CS2_0x00_R_8_0x0B]);
								
							break;
						
							case 2:
						
								// Temperaturwert formatieren und eintragen
							
								index = ((uint16_t) ( MBC_TMP_1 - 0x30 )) * 100 + ((uint16_t)( MBC_TMP_2 - 0x30 )) * 10 + (uint16_t)( MBC_TMP_3 - 0x30 );
								index = index / 4;
							
								can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D5] = INDEX_1_2;
								can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D6] = (uint8_t) ((index & 0xff00) >> 8);
								can_msg[CAN_MSG_CS2_0x00_R_8_0x0B][D7] = (uint8_t) ((index & 0x00ff));
							
								// Nachricht senden
								
								mbc_interface_send_message(can_msg[CAN_MSG_CS2_0x00_R_8_0x0B]);
						
							break;
							
							// Externe modulspezifische Messwerte
						
							default:
						
								mbc_cs2_index_messwerte_extern(msg[D5]);
						
							break;
							
						} // Ende switch (msg[D5])
						
					} // Ende if ( msg[DLC] == 6 )
					
				} // Ende if ( IsCS2GUiD && ( msg[D4] == CS2_STATUS_MW ) ) 
		
			break;

		}	// Ende switch (msg[COMMAND])
	
	} // Ende if ( com.init.f_init && ( msg[RESPONSE] == 0x00 ) )
	
}

//-------------------------------------------------------------------------------


