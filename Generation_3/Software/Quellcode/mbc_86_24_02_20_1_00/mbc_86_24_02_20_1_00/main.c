//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc86											*
//*******************************************************************************
//* Version:			V1.00													*
//* Hardware:			24.02.20												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			main.c											        *
//* Erstelldatum:		31.07.2022												*
//* Aenderungen:		-/-										 				*
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>

#include "mbc_lib.h"
#include "mbc_schiebebuehne.h"


//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von Variablen												    =
//===============================================================================

uint16_t			s88_baseaddress;			// s88 Basisadresse
uint16_t			s88_parameter[16][5];		// Array mit Pin-Infos
uint16_t            s88_bus_basis;				// Bus 1 = 1000, Bus 2 = 2000 

//===============================================================================
//= Definition von ISR-Variablen												=
//===============================================================================

volatile uint16_t	s88_counter = 0;	// Zaehlvariable

//===============================================================================
//= Deklaration von internen Funktionen											=
//===============================================================================

void		mbc_s88_timing_init( void );
void        mbc_s88_init ( void );
uint16_t	mbc_s88_time_get( void );
uint8_t		mbc_s88_pin_level_get( uint8_t index );
void		mbc_s88_pins_check( void );
void		mbc_s88_parameter_init( void );
uint8_t		mbc_cs2_s88( uint8_t *msg );
void		mbc_para_save( void );
void		mbc_para_check( void );

//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von internen Funktionen											=
//===============================================================================

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - S88-Funktionen														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Interruptroutine fuer den freilaufenden Timer mit 1s Zyklus			        *
//* Durch den Timer wird die seit dem letzten Ereignis vergangene Zeit je       *
//* Pin erhoeht.																*
//*******************************************************************************

#define PRESCALER      1024UL
#define PRESCALER_BITS ( 1 << CS22 ) | ( 1 << CS21 ) | ( 1 << CS20 )
#define TIME_BASE      100

SIGNAL (TIMER2_COMPA_vect)
{	
	uint8_t index;
	
	if (s88_counter == 65535UL) 
	{	
		s88_counter = 0;
	}
	else
	{
		s88_counter++;
	}
	
	// Ereigniszeit je Pin erhoehen
	
	for (index=0; index<16;index++)
	{
		if ( s88_parameter[index][3] < 65535 )
		{
			s88_parameter[index][3]++;
		}
	}

}

//*******************************************************************************
//* Freilaufenden Timer mit Zyklus 1ms initialisieren						    *
//*******************************************************************************

void mbc_s88_timing_init( void )
{
	// Timer2 Compareregister konfigurieren
	
	OCR2A = TIME_BASE;  
	
	// Timer2 auf CTC Modus konfigurieren
	
	TCCR2A = TCCR2A | ( 1 << WGM21 );  
	
	// Timer2 Vorteiler konfigurieren
	
	TCCR2B = TCCR2B | PRESCALER_BITS;
	
	// Timer2 auf Null setzen
	
	TCNT2 = 0;
	
	// CTC-Modus starten
	
	TIMSK2 = (1<<OCIE2A);

}

//*******************************************************************************
//* Timerstand abfragen fuer die Integrationszeitbestimmung						*
//* Return:	   aktueller Timerstand												*
//*******************************************************************************

uint16_t mbc_s88_time_get( void )
{
	return (s88_counter);
}

//*******************************************************************************
//* Funktion zum initialisieren der Rueckmeldepins								*
//*******************************************************************************

void mbc_s88_parameter_init( void )
{
	uint8_t *ptr_sys;
	uint8_t index;
	
	ptr_sys = &MBC_86_INTS88;
	
	for ( index = 0; index < MBC_86_L_INTS88; index++ )
	{
		// Stellung
		
		s88_parameter[index][0] = 0;
		
		// Starttimerstand Integrationszeit bei eintreten eines Ereignis
		
		s88_parameter[index][1] = 0;
		
		// Integrationszeitvorgaben

		s88_parameter[index][2] = (uint16_t) ( *( ptr_sys + index ) );
		
		// Zeit seit letztem Statuswechsel fuer Meldung an die CS2
		
		s88_parameter[index][3] = 0;
	}
	
	
}

//*******************************************************************************
//* Funktion zum initialisieren der Rueckmeldepins								*
//* Aktiviere den internen PullUp für die Optokoppler-Anbindung                 *
//*******************************************************************************

