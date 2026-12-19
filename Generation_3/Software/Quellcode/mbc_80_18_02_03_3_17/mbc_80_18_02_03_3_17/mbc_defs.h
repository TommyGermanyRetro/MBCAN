//*******************************************************************************
//* HEADER																		*
//* Definitionen zu den mbc-Modulen mbc80								   		*
//*******************************************************************************
//* Version:			V3.17													*
//* Hardware:			18.02.03												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.h												*
//* Erstelldatum:		01.10.2021												*
//* Aenderungen:		05.03.2017 - Baudraten BT und RS  						*
//*                     03.02.2018 - Neue Hardwareversion                       *
//*						29.01.2020 - CS3-Funktionalitaet als L88 ergaenzt		*
//*						22.12.2020 - L88-SW-Version aenderbar                   *
//*                     15.10.2021 - Protokollverbesserungen					*
//*                     06.11.2021 - WLAN-Addon-Versionb erstellt               *
//*						16.01.2022 - Rueckmeldeprozess optimiert                *
//*						04.02.2022 - Zentralenerkennung                         *
//*                     17.10.2022 - DS18B20 integriert                         *
//*						24.02.2023 - Rocrail-Funktionen ergaenzt				*
//*******************************************************************************

#ifndef _mbc_80_
	
	#define _mbc_80_   1
	
	//===========================================================================
	//= Definition CPU-Frequenz  												=
	//===========================================================================
	
	#define F_CPU		16000000UL
	
	//===========================================================================
	//= Definition Artikelnummer												=
	//===========================================================================
	
	#define ArtNum1     8
	#define ArtNum2     0
	#define ArtNum3     0
	#define ArtNum4     1

	#define CArtNum4    (0x30 + ArtNum4)
	#define CArtNum3    (0x30 + ArtNum3)
	#define CArtNum2    (0x30 + ArtNum2)
	#define CArtNum1    (0x30 + ArtNum1)

	#define SW_1        (0x30 + 3)
	#define SW_2        (0x30 + 1)
	#define SW_3        (0x30 + 7)
	
	#define HW_1		(0x30 + 1)		// 10er Stelle Jahr
	#define HW_2		(0x30 + 8)		// 1er Stelle Jahr
	#define HW_3		(0x30 + 0)		// 10er Stelle Monat
	#define HW_4		(0x30 + 2)		// 1er Stelle Monat
	#define HW_5		(0x30 + 0)		// 10er Stelle Tag
	#define HW_6		(0x30 + 3)		// 1er Stelle Tag
	
	//===========================================================================
	//=  Definition CAN-Busnummer												=
	//===========================================================================	
	
	#define CAN_MBCAN			0
	#define CAN_CS2				1	
	
	//===========================================================================
	//= Pinbelegungen fuer Ansteuerung der MCP2515-Bausteine					=
	//===========================================================================

	#define	MCP_CS_CH0			B,4				// PORT,PIN
	#define	MCP_CS_CH1			C,0				// PORT,PIN
	#define MCP_INT_CH0			B,2				// PORT,PIN
	#define MCP_INT_CH1			C,1				// PORT,PIN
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
	//= Deklaration A/D-Wandler													=
	//===========================================================================
	
	#define AD_SPG				0				// Spannung auf dem MBC-Bus
	#define AD_PLUG				1				// Spannung vom Steckernetzteil

	//===========================================================================
	//= Pinbelegungen Bluetooth-Moduls											=
	//===========================================================================
	
	#define MBC_BT_STATE		A,6				// PORT,PIN
	#define MBC_BT_CONNECT		A,7				// PORT,PIN
	
	//===========================================================================
	//= Pinbelegungen Terminierung												=
	//===========================================================================
	
	#define MBC_TERM_OUT		C,5				// PORT,PIN
	#define MBC_TERM_IN0		C,7				// PORT,PIN
	#define MBC_TERM_IN1		C,6				// PORT,PIN
	
	//---------------------------------------------------------------------------

	//===========================================================================
	//= Sonderbelegung des Systemarrays im nach dem Allgemeinblock				=
	//===========================================================================

	// MBC_80_L_BT_PW		Laenge modulspezifische Parameter
	// MBC_80_S_BT_PW		Index Start modulspezifische Parameter
	// MBC_80_BT_PW			Array mit dem Password des Moduls
	
	// Aus Kompatibilitaetsgruenden zu alten HW-Versionen

	#define MBC_80_L_BT_PW			4									
	#define MBC_80_S_BT_PW			MBC_S_GENPURP						
	#define MBC_80_BT_PW			modul.sys_array[MBC_80_S_BT_PW]			

	// MBC_80_L_BT_NAME		Laenge des Modulnamens
	// MBC_80_S_BT_NAME		Index Start Modulname
	// MBC_80_BT_NAME		Array mit dem Name des Moduls
	
	// Aus Kompatibilitaetsgruenden zu alten HW-Versionen

	#define MBC_80_L_BT_NAME		5									
	#define MBC_80_S_BT_NAME		(MBC_80_L_BT_PW + MBC_80_S_BT_PW)	
	#define MBC_80_BT_NAME			modul.sys_array[MBC_80_S_BT_NAME]	
	
	// MBC_80_L_L88_SW		Laenge der Softwareversion des L88
	// MBC_80_S_L88_SW		Index Start Softwareversion des L88
	// MBC_80_L88_SW		Array mit der Softwareversion des L88

	#define MBC_80_L_L88_SW			2
	#define MBC_80_S_L88_SW 		(MBC_80_L_BT_NAME + MBC_80_S_BT_NAME)
	#define MBC_80_L88_SW_1			modul.sys_array[MBC_80_S_L88_SW]
	#define MBC_80_L88_SW_2			modul.sys_array[MBC_80_S_L88_SW + 1]
	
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

	// #define EE_xxx				0x0A			// .....
		
	#define EE_BT_Passwort		0x0A			// Aus Kompatibilitaetsgruenden zu alten HW-Versionen
	#define EE_BT_Name			0x0B			// Aus Kompatibilitaetsgruenden zu alten HW-Versionen
	#define EE_L88_SW			0x0C			// ID Block SW-Version L88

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




