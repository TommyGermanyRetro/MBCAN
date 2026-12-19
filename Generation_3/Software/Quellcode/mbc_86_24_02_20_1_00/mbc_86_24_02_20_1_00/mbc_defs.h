//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc86											*
//*******************************************************************************
//* Version:			V1.00													*
//* Hardware:			24.02.20												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			defs.h											        *
//* Erstelldatum:		31.07.2022												*
//* Aenderungen:		-/-										 				*
//*******************************************************************************

#ifndef _MBC_86_
	
	#define _MBC_86_   1
	
	//===========================================================================
	//= Definition CPU-Frequenz  												=
	//===========================================================================
		
	#define F_CPU		16000000UL
	
	//===========================================================================
	//= Definition der Artikelnummer										    =
	//===========================================================================
		
	#define ArtNum1		8
	#define ArtNum2		6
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
	#define HW_4		(0x30 + 2)		// 1er Stelle Monat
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
	#define MCP_CS_BOOT         A,2             // PORT,PIN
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
	#define AD_PLUG				1				// PORT,PIN

	//===========================================================================
	//= Deklaration Relais-Ausgaenge und Rueckmeldungen							=
	//===========================================================================
	
	#define REL_1_L_OUT			D,0				// PORT,PIN
	#define REL_1_R_OUT			D,1				// PORT,PIN
	#define REL_2_L_OUT			D,2				// PORT,PIN
	#define REL_2_R_OUT			D,3				// PORT,PIN
	#define REL_1_IN			A,4				// PORT,PIN
	#define REL_2_IN			A,5				// PORT,PIN
	#define MOT_IN   			D,4				// PORT,PIN

	//===========================================================================
	//= Deklaration Eingaenge													=
	//===========================================================================

	#define IN00				C,0				// PORT,PIN
	#define IN01				C,1				// PORT,PIN
	#define IN02				C,2				// PORT,PIN
	#define IN03				C,3				// PORT,PIN
	#define IN04				C,4				// PORT,PIN
	#define IN05				C,5				// PORT,PIN
	#define IN06				C,6				// PORT,PIN
	#define IN07				C,7				// PORT,PIN

	//---------------------------------------------------------------------------

	//===========================================================================
	//* Sonderbelegung des Systemarrays nach dem Allgemeinblock				    =
	//===========================================================================

	// Laenge modulspezifische Parameter
	// Index Start modulspezifische Parameter
	// S88Addr HIGH
	// S88Addr LOW
	// Eingaenge 9-16
	// Eingaenge 1-8

	#define MBC_86_L_S88		4									
	#define MBC_86_S_S88		MBC_S_GENPURP						
	#define MBC_86_S88_H		modul.sys_array[MBC_86_S_S88]			    
	#define MBC_86_S88_L		modul.sys_array[MBC_86_S_S88 + 1]		    
	#define MBC_86_S88_RM_H		modul.sys_array[MBC_86_S_S88 + 2]		    
	#define MBC_86_S88_RM_L		modul.sys_array[MBC_86_S_S88 + 3]		    
	
	// Anzahl der S88PINS
	// Index Start S88PINS
	// Integrationszeit s88

	#define MBC_86_L_INTS88		16									
	#define MBC_86_S_INTS88	    (MBC_86_L_S88 + MBC_86_S_S88)	    
	#define MBC_86_INTS88		modul.sys_array[MBC_86_S_INTS88]
	
	// Anzahl der DCC-Lok-Adresse
	// Index Start DCC-Lok-Adresse
	// DCC-Lok-Adresse

	#define MBC_86_L_DCCLOK		1
	#define MBC_86_S_DCCLOK	    (MBC_86_L_INTS88 + MBC_86_S_INTS88)
	#define MBC_86_DCCLOK		modul.sys_array[MBC_86_S_DCCLOK]	
	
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

	#define EE_86_S88Addr		0x0A				// ID Block Adresse
	#define EE_86_S88Timing	    0x0B				// ID Block Timing
	#define EE_86_LOK			0x0C				// ID Block DCC-Lok-Adresse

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
	
	extern uint8_t can_msg_fx[13];
	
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



