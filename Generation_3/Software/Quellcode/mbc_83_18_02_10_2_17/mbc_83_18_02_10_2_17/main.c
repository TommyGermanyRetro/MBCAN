//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc-83											*
//*******************************************************************************
//* Version:			V2.17													*
//* Hardware:			20.01.2018												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			main.c													*
//* Erstelldatum:		20.01.2018				  								*
//* Aenderungen:		01.12.2019 - mbc-92-Funktionalitaet ergaenzt			*
//*						29.01.2020 - Vorbereitung auf CS3-Kommunikation			*
//*						02.01.2021 - Rueckmeldung verbessert					*
//*                     23.11.2021 - Kommunikationsfunktionen angepasst         *
//*                     30.12.2021 - Rueckmeldung optimiert                     *
//*						05.02.2022 - CAN-Baustein Empfindlichkeit angepasst     *
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*						28.07.2024 - Dimmfunktion ueberarbeitet                 *
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>

#include "mbc_lib.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Variablendefinition													        +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von Decoder-Variablen											=
//===============================================================================

uint16_t output_baseaddress = 0;			// Basisadresse des Moduls
uint16_t output_address = 0;				// Adresse des Decoderausgangs
uint8_t  output_state = 0;					// Hilfsvariable Rueckmeldung
uint8_t  output_number = 0;					// Ausgang 1-4
uint8_t  output_cycle_step = 0;				// Zwangsrueckmeldung
uint8_t  output_coil_is_active = 0;			// Spulenstrom eingeschaltet
uint8_t  switchboard_is_active = 0;			// Stellpult ist aktiv

//===============================================================================
//= Definition von Variablen fuer Interrupt-Routine							    =
//===============================================================================

volatile uint8_t  output_pulse_complete = 0;	// Pulszeit abgelaufen
volatile uint16_t output_pulse_maximum  = 20;	// Maximale Pulszeit

//===============================================================================
//= Definition von Hilfsvariablen												=
//===============================================================================

#define TRUE			1
#define FALSE			0
#define COIL_ON			1
#define COIL_OFF		0
#define COIL_ALL		0
#define CYCLE_OFF		0
#define CYCLE_START		1
#define CYCLE_MAX		4

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ interne Funktionen													        +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Deklaration von internen Funktionen										    =
//===============================================================================

void		mbc_output_switch( uint8_t output_coil, uint8_t output_on );
uint8_t		mbc_output_on(uint8_t output_number, uint8_t output_state, uint8_t output_real);
void        mbc_output_off( void );
void        mbc_output_state_init( void );
uint8_t		mbc_output_state_get( uint8_t output_number );
void		mbc_output_timing_init( void );
uint8_t		mbc_output_timing_check( void );
void		mbc_dimmer_init( void );
void		mbc_event_act( void );
void		mbc_switchboard_init( void );
void		mbc_switchboard_check( void );
void		mbc_para_check( void );
void		mbc_para_save( void );

//===============================================================================
//= Definition von internen Funktionen										    =
//===============================================================================

//*******************************************************************************
//* Interruptroutine fuer das Spulentiming										*
//* Wenn die Impulszeit fuer eine Spule abgelaufen ist,						    *
//* dann stoppe Timer1															*
//*******************************************************************************

SIGNAL (TIMER1_COMPA_vect)
{	
	static uint16_t output_pulse_count = 0;
	
	output_pulse_count++;
	
	// Pruefe, ob die fuer die entsprechende Spule voreingestellte Impulszeit
	// erreicht ist oder Zwangsruecksetzung der Relais um nicht endabgeschaltete 
	// Magnetartikel zu schuetzen 
	
	if ( ( output_pulse_count == output_pulse_maximum ) || ( output_pulse_count > ( ((uint16_t) MBC_83_AUS )) * 10 ) )
	{
		// Stoppe Timer1
		
		TIMSK1 &= ~(1<<OCIE1A);
		
		// Setze Flag, dass Impulszeit abgelaufen ist
		
		output_pulse_complete = TRUE;
		
		// Impulszeit zuruecksetzen
		
		output_pulse_count = 0;
	}
}

