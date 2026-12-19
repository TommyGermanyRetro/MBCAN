//*******************************************************************************
//* HEADER																		*
//* Definitionen zu den mbc-Modulen mbc82								   		*
//*******************************************************************************
//* Hier werden modulspezifische Parameter und Funktionen definiert             *
//*******************************************************************************
//* Version:			1.01													*
//* Hardware:			24.05.01												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.h												*
//* Erstelldatum:		01.04.2024												*
//* Aenderungen:		29.07.2024 - CS-Kenner angepasst    			  		*
//*******************************************************************************

#ifndef _mbc_93_
	
	#define _mbc_93_   1
	
	//===========================================================================
	//= Definition Artikelnummer												=
	//===========================================================================
	
	#define ArtNum1     9
	#define ArtNum2     3
	#define ArtNum3     0
	#define ArtNum4     1

	#define CArtNum4    (0x30 + ArtNum4)
	#define CArtNum3    (0x30 + ArtNum3)
	#define CArtNum2    (0x30 + ArtNum2)
	#define CArtNum1    (0x30 + ArtNum1)

	#define SW_1        (0x30 + 1)
	#define SW_2        (0x30 + 0)
	#define SW_3        (0x30 + 1)
	
	#define HW_1		(0x30 + 2)		// 10er Stelle Jahr
	#define HW_2		(0x30 + 4)		// 1er Stelle Jahr
	#define HW_3		(0x30 + 0)		// 10er Stelle Monat
	#define HW_4		(0x30 + 5)		// 1er Stelle Monat
	#define HW_5		(0x30 + 0)		// 10er Stelle Tag
	#define HW_6		(0x30 + 1)		// 1er Stelle Tag
	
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
	//= Pinbelegungen zum Luefter    											=
	//===========================================================================
		
	#define DIMMER				D,7				// PORT,PIN
	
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
	
	//---------------------------------------------------------------------------

	//===========================================================================
	//= Sonderbelegung des Systemarrays nach dem Allgemeinblock					=
	//===========================================================================
	//= Der Beginn des Sonderblocks ist mit MBC_S_GENPURP definiert             =
	//= und ergibt sich aus dem Allgemeinblock									=
	//===========================================================================
	
	// MBC_93_L_PARA				Laenge Parametersatz
	// MBC_93_S_PARA				Index Start Parametersatz
	// MBC_93_STATUS				Booster aktiv BIT x, Kurzschluss BIT y

	#define MBC_93_L_PARA			1
	#define MBC_93_S_PARA			MBC_S_GENPURP
	#define MBC_93_STATUS			modul.sys_array[MBC_93_S_PARA]
	
	// MBC_93_L_SW					Laenge der Softwareversion des L88
	// MBC_93_S_SW					Index Start Softwareversion des L88
	// MBC_93_SW_x					Array mit der Softwareversion des L88

	#define MBC_93_L_SW				2
	#define MBC_93_S_SW 			(MBC_93_L_PARA + MBC_93_S_PARA)
	#define MBC_93_SW_1				modul.sys_array[MBC_93_S_SW]
	#define MBC_93_SW_2				modul.sys_array[MBC_93_S_SW + 1]
	
	// MBC_93_L_SH					Laenge Kurzschlusslaenge
	// MBC_93_S_SH					Index Start Kurzschlusslaenge
	// MBC_93_SH					Kurzschlusslaenge

	#define MBC_93_L_SH				1
	#define MBC_93_S_SH 			(MBC_93_L_SW + MBC_93_S_SW)
	#define MBC_93_SH				modul.sys_array[MBC_93_S_SH]
		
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
		
	#define EE_93_SW				0x0A			// Softwareversion
	#define EE_93_SH				0x0B			// Kurzschlusslaenge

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
		
	extern uint8_t can_msg_booster_stop[17] ;
	extern uint8_t can_msg_booster_stop_response[17]   ;
	extern uint8_t can_msg_booster_go_response[17]   ;
	extern uint8_t can_msg_time[17];
	extern uint8_t can_msg_konfig_ok[17];
	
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
	
	#define ANZMESSWERTEMODUL	2	// Anzahl der modulspez. Messwerte 
	#define ANZKONFIGMODUL		1   // Anzahl der modulspez. Konfigurationskanaele
	#define CS2PAKETEMODUL      5   // Anzahl der 8 Byte Pakete je Index
	
	#define INDEX_1_1_EX		MARK1		// Arrayindex Messwerte extern
	#define INDEX_1_2_EX		(MARK1+1)	// Arrayindex Messwerte extern
	#define INDEX_2_1_EX		MARK3		// Arrayindex Parameter extern
	
	#define INDEX_1_1_EXA		0			// Arrayindex Messwerte cs2_index_ex
	#define INDEX_1_2_EXA		1			// Arrayindex Messwerte cs2_index_ex
	#define INDEX_2_1_EXA		2			// Arrayindex Parameter cs2_index_ex
	#define INDEX_2_1_EXA_KSLAT 7			// Arrayindex Parameter Latenzzeit Kurzschluss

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



