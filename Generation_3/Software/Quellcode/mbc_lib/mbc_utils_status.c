//*******************************************************************************
//* Hardware-Funktionen												   			*
//* Funktionen zur Status- und LED-Steuerung									*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_utils_status.c										*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		-/-														*
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include "mbc_lib.h"
#include "mbc_utils_status.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ TIMER-/EVENT-/LED-Funktionen												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von internen Funktionen											=
//===============================================================================

//*******************************************************************************
//*  Interruptroutine für Timer1 zur Steuerung der LED-Frequenz und der 		*
//*  Zeitereignisse fuer die Systemkomponenten ADC, 1-Wire und CAN				*
//*******************************************************************************

#define TIMER_CNT_100_MS					10
#define TIMER_TRAFFIC_START					0
#define TIMER_TRAFFIC_STOPP					2
#define TIMER_BLINKEN_MAX					5
#define TIMER_EVENT_SEKUNDE					10
#define LED_MUSTER_MAX						20			
#define LED_STEPS							13	

SIGNAL(TIMER0_OVF_vect)
{
	static uint16_t int_led_traffic_cnt		= 0;				// Zaehler fuer Traffic-LED
	static uint16_t int_led_blinktakt_cnt	= 0;				// Zaehler fuer LED-Blinktakt
	static uint16_t int_led_blinkbild_cnt	= 0;				// Zaehler fuer LED-Blink-Steps
	static uint16_t int_event_cnt_100_ms	= 0;				// Zaehler fuer 100-ms-Zyklus
	static uint16_t int_event_cnt_10_ms     = 0;				// Zaehler fuer 10-ms-Zyklus
	
	static uint8_t int_led_blinken[LED_MUSTER_MAX][LED_STEPS] =	// LED: Blinkschema
	{
		{ LG,LG,LG,LG,LG,LG,LG,LG,LG,LG,LG,LG,LG },
		// GRUEN
		{ LG,LG,LG,LG,LA,LA,LG,LA,LG,LG,LG,LG,LG }, // 1x Blinken -> LED_PC_OK = Neuanmeldung PC erfolgreich
		{ LG,LG,LG,LA,LA,LG,LA,LG,LA,LG,LG,LG,LG }, // 2x Blinken -> LED_CS2_OK = Neuanmeldung CS2 erfolgreich
		{ LG,LG,LA,LA,LG,LA,LG,LA,LG,LA,LG,LG,LG }, // 3x Blinken -> LED_IO_OK = Modulupdate erfolgreich
		{ LG,LA,LA,LG,LA,LG,LA,LG,LA,LG,LA,LG,LG }, // 4x Blinken -> LED_BT_OK = BT-Schreiben erfolgreich
		{ LA,LA,LG,LA,LG,LA,LG,LA,LG,LA,LG,LA,LG }, // 5x Blinken -> LED_UP_OK = FW-Upgrade erfolgreich
		{ LA,LG,LA,LG,LA,LG,LA,LG,LA,LG,LA,LG,LA }, // 6x Blinken
		// ROT
		{ LG,LG,LG,LG,LG,LA,LR,LA,LG,LG,LG,LG,LG },	// 1x Blinken -> LED_MCP_ERROR = MCP defekt
		{ LG,LG,LG,LG,LA,LR,LA,LR,LA,LG,LG,LG,LG }, // 2x Blinken -> LED_SP_ERROR = Spannung zu niedrig
		{ LG,LG,LG,LA,LR,LA,LR,LA,LR,LA,LG,LG,LG }, // 3x Blinken
		{ LG,LG,LA,LR,LA,LR,LA,LR,LA,LR,LA,LG,LG }, // 4x Blinken
		{ LG,LA,LR,LA,LR,LA,LR,LA,LR,LA,LR,LA,LG }, // 5x Blinken -> LED_FW_ERROR = FW-Upgrade abgebrochen
		{ LA,LR,LA,LR,LA,LR,LA,LR,LA,LR,LA,LR,LA }, // 6x Blinken -> LED_BOOT_ERROR = FW-Upgrade Systemfehler
		// ORANGE
		{ LG,LG,LG,LG,LG,LA,LO,LA,LG,LG,LG,LG,LG },	// 1x Blinken -> LED_NORMAL_START = Interne FW wird gestartet
		{ LG,LG,LG,LG,LA,LO,LA,LO,LA,LG,LG,LG,LG }, // 2x Blinken -> LED_FW_UPGRADE_P = FW-Upgrade Probedurchlauf
		{ LG,LG,LG,LA,LO,LA,LO,LA,LO,LA,LG,LG,LG }, // 3x Blinken -> LED_FW_UPGRADE_S = FW-Upgrade wird durchgefuehrt
		{ LG,LG,LA,LO,LA,LO,LA,LO,LA,LO,LA,LG,LG }, // 4x Blinken
		{ LG,LA,LO,LA,LO,LA,LO,LA,LO,LA,LO,LA,LG }, // 5x Blinken
		{ LA,LO,LA,LO,LA,LO,LA,LO,LA,LO,LA,LO,LA }  // 6x Blinken -> LED_MODKONFIG = Modul konfiguriert sich
	};
	
	// Setze Zaehlerregister zurueck

	TCNT0 = modul.events.timercnt;
	
	// Erhoehe ms-Zaehler

	int_event_cnt_10_ms++;
	
	// 100 ms ist der minimale Zyklustakt
	// auf welchem die Traffic-Anzeige, das Blinken fuer den POST-Code
	// sowie der Event-Zaehler beruhen
	
	if ( int_event_cnt_10_ms == TIMER_CNT_100_MS )
	{
		// Flag fuer 100-ms-Zyklus setzen
		
		modul.events.f_100ms = TRUE;
		
		// Wenn neues Blinken angefordert
		// setze Index-Zaehler zurueck
	
		if ( modul.led.f_blinken_neustart == TRUE )
		{
			modul.led.f_blinken_neustart = FALSE;
			int_led_blinkbild_cnt = 0;
		}
	
		// Erhoehe Zaehler fuer Traffic und Blinken
		// wenn angefordert

		if ( modul.led.f_traffic ) int_led_traffic_cnt++;
		if ( modul.led.f_blinken ) int_led_blinktakt_cnt++;
		
		// Erhoehe Zaehler fuer 100-ms-Zyklus
		
		int_event_cnt_100_ms++;
		
		// Setze 10_ms-Zaehler zurueck
	
		int_event_cnt_10_ms = 0;
	
		//************* Traffic-LED ***************
		
		// Pruefe auf Traffic-LED
		// Traffic == 1 -> Starte Signalisierung mit LED = ORANGE
		// Traffic == 2 -> Beende Signalisierung mit LED = GRUEN

		if ( int_led_traffic_cnt > TIMER_TRAFFIC_START )
		{
   			// Zeige Traffic, 
			// wenn kein Blinken zugelassen ist
		
			if ( !modul.led.f_blinken )
			{
				if ( int_led_traffic_cnt == TIMER_TRAFFIC_STOPP )
				{
					// Nehme Signalisierung Traffic zurueck
					
					LED(GRUEN);
					
					// Setze Flags und Zaehler zurueck
					
					modul.led.f_traffic = FALSE;
					int_led_traffic_cnt = 0;
				}
				else
				{
					// Signalisiere Traffic
					
					LED(ORANGE);
				}
			} 
			else
			{
				// Setze Flags und Zaehler zurueck
				
				modul.led.f_traffic = FALSE;
				int_led_traffic_cnt = 0;
			}
		}
	
		//************* LED-Blinken ***************
	
		// Wenn 500ms vergangen, dann pruefe auf LED-Blinken
		// arbeite Array mit den Blinkcodes entsprechend der Auswahl 
		// in modul.led.blinken_muster ab
		// Pruefe auch, ob es sich um kontinierliches Blinken handelt

		if (int_led_blinktakt_cnt == TIMER_BLINKEN_MAX)
		{
			// Flag fuer 500-ms-Zyklus setzen
			
			modul.events.f_500ms = TRUE;
			
			// Blinktakt-Zaehler zuruecksetzen
		
			int_led_blinktakt_cnt = 0;
		
			// Blinkbild-Zaehler hat Maximum erreicht?

			if (int_led_blinkbild_cnt == (LED_STEPS-modul.led.f_blinken_continous))
			{
 	 			// i-Zaehler zuruecksetzen
				
				int_led_blinkbild_cnt = 0;

				if(!modul.led.f_blinken_continous)
				{
					modul.led.f_blinken = FALSE;

					LED(GRUEN);
				}
				else
				{
					LED(int_led_blinken[modul.led.blinken_muster][int_led_blinkbild_cnt]);
						
					int_led_blinkbild_cnt++;
				}
   			}
			else
			{	
				if (modul.led.f_blinken)
				{
					LED(int_led_blinken[modul.led.blinken_muster][int_led_blinkbild_cnt]);
						
					int_led_blinkbild_cnt++;
	
				}
			}
		}
	
		//************* Event-Zaehler ***************
	
		// Wenn 1 Sekunde vergangen dann Eventzaehler erhoehen

		if (int_event_cnt_100_ms == TIMER_EVENT_SEKUNDE)
		{ 
			// s-Zaehler zuruecksetzen
	
			int_event_cnt_100_ms = 0;
	
			// Wenn Maximalwert des Eventzaehlers erreicht
			// dann zuruecksetzen und entsprechendes Flag setzen
				
			if ( modul.events.nummer < modul.events.maxcnt ) 
			{ 
				modul.events.nummer++;
				modul.events.f_ready = TRUE;
			}
			else
			{
				modul.events.nummer = 0;
			}
			
			// Flag fuer Sekunden-Zyklus setzen
			
			modul.events.f_sekunde = TRUE;
		}
	}
}	

