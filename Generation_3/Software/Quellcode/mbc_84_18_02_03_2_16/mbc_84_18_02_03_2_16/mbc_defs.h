//*******************************************************************************
//* HEADER																		*
//* Definitionen zu den mbc-Modulen	mbc84								   		*
//*******************************************************************************
//* Version:			V2.16													*
//* Hardware:			18.02.03												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.h												*
//* Erstelldatum:		01.01.2015												*
//* Aenderungen:		03.07.2017 - Servowege optimiert  						*
//*						29.01.2020 - Vorbereitung auf CS3-Kommunikation			*
//*						21.12.2020 - Rueckmeldung und Start optimiert           *
//*						23.11.2021 - Kommunikationsfunktionen angepasst         *
//*						02.01.2022 - Rueckmeldung auf LinkS88 ausgelagert       *
//*						05.02.2022 - CAN-Empfindlichkeit eingestellt			*
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*******************************************************************************

#ifndef _mbc_84_
	
	#define _mbc_84_   1
	
	//===========================================================================
	//=  Definition Artikelnummer												=
	//===========================================================================
	
	#define ArtNum1		8
	#define ArtNum2		4		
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
	#define HW_5		(0x30 + 0)		// 10er Stelle Tag
	#define HW_6		(0x30 + 3)		// 1er Stelle Tag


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
	//= Deklaration zu den Servo-LED											=
	//===========================================================================

	#define SERVO_LED_PORT		PORTC			// Port der ServoLED
	#define SERVO_LED_DDR		DDRC			// Richtung der ServoLED
	
	//===========================================================================
	//= Deklaration MUX-Eingaenge A/D-Wandler									=
	//===========================================================================

	#define AD_SPG				0				// Versorgungsspannung
	#define AD_PLUG				1				// Plugged
	
	//===========================================================================
	//= Deklaration Servo-PORT fuer 10 Servos von denen nur 4 genutzt werden	=
	//===========================================================================
	
	#define SERVO_DDR			DDRA			// Richtungsregister fuer Servos
	#define SERVO_PORT			PORTA			// PORT fuer Servos
	#define SERVOPORT			A
	#define NR_SERVOS			10				// Maximale Anzahl der moeglichen Servos
	#define SERVO__0			A,4				// PIN Servo 0
	#define SERVO_0			    PA4
	#define SERVO__1			A,5				// PIN Servo 1
	#define SERVO_1				PA5
	#define SERVO__2			A,6				// PIN Servo 2
	#define SERVO_2				PA6
	#define SERVO__3			A,7				// PIN Servo 3
	#define SERVO_3				PA7
	
	//===========================================================================
	//= Deklaration Stellpulteingaenge              							=
	//===========================================================================
		
	#define IN_1_G			    D,1				// PORT,PIN
	#define IN_1_R				D,0				// PORT,PIN
	#define IN_2_G				D,3				// PORT,PIN
	#define IN_2_R				D,2				// PORT,PIN
	#define IN_3_G				D,5				// PORT,PIN
	#define IN_3_R				D,4				// PORT,PIN
	#define IN_4_G				D,7				// PORT,PIN
	#define IN_4_R				D,6				// PORT,PIN
	
	//---------------------------------------------------------------------------

	//===========================================================================
	//= Deklaration der Struktur MODUL mit Modulparameter aus dem Systemarray	=
	//===========================================================================
		
	#define SERVO_IX_STEP		0		// servo_steps [][0] = Servostepindex
	#define SERVO_IX_DIR		1		// servo_steps [][1] = Servostepdir R->G = 0   G->R = 1
	#define SERVO_MAX_ROT		2		// servo_steps [][2] = ServoMax ROT
	#define SERVO_MAX_GRUEN		3		// servo_steps [][3] = ServoMax GRUEN
	#define SERVO_VZ			4		// servo_steps [][4] = Verzoegerung der Steps
	#define SERVO_VZ_IST		5		// servo_steps [][5] = Verzoegerung der Steps IST-Wert
	#define SERVO_MAX_STEPS		120		// Anzahl der Servoeinzelsteps

	//---------------------------------------------------------------------------

	//===========================================================================
	//= Deklaration der TIMER-Variablen											=
	//===========================================================================
		
	// Der Prescaler muss so gewaehlt werden, dass der Ausdruck
	// fuer MILLISEC_BASE einen Wert kleiner als 128 ergibt
	// MILLISEC_BASE ist der Timerwert, der 1 Millisekunde Zeitdauer ergeben soll.

	#define PRESCALER      128UL
	#define PRESCALER_BITS ( 1 << CS22 ) | ( 1 << CS20 )

	#define MILLISEC_BASE  ( F_CPU / PRESCALER / 1000UL - 1 )
	#define LEFT           ( CENTER - 60 )
	#define CENTER         ( MILLISEC_BASE / 2UL )
	#define RIGHT          ( CENTER + 60 )
	
	//---------------------------------------------------------------------------

	//===========================================================================
	//* Sonderbelegung des Systemarrays im nach dem Allgemeinblock				=
	//===========================================================================

	// Laenge modulspezifische Parameter
	// Index Start modulspezifische Parameter
	// MMAddr HIGH
	// MMAddr LOW
	// Stellung der Aktoren
	// Meldezyklus

	#define MBC_84_L_MM			4									
	#define MBC_84_S_MM			MBC_S_GENPURP						
	#define MBC_84_MM_H			modul.sys_array[MBC_84_S_MM]			    
	#define MBC_84_MM_L			modul.sys_array[MBC_84_S_MM + 1]		    
	#define MBC_84_MM			modul.sys_array[MBC_84_S_MM + 2]	
	#define MBC_84_RUECK        modul.sys_array[MBC_84_S_MM + 3] 	    

	// Laenge Maximalwerte Servos, Schrittweite und Center
	// Index Start Maximalwerte Servos, Schrittweite und Center
	// Servoanschlaege (Lx,Rx,Center,VZx)

	#define MBC_84_L_SVMAX		13									
	#define MBC_84_S_SVMAX		(MBC_84_L_MM + MBC_84_S_MM)			
	#define MBC_84_SVMAX		modul.sys_array[MBC_84_S_SVMAX]			

	// Laenge Servowege 120 Steps pro Servo und Richtung
	// Index Start Servowege
	// Servowege

	#define MBC_84_L_SVWEG		960									
	#define MBC_84_S_SVWEG		(MBC_84_L_SVMAX + MBC_84_S_SVMAX)	
	#define MBC_84_SVWEG		modul.sys_array[MBC_84_S_SVWEG]			
	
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
		
	#define EE_84_MMAddr		0x0A				// ID Block Adresse
	#define EE_84_AKTOR		    0x0B				// ID Block Aktorenstellung
	#define EE_84_SERVOSMAX	    0x0C				// ID Block Servomaximalwerte
	#define EE_84_SERVOSWEG	    0x0D				// ID Block Servowege
	#define EE_84_RUECK	        0x0E				// ID Block Zwangsrueckmeldung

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



