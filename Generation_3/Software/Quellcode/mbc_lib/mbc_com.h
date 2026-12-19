//*******************************************************************************
//* HEADER																		*
//* PC-/CS2-Kommunikations-Funktionen											*
//* fuer Interface beim ATMega644-Controller fuer MBCAN		       				*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_com.h												*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		02.02.2017 - CS2-Kenner-Nachricht ergaenzt				*
//*						02.08.2017 - Upgrade-Funktion implementiert				*
//*******************************************************************************


#ifndef _mbc_com_h_
 
	#define _mbc_com_h_   1

	// Wenn es sich um das Interface handelt, dann ergaenze die entsprechenden 
	// Funktionen aus der LIB "mbc_pc.h"

	#ifdef _mbc_80_
		#include "mbc_pc.h"
	#endif
	
	//---------------------------------------------------------------------------

	//===========================================================================
	//= Definition der Modul-Flags              								=
	//===========================================================================

	typedef struct
	{
		uint8_t f_transfer;		// Transferphase
		uint8_t f_write;		// Updatephase
		uint8_t f_read;			// Lesephase
		uint8_t block;			// Updateblock EEPROM
	} io_t;

	typedef struct
	{
		uint8_t f_init;			// Modul ist angemeldet
		uint8_t f_new;			// Neuanmeldungsphase
		uint8_t step;			// Stepzaehler bei Neuanmeldung
		uint8_t sysindex;		// Index Systemarray bei Neuanmeldung
		uint8_t f_startup;      // Modul ist neu gestartet
	} init_t;

	typedef struct
	{
		uint8_t f_DB_h;			// DB High
		uint8_t f_DB_m;			// DB Mid
		uint8_t f_DB_l;			// DB Low
		uint8_t f_DB;			// Datenbank aktuell
		uint8_t DB[12];			// Array mit Datenbanknummer
	} db_t;

	typedef struct
	{
		uint8_t f_init;         // Anmeldung erfolgreich
		uint8_t f_connect;      // Anmeldung CS2 erfolgreich
		uint8_t f_cs_mbcan;     // Parametriercenter ueber CS
		uint8_t f_auto;			// Automatikmodus freigegeben
		uint8_t f_startup;      // Modul ist neu gestartet
		uint8_t f_s88_startup;  // Modul muss nach Neustart einmal seine Stellungen uerbergen
		uint8_t f_auto_rec;     // Automatikkenner erhalten
		uint16_t auto_cnt;      // Verzoegerung Automatikkennerabfrage 
	} cs_t;

	typedef struct
	{
		init_t init;			// Neuanmeldung Modul
		db_t db;				// Datenbank
		io_t io;				// Datentransfer Modul-PC
		cs_t cs;				// Datentransfer Modul-CS2
	} config_t;

	extern config_t com;

	//===========================================================================
	//= Identifier fuer Sonderfunktionen 										=
	//===========================================================================

	#define MBC_EEPROM				0xfffd  // Sonderindex EEPROM-Block schreiben
	#define MBC_READ				0xfffe	// Sonderindex Lesen
	#define MBC_WRITE				0xffff	// Sonderindex Schreiben

	//===========================================================================
	//= CAN-Nachrichten initialisieren 											=
	//===========================================================================

	#define CAN_MSG_UV					0x00	// Ein-/Ausgabe universal
	#define CAN_MSG_INFO				0x01	// Infoblock
	#define CAN_MSG_ACK_MODUL			0x02	// Bestaetigung Modul
	#define CAN_MSG_ACK_IOREQUEST		0x03	// Bestaetigung IO-Transfer
	#define CAN_MSG_ACK_IOACT			0x04	// Bestaetigung Datentransfer
	#define CAN_MSG_ACK_UPREQUEST		0x05	// Bestaetigung Upgrade
	#define CAN_MSG_ACK_UPACT			0x06	// Bestaetigung Datentransfer
	#define CAN_MSG_S88					0x07	// Kontaktmeldung S88
	#define CAN_MSG_ZYKLUS              0x08    // Anstupsen Rueckmeldung Schaltdecoder
	#define CAN_MSG_CS2_0x00_5_0x0C		0x09	// Geraetekennung
	#define CAN_MSG_CS2_0x00_R_7_0x0C	0x0A	// Geraetekennung Antwort
	#define CAN_MSG_CS2_0x00_R_8_0x0B	0x0B	// Messwerte an CS2
	#define CAN_MSG_CS2_0x00_R_7_0x0B	0x0C	// True/False Konfigwert
	#define CAN_MSG_CS2_0x16			0x0D	// Schaltbefehl an die CS2
	#define CAN_MSG_CS2_0x22_R			0x0E	// S88 an CS2
	#define CAN_MSG_CS2_0x30_R			0x0F	// Alive an CS2
	#define CAN_MSG_CS2_0x3A_R_8		0x10	// Konfigdaten an CS2
	#define CAN_MSG_CS2_0x3A_R_6		0x11	// Acknowledge Konfigdaten an CS2
	
	//===========================================================================
	//= CAN-Befehlsnummern CS2-Kommunikation initialisieren						=
	//= Diese Nummern entsprechen der CAN-ID gemaess Maerklin-Definition		=
	//===========================================================================

	#define CAN_ID_SYSTEM_BEFEHLE				0x00	// Status
	#define CAN_ID_SYSTEM_BEFEHLE_RESPONSE		0x01	// Status Response
	#define CAN_ID_PING							0x30	// Softwarestand Anfrage/Teilnehmerping
	#define CAN_ID_PING_RESPONSE				0x31	// Softwarestand Anfrage/Teilnehmerping Response
	#define CAN_ID_KONFIG						0x3A	// Statusdaten Konfiguration
	#define CAN_ID_KONFIG_RESPONSE				0x3B	// Statusdaten Konfiguration Response
	#define CAN_ID_ZUBEHOER_SCHALTEN			0x16	// Schaltbefehl
	#define CAN_ID_ZUBEHOER_SCHALTEN_RESPONSE	0x17	// Schaltbefehl Response
	#define CAN_ID_S88_EVENT					0x22	// S88 Event
	#define CAN_ID_S88_EVENT_RESPONSE			0x23	// S88 Event Response
	#define CAN_ID_CONNECT6021                  0x44    // Lokuebernahme Connect6021
	#define CAN_ID_CONNECT6021_RESPONSE         0x45    // Lokuebernahme Connect6021 Response

	//===========================================================================
	//= CAN-Befehlsnummern CS2-Kommunikation initialisieren						=
	//= SUB-Command-Nummern zur CAN-ID 0x00										=
	//===========================================================================

	#define CAN_ID_SYSTEM_BEFEHLE_SUB_MW		0x0B	// Status Messwerteabfrage
	#define CAN_ID_SYSTEM_BEFEHLE_SUB_KN		0x0C	// Status Kennung
	
	// LocID-Identifier MBCAN
	
	#define CAN_LOCID_MBCAN						0x18	// D2 von Nachrichten mit LocID D0...D3

	// Anzahl der vordefinierten CAN-Nachrichtentemplates

	#define CAN_MSG_ANZAHL				0x12
	#define CAN_MSG_LAENGE              13
	
	// Array mit vordefinierten CAN-Nachrichtentemplates	

	extern uint8_t can_msg[CAN_MSG_ANZAHL][CAN_MSG_LAENGE]; 
	
	//===========================================================================
	//= CAN-Befehlsnummern PC-Kommunikation	initialisieren						=
	//= Dieser ist der zweite Teil in der Loc-ID der CAN-Nachricht 0x18xx		=
	//===========================================================================

	// PC_DB_H				PC - Datenbanknummer HIGH
	// PC_DB_M				PC - Datenbanknummer MID
	// PC_DB_L				PC - Datenbanknummer LOW
	// PC_KENNER			PC - Geraetekenner und Identifier
	// PC_NEU				PC - Neuanmeldungsanforderung des PC
	// PC_NEU_DATA			PC - Neuanmeldungskanal des PC
	// MD_NEU_DATA			MD - Neuanmeldungskanal des Moduls
	// PC_RESET				PC - Reset durch PC
	// PC_MD_DEL			PC - Modul wurde aus Datenbank geloescht
	// PC_ALIVE				PC - Alivemeldung durch PC angefordert
	// MD_ALIVE				MD - Acknowledge des Moduls auf PC_ALIVE
	// PC_ARRAY				PC - Anfordern, auf das Systemarray des Moduls 
	//							 zuzugreifen
	// MD_ARRAY				MD - Acknowledge des Moduls auf PC_ARRAY
	// PC_ARRAY_DATA		PC - Schreiben/Lesen und ggf. Wert und Systemarray-
	//							 index uebergeben
	// MD_ARRAY_DATA		MD - Ack des Moduls auf PC_ARRAY_DATA und Wert aus 
	//							 dem Systemarray uebergeben
	// PC_UPGRADE			PC - Anfordern, auf das Systemarray des Moduls 
	//							 zuzugreifen
	// MD_UPGRADE			MD - Acknowledge des Moduls auf PC_UPGRADE
	// PC_UPGRADE_DATA		PC - Schreiben/Lesen und ggf. Wert und Systemarray-
	//							 index uebergeben
	// MD_UPGRADE_DATA		MD - Ack des Moduls auf PC_UPGRADE_DATA und Wert 
	//							 aus dem Systemarray uebergeben
	// PC_BOOT				PC - Modul mit neuer Firmware starten
	// MD_S88				MD - S88-Stellungsmeldung
	// MD_ZYKLUS            MD - Anstupsen zur Rueckmeldung fuer Schaltdecoder
	
	#define PC_DB_H				0x00	
	#define PC_DB_M				0x01	
	#define PC_DB_L				0x02	
	#define PC_KENNER			0x03	
	#define PC_NEU				0x04	
	#define PC_NEU_DATA			0x05	
	#define MD_NEU_DATA			0x06	
	#define PC_RESET			0x07	
	#define PC_MD_DEL			0x08	
	#define PC_ALIVE			0x09	
	#define MD_ALIVE			0x0A	
	#define PC_ARRAY			0x0B	
	#define MD_ARRAY			0x0C	
	#define PC_ARRAY_DATA		0x0D	
	#define MD_ARRAY_DATA		0x0E	
	#define PC_UPGRADE			0x0F	
	#define MD_UPGRADE			0x10	
	#define PC_UPGRADE_DATA		0x11	
	#define MD_UPGRADE_DATA		0x12	
	#define PC_BOOT				0x13
	#define MD_S88				0x14	
	#define MD_ZYKLUS           0x15
	
	//===========================================================================
	//= CAN-Nachrichten fuer CS2-Kommunikation initialisieren					=
	//= Die angegebenen Indizes stehen fuer die Startposition der dynamischen	=
	//= Anteile in der Nachricht an die CS2 die von Modul zu Modul				=
	//= unterschiedlich sind oder sich im Betrieb aendern wie z.B. Temperatur	=
	//= Hier sind nur die Indizes gelistet, die bei allen Modulen gleich sind.  =
	//= In den mbc_def.c / .h der Modulen sind ergaenzende Indizes definiert    =
	//===========================================================================

	// INDEX 0			- Allgemeine Angaben zum angeschlossenen Geraet
	// INDEX_ALLG 1.1	- Erster Messwert - Spannungsangabe
	// INDEX_ALLG 1.2	- Zweiter Messwert - Temperaturangabe
	// INDEX_CTRL 2.1	- Seriennummer aus dem Dallas-Chip
	// INDEX_CTRL 2.2	- GUiD
	// INDEX_CTRL 2.3	- Firmware
	// INDEX_CTRL 2.4	- Hardware

	#define ANZMESSWERTE		2					// Anzahl der Messwerte (INDEX 1.x)
	#define ANZKONFIG			4					// Anzahl der Konfigurationskanaele (INDEX 2.x)
	#define CS2PAKETE			5					// Anzahl der 8-Byte-Pakete
	#define INDEX_0				0					// Arrayindex INDEX 0
	#define INDEX_0_ART_NR		11					// Start Artikelnummer in INDEX 0
	#define INDEX_0_TYP			26					// Start TYP in INDEX 0
	#define INDEX_0_SERNR		4					// Start SERNUMMER in INDEX 0
	#define INDEX_1_1			1					// Arrayindex INDEX 1_1
	#define INDEX_1_2			2					// Arrayindex INDEX 1_2
	#define INDEX_2_1			3  					// Arrayindex INDEX 2_1
	#define INDEX_2_1_IN		MARK2
	#define INDEX_2_1_SERNRDS	15					// Start SERNUMMER in INDEX 2_1
	#define INDEX_2_2			4  					// Arrayindex INDEX 2_2
	#define INDEX_2_2_IN		(MARK2+1)
	#define INDEX_2_2_GU_1		15					// 1. Teil GUiD
	#define INDEX_2_2_GU_2		17					// 2. Teil GUiD
	#define INDEX_2_2_GU_3		18					// 3. Teil GUiD
	#define INDEX_2_2_GU_4		22					// 4. Teil GUiD
	#define INDEX_2_3			5  					// Arrayindex INDEX 2_3
	#define INDEX_2_3_IN		(MARK2+2)
	#define INDEX_2_3_FW_1		13					// 1. Teil FW
	#define INDEX_2_3_FW_2		15					// 2. Teil FW
	#define INDEX_2_3_FW_3		16					// 3. Teil FW
	#define INDEX_2_4			6  					// Arrayindex INDEX 2_4
	#define INDEX_2_4_IN		(MARK2+3)
	#define INDEX_2_4_HW_1		13					// 1. Teil HW
	#define INDEX_2_4_HW_2		14					// 2. Teil HW
	#define INDEX_2_4_HW_3		16					// 3. Teil HW
	#define INDEX_2_4_HW_4		17					// 4. Teil HW
	#define INDEX_2_4_HW_5		19					// 5. Teil HW
	#define INDEX_2_4_HW_6		20					// 6. Teil HW
		
	// Definition der Arraypointer zur Bestimmung des jeweiligen
	// Arrays mit den Parameterinformationen für die CSx
	// Hier werden die MARKs zu den ggf. bei den Modulen
	// definierten Indizes beruecksichtigt
	
	#define MARK1               (ANZMESSWERTE+1)
	#define MARK2				(MARK1+ANZMESSWERTEMODUL)
	#define MARK3				(MARK2+ANZKONFIG)
	#define MARK4				(MARK3+ANZKONFIGMODUL)
	
	// Maxinalwerte der Indizes festlegen
	
	#define ANZMWGESAMT			(ANZMESSWERTE + ANZMESSWERTEMODUL)	
	#define ANZKONFGESAMT		(ANZKONFIG + ANZKONFIGMODUL)
	
	// Array mit den Status- und Konfigurationsdaten, die 
	// bei allen Modulen gleich sind
	
	extern uint8_t cs2_index[ANZMESSWERTE+ANZKONFIG+1][CS2PAKETE*8];

	//---------------------------------------------------------------------------

	//===========================================================================
	//= Deklaration von externen Funktionen										=
	//===========================================================================

	//***************************************************************************
	//* Kommunikation vorbereiten												*
	//* Dazu gehoert die Flags zu setzen sowie die HASH-Werte, wenn das Modul   *
	//* eine gueltuge GUiD hat													*
	//***************************************************************************

	void mbc_connect_init ( void );

	//***************************************************************************
	//*  Kommuniziere mit dem PC und der CS2									*
	//*  msg:   	Datenstruktur mit der empfangenen CAN-Nachricht				*
	//***************************************************************************

	void mbc_connect_check ( uint8_t *msg );

#endif  /* _mbc_com_h_ */