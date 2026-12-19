//*******************************************************************************
//* HEADER																		*
//* Definitionen zu den mbc-Modulen mbc-81								   		*
//*******************************************************************************
//* Version:			V2.16													*
//* Hardware:			18.02.12												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.h												*
//* Erstelldatum:		02.10.2016			  									*
//*	Aenderungen:		31.03.2018 - Anpassungen zu Auto-Aus und Meldezyklus	*
//*						28.11.2019 - AUS-Befehl beim loslassen der Taste        *
//*						29.01.2020 - Vorbereitung auf CS3-Kommunikation			*
//*						09.07.2021 - BUS-0-Matrixfunktion ergaenzt              *
//*						05.02.2022 - CAN-Empfindlichkeit angepasst				*
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*******************************************************************************

#ifndef _mbc_81_
	
	#define _mbc_81_   1
	
	//===========================================================================
	//= Definition CPU-Frequenz  												=
	//===========================================================================
		
	#define F_CPU		16000000UL
	
	//===========================================================================
	//=  Definition Artikelnummer												=
	//===========================================================================
	
	#define ArtNum1		8
	#define ArtNum2		1		// Hilfswert, wird durch die Bestueckung bestimmt
	#define ArtNum3		0
	#define ArtNum4		1

	#define CArtNum4	(0x30 + ArtNum4)
	#define CArtNum3	(0x30 + ArtNum3)
	#define CArtNum2	(0x30 + ArtNum2)
	#define CArtNum1	(0x30 + ArtNum1)
	
	#define SW_1		(0x30 + 2)
	#define SW_2		(0x30 + 1)
	#define SW_3		(0x30 + 6)
	
	#define HW_1		(0x30 + 1)		// 10er Stelle Jahr
	#define HW_2		(0x30 + 8)		// 1er Stelle Jahr
	#define HW_3		(0x30 + 0)		// 10er Stelle Monat
	#define HW_4		(0x30 + 2)		// 1er Stelle Monat
	#define HW_5		(0x30 + 1)		// 10er Stelle Tag
	#define HW_6		(0x30 + 2)		// 1er Stelle Tag
	
	//===========================================================================
	//=  Definition CAN-Busnummer												=
	//===========================================================================	
	
	#define CAN_MBCAN			0
	
	//===========================================================================
	//= Pinbelegungen fuer Ansteuerung der MCP2515-Bausteine					=
	//===========================================================================

	#define	MCP_CS_CH0			B,4				// PORT,PIN
	#define	SPI_MOSI			B,5				// PORT,PIN
	#define	SPI_MISO			B,6				// PORT,PIN
	#define	SPI_SCK				B,7				// PORT,PIN
	
	//===========================================================================
	//= Pinbelegungen fuer Ansteuerung des DS1820								=
	//===========================================================================

	#define OWIPIN				B,0				// PORT,PIN
	
	//===========================================================================
	//= Pinbelegungen zum Ruecksetzen des Moduls								=
	//===========================================================================
	
	#define MBC_RESET			A,3				// PORT,PIN

	//===========================================================================
	//= Pinbelegungen zum BOOT-EEPROM											=
	//===========================================================================
	
	#define MCP_CS_BOOT			A,2				// PORT,PIN

	//===========================================================================
	//= Deklaration zur Status-LEDS												=
	//===========================================================================

	#define LEDPORTHOST			PORTB			// Port der StatusLED
	#define LEDPORT				B				// Portbuchstabe der StatusLED
	#define LEDPINGRN			1				// PIN der gruenen StatusLED
	#define LEDPINROT			3				// PIN der roten StatusLED
	
	//===========================================================================
	//= Deklaration zu den Stellungs-LEDS										=
	//===========================================================================
	
	#define L01					A,6				// PORT,PIN
	#define L02					A,7				// PORT,PIN
	#define L03					C,7				// PORT,PIN
	#define L04					C,6				// PORT,PIN
	#define L05					C,5				// PORT,PIN
	#define L06					C,4				// PORT,PIN
	#define L07					C,3				// PORT,PIN
	#define L08					C,2				// PORT,PIN
	#define L09					D,0				// PORT,PIN
	#define L10					D,1				// PORT,PIN
	#define L11					D,2				// PORT,PIN
	#define L12					D,3				// PORT,PIN
	#define L13					D,4				// PORT,PIN
	#define L14					D,5				// PORT,PIN
	#define L15					D,6				// PORT,PIN
	#define L16					D,7				// PORT,PIN
	
	//===========================================================================
	//= Deklaration zu den Tasterpins am PCF8574								=
	//===========================================================================
	
	#define TASTER				{0,1,2,3,7,6,5,4}
	
	//===========================================================================
	//= Deklaration MUX-Eingaenge A/D-Wandler									=
	//===========================================================================	
	
	#define AD_SPG				0				// Versorgungsspannung
	#define AD_PLUG				1				// Steckernetzteilspannung

	//---------------------------------------------------------------------------

	//===========================================================================
	//= Sonderbelegung des Systemarrays nach dem Allgemeinblock				    =
	//===========================================================================

	#define MBC_81_L_MM		2									    // Laenge modulspezifische Parameter
	#define MBC_81_S_MM		MBC_S_GENPURP						    // Index Start modulspezifische Parameter
	#define MBC_81_MM_H		modul.sys_array[MBC_81_S_MM]	        // MMAddr HIGH
	#define MBC_81_MM_L		modul.sys_array[MBC_81_S_MM + 1]        // MMAddr LOW
	
	#define MBC_81_L_STATUS	1									    // Laenge modulspezifische Parameter
	#define MBC_81_S_STATUS	(MBC_81_L_MM + MBC_81_S_MM)			    // Index Start modulspezifische Parameter
	#define MBC_81_STATUS	modul.sys_array[MBC_81_S_STATUS]        // Nutzung des Moduls

	//---------------------------------------------------------------------------		

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ START																	+
	//+ EEPROM-Daten und Funktionen fuer modulspezifische Parameterdaten		+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	//===========================================================================
	//= Externe Parameter fuer die EEPROM-Steuerung     						=
	//===========================================================================
	
	//***************************************************************************
	//* Definition von EEPROM-Identifier										*
	//***************************************************************************
	//* Hier werden die Schluesselindizes fuer die zusaetzlichen modulbezogenen *
	//* EEPROM-Parameter festgelegt. Aus Systemgruenden sollten diese mit dem   *
	//* Wert 0x0A starten														*
	//***************************************************************************

	// #define EE_xxx			0x0A				// .....

    #define EE_81_MMAddr		0x0A				// ID Block Adresse
	#define EE_81_Nutzung		0x0B				// ID Block Nutzung
	
	//---------------------------------------------------------------------------
	
	//===========================================================================
	//= Externe Funktionen fuer die EEPROM-Steuerung   							=
	//===========================================================================

	//***************************************************************************
	//* Parameterdaten aus dem EEPROM lesen 									*
	//***************************************************************************
	//* Routine zum Lesen der modulspezifischen EEPROM-Daten					*
	//***************************************************************************

	void mbc_eeprom_read_para ( void );

	//***************************************************************************
	//* Parameterdaten in das EEPROM schreiben									*
	//* block: Identifier des zu schreibenden Blocks (0x0A....)					*
	//***************************************************************************
	//* Routine zum Schreiben der modulspezifischen EEPROM-Daten				*
	//* im durch block angegebenen Schluesselindex								*
	//***************************************************************************
	
	void mbc_eeprom_write_para ( uint8_t block );
	
	//***************************************************************************
	//* Parameterdaten im EEPROM loeschen								        *
	//***************************************************************************
	//* Routine zum Loeschen der modulspezifischen EEPROM-Daten					*
	//***************************************************************************
	
	void mbc_eeprom_erase_para ( void );
		
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ ENDE																	+
	//+ EEPROM-Daten für modulspezifische Parameterdaten						+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	//---------------------------------------------------------------------------
	
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ Start																	+
	//+ Modulspezifische CAN-Nachrichten										+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	//===========================================================================
	//= Definition von externen Variablen										=
	//===========================================================================

	//***************************************************************************
	//* Erweiterung der CAN-Nachrichten										    *
	//***************************************************************************	
		
	// extern uint8_t can_msg_xyz[17];
	
	//===========================================================================
	//= Definition der externen Funktionen										=
	//===========================================================================

	//***************************************************************************
	//* CAN-Parameter HASH und GUiD initialisieren fuer externe CAN-MSG         *
	//* Diese Funktion wird in mbc_com.c benoetigt								*
	//***************************************************************************
	//* Wenn es zusaetzliche CAN-Nachrichten gibt die GUiD und HASH benoetigen  *
	//* dann uebernehme diese													*
	//***************************************************************************

	void mbc_interface_hash_init_extern( void );
	
	//***************************************************************************
	//* Softwareversion fuer Maerklin-spezifische Module (z.B. Booster, L88     *
	//* Diese Funktion wird in mbc_com.c benoetigt								*
	//***************************************************************************
	//* Maerklin-spezifische Module wie L88 und Booster muessen simulierte      *
	//* Softwareversionen erhalten um die Updateanforderungen der CSx zu     	*
	//* umgehen																	*
	//***************************************************************************	
	
	void mbc_interface_sw_init_extern( void );
	
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ ENDE																	+
	//+ Modulspezifische CAN-Nachrichten										+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	//---------------------------------------------------------------------------

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ START																	+
	//+ Modulspezifische CSx-GUI-Parameter										+
	//+ Diese werden in mbc_com.c und .h benoetigt								+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	//===========================================================================
	//= Definition von externen Variablen										=
	//===========================================================================
	
	//***************************************************************************
	//* Modulspezifische Parameter zur Anzeige und Verwaltung in der CSx-GUI	*
	//***************************************************************************
	
	#define ANZMESSWERTEMODUL	0	// Anzahl der modulspez. Messwerte 
	#define ANZKONFIGMODUL		0   // Anzahl der modulspez. Konfigurationskanaele
	#define CS2PAKETEMODUL      5   // Anzahl der 8 Byte Pakete je Index

	// Array mit den modulspezifischen Status- und Konfigurationsdaten
	
	extern uint8_t cs2_index_ex[ANZMESSWERTEMODUL+ANZKONFIGMODUL][CS2PAKETEMODUL*8];

	//===========================================================================
	//= Definition von externen Funktionen										=
	//===========================================================================
	
	//***************************************************************************
	//* Funktion zur Beantwortung der Anfragen der CSx zu modulspezifischen		*
	//* Messwerten zur Anzeige und Verwaltung in der CSx-GUI					*
	//* kanal:  Messkanalnummer													*
	//***************************************************************************	
	
	 void mbc_cs2_index_messwerte_extern(uint8_t kanal);
	 
	//***************************************************************************
	//* Funktion zur Beantwortung der Anfragen der CSx zu modulspezifischen		*
	//* Parametern zur Anzeige und Verwaltung in der CSx-GUI					*
	//* *msg:  CAN-Nachricht													*
	//***************************************************************************	
	
	 void mbc_cs2_index_parameter_extern(uint8_t *msg);
	
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ ENDE																	+
	//+ Modulspezifische CSx-GUI-Parameter										+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	//---------------------------------------------------------------------------

#endif /* _mbc_defs_h_ */



