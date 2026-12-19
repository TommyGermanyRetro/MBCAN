//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc93											*
//* mfx-Booster auf Basis 6017  												*
//*******************************************************************************
//* Version:			1.01													*
//* Hardware:			24.05.01											    *
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			main.c											        *
//* Erstelldatum:		01.04.2024												*
//* Aenderungen:		29.07.2024 - CS-Kenner angepasst    			  		*
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>
#include <string.h>

#include "mbc_lib.h"
#include "mbc_utils.h"

//-------------------------------------------------------------------------------

//===============================================================================
//= Deklaration von globalen Variablen										    =
//===============================================================================

#define HIGH					0xff
#define LOW						0x00

// Bitmuster am PORTD fuer die Systemzustaende

#define OFF_OK					((PORTD & 0xfc) | 0x00 )
#define ON_OK					((PORTD & 0xfc) | 0x01 )
#define OFF_SHORT				((PORTD & 0xfc) | 0x02 )

// Bitmuster fuer die Statusrueckmeldung an das Parametriercenter

#define ON_OK_STATUS			0b0100000
#define OFF_SHORT_STATUS		0b0010000
#define OFF_OK_STATUS			0b0000000

// Statusflags fuer die Programmsteuerung

uint8_t			 MBC_93_ON		= LOW;
volatile uint8_t MBC_93_SHORT	= LOW;

//-------------------------------------------------------------------------------

//===============================================================================
//= Deklaration von internen Funktionen										    =
//===============================================================================

static void mbc_para_check( void );
static void mbc_booster_init( void );
static void mbc_fan_init( void );
static void mbc_fan_set( void );

//===============================================================================
//= Definition von internen Funktionen										    =
//===============================================================================

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Kurzschlusserkennung												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//*  Interruptroutine INT1														*
//*  Mit INT1 wird das Kurzschlussignal vom Boosterbus ausgewertet	 		    *
//*  Dieses wird durch eine steigende Flanke am INT1 signalisiert               *
//*  Da der Booster beim mfx-Signal generell den quasi-Kurzschluss durchfaehrt  *
//*  wegen der Rueckmeldung muss der Kurzschluss eine zeitlang anliegen damit   *
//*  eine Überlast sauber an die CS/MS gemeldet werden kann. Mit den hier       *
//*  verwendeten Parametern ergibt sich eine Mindestzeit von 48 ms              *
//*******************************************************************************

SIGNAL(INT1_vect)
{
	static uint8_t level = LOW;
	
	// Stelle Flanke des Interrupts um
	// Starte oder Stoppe die Latenzzeitmessung fuer die Kurzschluserkennung
	
	if (level)
	{
		// Setze die Kurzschlusszeitmessung zurueck
		// Wenn es sich um einen zeitlich kurzen Kurzschluss
		// handelt wird die Latenzzeitmessung gestoppt
	
		TCCR1B = 0; 
		
		// Steigende Flanke zur Detektion eines Kurzschlusses
		
		EICRA = (1<<ISC11) | (1<<ISC10);
		
		// aktueller Level 0
		
		level = LOW;
	}
	else
	{
		// Starte Kurzschlusszeitmessung (48 ms = 750UL)
		// Die Latenzzeit kann verlaengert werden ueber MBC_93_SH
		
		TCNT1 = 65535UL - ( 750UL + ( (uint16_t) MBC_93_SH ) * 750UL );
		TCCR1B = (1<<CS12) | (1<<CS10); 
	
		// Fallende Flanke zur Detektion des Aufloesens des Kurzschlusses
		
		EICRA = (1<<ISC11);
				
		// aktueller Level 1
		
		level = HIGH;
				
	}
	

}

//*******************************************************************************
//*  Interruptroutine TIMER1 fuer die Kurzschlusszeitmessung					*
//*******************************************************************************

SIGNAL(TIMER1_OVF_vect)
{   
    // Stoppe Kurzschlussmessung
	
	TCCR1B = 0; 
	
	// Signalisiere das Vorliegen eines Kurzschlusses
	
	MBC_93_SHORT = HIGH;
}

