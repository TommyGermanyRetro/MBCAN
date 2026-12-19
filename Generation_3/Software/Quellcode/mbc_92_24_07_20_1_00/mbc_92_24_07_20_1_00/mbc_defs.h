//*******************************************************************************
//* HEADER																		*
//* Definitionen zu den mbc-Modulen mbc-92								   		*
//*******************************************************************************
//* Version:			V1.00													*
//* Hardware:			24.07.20												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.h												*
//* Erstelldatum:		01.04.2024				  								*
//*	Aenderungen:		-/-                                                     *
//*******************************************************************************

#ifndef _mbc_92_
	
	#define _mbc_92_   1
	
	//===========================================================================
	//=  Definition Artikelnummer												=
	//===========================================================================
	
	#define ArtNum1		9
	#define ArtNum2		2		
	#define ArtNum3		0
	#define ArtNum4		1

	#define CArtNum4	(0x30 + ArtNum4)
	#define CArtNum3	(0x30 + ArtNum3)
	#define CArtNum2	(0x30 + ArtNum2)
	#define CArtNum1	(0x30 + ArtNum1)
	
	#define SW_1		(0x30 + 1)
	#define SW_2		(0x30 + 0)
	#define SW_3		(0x30 + 0)
	
	#define HW_1		(0x30 + 2)		// 10er Stelle Jahr
	#define HW_2		(0x30 + 4)		// 1er Stelle Jahr
	#define HW_3		(0x30 + 0)		// 10er Stelle Monat
	#define HW_4		(0x30 + 7)		// 1er Stelle Monat
	#define HW_5		(0x30 + 2)		// 10er Stelle Tag
	#define HW_6		(0x30 + 0)		// 1er Stelle Tag
	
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
	//= Deklaration MUX-Eingaenge A/D-Wandler									=
	//===========================================================================	
	
	#define AD_SPG				0				// Versorgungsspannung
	#define AD_PLUG				1				// Steckernetzteilerkennung
		
	//===========================================================================
	//= Deklaration Relais-Ausgaenge und Rueckmeldungen							=
	//===========================================================================
		
	#define REL_1_L_OUT			C,0				// PORT,PIN
	#define REL_1_R_OUT			C,1				// PORT,PIN
	#define REL_2_L_OUT			C,2				// PORT,PIN
	#define REL_2_R_OUT			C,3  			// PORT,PIN
	#define REL_3_L_OUT			C,4				// PORT,PIN
	#define REL_3_R_OUT			C,5				// PORT,PIN
	#define REL_4_L_OUT			C,6				// PORT,PIN
	#define REL_4_R_OUT			C,7				// PORT,PIN
	
	//===========================================================================
	//= Deklaration Keyboard                        							=
	//===========================================================================
		
	#define IN_1_G			    D,0				// PORT,PIN
	#define IN_1_R				D,1				// PORT,PIN
	#define IN_2_G				D,2				// PORT,PIN
	#define IN_2_R				D,3				// PORT,PIN
	#define IN_3_G				D,4 			// PORT,PIN
	#define IN_3_R				D,5				// PORT,PIN
	#define IN_4_G				D,6				// PORT,PIN
	#define IN_4_R				D,7				// PORT,PIN
	
	//===========================================================================
	//= Deklaration Stellungsanzeige                  							=
	//===========================================================================
	
	#define REL_1_L_LED         A,4
	#define REL_2_L_LED         A,5
	#define REL_3_L_LED         A,6
	#define REL_4_L_LED         A,7
	
	//---------------------------------------------------------------------------

	//===========================================================================
	//= Sonderbelegung des Systemarrays im nach dem Allgemeinblock				=
	//===========================================================================

	#define MBC_92_L_MM			6									// Laenge modulspezifische Parameter
	#define MBC_92_S_MM			MBC_S_GENPURP						// Index Start modulspezifische Parameter
	#define MBC_92_MM_H			modul.sys_array[MBC_92_S_MM]		// MMAddr HIGH
	#define MBC_92_MM_L			modul.sys_array[MBC_92_S_MM + 1]	// MMAddr LOW
	#define MBC_92_MM			modul.sys_array[MBC_92_S_MM + 2]	// Stellung der Aktoren
	#define MBC_92_MM_ART		modul.sys_array[MBC_92_S_MM + 3]	// Art der Aktoren
	#define MBC_92_AUS			modul.sys_array[MBC_92_S_MM + 4]	// Auto-Aus
	#define MBC_92_RUECK		modul.sys_array[MBC_92_S_MM + 5]	// Zwangsrueckmeldung

	#define MBC_92_L_ZEIT	    4									// Laenge MM-Spulenzeit
	#define MBC_92_S_ZEIT	    (MBC_92_L_MM + MBC_92_S_MM)	        // Index Start MM-Spulenzeit
	#define MBC_92_TIO			modul.sys_array[MBC_92_S_ZEIT]		// Einschaltzeit MM-Spulen
		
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

	#define EE_92_MMAddr		0x0A				// ID Block Adresse
	#define EE_92_MM_TIMING		0x0B				// ID Block Timing
	#define EE_92_MM_ART	    0x0C				// ID Block Art der Aktoren
	#define EE_92_AUS			0x0D				// ID Block Aus
	#define EE_92_RUECK			0x0E				// ID Block Zwangsrueckmeldung
	#define EE_92_AKTOR			0x0F				// ID Block Aktorenstellung
	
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



