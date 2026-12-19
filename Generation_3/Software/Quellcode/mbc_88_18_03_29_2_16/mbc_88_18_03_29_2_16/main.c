//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc88											*
//*******************************************************************************
//* Version:			V2.16													*
//* Hardware:			18.03.29												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			main.c											        *
//* Erstelldatum:		01.01.2015												*
//* Aenderungen:		26.09.2016 - CS2-Automatik ergaenzt						*
//* 					29.01.2020 - Vorbereitung auf CS3-Kommunikation			*
//*						30.12.2020 - Bus 1 bis 3 Funktion                       *
//*						29.11.2021 - Kommunikationsfunktionen angepasst         *
//*                     05.02.2022 - CAN-Empfindlichkeit angepasst              *
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>

#include "mbc_lib.h"

//===============================================================================
//= Definition von globalen Variablen										    =
//===============================================================================

uint16_t			s88_baseaddress;			// s88 Basisadresse
uint16_t			s88_parameter[16][4];		// Array mit Pin-Infos
uint16_t            s88_bus_basis;				// Bus 1=1000, 2=2000, 3=3000 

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
//+ S88-Funktionen																+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Interruptroutine fuer den freilaufenden Timer mit 1 ms Zyklus		        *
//* Durch den Timer wird die seit dem letzten Ereignis vergangene Zeit je       *
//* Pin erhoeht.																*
//*******************************************************************************

#define PRESCALER      1024UL
#define PRESCALER_BITS ( 1 << CS22 ) | ( 1 << CS21 ) | ( 1 << CS20 )
#define TIME_BASE      16								// entspricht 1 ms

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
	
	for (index=0; index<MBC_88_L_INTS88;index++)
	{
		if ( s88_parameter[index][3] < 65535UL )
		{
			s88_parameter[index][3]++;
		}
	}

}

//*******************************************************************************
//* Freilaufenden Timer mit Zyklus 1 ms initialisieren						    *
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

	ptr_sys = &MBC_88_INTS88;
	
	for ( index = 0; index < ( 2 * MBC_88_L_INTS88 ); index++ )
	{
		// Stellung
		
		s88_parameter[index][0] = 0;
		
		// Starttimerstand Integrationszeit bei eintreten eines Ereignis
		
		s88_parameter[index][1] = 0;
		
		// Integrationszeitvorgaben

		s88_parameter[index][2] = (uint16_t) ( *( ptr_sys + index ) ) * 10;
		
		// Zeit seit letztem Statuswechsel fuer Meldung an die CS2
		
		s88_parameter[index][3] = 0;
		
	}
}

//*******************************************************************************
//* Funktion zum initialisieren der Rueckmeldepins								*
//*******************************************************************************

void mbc_s88_init( void )
{
	RESET(IN00);
	RESET(IN01);
	RESET(IN02);
	RESET(IN03);
	RESET(IN04);
	RESET(IN05);
	RESET(IN06);
	RESET(IN07);
	SET_INPUT(IN00);
	SET_INPUT(IN01);
	SET_INPUT(IN02);
	SET_INPUT(IN03);
	SET_INPUT(IN04);
	SET_INPUT(IN05);
	SET_INPUT(IN06);
	SET_INPUT(IN07);
	SET(OUT00);
	SET(OUT01);
	SET(OUT02);
	SET(OUT03);
	SET(OUT04);
	SET(OUT05);
	SET(OUT06);
	SET(OUT07);
	SET_OUTPUT(OUT00);
	SET_OUTPUT(OUT01);
	SET_OUTPUT(OUT02);
	SET_OUTPUT(OUT03);
	SET_OUTPUT(OUT04);
	SET_OUTPUT(OUT05);
	SET_OUTPUT(OUT06);
	SET_OUTPUT(OUT07);
}

//*******************************************************************************
//* Einlesen der Rueckmeldepins													*
//* Return:	   PIN-Level														*
//*******************************************************************************

uint8_t mbc_s88_pin_level_get( uint8_t index )
{
	if ( index == 0 ) return (GET(IN00));
	if ( index == 1 ) return (GET(IN01));
	if ( index == 2 ) return (GET(IN02));
	if ( index == 3 ) return (GET(IN03));
	if ( index == 4 ) return (GET(IN04));
	if ( index == 5 ) return (GET(IN05));
	if ( index == 6 ) return (GET(IN06));
	if ( index == 7 ) return (GET(IN07));
	
	return (0);
}

//*******************************************************************************
//*	Rueckmelder einlesen														*
//*******************************************************************************