//===============================================================================
//= Definition von externen Funktionen											=
//===============================================================================

//*******************************************************************************
//* Eventtimer starten															*
//*******************************************************************************

void mbc_event_init ( void )
{
	// LED initialisieren
	
	SET_OUTPUT(LEDGRN);
	RESET(LEDGRN);
	SET_OUTPUT(LEDROT);
	RESET(LEDROT);
	
	// Countregister setzen auf 10 ms
	// Abhaengig von der Controllerfrequenz
	
	if (F_CPU == 16000000UL)
	{
		// Prescaler
		
		TCCR0B = (1 << CS02) | (1 << CS00); // 0x03;

		// Reload-Wert fuer Zaehler setzen
		
		modul.events.timercnt = (uint8_t) ( 256UL - (( F_CPU / 1024UL ) / 100UL ) );

		// Zaehler initial setzen

		TCNT0 = modul.events.timercnt;
	}
	
	if (F_CPU > 16000000UL)
	{
		// Prescaler
		
		TCCR0B = 0x04;

		// Zaehler initial setzen

		TCNT0 = (uint8_t) ( 256UL - (( F_CPU / 256UL ) / 1000UL ) );

		// Reload-Wert fuer Zaehler setzen
		
		modul.events.timercnt = (uint8_t) ( 256UL - (( F_CPU / 256UL ) / 1000UL ) );
	}

	// Events initialisieren

	modul.events.maxcnt	= EVENT_INTERVAL;	// Event: Maximalwert Ereigniszaehler
	modul.events.f_ready = FALSE;			// Event: Event liegt vor
	modul.events.nummer	= 0;				// Event: Nummer des aktuellen Events
	modul.events.f_sekunde = FALSE;         // Event: Sekunden-Zyklus liegt vor
	modul.events.f_500ms = FALSE;           // Event: 500-ms-Zyklus liegt vor
	modul.events.f_100ms = FALSE;			// Event: 100-ms-Zyklus liegt vor
	
	// LED initialisieren
	
	modul.led.f_traffic	= FALSE;			// LED: Trafficblinken angefordert
	modul.led.f_blinken	= FALSE;			// LED: Blinken zugelassen
	modul.led.f_blinken_continous = FALSE;	// LED: Blinken 0:=1x  1:=nx
	modul.led.f_blinken_neustart = FALSE;	// LED: Neustart Blinken
	modul.led.blinken_muster = 0;			// LED: Auswahl LED-Muster
	
	// Interrupt freigeben
		
	TIMSK0 |= ( 1 << TOIE0 );

}