//*******************************************************************************
//* Spulentiminginterrupt initialisieren										*
//*******************************************************************************

void mbc_output_timing_init( void )
{
	// Timer1 Compareregister auf 1,024 ms setzen
	
	OCR1A = 15;
	
	// Timer1 auf CTC Modus konfigurieren und Vorteiler auf 1024 einstellen
	
	TCCR1A = 0;
	
	TCCR1B = ( 1 << WGM12 ) | ( 1 << CS12 ) | ( 1 << CS10 );
	
	// Timer1 auf Null setzen
	
	TCNT1 = 0;
}

//*******************************************************************************
//* Pruefen ob Spulentiming abgelaufen ist										*
//* return:		0 = noch nicht abgelaufen										*
//*				1 = abgelaufen    												*
//*******************************************************************************

uint8_t mbc_output_timing_check( void )
{
	// Pruefe, ob Flag zur abgelaufenen Impulszeit gesetzt ist
	// Wenn ja, dann setze Flag zurueck und gebe 1 an Hauptprogramm zurueck  
	
	if (output_pulse_complete == TRUE)
	{
		output_pulse_complete = FALSE;
		
		return( TRUE );
	}
	
	// Wenn nein, dann gebe 0 an Hauptprogramm zurueck 
	
	return( FALSE );
}

//*******************************************************************************
//* Bereite die Ports fuer die Ausgaenge/Stellpult vor							*
//* Ausgaenge ohne PULL-UP														*
//* Eingaenge ohne PULL-UP														*
//* Die Definition der Ausgaenge erfolgt in der Datei mbc_defs.h				*
//*******************************************************************************

void mbc_output_state_init ( void )
{
	// Spulenausgaenge
	
	SET_OUTPUT(REL_1_L_OUT);
	RESET(REL_1_L_OUT);
	SET_OUTPUT(REL_1_R_OUT);
	RESET(REL_1_R_OUT);
	SET_OUTPUT(REL_2_L_OUT);
	RESET(REL_2_L_OUT);
	SET_OUTPUT(REL_2_R_OUT);
	RESET(REL_2_R_OUT);
	SET_OUTPUT(REL_3_L_OUT);
	RESET(REL_3_L_OUT);
	SET_OUTPUT(REL_3_R_OUT);
	RESET(REL_3_R_OUT);
	SET_OUTPUT(REL_4_L_OUT);
	RESET(REL_4_L_OUT);
	SET_OUTPUT(REL_4_R_OUT);
	RESET(REL_4_R_OUT);
	
	// Stellungseingaenge
	
	SET(REL_1_IN);
	SET_INPUT(REL_1_IN);
	SET(REL_2_IN);
	SET_INPUT(REL_2_IN);
	SET(REL_3_IN);
	SET_INPUT(REL_3_IN);
	SET(REL_4_IN);
	SET_INPUT(REL_4_IN);
	
	// Stellungsanzeige auslesen
	
	for( uint8_t output_number = 0; output_number < 4; output_number++ )
	{	
		MBC_83_MM = ( MBC_83_MM & ~( 0x03 << ( output_number * 2 ) ) );

		if ( mbc_output_state_get(output_number) == 0x00 )
		{
			MBC_83_MM |= ( 0x02 << ( output_number * 2 ) );
		}
		else
		{
			MBC_83_MM |= ( 0x01 << ( output_number * 2 ) );
		}
	}
}

//*******************************************************************************
//* Schalten des Ausgangs														*
//* Je nach Richtung (on = 0 oder 1) und dem Ausgangsindex 0..7 wird die		*
//* entsprechende Spule ein oder alle Spulen ausgeschaltet						*
//* Die Definition der Spulen erfolgt in der Datei mbc_defs.h					*
//* output_coil:	korrespondierende Spule zum Ausgang							*
//* output_on:		0 = AUS, 1 = EIN											*
//*******************************************************************************

