//*******************************************************************************
//* HEADER																		*
//* Hardware-Funktionen												   			*
//* Funktionen zur Status- und LED-Steuerung									*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_utils_status.h										*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		-/-														*
//*******************************************************************************

#ifndef _mbc_utils_timer_h_

	#define _mbc_utils_timer_h_   1

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ TIMER-/EVENT-/LED-Funktionen											+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	//===========================================================================
	//= Deklaration von Keywords zu Events										=
	//===========================================================================

	#define EVENT_INTERVAL			10	// Anzahl der Events

	//===========================================================================
	//= Deklaration von Keywords und Makros zu LEDS								=
	//===========================================================================

	#define LEDGRN			LEDPORT,LEDPINGRN
	#define LEDROT			LEDPORT,LEDPINROT

	#define LEDPINS         ((1<<LEDPINGRN)|(1<<LEDPINROT))
	#define NON_LEDPINS     ~LEDPINS

	#define AUS				0x00
	#define LA              AUS
	#define EIN				(1<<LEDPINGRN)
	#define GRUEN  			EIN
	#define LG				GRUEN
	#define ROT    			(1<<LEDPINROT)
	#define LR              ROT
	#define ORANGE 			((1<<LEDPINGRN)|(1<<LEDPINROT))
	#define LO				ORANGE

	#define LED(x)			(LEDPORTHOST = (LEDPORTHOST & NON_LEDPINS) | x)

	#define LED_PC_OK		 1,0		// LED-Anzeige Neuanmeldung PC erfolgreich
	#define LED_CS2_OK		 2,0		// LED-Anzeige Neuanmeldung CS2 erfolgreich
	#define LED_IO_OK	     3,0		// LED-Anzeige Modulzugriff erfolgreich
	#define LED_BT_OK        4,0		// LED-Anzeige BT-Schreiben erfolgreich
	#define LED_UP_OK        5,0		// LED-Anzeige Modulupgrade erfolgreich
	
	#define LED_MCP_ERROR	 7,1		// LED-Anzeige MCP defekt
	#define LED_SPG_ERROR    8,1        // LED-Anzeige Spannung zu niedrig
	#define LED_FW_ERROR     11,0       // LED-Anzeige Firmwarefehler
	#define LED_BOOT_ERROR	 12,1		// LED-Anzeige BOOT-Fehler
	
	#define LED_NORMAL_START 13,0       // LED-Anzeige Modul startet mit interner Firmware
	#define LED_FW_UPGRADE_P 14,0		// LED-Anzeige Modul Firmware-Upgrade - Probelauf
	#define LED_FW_UPGRADE_S 15,0		// LED-Anzeige Modul Firmware-Upgrade - Scharf
	#define LED_MODKONFIG	 18,1	    // LED-Anzeige Modul konfiguriert sich
	
	//===========================================================================
	//= Struct Events initialisieren											=
	//===========================================================================

	typedef struct
	{
		uint8_t f_ready;					// Event: Event liegt vor
		uint8_t f_sekunde;					// Event: Sekunden-Zyklus liegt vor
		uint8_t f_500ms;					// Event: 500-ms-Zyklus liegt vor
		uint8_t f_100ms;					// Event: 100-ms-Zyklus liegt vor
		uint8_t nummer;						// Event: Nummer des aktuellen Sekunden-Events
		uint8_t maxcnt;						// Event: Maximalwert Ereigniszaehler
		uint8_t timercnt;					// Event: Teilerfaktor fuer Timer 0
	} event_t;
		
	//===========================================================================
	//= Struct LED initialisieren												=
	//===========================================================================
		
	typedef struct
	{
		uint8_t f_traffic;					// LED: Trafficblinken angefordert
		uint8_t f_blinken;					// LED: Blinken zugelassen
		uint8_t f_blinken_continous;		// LED: Blinken 0:=1x  1:=nx
		uint8_t f_blinken_neustart;			// LED: Neustart Blinken
		uint8_t blinken_muster;				// LED: Auswahl LED-Muster
	} led_t;

	//===========================================================================
	//= Deklaration von externen Funktionen										=
	//===========================================================================

	//***************************************************************************
	//* Eventtimer starten														*
	//***************************************************************************

	void mbc_event_init ( void );

	//***************************************************************************
	//* LED-Blinken 														    *
	//* muster:		Zeile in der LED Blinkmustertabelle							*
	//* block:		einmalig = 0, kontinuierlich = 1							*
	//***************************************************************************

	void mbc_event_led_toggle_on (uint8_t muster, uint8_t block);

	//***************************************************************************
	//* LED-Blinken aus															*
	//***************************************************************************

	void mbc_event_led_toggle_off ( void );

	//***************************************************************************
	//* Traffic-Anzeige anfordern												*
	//***************************************************************************

	void mbc_event_led_traffic ( void );

	//***************************************************************************
	//* Event fuer Sekunden-Zyklus abfragen						                *
	//* Return:		0 = Es liegt kein Event vor									*
	//*				1 = Es liegt ein Event vor									*
	//***************************************************************************

	uint8_t mbc_event_sekunde ( void );
	
	//***************************************************************************
	//* Event fuer 500-ms-Zyklus abfragen						                *
	//* Return:		0 = Es liegt kein Event vor									*
	//*				1 = Es liegt ein Event vor									*
	//***************************************************************************

	uint8_t mbc_event_500ms ( void );
	
	//***************************************************************************
	//* Event fuer 100-ms-Zyklus abfragen						                *
	//* Return:		0 = Es liegt kein Event vor									*
	//*				1 = Es liegt ein Event vor									*
	//***************************************************************************

	uint8_t mbc_event_100ms ( void );

	//***************************************************************************
	//* Aktuelle Eventnummer abfragen											*
	//* Return:		Eventnummer													*
	//***************************************************************************

	uint8_t mbc_event_nummer ( void );

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ ENDE TIMER-/EVENT-/LED-Funktionen										+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	//---------------------------------------------------------------------------

#endif /* _mbc_utils_status_h_ */
