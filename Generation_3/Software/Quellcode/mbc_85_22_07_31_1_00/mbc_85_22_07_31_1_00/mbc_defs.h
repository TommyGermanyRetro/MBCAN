//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc85											*
//*******************************************************************************
//* Version:			V1.00													*
//* Hardware:			31.07.2022												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			defs.h											        *
//* Erstelldatum:		31.07.2022												*
//* Aenderungen:		-/-										 				*
//*******************************************************************************

#ifndef _MBC_85_
	
	#define _MBC_85_   1
	
	//===========================================================================
	//= Definition CPU-Frequenz  												=
	//===========================================================================
		
	#define F_CPU		16000000UL
	
	//===========================================================================
	//= Definition der Artikelnummer										    =
	//===========================================================================
		
	#define ArtNum1		8
	#define ArtNum2		5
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
	#define HW_2		(0x30 + 2)		// 1er Stelle Jahr
	#define HW_3		(0x30 + 0)		// 10er Stelle Monat
	#define HW_4		(0x30 + 7)		// 1er Stelle Monat
	#define HW_5		(0x30 + 3)		// 10er Stelle Tag
	#define HW_6		(0x30 + 1)		// 1er Stelle Tag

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
	//= Deklaration Eingaenge													=
	//===========================================================================

	#define IN00				D,2				// PORT,PIN
	#define IN01				D,3				// PORT,PIN
	#define IN02				D,4				// PORT,PIN
	#define IN03				D,5				// PORT,PIN
	#define IN04				A,4				// PORT,PIN
	#define IN05				A,5				// PORT,PIN
	#define IN06				A,6				// PORT,PIN
	#define IN07				A,7				// PORT,PIN
	#define IN08				C,7				// PORT,PIN
	#define IN09				C,6				// PORT,PIN
	#define IN10				C,5				// PORT,PIN
	
	//===========================================================================
	//= Deklaration Pins am MCP23017 fuer Stellungsanzeige						=
	//= DISPL_LOW = GPIOB														=
	//= DISPL_HIGH = GPIOB														=
	//===========================================================================

	#define DISPL_LOW			{0,1,2,3,4,5,6,7}
	#define DISPL_HIGH			{3,2,1,0,4,5,6,7}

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

	#define MBC_85_L_S88		4									
	#define MBC_85_S_S88		MBC_S_GENPURP						
	#define MBC_85_S88_H		modul.sys_array[MBC_85_S_S88]			    
	#define MBC_85_S88_L		modul.sys_array[MBC_85_S_S88 + 1]		    
	#define MBC_85_S88_RM_H		modul.sys_array[MBC_85_S_S88 + 2]		    
	#define MBC_85_S88_RM_L		modul.sys_array[MBC_85_S_S88 + 3]		    
	
	// Anzahl der S88PINS
	// Index Start S88PINS
	// Integrationszeit s88

	#define MBC_85_L_INTS88		16									
	#define MBC_85_S_INTS88	    (MBC_85_L_S88 + MBC_85_S_S88)	    
	#define MBC_85_INTS88		modul.sys_array[MBC_85_S_INTS88]
	
	// Anzahl der MM-Lok-Adresse
	// Index Start MM-Lok-Adresse
	// MM-Lok-Adresse

	#define MBC_85_L_MMLOK		1
	#define MBC_85_S_MMLOK	    (MBC_85_L_INTS88 + MBC_85_S_INTS88)
	#define MBC_85_MMLOK		modul.sys_array[MBC_85_S_MMLOK]	
	
	// Anzahl der MM-Lok-Geschwindigkeit
	// Index Start MM-Lok-Geschwindigkeit
	// MM-Lok-Geschwindigkeit

	#define MBC_85_L_MMLOK_G	1
	#define MBC_85_S_MMLOK_G    (MBC_85_L_MMLOK + MBC_85_S_MMLOK)
	#define MBC_85_MMLOK_G		modul.sys_array[MBC_85_S_MMLOK_G]
	
	// Laenge Angabe zum Magentoffset
	// Index Angaben zum Magentoffset
	// Angaben zum Magentoffset
		
	#define MBC_85_L_OFFSET		2
	#define MBC_85_S_OFFSET		(MBC_85_L_MMLOK_G + MBC_85_S_MMLOK_G)
	#define MBC_85_OFFSET_H		modul.sys_array[MBC_85_S_OFFSET]
	#define MBC_85_OFFSET_L		modul.sys_array[MBC_85_S_OFFSET+1]
	
	// Laenge Angabe zur Position
	// Index Angaben zur Position
	// Angaben zur Drehscheibenposition
		
	#define MBC_85_L_POS		1
	#define MBC_85_S_POS		(MBC_85_L_OFFSET + MBC_85_S_OFFSET)
	#define MBC_85_POS			modul.sys_array[MBC_85_S_POS]

	// Laenge Angabe zu Rohdaten Zielwinkel
	// Index Angaben zu Rohdaten Zielwinkel
	// Angaben zur Drehscheibenposition
	
	#define MBC_85_L_ANG		32
	#define MBC_85_S_ANG		(MBC_85_L_POS + MBC_85_S_POS)
	#define MBC_85_ANG			modul.sys_array[MBC_85_S_ANG]	
	
	// Laenge Angabe Gleis vorhanden
	// Index Angaben Gleis vorhanden
	// Angaben Gleis vorhanden High
	// Angaben Gleis vorhanden Low
	
	#define MBC_85_L_ISTGLEIS 	2                                       
	#define MBC_85_S_ISTGLEIS 	(MBC_85_L_ANG + MBC_85_S_ANG)           
	#define MBC_85_ISTGLEIS_H	modul.sys_array[MBC_85_S_ISTGLEIS]      
	#define MBC_85_ISTGLEIS_L	modul.sys_array[MBC_85_S_ISTGLEIS+1]   
	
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

	#define EE_85_S88Addr		0x0A				// ID Block Adresse
	#define EE_85_S88Timing	    0x0B				// ID Block Timing
	#define EE_85_MM_LOK	    0x0C				// ID Block MM-Lok-Adresse
	#define EE_85_MM_LOK_G      0x0D                // ID Block MM-Lok-Geschwindigkeit
	#define EE_85_POS		    0x0E				// ID Block Position
	#define EE_85_OFFSET	    0x0F				// ID Block Magnetoffset
	#define EE_85_WINKEL	    0x10				// ID Block Zielwinkel
	#define EE_85_ISTGLEIS	    0x11				// ID Block Gleis vorhanden
	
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