void mbc_output_switch(uint8_t output_coil, uint8_t output_on)
{
	if (output_on == COIL_ON)
	{
		if ( output_coil == 0 ) SET(REL_1_L_OUT);
		if ( output_coil == 1 ) SET(REL_1_R_OUT);
		if ( output_coil == 2 ) SET(REL_2_L_OUT);
		if ( output_coil == 3 ) SET(REL_2_R_OUT);
		if ( output_coil == 4 ) SET(REL_3_L_OUT);
		if ( output_coil == 5 ) SET(REL_3_R_OUT);
		if ( output_coil == 6 ) SET(REL_4_L_OUT);
		if ( output_coil == 7 ) SET(REL_4_R_OUT);
	}
	else
	{
		RESET(REL_1_L_OUT);
		RESET(REL_1_R_OUT);
		RESET(REL_2_L_OUT);
		RESET(REL_2_R_OUT);
		RESET(REL_3_L_OUT);
		RESET(REL_3_R_OUT);
		RESET(REL_4_L_OUT);
		RESET(REL_4_R_OUT);
	}
}

//*******************************************************************************
//* Stellung des Ausgabngs einlesen												*
//* Die Definition der Relais erfolgt in der Datei mbc_defs.h					*
//* function:	Nummer des Ausgangs												*
//* return:		Stellung des Ausgangs											*
//*******************************************************************************

uint8_t mbc_output_state_get( uint8_t function )
{
	uint8_t state = 0;
	
	if ( function == 0 ) state = (~GET(REL_1_IN)) & 0x01;
	if ( function == 1 ) state = (~GET(REL_2_IN)) & 0x01;
	if ( function == 2 ) state = (~GET(REL_3_IN)) & 0x01;
	if ( function == 3 ) state = (~GET(REL_4_IN)) & 0x01;
				
	return ( state );
}

//*******************************************************************************
//* Ausgang einschalten															*
//* output_state:	Linke oder rechte Spule des Ausgangs						*
//* output_number:	Nummer des Ausgangs											*
//* Return:			1 = Strom ist an											*
//*******************************************************************************

uint8_t mbc_output_on(uint8_t output_number, uint8_t output_state, uint8_t output_real)
{
	uint8_t *ptr;
	
	// Ausgang einschalten

	if (output_real) mbc_output_switch( output_number * 2 + output_state, COIL_ON );
	
	// Initialisiere die Impulszeit fuer den Timer1
	
	ptr = &MBC_83_TIO;
	
	output_pulse_maximum = *(ptr + output_number) * 10;
	
	// Timer1 auf Null setzen
	
	TCNT1 = 0;
	
	// Starte Timer1 im CTC-Mode
	
	TIMSK1 = (1<<OCIE1A);
	
	// Setze Spule-ist-an-Flag
	
	return( TRUE );
}

//*******************************************************************************
//* Ausgang ausschalten															*
//*******************************************************************************

void mbc_output_off( void )
{
	// Magnetartikel aus
	
	mbc_output_switch( COIL_ALL, COIL_OFF );

	// Sende Abschluss an die CS2 fuer vorangegangenes aktiviertes Relais
	// vom Rueckmeldezyklus oder Stellpultaktion
	
	if ( output_coil_is_active )
	{
		// Strom-Aus-Befehl
			
		can_msg[CAN_MSG_CS2_0x16][D5] = 0x00;
			
		// CAN-Botschaft zum Ausschalten des Magnetartikel senden
			
		mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
	}
	
	// Stellpult-Flag zuruecksetzen
			
	switchboard_is_active = FALSE;
	
	// Strom-An-Flag zuruecksetzen
	
	output_coil_is_active = FALSE;
	
}

//*******************************************************************************
//* Timer2 fuer Dimmer parametrieren											*
//* Der Timer laeuft frei als PWM                                               *
//*******************************************************************************