void mbc_s88_init( void )
{
	SET(IN00);
	SET_INPUT(IN00);
	SET(IN01);
	SET_INPUT(IN01);
	SET(IN02);
	SET_INPUT(IN02);
	SET(IN03);
	SET_INPUT(IN03);
	SET(IN04);
	SET_INPUT(IN04);
	SET(IN05);
	SET_INPUT(IN05);
	SET(IN06);
	SET_INPUT(IN06);
	SET(IN07);
	SET_INPUT(IN07);
	SET(MOT_IN);
	SET_INPUT(MOT_IN);
}

//*******************************************************************************
//* Hilfsfunktion zum Einlesen der Rueckmeldepins								*
//* Return:	   PIN-Level														*
//*******************************************************************************

uint8_t mbc_s88_pin_level_get( uint8_t index )
{
	if ( index == 0 )  return (GET(IN00));
	if ( index == 1 )  return (GET(IN01));
	if ( index == 2 )  return (GET(IN02));
	if ( index == 3 )  return (GET(IN03));
	if ( index == 4 )  return (GET(IN04));
	if ( index == 5 )  return (GET(IN05));
	if ( index == 6 )  return (GET(IN06));
	if ( index == 7 )  return (GET(IN07));

	return (0);
}

//*******************************************************************************
//*	Rueckmelder einlesen														*
//*******************************************************************************

