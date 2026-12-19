//*******************************************************************************
//* Hardware-Funktionen zum internen ADC							   			*
//* Funktionen zum Umgang mit dem AVR-internen A/D-Wandler						*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_utils.adc.c											*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		-/-														*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_utils_adc.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ADC fuer Versorgungsspannung und Versorgungsart								+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von internen Funktionen											=
//===============================================================================

//*******************************************************************************
//* Interruptroutine A/D-Wandler												*
//*******************************************************************************

SIGNAL(ADC_vect)
{	
	modul.adc.adc_wert = (uint16_t) ADC; 

	modul.adc.f_adc_busy  = FALSE;
	modul.adc.f_adc_ready = TRUE;
}

//===============================================================================
//= Definition von externen Funktionen											=
//===============================================================================

//*******************************************************************************
//* Hole Wandlungsergebnis fuer das Steckernetzteil ab							*
//*******************************************************************************

void mbc_adc_read_plugged ( void )
{
	uint16_t adc;

	// Flag zuruecksetzen
	
	modul.adc.f_adc_ready = FALSE;

	// A/D-Wert formatieren

	adc = modul.adc.adc_wert;
	
	// Spannungswert < 18 V ?
	// Wenn ja, dann ist kein Steckernetzteil gesteckt
	
	if ( adc < 340 )
	{
		MBC_PLUGGED = 0;
	}
	else
	{
		MBC_PLUGGED = 1;
	}
	
}

//*******************************************************************************
//* Hole Wandlungsergebnis fuer die MBC-Bus-Spannung ab							*
//*******************************************************************************

void mbc_adc_read_vspg ( void )
{
	uint16_t adc;
	double dadc;
	char sadc[5];
	static uint8_t hurdle = 0;
	
	// Flag zuruecksetzen
	
	modul.adc.f_adc_ready = FALSE;

	// A/D-Wert formatieren

	adc = modul.adc.adc_wert;
	
	dadc = ((double) adc) / 1024.0d * 5.0d * 10.2d / 1.1d;
	
	dtostrf(dadc,4,1,sadc);
	
	// A/D-Wert im Systemarray speichern

	MBC_SPG_1 = sadc[0];
	MBC_SPG_2 = sadc[1];
	MBC_SPG_3 = sadc[3];
	
	// Spannungswert < 17 V ?
	// Wenn ja, dann zeige mit roter LED (6x Blinken kontinuierlich) Status an
	
	if ( adc < 360 )
	{
		if ( hurdle == 0 )
		{
			mbc_event_led_toggle_on(LED_SPG_ERROR);
			hurdle = 1;
		}
	}
	else
	{
		if ( hurdle == 1 )
		{
			mbc_event_led_toggle_off();
			hurdle = 0;
		}
		
	}
}

//*******************************************************************************
//* Starte Wandlung																*
//* channel:	ADC-Kanal														*
//*******************************************************************************

void mbc_adc_start ( uint8_t channel )
{
	// Wandlung starten
	// One Shot

	ADMUX  = 0x40 | channel;
	ADCSRA |= 0x40;
	
	modul.adc.f_adc_busy = TRUE;

}

//*******************************************************************************
//*  Initialisiere A/D-Wandler													*
//*******************************************************************************

void mbc_adc_init ( void )
{
	// Initialisiere ADC
	// 1-Shot-Wandlung, Teiler 128, Interrupt freigegeben
	// 5V-Referenz

	ADCSRA = 0x8f;
	ADMUX  = 0x40;

	// Erste Wandlung starten um A/D-Wandler zu kalibrieren

	mbc_adc_start(AD_SPG);

	modul.adc.f_adc_init =  TRUE;
	modul.adc.f_adc_ready = FALSE;
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE ADC																	+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------