void mbc_dimmer_init( void )
{
	SET_OUTPUT(DIMMER);
	
	// Timer2 auf PWM einstellen, Prescaler auf 1024
	// Nur Pin OC2A (PD7) verwenden
	
	TCCR2A = (1<<WGM21) | (1<<WGM20) | (1<<COM2A1);  
					 
	TCCR2B = (1<<CS22) | (1<<CS21) | (1<<CS20);  
	
	// Stelle den Toogle-Punkt der PWM ein von 1 -> 0   

	OCR2A = MBC_83_DIMM;    
}

//*******************************************************************************
//* Meldezyklus abarbeiten       											    *
//*******************************************************************************

void mbc_event_act( void )
{
	// Sende Stellung an die CSx fuer aktuellen Ausgang
	// Wenn der Zyklus von 4 Relais erreicht ist
	// dann beende den Zwangsrueckmeldung
	
	if  ( output_cycle_step > CYCLE_OFF ) 
	{
		if ( output_cycle_step <= CYCLE_MAX )
		{
			// Bestimme zu meldenden Ausgang
		
			output_number = output_cycle_step - 1;
		
			// Hole den aktuellen Schaltzustand des ausgewaehlten Ausgangs
			// Es werden immer die moegliche ROT- und GRUEN-Stellung ausgewertet
		
			output_state = mbc_output_state_get(output_number);
		
			// Lege den aktuellen Schaltzustand des ausgewaehlten Ausgangs im Zwischenspeicher
			// der Systemvariablen ab
			// Loesche dazu zunaechst die Info zum ausgewaehlten Ausgang und setze dann
			// die Stellungsbits neu
		
			MBC_83_MM = ( MBC_83_MM & ~( 0x03 << ( output_number * 2 ) ) ); 

			if ( output_state == 0x00 )
			{
				MBC_83_MM |= ( 0x02 << ( output_number * 2 ) );
			}
			else
			{
				MBC_83_MM |= ( 0x01 << ( output_number * 2 ) );
			}
		
			// Konfiguriere CAN-Botschaft an die CSx/MBCAN-Bus
		
			output_address = output_baseaddress + ( (uint16_t) output_number);
		
			can_msg[CAN_MSG_CS2_0x16][D2] = (uint8_t) ( ( output_address & 0xff00 ) >> 8 );
			can_msg[CAN_MSG_CS2_0x16][D3] = (uint8_t) ( ( output_address & 0x00ff ) );

			// Strom-Ein-Kommando

			can_msg[CAN_MSG_CS2_0x16][D5] = 0x01;
		
			// Stellung Rot/Gruen eintragen
		
			can_msg[CAN_MSG_CS2_0x16][D4] = (output_state) & 0x01;
		
			// CAN-Botschaft zum Einschalten der Magnetartikel senden
		 
			mbc_can_send_message( can_msg[CAN_MSG_CS2_0x16], CAN_MBCAN );
		
			// Sperre fuer AC-Adapter mbc-92 auswerten
			// Wenn keine Sperre, dann schalte adressierten Ausgang ein
			// Die Sperre ist aktiv, wenn die Art des Ausgangs auf StartUp gestellt ist
		
			if (!( MBC_83_MM_ART & ( 0x03 << ( (output_cycle_step - 1) * 2 ) ) ) )
			{
				output_coil_is_active = mbc_output_on( output_number, output_state,1 );
			}
			else
			{
				output_coil_is_active = mbc_output_on( output_number, output_state,0 );
			}
		
		}
		
		// Erhoehe den Zykluszaehler
			
		if ( ++output_cycle_step > CYCLE_MAX )
		{
			// Stoppe Rueckmeldezyklus
				
			output_cycle_step = CYCLE_OFF;
				
		}
	}
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Relais-Funktionen													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Stellpult-Funktionen											    +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Initialisieren des Stellpults												*
//*******************************************************************************

void mbc_switchboard_init( void )
{
	// Stellungseingaenge Stellpult

	SET(IN_1_G);
	SET_INPUT(IN_1_G);
	SET(IN_1_R);
	SET_INPUT(IN_1_R);
	SET(IN_2_G);
	SET_INPUT(IN_2_G);
	SET(IN_2_R);
	SET_INPUT(IN_2_R);
	SET(IN_3_G);
	SET_INPUT(IN_3_G);
	SET(IN_3_R);
	SET_INPUT(IN_3_R);
	SET(IN_4_G);
	SET_INPUT(IN_4_G);
	SET(IN_4_R);
	SET_INPUT(IN_4_R);
}

//*******************************************************************************
//* Auswerten des Stellpults													*
//*******************************************************************************

void mbc_switchboard_check( void )
{
	// Pruefe ob Schaltbefehl per Stellpult gegeben wurde
	// Fuehre aber nur aus, wenn aktuell kein Decoder aktiv ist
	
	switchboard_is_active = FALSE;
	
	if ( output_coil_is_active == FALSE )
	{
		// Hole Stellpult

		// Stellung GRUEN Ausgang 1?
		
		if (!GET(IN_1_G))
		{
			output_number= 0;
			output_state = 0x00;
			switchboard_is_active = TRUE;
		}

		// Stellung ROT Ausgang 1?
		
		if (!GET(IN_1_R))
		{
			output_number= 0;
			output_state = 0x01;
			switchboard_is_active = TRUE;
		}

		// Stellung GRUEN Ausgang 2?
		
		if (!GET(IN_2_G))
		{
			output_number= 1;
			output_state = 0x00;
			switchboard_is_active = TRUE;
		}

		// Stellung ROT Ausgang 2?
		
		if (!GET(IN_2_R))
		{
			output_number= 1;
			output_state = 0x01;
			switchboard_is_active = TRUE;
		}

		// Stellung GRUEN Ausgang 3?

		if (!GET(IN_3_G))
		{
			output_number= 2;
			output_state = 0x00;
			switchboard_is_active = TRUE;
		}

		// Stellung ROT Ausgang 3?
		
		if (!GET(IN_3_R))
		{
			output_number= 2;
			output_state = 0x01;
			switchboard_is_active = TRUE;
		}

		// Stellung GRUEN Ausgang 4?
		
		if (!GET(IN_4_G))
		{
			output_number= 3;
			output_state = 0x00;
			switchboard_is_active = TRUE;
		}

		// Stellung ROT Ausgang 4?
		
		if (!GET(IN_4_R))
		{
			output_number= 3;
			output_state = 0x01;
			switchboard_is_active = TRUE;
		}

		// Sende CAN-Botschaft und schalte Magnetartikel
		
		if ( switchboard_is_active == TRUE )
		{
			// Konfiguriere CAN-Botschaft an die CS2
			
			output_address = output_baseaddress + ( (uint16_t) output_number);
			
			can_msg[CAN_MSG_CS2_0x16][D2] = (uint8_t) ( ( output_address & 0xff00 ) >> 8 );
			can_msg[CAN_MSG_CS2_0x16][D3] = (uint8_t) ( ( output_address & 0x00ff ) );
			can_msg[CAN_MSG_CS2_0x16][D5] = 0x01;
			
			// Stellung Rot/Gruen eintragen
			
			can_msg[CAN_MSG_CS2_0x16][D4] = output_state;
			
		    // Lege den aktuellen Schaltzustand des ausgewaehlten Ausgangs im Zwischenspeicher
		    // der Systemvariablen ab
		    // Loesche dazu zunaechst die Info zum ausgewaehlten Ausgang und setze dann
		    // die Stellungsbits neu
							    
		    MBC_83_MM = ( MBC_83_MM & ~( 0x03 << ( output_number * 2 ) ) );

		    if ( can_msg[CAN_MSG_UV][D4] == 0x00 )
		    {
			    MBC_83_MM |= ( 0x01 << ( output_number * 2 ) );
		    }
		    else
		    {
			    MBC_83_MM |= ( 0x02 << ( output_number * 2 ) );
		    }
			
			// CAN-Botschaft zum Einschalten der Magnetartikel senden
			
			mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
			
			// Bestimme gespeicherte Stellung der Magnetartikel als
			// anzusteuernde Spule
			// Schalte adressierten Magnetartikel ein
			
			output_coil_is_active = mbc_output_on(output_number, output_state,1);
			
		}
	}
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Stellpult-Funktionen												    +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Modulparameter														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Parameterdaten der Modulstruktur zuweisen								    *
//*******************************************************************************

void mbc_para_save( void )
{
	// Weise die neuen Werte den Decoder-/Controllervariablen zu
	
	// MMAddr
	
	output_baseaddress = ( ((uint16_t) MBC_83_MM_H) << 8 ) | (uint16_t) MBC_83_MM_L;
	
	// Dimmer
		
	OCR2A = MBC_83_DIMM;
	
}

//*******************************************************************************
//* Auf Parameteraenderungen pruefen    									    *
//*******************************************************************************

void mbc_para_check( void )
{
	if (com.io.block != 0) 
	{
		// Initialisiere Modulparameter
		
		mbc_para_save();
		
		// Setze Update-Block-Flag zurueck

		com.io.block = 0;
		
	}
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Modulparameter														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//*******************************************************************************
//*  Hauptprogramm																*
//*******************************************************************************

int main (void)
{	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Hardware (PIO, ADC, 1-Wire)			        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_hw_init();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Lese Modulparameter aus dem EEPROM aus						++++++
	//++++++ und speichere diese in den Modulvariablen					++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_eeprom_read_para();
	mbc_para_save();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Relaistiming-Interrupt				        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_output_timing_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Relais-Ports vorbereiten									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_output_state_init();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Stellpult initialisieren									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_switchboard_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere SPI-Interface							    ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_spi_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere CAN-Controller und setze ihn auf Normal-Mode ++++++
	//++++++ (m) = Kanalnummer 0 bis 3									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_can_init(CAN_MBCAN);
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gebe globale Interrupts frei 								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++	

	sei();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Warte, bis alle Register einmal beschrieben wurden			++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_hw_filled();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Kommunikation initialisieren								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_connect_init();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Dimmer fuer StartUp vorbereiten							++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	mbc_dimmer_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gehe in die Endlosschleife 								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	while (1)
	{ 
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ TIMER-Events aktualisieren									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		mbc_hw_check();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Modulparameter geaendert? Dann aktualisiere die Parameter	++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		mbc_para_check();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Auswerten des Stellpults									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		if ( !output_coil_is_active ) mbc_switchboard_check();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Rueckmeldezyklus aktiv?                                    ++++++
		//++++++ Dann arbeite naechsten Schritt ab                          ++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
				
		if ( !output_coil_is_active ) mbc_event_act();
	
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Impulszeit abgelaufen?   								    ++++++
		//++++++ Dann setze Flags zurueck                                   ++++++
		//++++++ War der Ausloeser eine Zwangsrueckmeldung oder das         ++++++
		//++++++ Stellpult, dann schliesse das Schaltkommande ggue. der     ++++++
		//++++++ CSx ab														++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		if ( output_coil_is_active && mbc_output_timing_check() ) 
		{ 
			mbc_output_off ();
		}

		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ CAN-Nachricht empfangen?									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		// Hole Nachricht vom CAN-Baustein
			
		if ( mbc_can_get_message(can_msg[CAN_MSG_UV],CAN_MBCAN) )
		{
			// Pruefe ob Anfrage vom PC
			
			mbc_connect_check( can_msg[CAN_MSG_UV] );
				
			// Pruefe ob Schaltbefehl empfangen wurde im Loc-ID-Bereich Maerklin-Motorola			
				
			if ( ( can_msg[CAN_MSG_UV][CAN_ID] == 0x16 ) && ( ( can_msg[CAN_MSG_UV][D2] & 0xf0 ) == 0x30 )  )
			{
				// MM-Adresse feststellen
				
				output_address =    (uint16_t) ( can_msg[CAN_MSG_UV][D2] << 8 );
				output_address |= ( (uint16_t) ( can_msg[CAN_MSG_UV][D3] ));
				
				// Einschaltkommando gegeben fuer gueltige MM-Decoderadresse
				
				if ( ( output_address >= output_baseaddress ) & ( output_address <= ( output_baseaddress + 3 ) ) )
				{
					// Strom ja/nein feststellen
					// Wenn ja, dann schalte Spule ein und starte den Timer fuer
					// die Pulslaenge
											
					if ( can_msg[CAN_MSG_UV][D5] )
					{
						// Relais auswaehlen
													
						output_number = (uint8_t) (output_address - output_baseaddress);
							
						// Magnetartikel aus, falls noch einer eingeschaltet ist
						// z.B. beim automatischen Rueckmelden oder bei laenger andauernden Schaltimpulsen
						// Setze dazu auch das Stellpult-Flag zurueck

						mbc_output_off ();
						
					    // Lege den aktuellen Schaltzustand des ausgewaehlten Ausgangs im Zwischenspeicher
						// der Systemvariablen ab
						// Loesche dazu zunaechst die Info zum ausgewaehlten Ausgang und setze dann
						// die Stellungsbits neu
									
						MBC_83_MM = ( MBC_83_MM & ~( 0x03 << ( output_number * 2 ) ) );

						if ( can_msg[CAN_MSG_UV][D4] == 0x00 )
						{
							MBC_83_MM |= ( 0x02 << ( output_number * 2 ) );
						}
						else
						{
							MBC_83_MM |= ( 0x01 << ( output_number * 2 ) );
						}
							
						// Schalte adressierten Magnetartikel ein
							
						output_coil_is_active = mbc_output_on( output_number, can_msg[CAN_MSG_UV][D4],1 );
							
					}
					
					// Bestaetigung an die CSx/MS2 senden
					// Sichere auch die Decoderdaten fuer die automatische Strom-Aus-Meldung
					
					can_msg[CAN_MSG_CS2_0x16][D0] = can_msg[CAN_MSG_UV][D0];
					can_msg[CAN_MSG_CS2_0x16][D1] = can_msg[CAN_MSG_UV][D1];
					can_msg[CAN_MSG_CS2_0x16][D2] = can_msg[CAN_MSG_UV][D2];
					can_msg[CAN_MSG_CS2_0x16][D3] = can_msg[CAN_MSG_UV][D3];
					can_msg[CAN_MSG_CS2_0x16][D4] = can_msg[CAN_MSG_UV][D4];
					
					can_msg[CAN_MSG_UV][HASH_H] = can_msg[CAN_MSG_CS2_0x16][HASH_H];
					can_msg[CAN_MSG_UV][HASH_L] = can_msg[CAN_MSG_CS2_0x16][HASH_L];
					can_msg[CAN_MSG_UV][CAN_ID] = 0x17;
					
					mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_MBCAN);
				}
			}
			
			// Rueckmeldeaufforderung vom vorgelagerten LinkS88 erhalten?
			// Dann starte Rueckmeldeautomat, aber nur wenn gerade keine Spule aktiv ist und Rueckmeldung freigegeben ist
			
			if( ( can_msg[CAN_MSG_UV][D2] == 0x18 ) && (can_msg[CAN_MSG_UV][D3] == MD_ZYKLUS ) && MBC_83_RUECK && !output_coil_is_active )
			{
				// MM-Adresse feststellen
				
				output_address = (uint16_t) ( can_msg[CAN_MSG_UV][D6] << 8 );
				output_address |= ( (uint16_t) ( can_msg[CAN_MSG_UV][D7] ));
				
				// Wenn Aufruf zur Base-Adresse des Moduls passt, dann Automat starten
				
				if ( output_address == ( output_baseaddress - 0x3000 ) )
				{
					output_cycle_step = 1;
				}
			}
			
		}			
	}
		
	return (0);
}

//-------------------------------------------------------------------------------