void mbc_s88_pins_check( void )
{
	uint8_t   index;								// Zaehlregister
	uint16_t  s88_pin_nr = 0;						// Kontaktnummer
	uint8_t   s88_pin_level = 0;					// Rueckmeldelevel
	uint16_t  s88_time_periode = 0;					// Hilfsvariable fuer Hysterese
	uint16_t  s88_bus_nr = 1;						// s88-Busnummer
	uint16_t  s88_baseaddress = 0;					// s88-Modulnummer
	uint8_t   s88_state_low = 0;					// untere 8 Rueckmelder
	uint8_t   s88_state_high = 0;					// obere 8 Rueckmelder
		
	// Setze Kontaktstandsspeicher zurueck
		
	s88_state_low = s88_state_high = 0;
	MBC_86_S88_RM_H = MBC_86_S88_RM_L = 0;
	
	// Arbeite die einzelnen Kontakte ab (beim mbc85 sind dies 12 Eingaenge)
	
	for ( index = 0; index < 10; index++ )
	{
		// Hole Pinlevel gemaess Festlegung im Eingangsarray
		
		if (index == 0)
		{
			// Position 0 ist dadurch gekennzeichnet, dass die naechste Gleisposition 0 ist
			// und die Buehne steht
			 
			if ( ( sb.gleis_pos == 0 ) && !sb.buehne_busy )
			{
				s88_pin_level = 0;
			}
			else
			{
				s88_pin_level = 1;
			}
		}
		else if (index == 9)
		{
			// Position 9 wertet aus, ob der Motor noch laeuft
			
			s88_pin_level = GET(MOT_IN);
		}
		else
		{
			// Position 1-8 werten die Gleisrueckmeldungen aus
						
			s88_pin_level = mbc_s88_pin_level_get(index-1);
		}
		
		// Es liegt kein Ereignis an wenn der Pinlevel 1 ist. Da das Signal ueber die 0-Leitung gepulst ist
		// braucht es einen Integrator um das FlipFlop des Originaldecoders zu simulieren
		// Die Zeitauswertung startet erst dann, wenn es ein Ereignis gegeben hatte (s88_parameter[index][0] = 1) und
		// der Pinlevel 1 signalisiert, dass das Ereignis vorueber ist
		
		if ( (s88_pin_level == 1) && ( (s88_parameter[index][0] == 1) || com.init.f_startup || com.cs.f_startup ) )
		{
			// Integrator als FlipFlop-Ersatz, um eine Entprellung und eine Haltezeit nach dem abfallen des Ereignisses
			// zu ermoeglichen.
			// Bestimme dazu den Timerstand seit Eintritt des letzten Ereignisses.
			// Da der Timer kontinuierlich durchlaeuft kann es sein, dass er bei Null wieder startet.
			// Somit muss ggf. eine Nullunterdrueckung errechnet werden.
			// Die Integrationszeit kann deshalb auch nur maximal 4s betragen um eine Ueberholung des Zaehlerstandes
			// zu vermeiden.
			
			s88_time_periode = mbc_s88_time_get();
			
			if ( s88_parameter[index][1] > s88_time_periode )
			{
				s88_time_periode = 65535UL - s88_parameter[index][1] + s88_time_periode;
			}
			else
			{
				s88_time_periode = s88_time_periode - s88_parameter[index][1];
			}
			
			// Entspricht Timerstand der vorgegebenen Integrations-/Haltezeitzeit?
			// Dann nehme s88-Ereignis zurueck
			
			if ( ( s88_time_periode >= s88_parameter[index][2] ) || com.init.f_startup || com.cs.f_startup )
			{
				// Bei Stellungswechsel toogle Flag und setze
				// CAN-Nachricht ab
				
				s88_parameter[index][0] = 0;
				
				if ( index == 9 ) 
				{
					sb.buehne_busy = FALSE;
				}
				else
				{
					if (sb.buehne_busy)
					{
						if ( sb.gleis_dir )
						{
							sb.gleis_next = sb.gleis_pos + 1;
						}
						else
						{
							sb.gleis_next = sb.gleis_pos - 1;
						}
					}
				}
				
				// Bestimme rueckzumeldenden s88-Kontakt
				
				can_msg[CAN_MSG_S88][D4] = MBC_86_S88_H;
				can_msg[CAN_MSG_S88][D5] = MBC_86_S88_L;
				
				can_msg[CAN_MSG_S88][D6] = index;
				can_msg[CAN_MSG_S88][D7] = 0x00;
				
				// Setze Ereignisnachricht an das mbc80-PC-Interface ab
				
				mbc_can_send_message(can_msg[CAN_MSG_S88],CAN_MBCAN);
			
				// Setze Ereignisnachricht an die CS2 ab falls Automatikfunktion freigegeben
				
				if ( com.cs.f_connect || com.cs.f_startup )
				{
					// Setze Nachricht an CS2/3 zusammen
					// Baue Meldung aus der Busnummer und der Modulnummer zusammen
	
					s88_baseaddress = 0;
					
					if (MBC_86_S88_L == 0) s88_bus_nr = 0;
					if ( (MBC_86_S88_L > 0) && (MBC_86_S88_L < 32) ) s88_bus_nr = 1;
					if ( (MBC_86_S88_L > 31) && (MBC_86_S88_L < 63) ) s88_bus_nr = 2;
					if (MBC_86_S88_L > 62) s88_bus_nr = 3;
					
					if (s88_bus_nr != 0)
					{
						s88_baseaddress = ( ( ( ( uint16_t) MBC_86_S88_L - 31 * (s88_bus_nr - 1UL) ) - 1 ) << 4 );
					}
		
					s88_pin_nr = 1000UL * s88_bus_nr + s88_baseaddress + index + 1;
	
					can_msg[CAN_MSG_CS2_0x22_R][D2] = (uint8_t) ( ( s88_pin_nr & 0xff00 ) >> 8 );
					can_msg[CAN_MSG_CS2_0x22_R][D3] = (uint8_t) ( s88_pin_nr & 0x00ff );
					can_msg[CAN_MSG_CS2_0x22_R][D4] = 0x01;
					can_msg[CAN_MSG_CS2_0x22_R][D5] = 0x00;
					can_msg[CAN_MSG_CS2_0x22_R][D6] = (uint8_t) ( ( s88_parameter[index][3] & 0xff00 ) >> 8 );
					can_msg[CAN_MSG_CS2_0x22_R][D7] = (uint8_t) ( s88_parameter[index][3] & 0x00ff );
					
					// Setze Zeit seit letztem Statuswechsel auf Null zurueck
					
					s88_parameter[index][3] = 0;
					
					// Sende Nachricht an CS2/3
					
					mbc_can_send_message(can_msg[CAN_MSG_CS2_0x22_R],CAN_MBCAN);
				}
			}
		}
		
		// Es liegt ein Ereignis an wenn der Pinlevel 0 ist.
		
		if (s88_pin_level == 0)
		{
			// Bei Stellungswechsel toogle Flag und setze CAN-Nachricht ab
			// Ansonsten verlaengere die Haltezeit

			if ( ( s88_parameter[index][0] == 0 ) || com.init.f_startup || com.cs.f_startup )
			{
				// Setze den Integrator zurueck um die Ereignislaufzeit zu starten
				// und lege den aktuellen Timerstand zum Pin im Array ab
				
				s88_parameter[index][1] = mbc_s88_time_get();
				
				s88_parameter[index][0] = 1;
				
				if ( index == 9 ) 
				{
					sb.buehne_busy = TRUE;
				}
				else
				{
					sb.gleis_pos = index;
					mbc_schiebebuehne_position();
				}
				
				// Bestimme rueckzumeldenden s88-Kontakt
				
				can_msg[CAN_MSG_S88][D4] = MBC_86_S88_H;
				can_msg[CAN_MSG_S88][D5] = MBC_86_S88_L;
				
				can_msg[CAN_MSG_S88][D6] = index;
				can_msg[CAN_MSG_S88][D7] = 0x01;
				
				// Setze Ereignisnachricht an mbc80-PC-Interface ab
				
				mbc_can_send_message(can_msg[CAN_MSG_S88],CAN_MBCAN);
									
				// Setze Ereignisnachricht an die CS2 ab falls Automatikfunktion freigegeben
				
				if ( com.cs.f_connect || com.cs.f_startup ) 
				{
					// Setze Nachricht an CS2/3 zusammen
					// Baue Meldung aus der Busnummer und der Modulnummer zusammen

					s88_baseaddress = 0;
					
					if (MBC_86_S88_L == 0) s88_bus_nr = 0;
					if ( (MBC_86_S88_L > 0) && (MBC_86_S88_L < 32) ) s88_bus_nr = 1;
					if ( (MBC_86_S88_L > 31) && (MBC_86_S88_L < 63) ) s88_bus_nr = 2;
					if (MBC_86_S88_L > 62) s88_bus_nr = 3;

					if (s88_bus_nr != 0)
					{
						s88_baseaddress = ( ( ( ( uint16_t) MBC_86_S88_L - 31 * (s88_bus_nr - 1UL) ) - 1 ) << 4 );
					}

					s88_pin_nr = 1000UL * s88_bus_nr + s88_baseaddress + index + 1;
					
					can_msg[CAN_MSG_CS2_0x22_R][D2] = (uint8_t) ( ( s88_pin_nr & 0xff00 ) >> 8 );
					can_msg[CAN_MSG_CS2_0x22_R][D3] = (uint8_t) ( s88_pin_nr & 0x00ff );
					can_msg[CAN_MSG_CS2_0x22_R][D4] = 0x00;
					can_msg[CAN_MSG_CS2_0x22_R][D5] = 0x01;
					can_msg[CAN_MSG_CS2_0x22_R][D6] = (uint8_t) ( ( s88_parameter[index][3] & 0xff00 ) >> 8 );
					can_msg[CAN_MSG_CS2_0x22_R][D7] = (uint8_t) ( s88_parameter[index][3] & 0x00ff );
					
					// Setze Zeit seit letztem Statuswechsel auf Null zurueck
					
					s88_parameter[index][3] = 0;
					
					// Sende Nachricht an CS2
					
					mbc_can_send_message(can_msg[CAN_MSG_CS2_0x22_R],CAN_MBCAN);

				}
			}
			else
			{
				// Setze den Integrator zurueck um die Ereignislaufzeit neu zu starten
				// und lege den aktuellen Timerstand zum Pin im array ab
				
				s88_parameter[index][1] = mbc_s88_time_get();
			}
		}
		
		// Sichere aktuellen Rueckmeldezustand im Anzeigeregister fuer den MCP23017
		
		s88_pin_level = (uint8_t) s88_parameter[index][0];
		
		if (index < 8)
		{
			MBC_86_S88_RM_L = MBC_86_S88_RM_L | ( s88_pin_level << (index) );
		}
		else
		{
			MBC_86_S88_RM_H = MBC_86_S88_RM_H | ( s88_pin_level << (index-8) );
		}
		
	}
	
	if (com.init.f_startup) com.init.f_startup = 0;
	
	if (com.cs.f_startup) com.cs.f_startup = 0;
	
	// Gebe die Rueckmeldungen auf den LED aus wenn es eine Aenderung gegeben hat
	
	s88_state_low = ~s88_state_low;
	s88_state_high = ~s88_state_high;
	
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Ende - S88-Funktionen													    +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - S88-Kommunikationsfunktionen mit der CSx/MBCAN						+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Funktion zur Auswertung der CS2-Anfrage zum s88-Automatikmodus				*
//* *msg:  Nachricht der CS2													*
//*******************************************************************************

uint8_t mbc_cs2_s88( uint8_t *msg )
{
	// Parameter zu den Rueckmeldepins
	
	// 0x00 - Pin Reset ?			Rueckmelder aus Überwachung nehmen / Reset aller Konfigurationen
	// 0x01 - Pin Read ?			Melde Status (Primaer für Blockmodus)
	// 0x02 - Pin Watch change		Meldet Aenderung (Standardverhalten)
	// 0x03 - Pin Watch aktiv		Meldet nur Aktivierung des Pins (Wird zu 1)
	// 0x04 - Pin Watch deakt		Meldet nur Deaktivierung des Pins (Wird zu 0)
	// 0x05 - Pin Count				schaltet Zaehlen von Ereignissen ein (Aktivierungen)
	// 0x06 - Pin Time				Zeit vom Empfang Befehl bis zur Statusaenderung
	// 0xFE - Pin Count Reset		loescht Zaehlwert / Zeitwert / letzten Status
	// 0xFF - Broadcast				ein Melder in Ueberwachung nehmen (mit vorheriger Konfig)

	// Nachricht von der CS2 zur Uebermittlung einer Kontaktstellung erhalten
	// Antworte mit Kontaktbelegung, aber nur wenn das Modul an der CS2 als Automatikmodul angemeldet ist
	// und es sich um einen gueltigen Modul-Kenner der CS2 handelt

	if ( ( msg[CAN_ID]==0x22 ) && ( msg[DLC]==0x04 ) && com.cs.f_connect )
	{
		uint16_t pin;
		uint16_t s88_base_modul;
		uint16_t s88_base_msg;
		uint16_t s88_bus_nr = 0;
				
		// Bestimme Busnummer und stelle Basemoduladresse entsprechend ein
				
		s88_base_modul = (uint16_t) MBC_86_S88_L;
				
		if ( (s88_base_modul > 0) && (s88_base_modul < 32) )
		{
			s88_bus_nr = 1;
		}
		
		if ( (s88_base_modul > 31) && (s88_base_modul < 63) )
		{
			s88_bus_nr = 2;
			s88_base_modul -= 31;
		}
		
		if (s88_base_modul > 62)
		{
			s88_bus_nr = 3;
			s88_base_modul -= 62;
		}
		
		// Pruefe, ob die Abfrage zum Modul gehoert
		// Dazu gehoert auch die Pruefung auf die Busnummer
		// Bestimme dann durch Subtraktion die Kontaktnummer und bestimme die Modulnummer
		// Wenn eines von dreien nicht passt dann verlasse die Funktion
				
		s88_base_msg = ( ( (uint16_t) msg[D2] ) << 8 ) | (uint16_t) msg[D3];
		
		if ( (s88_base_msg > 500)  && (s88_bus_nr == 0)) return(0);
		if ( ( (s88_base_msg < 500) || (s88_base_msg > 1500) ) && (s88_bus_nr == 1)) return(0);
		if ( ( (s88_base_msg < 1500) || (s88_base_msg > 2500) ) && (s88_bus_nr == 2)) return(0);
		if ( (s88_base_msg < 2500) && (s88_bus_nr == 3)) return(0);
		
		// Wenn es eine Anfrage an den Bus 1, 2 oder 3 ist dann pruefe die Modulnummer
		// Stimmt sie nicht, beende die Anfrage
		
		if (s88_base_msg > 500)
		{
			s88_base_msg = s88_base_msg - 1000UL * s88_bus_nr;
			s88_base_msg = ( ( s88_base_msg - 1UL ) >> 4 ) + 1UL;
			if (s88_base_msg != s88_base_modul) return(0);
		}
	
		// Setze Kontaktnummer in die Antwort ein
	
		can_msg[CAN_MSG_CS2_0x22_R][D2] = msg[D2];
		can_msg[CAN_MSG_CS2_0x22_R][D3] = msg[D3];
	
		// Bestimme Kontaktnummer
		// Beruecksichtige dabei die Busnummer
		
		pin = ( ( ( (uint16_t) msg[D2] << 8 ) | (uint16_t) msg[D3] ) - (1000UL * s88_bus_nr + 1UL ) ) & 0x0f;
				
		// Wenn die Kontaktnummer max. 16 ist dann melde an die CS2/3 zurueck
		
		if ( pin < 16 )
		{
			// Pruefe DLC der Anfrage
			
			switch(msg[DLC])
			{
				// Abfrage des aktuellen Status eines Eingangs, Antwort mit DLC = 8
				
				case 0x04:
				
					// Speichere s88-Wert in s88-CAN-Nachricht
				
					can_msg[CAN_MSG_CS2_0x22_R][D4] = (uint8_t) s88_parameter[pin][0];
					can_msg[CAN_MSG_CS2_0x22_R][D5] = (uint8_t) s88_parameter[pin][0];
					can_msg[CAN_MSG_CS2_0x22_R][D6] = 0x00;
					can_msg[CAN_MSG_CS2_0x22_R][D7] = 0x00;
				
					// Sende S88-CAN-Nachricht
				
					mbc_can_send_message(can_msg[CAN_MSG_CS2_0x22_R],CAN_MBCAN);
				
				break;
				
				// Einen Eingang für verteilte Anwendung anmelden und das Versenden
				// von Statusaenderungen einschalten, Antwort mit DLC = 8.
				
				case 0x05:
				
				
				break;
				
				// Abfrage / Setzen Eigenschaften im Blockmodus. Beim Abfragen wird für jeden
				// Eingang eine Antwort im Antwortformat mit DLC = 8 versendet. (Primaer zum Programmstart).
				
				case 0x07:
				
				
				break;
			}
		}
	}
	
	return (1);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - S88-Kommunikationsfunktionen mit der CSx/MBCAN						+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Modulvariablen zuweisen												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Parameterdaten der Modulstruktur zuweisen								    *
//*******************************************************************************

void mbc_para_save( void )
{
	uint8_t index;
	uint8_t *sys;
	
	switch ( com.io.block )
	{
		case EE_86_S88Timing:
		
			// Weise Integrationskonstaten fuer die Eingaenge zu
			
			sys = &MBC_86_INTS88;

			for ( index = 0; index < MBC_86_L_INTS88; index++ )
			{
				s88_parameter[index][2] = (uint16_t) ( *( sys + index ) ) * 10;
			}
			
		break;
		
	}   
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
//+ ENDE - Modulvariablen zuweisen												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//*******************************************************************************
//*  Hauptprogramm																*
//*******************************************************************************

int main (void)
{	
	uint8_t startup = 1;
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Hardware (PIO, ADC, 1-Wire)			        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_hw_init();

    //++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    //++++++ Hole Modulparameter aus dem EEPROM              	        ++++++
    //++++++ und weise die Modulvariablen zu							++++++
    //++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

    mbc_eeprom_read_para();
   
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Pins fuer die Rueckmeldeeingaenge	        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_s88_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Integrationszeittimer initiieren					        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_s88_timing_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+++++	 Array fuer die Integrationszeit je Pin initialisieren		++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_s88_parameter_init();
	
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
	//++++++ Initialisiere Schiebebuehne                                ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_schiebebuehne_init();
	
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
		//++++++ Modulparameter geaendert? Dann aktualisiere die Parameter  ++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		mbc_para_check();

		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Rueckmelder einlesen und an Zentrale melden				++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		if (com.init.f_init) mbc_s88_pins_check();	
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Pruefe Stand des Automaten                                 ++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
				
		if (com.init.f_init & startup) 
		{
			mbc_schiebebuehne_position();
			startup = 0;
		}	
		
		if (mbc_event_100ms()) mbc_schiebebuehne_automat();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ CAN-Nachricht empfangen?									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		// Hole Nachricht vom CAN-Baustein
			
		if ( mbc_can_get_message(can_msg[CAN_MSG_UV],CAN_MBCAN) )
		{
			// Pruefe ob Anfrage vom PC
			
			mbc_connect_check(can_msg[CAN_MSG_UV]);
				
			// Pruefe auf CS2-Automatikfunktion wenn Modul initialisiert ist
				
			if ( com.init.f_init && com.cs.f_connect ) 
			{
				// Werte die empfange Nachricht aus ob es sich um ein s88-Kommando handelt
					
				mbc_cs2_s88(can_msg[CAN_MSG_UV]);
				
				// Werte die empfange Nachricht aus ob es sich um ein Lok-Kommando handelt 
				
				mbc_schiebebuehne_can(can_msg[CAN_MSG_UV]);
	
			}
			
		}			
	}
		
	return (0);
}

//-------------------------------------------------------------------------------