//*******************************************************************************
//*  Initialisiere INT1 und TIMER1 zur Kommunikation mit dem Booster			*
//*******************************************************************************

static void mbc_booster_init()
{
	// Initialisiere LEDs und Ausgaenge fuer ON/OFF und SHORT
	
	DDRD = 0x03;
	PORTD = OFF_OK;
	
	// Stelle TIMER1 auf 64 microsec ein
	// TIMER1 dient der Level-Zeitdauermessung ueber INT1
	
	TCCR1A = 0x00;
	TCCR1B = 0x00; 	
	TIMSK1 |= (1<<TOIE1);

	// Bereite INT1 vor und gebe Interrupt frei
	// Interrupt ist zunaechst auf steigende Flanke eingestellt
	
	EICRA = (1<<ISC11) | (1<<ISC10);
	EIMSK = (1<<INT1);
		
	// Intialisiere Systemflags
	
	MBC_93_ON = LOW;
	MBC_93_SHORT = LOW;
	
}


//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Ende - Kurzschlusserkennung												    +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Luefter             												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Timer2 fuer Luefter parametrieren											*
//* Der Timer laeuft frei als PWM                                               *
//*******************************************************************************

void mbc_fan_init( void )
{
	SET_OUTPUT(DIMMER);
	
	// Timer2 auf PWM einstellen, Prescaler auf 1024
	// Nur Pin OC2A (PD7) verwenden
	
	TCCR2A = (1<<WGM21) | (1<<WGM20) | (1<<COM2A1);  
					 
	TCCR2B = (1<<CS22) | (1<<CS21) | (1<<CS20);  
	
	// Stelle den Toogle-Punkt der PWM ein von 1 -> 0   

	OCR2A = 55;    
}

//*******************************************************************************
//* Luefter entsprechend Temperatur einstellen   								*
//*******************************************************************************

