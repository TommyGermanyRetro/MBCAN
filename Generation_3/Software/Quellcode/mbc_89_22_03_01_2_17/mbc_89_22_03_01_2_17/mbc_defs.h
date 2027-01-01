//*******************************************************************************
//* HEADER																		*
//* Definitionen zu den mbc-Modulen mbc-89								   		*
//*******************************************************************************
//* Version:			V2.17													*
//* Hardware:			22.03.01												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			defs.h													*
//* Erstelldatum:		02.04.2018				  								*
//* Aenderungen:		09.11.2021 - Neue Hardwareversion						*
//*                     20.08.2022 - Korrektur I2C-Kommunikation				*
//*						04.09.2022 - Veraenderbare I2C-Frequenz eingefuegt		*
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*                     01.01.2027 - Decoder 80 am Gleis korrigiert             *
//*******************************************************************************

#ifndef _mbc_89_
	
	#define _mbc_89_   1

	//---------------------------------------------------------------------------
	
	//===========================================================================
	//= Definition der Controllerfrequenz          								=
	//===========================================================================

	#ifndef F_CPU
	#define F_CPU  18432000UL
	#endif
	
	//---------------------------------------------------------------------------

	//===========================================================================
	//=  Definition Artikelnummer												=
	//===========================================================================
	
	#define ArtNum1		8
	#define ArtNum2		9		
	#define ArtNum3		0
	#define ArtNum4		2

	#define CArtNum4	(0x30 + ArtNum4)
	#define CArtNum3	(0x30 + ArtNum3)
	#define CArtNum2	(0x30 + ArtNum2)
	#define CArtNum1	(0x30 + ArtNum1)
	
	#define SW_1		(0x30 + 2)
	#define SW_2		(0x30 + 1)
	#define SW_3		(0x30 + 7)
	
	#define HW_1		(0x30 + 2)		// 10er Stelle Jahr
	#define HW_2		(0x30 + 2)		// 1er Stelle Jahr
	#define HW_3		(0x30 + 0)		// 10er Stelle Monat
	#define HW_4		(0x30 + 3)		// 1er Stelle Monat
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

	#define OWIPIN				B,0				// PORT,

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
	//= Deklaration TRACK-PIN (INT0)											=
	//===========================================================================

	#define TRACKPORT		    D				// Track-Signal-Port
	#define TRACKPIN			2				// Track-Signal-Pin
	
	//===========================================================================
	//= Deklaration MUX-Eingaenge A/D-Wandler									=
	//===========================================================================	
	
	#define AD_SPG				0				// Versorgungsspannung
	#define AD_PLUG				1				// Steckernetzteilerkennung

	//===========================================================================
	//= Deklaration CU6021-Connect												=
	//===========================================================================
	
	#define CU_EXT				C,5				// CU angesteckt
	#define CU_STOP_OUT			C,4				// STOP Ausgang
	#define CU_STOP_IN			C,3				// STOP Eingang
	#define CU_GO_OUT			C,7				// GO Ausgang
	#define CU_GO_IN			C,6				// GO Eingang
	#define CU_SCL				C,0				// GO Eingang
	#define CU_SDA  			C,1				// GO Eingang

	//---------------------------------------------------------------------------

	//===========================================================================
	//= Sonderbelegung des Systemarrays nach dem Allgemeinblock				    =
	//===========================================================================
 	
	// MBC_89_L_6021_SW		Laenge der Softwareversion des L88
	// MBC_89_S_6021_SW		Index Start Softwareversion des L88
	// MBC_89_6021_SW		Array mit der Softwareversion des L88

	#define MBC_89_L_6021_SW		2
	#define MBC_89_S_6021_SW 		MBC_S_GENPURP
	#define MBC_89_6021_SW_1		modul.sys_array[MBC_89_S_6021_SW]
	#define MBC_89_6021_SW_2		modul.sys_array[MBC_89_S_6021_SW + 1]
	
	// MBC_89_L_LOKS		Laenge lokspezifische Parameter
	// MBC_89_S_LOKS		Index Start lokspezifische Parameter
	// MBC_89_STEP			Schrittweite Protokoll
	// MBC_89_LOKS_ITEMS	Anzahl der Eigenschaften von MBC_89_LOKS
	// MBC_89_LOKS			Lok-Speicher
	//						*( mm_lok )		= 0x00; Speed
	//						*( mm_lok + 1 ) = 0x00; Dir
	//						*( mm_lok + 2 ) = 0x00; F0
	//						*( mm_lok + 3 ) = 0x00; F1...F4
	//						*( mm_lok + 4 ) = 0x00; GUiD 4
	//						*( mm_lok + 5 ) = 0x00; GUiD 3
	//						*( mm_lok + 6 ) = 0x00; GUiD 2
	//						*( mm_lok + 7 ) = 0x00; GUiD 1
	//						*( mm_lok + 8 ) = 0x00; 6021Connect
	//						*( mm_lok + 9 ) = 0x00; INFRAConnect
	
	#define MBC_89_L_LOKS			810
	#define MBC_89_S_LOKS			(MBC_89_S_6021_SW + MBC_89_L_6021_SW)
	#define MBC_89_LOKS				modul.sys_array[MBC_89_S_LOKS] 
	#define MBC_89_STEP  			68UL
	#define MBC_89_LOKS_ITEMS		10
	#define MBC_89_LOK_SPEED        *( mm_lok )
	#define MBC_89_LOK_DIR          *( mm_lok + 1 )
	#define MBC_89_LOK_F0           *( mm_lok + 2 )
	#define MBC_89_LOK_FX           *( mm_lok + 3 ) 
	#define MBC_89_LOK_ADDR_4		*( mm_lok + 4 )
	#define MBC_89_LOK_ADDR_3		*( mm_lok + 5 )
	#define MBC_89_LOK_ADDR_2		*( mm_lok + 6 )
	#define MBC_89_LOK_ADDR_1		*( mm_lok + 7 )
	#define MBC_89_LOK_MAPPED       *( mm_lok + 8 )
	#define MBC_89_LOK_INFRA        *( mm_lok + 9 )
	
	// MBC_89_L_MAGNET		Laenge magnetartikelspezifische Parameter
	// MBC_89_S_MAGNET		Index Start magnetartikelspezifische Parameter
	// MBC_89_MAGNET		Protokollspeicher MM2/DCC fuer Keyboard
	
	#define MBC_89_L_MAGNET			65
	#define MBC_89_S_MAGNET			(MBC_89_L_LOKS + MBC_89_S_LOKS)
	#define MBC_89_MAGNET			modul.sys_array[MBC_89_S_MAGNET]
	
	// MBC_89_L_ZENTRALE	Laenge Angaben zur Zentrale
	// MBC_89_S_ZENTRALE	Index Angaben zur Zentrale
	// MBC_89_ZENTRALE		Angaben zur Zentrale
	
	#define MBC_89_L_ZENTRALE		1
	#define MBC_89_S_ZENTRALE		(MBC_89_L_MAGNET + MBC_89_S_MAGNET)
	#define MBC_89_ZENTRALE			modul.sys_array[MBC_89_S_ZENTRALE]
	
	// MBC_89_L_BASIS		Laenge Angabe zur MM-Basis
	// MBC_89_S_BASIS		Index Angaben zur MM-Basis
	// MBC_89_BASIS			Angaben zur MM-Basis
	
	#define MBC_89_L_BASIS			1
	#define MBC_89_S_BASIS			(MBC_89_L_ZENTRALE + MBC_89_S_ZENTRALE)
	#define MBC_89_BASIS			modul.sys_array[MBC_89_S_BASIS]	
	
	// MBC_89_L_I2C			Laenge Angabe zur I2C-Frequenz
	// MBC_89_S_I2C			Index Angaben zurI2C-Frequenz
	// MBC_89_I2C			Angaben zur I2C-Frequenz
	
	#define MBC_89_L_I2C			1
	#define MBC_89_S_I2C			(MBC_89_L_BASIS + MBC_89_S_BASIS)
	#define MBC_89_I2C				modul.sys_array[MBC_89_S_I2C]
	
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

	// #define EE_xxx			0x0A			// .....
	
	#define EE_6021_SW			0x0A			// ID Block SW-Version 6021Connect
	#define EE_MM_DCC			0x0B			// ID Block Protokoll Magnetartikel
	#define EE_ZENTRALE			0x0C			// ID Block Angabe zur Zentrale
	#define EE_BASIS            0x0D            // ID Block Basis x von 4
	#define EE_I2C              0x0E            // ID Block I2C-Frequenz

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
		
	extern uint8_t can_msg_booster_stop[13] ;
	extern uint8_t can_msg_booster_stop_response[13];
	extern uint8_t can_msg_booster_go[13] ;
	extern uint8_t can_msg_booster_go_response[13];
	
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