//*******************************************************************************
//* LED-Blinken 														        *
//* muster:		Zeile in der LED Blinkmustertabelle								*
//* block:		einmalig = 0, kontinuierlich = 1								*
//*******************************************************************************

void mbc_event_led_toggle_on ( uint8_t muster, uint8_t block )
{
	// Muster setzen fuer Eventtimer
	
	modul.led.blinken_muster   		= muster;
	
	// Flags setzen
	
	modul.led.f_blinken_neustart	= TRUE;
	modul.led.f_blinken  			= TRUE;
	modul.led.f_blinken_continous   = block;
}

//*******************************************************************************
//* LED-Blinken aus																*
//*******************************************************************************

void mbc_event_led_toggle_off ( void )
{
	// Alle Flags zuruecksetzen
	
	modul.led.f_blinken	= FALSE;
	modul.led.f_blinken_continous = FALSE;

	// LED ausschalten
	
	LED(GRUEN);
}

//*******************************************************************************
//* Traffic-Anzeige anfordern													*
//*******************************************************************************

void mbc_event_led_traffic ( void )
{
	// Flag setzen
	
	modul.led.f_traffic = TRUE;
}

//*******************************************************************************
//* Event fuer Sekunden-Zyklus abfragen							                *
//* Return:		0 = Es liegt kein Event vor										*
//*				1 = Es liegt ein Event vor										*
//*******************************************************************************

uint8_t mbc_event_sekunde ( void )
{
	// Pruefe Flag
	
	if ( modul.events.f_sekunde )
	{
		modul.events.f_sekunde = FALSE;
		return (TRUE);	
		
	}
	else
	{
		return(FALSE);
	}
}

//*******************************************************************************
//* Event fuer 500-ms-Zyklus abfragen							                *
//* Return:		0 = Es liegt kein Event vor										*
//*				1 = Es liegt ein Event vor										*
//*******************************************************************************

uint8_t mbc_event_500ms ( void )
{
	// Pruefe Flag
	
	if ( modul.events.f_500ms )
	{
		modul.events.f_500ms = FALSE;
		return (TRUE);	
		
	}
	else
	{
		return(FALSE);
	}
}

//*******************************************************************************
//* Event fuer 100-ms-Zyklus abfragen							                *
//* Return:		0 = Es liegt kein Event vor										*
//*				1 = Es liegt ein Event vor										*
//*******************************************************************************

uint8_t mbc_event_100ms ( void )
{
	// Pruefe Flag
	
	if ( modul.events.f_100ms )
	{
		modul.events.f_100ms = FALSE;
		return (TRUE);	
		
	}
	else
	{
		return(FALSE);
	}
}

//*******************************************************************************
//* Atuelle Eventnummer abfragen												*
//* Return:		Eventnummer													    *
//*******************************************************************************

uint8_t mbc_event_nummer ( void )
{
	return (modul.events.nummer);	
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE TIMER-/EVENT-/LED-Funktionen											+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------