void mbc_s88_pins_check( void )
{
	uint8_t	  index;
	uint8_t   s88_pin_level = 0;
	uint16_t  s88_pin_nr = 0; 
	uint16_t  s88_time_periode = 0;   
	uint8_t   s88_state = 0;
	uint16_t  s88_bus_nr = 1;
	uint16_t  s88_baseaddress;	
	
	// Arbeite die einzelnen Kontakte ab
	
	for ( index = 0; index < MBC_88_L_INTS88; index++ )
	{
			
		// Hole Pinlevel gemaess Festlegung im Eingangsarray
			
		s88_pin_level = mbc_s88_pin_level_get(index);
			
		// Es liegt kein Ereignis an wenn der Pinlevel 1 ist. Da das Signal ueber die 0-Leitung gepulst ist
		// braucht es einen Integrator um das FlipFlop des Originaldecoders zu simulieren
		// Die Zeitauswertung startet erst dann, wenn es ein Ereignis gegeben hatte (s88_parameter[index][0] = 1) und
		// der Pinlevel 1 signalisiert, dass das Ereignis vorueber ist
			
		if ( (s88_pin_level == 1) && (s88_parameter[index][0] == 1) )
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
				
			if ( s88_time_periode >= s88_parameter[index][2] )
			{
				// Bei Stellungswechsel toogle Flag und setze
				// CAN-Nachricht ab
					
				s88_parameter[index][0] = 0;
					
				// Bestimme rueckzumeldenden s88-Kontakt
					
				can_msg[CAN_MSG_S88][D4] = MBC_88_S88_H;
				can_msg[CAN_MSG_S88][D5] = MBC_88_S88_L;
					
				can_msg[CAN_MSG_S88][D6] = index + MBC_88_S88_MOD * 8;
				can_msg[CAN_MSG_S88][D7] = 0x00;
					
				// Setze Ereignisnachricht an das mbc80-PC-Interface ab
					
				mbc_can_send_message(can_msg[CAN_MSG_S88],CAN_MBCAN);
					
				// Setze Ereignisnachricht an die CS2/3 ab falls Automatikfunktion freigegeben
					
				if ( com.init.f_init && com.cs.f_connect )
				{
					// Setze Nachricht an CS2 zusammen
					// Baue Meldung aus der Busnummer und der Modulnummer zusammen
					
					if ( (MBC_88_S88_L > 31) && (MBC_88_S88_L < 63) ) s88_bus_nr = 2;
					if (MBC_88_S88_L > 62) s88_bus_nr = 3;
					
					s88_baseaddress = ( ( ( ( uint16_t) MBC_88_S88_L - 31 * (s88_bus_nr - 1UL) ) - 1 ) << 4 );
						
					s88_pin_nr = 1000UL * s88_bus_nr + s88_baseaddress + index + 1 + MBC_88_S88_MOD * 8;
						
					can_msg[CAN_MSG_CS2_0x22_R][D2] = (uint8_t) ( ( s88_pin_nr & 0xff00 ) >> 8 );
					can_msg[CAN_MSG_CS2_0x22_R][D3] = (uint8_t) ( s88_pin_nr & 0x00ff );
					can_msg[CAN_MSG_CS2_0x22_R][D4] = 0x01;
					can_msg[CAN_MSG_CS2_0x22_R][D5] = 0x00;
					can_msg[CAN_MSG_CS2_0x22_R][D6] = (uint8_t) ( ( s88_parameter[index][3] & 0xff00 ) >> 8 );
					can_msg[CAN_MSG_CS2_0x22_R][D7] = (uint8_t) ( s88_parameter[index][3] & 0x00ff );
						
					// Setze Zeit seit letztem Statuswechsel auf Null zurueck
						
					s88_parameter[index][3] = 0;
						
					// Sende Nachricht an CS2
						
					mbc_can_send_message(can_msg[CAN_MSG_CS2_0x22_R],CAN_MBCAN);
				}
			}
		}
			
		// Es liegt ein Ereignis an wenn der Pinlevel 0 ist.
			
		if (s88_pin_level == 0)
		{
			// Bei Stellungswechsel toogle Flag und setze CAN-Nachricht ab
			// Ansonsten verlaengere die Haltezeit
			
			if ( s88_parameter[index][0] == 0 )
			{
					
				// Setze den Integrator zurueck um die Ereignislaufzeit zu starten
				// und lege den aktuellen Timerstand zum Pin im Array ab
					
				s88_parameter[index][1] = mbc_s88_time_get();
					
				s88_parameter[index][0] = 1;

				// Bestimme rueckzumeldenden s88-Kontakt

				can_msg[CAN_MSG_S88][D4] = MBC_88_S88_H;
				can_msg[CAN_MSG_S88][D5] = MBC_88_S88_L;
					
				can_msg[CAN_MSG_S88][D6] = index + MBC_88_S88_MOD * 8;
				can_msg[CAN_MSG_S88][D7] = 0x01;
					
				// Setze Ereignisnachricht an mbc89-PC-Interface ab
					
				mbc_can_send_message(can_msg[CAN_MSG_S88],CAN_MBCAN);
					
				// Setze Ereignisnachricht an die CS2 ab falls Automatikfunktion freigegeben
					
				if (com.init.f_init && com.cs.f_connect )
				{
					// Setze Nachricht an CS2 zusammen
					// Baue Meldung aus der Busnummer und der Modulnummer zusammen
						
					if ( (MBC_88_S88_L > 31) && (MBC_88_S88_L < 63) ) s88_bus_nr = 2;
					if (MBC_88_S88_L > 62) s88_bus_nr = 3;
					
					s88_baseaddress = ( ( ( ( uint16_t) MBC_88_S88_L - 31 * (s88_bus_nr - 1UL) ) - 1 ) << 4 );
					
					s88_pin_nr = 1000UL * s88_bus_nr + s88_baseaddress + index + 1 + MBC_88_S88_MOD * 8;
						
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
			
		// Sichere aktuellen Rueckmeldezustand im Anzeigeregister
			
		if (!s88_parameter[index][0]) s88_state = s88_state | ( 1 << (7 - index) );
	}
		
	// Gebe die Rueckmeldungen auf den LED aus
		
	PORTC = s88_state;

	MBC_88_S88_RM = ~s88_state;	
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
		
	// Parameter zu den Rueckmeldepins in msg[D0]
	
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

	if ( ( msg[CAN_ID]==0x22 ) && ( msg[DLC]==0x04 ) && com.cs.f_connect )
	{
		uint16_t pin;
		uint16_t s88_base_modul;
		uint16_t s88_base_msg;
		uint16_t s88_bus_nr = 1;
		
		// Bestimme Busnummer und stelle Basemoduladresse entsprechend ein
		
		s88_base_modul = ( uint16_t) MBC_88_S88_L;
				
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
		
		if ( (s88_base_msg > 1500) && (s88_bus_nr == 1)) return(0);
		if ( ((s88_base_msg < 1500) || (s88_base_msg > 2500)) && (s88_bus_nr == 2)) return(0);
		if ( (s88_base_msg < 2500) && (s88_bus_nr == 3)) return(0);
		
		s88_base_msg = s88_base_msg - 1000UL * s88_bus_nr;
		
		s88_base_msg = ( ( s88_base_msg - 1UL ) >> 4 ) + 1UL;

		if (s88_base_msg != s88_base_modul) return(0);
		
		// Setze Kontaktnummer in die Antwort ein
	
		can_msg[CAN_MSG_CS2_0x22_R][D2]=msg[D2];
		can_msg[CAN_MSG_CS2_0x22_R][D3]=msg[D3];
	
		// Bestimme Kontaktnummer
		// Beruecksichtige dabei die Busnummer
	
		pin = ( ( ( (uint16_t) msg[D2] << 8 ) | (uint16_t) msg[D3] ) - (1000UL * s88_bus_nr + 1UL ) ) & 0x0f;
		
		// Wenn Kontaktnummer nicht zum Halbmodul passt, dann beende die Abfrage
		
		if ( ( MBC_88_S88_MOD == 0 ) && (pin > 7) ) return(0);
		
		// Wenn Kontaktnummer passt, aber die Eingaenge 9 - 16 abgefragt werden,
		// dann mappe die Pin-Info auf die Eingaenge 1 - 8 des Moduls
		
		if ( pin > 7 ) pin-=8;
		
		// Melde an die CS2 zurueck
		// Pruefe DLC der Anfrage
			
		switch(msg[DLC])
		{
			// Abfrage des aktuellen Status eines Eingangs, Anwort mit DLC = 8
				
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
	
	return(1);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - S88-Kommunikationsfunktionen mit der CSx/MBCAN						+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Modulvariablen zuweisen												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Parameterdaten der Modulstruktur zuweisen								    *
//*******************************************************************************

void mbc_para_save()
{
	uint8_t index;
	uint8_t *sys;
	
	sys = &MBC_88_INTS88;
	
	for ( index = 0; index < MBC_88_L_INTS88; index++ )
	{
		s88_parameter[index][2] = (uint16_t) ( *( sys + index ) ) * 10;
	}
}

//*******************************************************************************
//* Auf Parameteraenderungen pruefen    									    *
//*******************************************************************************

void mbc_para_check()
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
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    //++++++ Initialisiere Hardware (PIO, ADC, 1-Wire)			        ++++++
    //++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    
    mbc_hw_init();

    //++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    //++++++ Hole Modulparameter aus dem EEPROM              	        ++++++
	//++++++ und weise die Modulvariablen zu							++++++
    //++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

    mbc_eeprom_read_para();
	mbc_para_save();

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
		//++++++	Rueckmelder einlesen									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		mbc_s88_pins_check();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ CAN-Nachricht empfangen?									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		// Hole Nachricht vom CAN-Baustein
			
		if ( mbc_can_get_message(can_msg[CAN_MSG_UV],CAN_MBCAN) )
		{
			// Pruefe ob Anfrage vom PC
			
			mbc_connect_check(can_msg[CAN_MSG_UV]);
				
			// Pruefe auf CS2-Automatikfunktion wenn Modul initialisiert ist
				
			if ( com.init.f_init && com.cs.f_connect) 
			{					
				// Werte die empfange Nachricht aus ob es sich um ein s88-Kommando handelt
					
				mbc_cs2_s88(can_msg[CAN_MSG_UV]);
	
			}
		}			
	}
		
	return (0);
}

//-------------------------------------------------------------------------------