void mbc_fan_set( void )
{
	float temp = 0;
	
	if (modul.owi.f_owi_value < 20.0)
	{
		OCR2A = 55;
	}
	else if  (modul.owi.f_owi_value < 60.0)
	{
		temp = modul.owi.f_owi_value - 20.0;
		temp *= 5.0;
		OCR2A = (uint8_t) (55 + temp);
	}
	else
	{
		OCR2A = 255;
	}
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Ende - Luefter           												    +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Modulparameter aendern												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Auf Parameteraenderungen pruefen    									    *
//*******************************************************************************
//* Anhand des Flags wird geprueft, ob sich der EEPROM-Inhalt geaendert hat     *
//* Entsprechend des EEPROM-Block-ID kann dann die Aktualisierung von           *
//* Programmvariablen angestoßen werden die als Alias oder zusammengesetzten    *
//* Variablentypen (z.B. 16 Bit Integer) Verwendung finden                      *
//* Die EEPROM-Block-ID ist im Systemflagarray unter modul.io.block gespeichert *
//*******************************************************************************

static void mbc_para_check()
{
	if (com.io.block != 0) 
	{
		
		// Setze Update-Block-Flag zurueck

		com.io.block = 0;
		
	}
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Modulparameter aendern												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//*******************************************************************************
//*  Hauptprogramm																*
//*******************************************************************************

int main (void)
{		
	// Flags fuer die GUiD-Identifikation
	
	uint8_t isGUiD_modul;
	uint8_t isGUiD_universal;
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Hardware (PIO, ADC, 1-Wire)			        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_hw_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Hardware zum Booster					        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_booster_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Modulparameter aus dem EEPROM     	        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_eeprom_read_para();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere SPI-Interface							    ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_spi_init();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere CAN-Controller und setze ihn auf Normal-Mode ++++++
	//++++++ m = Kanalnummer											++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_can_init(CAN_MBCAN);
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Lueftersteuerung								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_fan_init();
	
    //++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gebe globale Interrupts frei 								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++	

	sei();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Warte, bis alle Register einmal beschrieben wurden			++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_hw_filled();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Kommunikation mit PC und CS2					++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_connect_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gehe in die Endlosschleife 								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	while (1)
	{ 
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ TIMER-Events auswerten   									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		mbc_hw_check();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Modulparameter geaendert? Dann aktualisiere die Parameter	++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		mbc_para_check();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Kurzschlusserkennung auswerten								++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
				
		if (MBC_93_SHORT && MBC_93_ON)
		{
			// Schalte ON/OFF auf AUS und signalisiere den Kurzschluss per LED
			// Gebe Notstopp an CSx weiter 
			
			// LED ansteuern und Booster ausschalten
			
			PORTD = OFF_SHORT; 
			
			// Systemflag auf STOPP
			
			MBC_93_ON = LOW;
			MBC_93_SHORT = LOW;
			
			// Systenstatus aktualisieren
			
			MBC_93_STATUS = OFF_SHORT_STATUS;  
			
			// Wenn Modul initialisiert, dann Meldung an die Zentrale ueber CAN-Bus
			
			if ( com.init.f_init) mbc_can_send_message(can_msg_booster_stop,CAN_MBCAN);
	
    	}
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Lueftersteuerung           								++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		mbc_fan_set();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ CAN-Nachricht empfangen?									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		// Hole Nachricht vom CAN-Baustein
			
		if ( mbc_can_get_message(can_msg[CAN_MSG_UV],CAN_MBCAN) )
		{
			// Pruefe ob Anfrage von PC resp. CSx/MSx
				
			mbc_connect_check( can_msg[CAN_MSG_UV] );
				
			// GUiD pruefen, ob eine universelle oder modulbezogene Anfrage für STOPP/GO 
				
			if (( can_msg[CAN_MSG_UV][D0] == 0x00 ) && ( can_msg[CAN_MSG_UV][D1] == 0x00 ) && ( can_msg[CAN_MSG_UV][D2] == 0x00 ) && ( can_msg[CAN_MSG_UV][D3] == 0x00 ))
			{
				isGUiD_universal = 1;
			}
			else
			{
				isGUiD_universal = 0;
			}
				
			if (( can_msg[CAN_MSG_UV][D0] == MBC_CS2_GER ) && ( can_msg[CAN_MSG_UV][D1] == MBC_UiD_2 ) && ( can_msg[CAN_MSG_UV][D2] == MBC_UiD_2 ) && ( can_msg[CAN_MSG_UV][D3] == MBC_UiD_3 ))
			{
				isGUiD_modul = 1;
			}
			else
			{
				isGUiD_modul = 0;
			}
				
			// Pruefe auf Steuerbefehle der CSx/MSx
				
			// System HALT angefordert
				
			if ( com.init.f_init && ( can_msg[CAN_MSG_UV][CAN_ID] == 0x00 ) && ( isGUiD_universal | isGUiD_modul ) && ( can_msg[CAN_MSG_UV][D4] == 0x00 ) )
			{
				// Signalisiere mit LED den neuen Status
					
				PORTD = OFF_OK;
					
				// Systemflag auf STOPP
					
				MBC_93_ON = LOW;
					
				// Status fuer Abfragen setzen
					
				MBC_93_STATUS = OFF_OK_STATUS;
					
				// Antworte der CS/MS die STOPP-Anfrage mit GUiD und HASH
					
				mbc_can_send_message(can_msg_booster_stop_response,CAN_MBCAN);
			}
				
			// System GO angefordert
				
			if ( com.init.f_init && ( can_msg[CAN_MSG_UV][CAN_ID] == 0x00 ) && ( isGUiD_universal | isGUiD_modul ) && ( can_msg[CAN_MSG_UV][D4] == 0x01 ) )
			{
				// Signalisiere mit LED den neuen Status
					
				PORTD = ON_OK;
										
				// Systemflag auf GO
					
				MBC_93_ON = HIGH;
					
				MBC_93_SHORT = LOW;
					
				// Status fuer Abfragen setzen
					
				MBC_93_STATUS = ON_OK_STATUS; 
					
				// Antworte der CS/MS die GO-Freigabe mit GUiD und HASH
					
				mbc_can_send_message(can_msg_booster_go_response,CAN_MBCAN);
						
			}
		}
	}
		
	return (0);
}

//-------------------------------------------------------------------------------
