//*******************************************************************************
//* Hardware-Funktionen												   			*
//* Funktion zum Umgang mit den AVR-internen Hardwarekomponenten				*
//* sowie des externen SPI-EEPROMS												*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_utils.c												*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		CS-Kenner angepasst										*
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include "mbc_lib.h"
#include "mbc_utils.h"

//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von Variablen												    =
//===============================================================================

modul_t modul;

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Interne Hardware und Events verwalten										+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von externen Funktionen										    =
//===============================================================================

//*******************************************************************************
//*  Interne Hardware initialisieren											*
//*******************************************************************************

void mbc_hw_init ( void )
{
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Systemarray vorbereiten									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	for (uint16_t index = 0; index < MBC_ARRAY_MAX; index ++)
	{
		modul.sys_array[index] = 0;
	}
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ GUiD vorbereiten   										++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	MBC_UiD_1 = 0xff;
	MBC_UiD_2 = 0xff;
	MBC_UiD_3 = 0xff;
	MBC_UiD_4 = 0xff;
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ EEPROM auslesen											++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_eeprom_read();
		
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Eventtimer									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_event_init();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere A/D-Wandler									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_adc_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere den 1-Wire und lese Seriennummer aus			++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_owi_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Artikelnummer												++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	MBC_ART_1 = CArtNum1;
	MBC_ART_2 = CArtNum2;
	MBC_ART_3 = CArtNum3;
	MBC_ART_4 = CArtNum4;
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Softwareversion											++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	MBC_SW_1 = SW_1;
	MBC_SW_2 = SW_2;
	MBC_SW_3 = SW_3;
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Hardwareversion											++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	MBC_HW_1 = HW_1;
	MBC_HW_2 = HW_2;
	MBC_HW_3 = HW_3;
	MBC_HW_4 = HW_4;
	MBC_HW_5 = HW_5;
	MBC_HW_6 = HW_6;
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ CS2-Geraetekennung											++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	MBC_KN_H = 0xaa;
	MBC_KN_L = 0xaa;
	
}

//*******************************************************************************
//*  Hole Stati der internen Hardware											*
//*  10 Events, alle 10 s wiederholend, sind moeglich                           *
//*  Ausfuehrung erfolgt im Polling-Betrieb										*
//*******************************************************************************

void mbc_hw_check ( void )
{
	if ( modul.events.f_ready )
	{
		
		// Timerstand auswerten
		// Die Eventnummer wird alle 1 s hochgezaehlt
		
		switch( modul.events.nummer )
		{
		
			// Interne Wertewandlung starten
			// Starte Versorgungsspannungsmessung
			// Starte Temperaturmessung
				
			case 1:	
							
					// Starte Temperaturmessung
					
					mbc_owi_start_tempmess();
					
					// Starte Versorgungsspannungsmessung

					mbc_adc_start(AD_SPG);
					
					// Setze Flag zurueck

					modul.events.f_ready = 0;
					
			break;

			// Versorgungsspannungswert auslesen
			// Starte Steckernetzteilspannungsmessung
				
			case 2:

					// Lese Versorgungsspannung
					
					mbc_adc_read_vspg();
					
					// Starte Erfassung der Versorgungsart (MBCAN-Bus oder Steckernetzteil)
					
				    mbc_adc_start(AD_PLUG);
					
					// Setze Flag zurueck

					modul.events.f_ready = 0;
					
			break;
			
			// Lese Steckernetzteilspannung
					
			case 3:
			
					// Lese Versorgungsart
					
					mbc_adc_read_plugged();
					
					// Setze Flag zurueck
			
					modul.events.f_ready = 0;
			
			break;
					
			// Temperaturwert auslesen
				
			case 9:
					
					// Lese Temperatur
					
					mbc_owi_read_tempmess();
					
					// Setze Flag zurueck

					modul.events.f_ready = 0;
					
			break;
					
			default:
					
					// Setze Flag zurueck
					
					modul.events.f_ready = 0;

		}
	}
}

//*******************************************************************************
//*  Warte bis alle Zustandsregister einmal beschrieben sind				    *
//*******************************************************************************

void mbc_hw_filled( void )
{
	// Aktiviere kontinuierliches Blinken der ORANGE-LED
	
	mbc_event_led_toggle_on(LED_MODKONFIG);
	
	// Setze Eventnummer auf 0 um Abarbeitung zu synchroniesieren
	
	modul.events.nummer = 0;
	
	// Warte, bis 10 Sekunden abgelaufen sind
	// Dann sind alle Events einmal abgearbeitet worden
	
	while ( mbc_event_nummer() < EVENT_INTERVAL )
	{
		mbc_hw_check();
	}
	
	// Stoppe kontinuierliches Blinken der ORANGE-LED
	
	mbc_event_led_toggle_off();
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE Interne Hardware														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------