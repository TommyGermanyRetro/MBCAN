//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc84											*
//*******************************************************************************
//* Version:			V2.16													*
//* Hardware:			18.02.03												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			main.c											        *
//* Erstelldatum:		01.01.2015												*
//* Aenderungen:		03.07.2017 - Servowege optimiert  						*
//*						29.01.2020 - Vorbereitung auf CS3-Kommunikation			*
//*						21.12.2020 - Rueckmeldung und Start optimiert           *
//*						23.11.2021 - Kommunikationsfunktionen angepasst         *
//*						02.01.2022 - Rueckmeldung auf LinkS88 ausgelagert       *
//*						05.02.2022 - CAN-Empfindlichkeit eingestellt			*
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>

#include "mbc_lib.h"

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Variablendefinition													        +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von globalen Decoder-Variablen									=
//===============================================================================

uint16_t	servo_baseaddress	= 0;			// Basisadresse des Decoders
uint8_t		servo_steps[NR_SERVOS][6];			// Servoparameter
uint8_t		switchboard_is_active	= 0;		// Stellpult ist aktiv
uint8_t     switchboard_servo = 0;				// Durch Stellpult ausgewaehltes Servo
uint8_t     switchboard_servo_direction = 0;	// Durch Stellpult ausgewaehltes Servo
uint8_t     event_is_active = 0;				// Rueckmedlung ist aktiv

//===============================================================================
//= Definition von ISR-Variablen												=
//===============================================================================

volatile uint8_t servo_pin[NR_SERVOS];
volatile uint8_t servo_value[NR_SERVOS];
volatile uint8_t servo_changed[NR_SERVOS];
volatile uint8_t servo_id;
volatile uint8_t servo_event = 0;

//===============================================================================
//= Definition von Hilfsvariablen												=
//===============================================================================

#define TRUE			1
#define FALSE			0

//-------------------------------------------------------------------------------

//===============================================================================
//= Deklaration von internen Funktionen											=
//===============================================================================

void	mbc_servo_init( void );
void	mbc_servo_value(uint8_t value, uint8_t number);
void	mbc_servo_curve_init( void );
void    mbc_servo_event_act ( void );
void	mbc_servo_state_show( void );
void	mbc_servo_state_init( void );
void	mbc_switchboard_init( void );
void	mbc_switchboard_check( void );
void	mbc_servo_state_event_check ( void );
void	mbc_para_save( void );
void	mbc_para_check( void );

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Servo-Funktionen													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Interruptfunktion fuer die TIMER-Steuerung der Servos						*
//*******************************************************************************
	
SIGNAL (TIMER2_COMPA_vect)
{
	static uint8_t puls = 0;

		if ( puls == 1 )
		{
			// Den Puls des aktuellen Servos beenden
			
			SERVO_PORT &= ~servo_pin[servo_id];
			
			// Fuelle die Zeit auf um einen Zyklus von 20 ms pro Servo hin zu bekommen
		
			OCR2A = 248 - servo_value[servo_id];

			puls = 0;
			
			if ( ++servo_id == NR_SERVOS ) servo_id = 0;

		}
		else
		{
			// Puls beginnen fuer das Servo
				
			SERVO_PORT |= servo_pin[servo_id];
								
			// Den Timer so einstellen, dass bei Pulsende die ISR erneut aufgerufen wird
		
			OCR2A = servo_value[servo_id];
		
			// Servoevent setzen
		
			servo_event = 1;

			puls = 1;
		}

}

//*******************************************************************************
//* Servos initialisieren														*
//*******************************************************************************

void mbc_servo_init( void )
{
	uint8_t index;
	uint8_t *ptr_servo_max;
	
	// Servoarray initialisieren
	// Um auf ca. 20 ms Gesamtzyklus je Servo zu kommen
	// wird das TIMING auf acht Servos ausgelegt.
	// Nur die vier ersten Servos werden genutzt.
	
    // PIN-Zuweisung zu den Servos
	// Inaktive Servos werden auf Null gesetzt
	
	for( index = 0; index < 8; index++ )
	{
		servo_pin[index] = 0;
	}
	   	
  	// Weise PIN den Servos zu
						
	servo_pin[0] = 1<<SERVO_0;
	servo_pin[1] = 1<<SERVO_1;
	servo_pin[2] = 1<<SERVO_2;
	servo_pin[3] = 1<<SERVO_3;
		
	SERVO_DDR |= (1<<SERVO_0) |  (1<<SERVO_1) |  (1<<SERVO_2) |  (1<<SERVO_3);
	SERVO_PORT &= 0x0f;
	
	// Pointer auf die Endanschlaege
					
	ptr_servo_max = &MBC_84_SVMAX;
		
	// Alle Servos in Endlage, 
	// bei Neueinrichtung in Mittelstellung

	for( index = 0; index < 4; index++ )
	{
		servo_value[index] = MILLISEC_BASE + CENTER;
		servo_changed[index] = 0;
		servo_steps[index][SERVO_IX_STEP] = 0;
		servo_steps[index][SERVO_IX_DIR] = 0;
		servo_steps[index][SERVO_MAX_ROT] = CENTER - * ( ptr_servo_max + index * 2 );
		servo_steps[index][SERVO_MAX_GRUEN] = CENTER + * ( ptr_servo_max + index * 2 + 1);
		servo_steps[index][SERVO_VZ] = * ( ptr_servo_max + index + 9);
		servo_steps[index][SERVO_VZ_IST] = 0;
		
		// GRUEN
		
		if ( ( MBC_84_MM & ( 0x01 << ( 2 * index ) ) ) )
		{
			// Sofort in Endlage
			
			servo_value[index] =  MILLISEC_BASE + servo_steps[index][SERVO_MAX_GRUEN];
			
			// Servosteps auf maximal
			
			servo_steps[index][SERVO_IX_STEP] = SERVO_MAX_STEPS;

			// Servorichtung von Gruen auf Rot aendern

			servo_steps[index][SERVO_IX_DIR] = 1;
		}
		
		// ROT
		
		if ( ( MBC_84_MM & ( 0x02 << ( 2 * index ) ) )   )
		{
			// Sofort in Endlage

			servo_value[index] =  MILLISEC_BASE + servo_steps[index][SERVO_MAX_ROT];
			
			// Servorichtung von Rot auf Gruen aendern

			servo_steps[index][SERVO_IX_DIR] = 0;
		}
	}	
	
	// Alle inaktiven Servos auf Maximalstellung
	// Alle anderen Servoeinstellungen auf 0 konfigurieren

	for( index = 4; index < NR_SERVOS; index++ )
	{
		servo_value[index] = 2 * MILLISEC_BASE;
		servo_changed[index] = 0;
		servo_steps[index][SERVO_IX_STEP] = 0;
		servo_steps[index][SERVO_IX_DIR] = 0;
		servo_steps[index][SERVO_MAX_ROT] = 0;
		servo_steps[index][SERVO_MAX_GRUEN] = 0;
		servo_steps[index][SERVO_VZ] = 0;
		servo_steps[index][SERVO_VZ_IST] = 0;
	}
	
	// CENTER-Wert festlegen. Wird vom PC fuer die Servowege benoetigt
	
	* ( ptr_servo_max + 8 ) = CENTER;
	
	// Timer2 auf CTC Modus konfigurieren
	// fuer Zykluszeit des Servoimpulses
	
	OCR2A = servo_value[0];
	
	TCCR2A |= ( 1 << WGM21 );  
	
	TCCR2B = TCCR2B | PRESCALER_BITS;
	
	TCNT2 = 0;
	
	TIMSK2 = (1<<OCIE2A);

}

//*******************************************************************************
//* Servovalue zuweisen fuer ISR												*
//*******************************************************************************

void mbc_servo_value(uint8_t value, uint8_t number)
{
	servo_value[number] =  MILLISEC_BASE + value;
}

//*******************************************************************************
//* Servoevent auslesen															*
//* Ist 1 wenn die ISR aufgerufen wurde. Danach koennen die Servosteps			*
//* weiter ausgefuehrt werden													*
//*******************************************************************************

uint8_t mbc_servo_event( void )
{
	if (servo_event)
	{
		servo_event = 0;
		return (1);
	}
	else
	{
		return (0);
	}
}

//*******************************************************************************
//* Fuehre Servoschritt aus														*
//*******************************************************************************

void mbc_servo_event_act ( void )
{
	uint8_t     *ptr_servo_step;			// Hilfspointer Stepwerte

	ptr_servo_step = &MBC_84_SVWEG;
	
	// Teste, ob eine Verzoegerung vorgesehen ist
	// Wenn nein, dann gehe direkt in die Endlage
	// Wenn ja, dann spule Servoweg ab, verzoegert um die eingestellten Steps

	if ( servo_steps[servo_id][SERVO_VZ] == 0)
	{
		// GRUEN
	
		if ( ( MBC_84_MM & ( 0x01 << ( 2 * servo_id ) ) ) )
		{
			// Sofort in Endlage

			mbc_servo_value (servo_steps[servo_id][SERVO_MAX_GRUEN],servo_id);
	
			// Servosteps auf Maximun
			
			servo_steps[servo_id][SERVO_IX_STEP] = SERVO_MAX_STEPS;

			// Servorichtung von Gruen auf Rot aendern

			servo_steps[servo_id][SERVO_IX_DIR] = 1;
		}
	
		// ROT
	
		if ( ( MBC_84_MM & ( 0x02 << ( 2 * servo_id ) ) )   )
		{
			// Sofort in Endlage

			mbc_servo_value (servo_steps[servo_id][SERVO_MAX_ROT],servo_id);

			// Servosteps auf 0

			servo_steps[servo_id][SERVO_IX_STEP] = 0;

			// Servorichtung von Rot auf Gruen aendern

			servo_steps[servo_id][SERVO_IX_DIR] = 0;
		}
	
	}
	else
	{
	
		// Verzoegerungsindex erhoehen
	
		servo_steps[servo_id][SERVO_VZ_IST]++;
	
		// Wenn die IST-Kennzahl des Verzoegerungsindex groesser ist als der SOLL-Wert
		// dann fuehre naechsten STEP im Servoweg aus
	
		if ( servo_steps[servo_id][SERVO_VZ_IST] > servo_steps[servo_id][SERVO_VZ] )
		{
			// Wenn aktueller Servowert innerhalb der Maximalgrenzen dann weise neuen Servowert zu
			// Ansonsten teste welche Grenze erreicht ist. Zuerst auf GRUEN dann auf ROT
		
			if ( ( *(ptr_servo_step + servo_steps[servo_id][SERVO_IX_STEP]) <= servo_steps[servo_id][SERVO_MAX_GRUEN] ) &&
			( *(ptr_servo_step + servo_steps[servo_id][SERVO_IX_STEP]) >= servo_steps[servo_id][SERVO_MAX_ROT]   ) )
			{
				mbc_servo_value (*(ptr_servo_step + servo_id * 2 * SERVO_MAX_STEPS + servo_steps[servo_id][SERVO_IX_STEP]),servo_id);
				
			}
		
			// Maximalwert GRUEN erreicht? Wenn ja, dann weise Servo den Maximalwert fuer GRUEN zu
		
			else if ( *(ptr_servo_step + servo_steps[servo_id][SERVO_IX_STEP]) > servo_steps[servo_id][SERVO_MAX_GRUEN] )
			{
				mbc_servo_value (servo_steps[servo_id][SERVO_MAX_GRUEN],servo_id);
				
			}
		
			// Maximalwert ROT erreicht? Wenn ja, dann weise Servo den Maximalwert fuer ROT zu
		
			else if ( *(ptr_servo_step + servo_steps[servo_id][SERVO_IX_STEP]) < servo_steps[servo_id][SERVO_MAX_ROT] )
			{
			mbc_servo_value (servo_steps[servo_id][SERVO_MAX_ROT],servo_id);
		
			}
		
			// Setze den STEP-Zaehler weiter und pruefe ab, wo sich der aktueller Zaehlerstand der Steps gerade befindet
		
			// Stellung: GRUEN
			// Stepsanpassung
			// Schaltrichtung des Servos ist ROT -> GRUEN
			// Die Anzahl der Maximalsteps ist noch nicht erreicht
		
			if ( ( MBC_84_MM & ( 0x01 << ( 2 * servo_id ) ) ) && (servo_steps[servo_id][SERVO_IX_STEP] < SERVO_MAX_STEPS ) && (servo_steps[servo_id][SERVO_IX_DIR] == 0 ) )
			{
				// Zaehle Index fuer Servostep hoch
			
				servo_steps[servo_id][SERVO_IX_STEP]++;
			
				// Maximalstep fuer Endlage erreicht? Dann aendere Richtungswert auf GRUEN -> ROT
			
				if ( servo_steps[servo_id][SERVO_IX_STEP] == SERVO_MAX_STEPS )
				{
					servo_steps[servo_id][SERVO_IX_DIR] = 1;
				}
			}
		
			// Stellung: ROT
			// Stepsanpassung
			// Schaltrichtung des Servos ist GRUEN -> ROT
			// Die Anzahl der Maximalsteps ist noch nicht erreicht
		
			if	( ( MBC_84_MM & ( 0x02 << ( 2 * servo_id ) ) ) && (servo_steps[servo_id][SERVO_IX_STEP] < ( 2 * SERVO_MAX_STEPS ) ) && (servo_steps[servo_id][SERVO_IX_DIR] == 1 ) )
			{
				// Zaehle Index fuer Servostep hoch
			
				servo_steps[servo_id][SERVO_IX_STEP]++;
			
				// Maximalstep fuer Endlage erreicht? Dann aendere Richtungswert auf ROT -> GRUEN
				// Und setze den Stepindex auf den Anfang der Arrays zurueck um den festgelegten Bewegungsablauf
				// neu zu starten
			
				if ( servo_steps[servo_id][SERVO_IX_STEP] == 2 * SERVO_MAX_STEPS )
				{
					servo_steps[servo_id][SERVO_IX_DIR] = 0;
					servo_steps[servo_id][SERVO_IX_STEP] = 0;
				}
			}
		
			// Stellung: GRUEN
			// Schaltrichtung des Servos ist GRUEN -> ROT
			// Befehl wird zurueckgenommen noch bevor die Endlage erreicht ist
			// Setze Servo wieder auf Stellung GRUEN
		
			if	( ( MBC_84_MM & ( 0x01 << ( 2 * servo_id ) ) ) && (servo_steps[servo_id][SERVO_IX_STEP] < ( 2 * SERVO_MAX_STEPS ) ) && (servo_steps[servo_id][SERVO_IX_DIR] == 1 ) )
			{
				servo_steps[servo_id][SERVO_IX_STEP] = SERVO_MAX_STEPS;
			}

			// Stellung: ROT
			// Schaltrichtung des Servos ist ROT -> GRUEN
			// Befehl wird zurueckgenommen noch bevor die Endlage erreicht ist
			// Setze Servo wieder auf Stellung ROT
		
			if ( ( MBC_84_MM & ( 0x02 << ( 2 * servo_id ) ) ) && (servo_steps[servo_id][SERVO_IX_STEP] < SERVO_MAX_STEPS ) && (servo_steps[servo_id][SERVO_IX_DIR] == 0 ) )
			{
				servo_steps[servo_id][SERVO_IX_STEP] = 0;
			}
		
			// Istwert zum Verzoegerungsindex zuruecksetzen
		
			servo_steps[servo_id][SERVO_VZ_IST] = 0;
		}
	}
}

//*******************************************************************************
//* Servowege initial festlegen	falls keine vorhanden							*
//*******************************************************************************

void mbc_servo_curve_init( void )
{
	uint8_t     *ptr_step;
	uint8_t     index;
    
	ptr_step = &MBC_84_SVWEG;

	// Wenn noch keine Erstinstallation des Servowegs vorgenommen wurde
	// z.B. nach einem Neuaufsetzen des Moduls dann lege einen linearen Weg 
	// zwischen den beiden Endlagen jedes Servos fest

	if (*ptr_step == 0)
	{
 
		*ptr_step = CENTER - 60;
		*( ptr_step + 2 * SERVO_MAX_STEPS ) = *ptr_step;
		*( ptr_step + 4 * SERVO_MAX_STEPS ) = *ptr_step;
		*( ptr_step + 6 * SERVO_MAX_STEPS ) = *ptr_step;
  
		for (index = 1; index < SERVO_MAX_STEPS; index++)
		{
		  * ( ptr_step + index ) = * ( ptr_step + index - 1 ) + 1;
		  * ( ptr_step + index + 2 * SERVO_MAX_STEPS ) = * ( ptr_step + index );
		  * ( ptr_step + index + 4 * SERVO_MAX_STEPS ) = * ( ptr_step + index );
		  * ( ptr_step + index + 6 * SERVO_MAX_STEPS ) = * ( ptr_step + index );
		}
  
		*( ptr_step + SERVO_MAX_STEPS ) = *(ptr_step + SERVO_MAX_STEPS - 1);
		*( ptr_step + SERVO_MAX_STEPS + 2 * SERVO_MAX_STEPS ) = *(ptr_step + SERVO_MAX_STEPS + 2 * SERVO_MAX_STEPS - 1 );
		*( ptr_step + SERVO_MAX_STEPS + 4 * SERVO_MAX_STEPS ) = *(ptr_step + SERVO_MAX_STEPS + 4 * SERVO_MAX_STEPS - 1 );
		*( ptr_step + SERVO_MAX_STEPS + 6 * SERVO_MAX_STEPS ) = *(ptr_step + SERVO_MAX_STEPS + 6 * SERVO_MAX_STEPS - 1 );
  
		for (index = SERVO_MAX_STEPS + 1; index < ( 2 * SERVO_MAX_STEPS ); index++)
		{
			  * ( ptr_step + index ) = * ( ptr_step + index - 1 ) - 1;
			  * ( ptr_step + index + 2 * SERVO_MAX_STEPS ) = * ( ptr_step + index );
			  * ( ptr_step + index + 4 * SERVO_MAX_STEPS ) = * ( ptr_step + index );
			  * ( ptr_step + index + 6 * SERVO_MAX_STEPS ) = * ( ptr_step + index );
		}
	}
}

//*******************************************************************************
//* Meldezyklus und Stellpult abarbeiten									    *
//* Dieser Automat wird immer dann angeworfen, wenn die CSx/MSx eine            *
//* Stellungsrueckmeldung erhalten soll oder ein Taste des Stellpults gedrueckt *
//* wurde.                                                                      *
//* Bei einer Zwamgsrueckmeldung ist event_is_active initial TRUE. Der Automat  *
//* startet dann bei servo = 0 und durchlaueft alle vier Servos                 *
//* Nur wenn event_is_active FALSE ist wird auch eine Switchboard-Kommande      *
//* ausgewertet. Das stellt sicher, dass der Automat nicht durcheinander kommt  *
//* mit den Ein- und Ausschaltkommandos auf dem CAN-Bus.                        *
//*******************************************************************************

void mbc_servo_state_event_check ( void )
{
	uint8_t servo_direction = 0;
	uint16_t servo_address  = 0;	
	static uint8_t servo = 0;		
	static uint8_t one_shot = 0;
		
	// Sende Rueckmeldung des ausgewaehlten Servos zurueck wenn Switchboard aktiviert wurde
	// Es wird nur das geschaltete Servo zurueckgegeben (one_shot)
	// Wird nur ausgefuehrt, wenn keine Zwangsrueckmeldung lauft
	
	if ( switchboard_is_active && !one_shot && !event_is_active )
	{
			// Aktiviere one_shot
			
			one_shot = TRUE;
			
			// Setze zu meldendes Servo
			
			servo = switchboard_servo;
	}
	
	// Rueckmeldungen auf dem MBCAN-Bus alle 100 ms je Servo einmalig resp.
	// wenn Rueckmeldung angefordert wird
	
	if ( mbc_event_100ms() && ( event_is_active || one_shot ) ) 
	{	
		// Setze Nachricht an CSx/MSx ab, dass Strom ausgeschaltet wird
		// Wird ausgefuehrt, nachdem der erste Servo aktiviert wurde
		// resp. wenn durch den one_shot das die Servo-ID auf 3 gestellt wurde
		
		if ( ( servo > 0 ) && event_is_active )
		{
			can_msg[CAN_MSG_CS2_0x16][D5] = 0x00;
			
			mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
		}
		
		// Sende Nachricht an die CSx/MSx
		
		if ( servo < 4 )
		{			
			// Hole den zwischengespeicherten Schaltzustand des ausgewaehlten Servo aus den Systemvariablen
	
			servo_direction = ( MBC_84_MM & ( 0x03 << (servo * 2) ) ) >> (servo * 2);
	
			// Bestimme MM-Adresse des Servos
	
			servo_address = servo_baseaddress + ( (uint16_t) servo );
	
			can_msg[CAN_MSG_CS2_0x16][D2] = (uint8_t) ( ( servo_address & 0xff00 ) >> 8 );
			can_msg[CAN_MSG_CS2_0x16][D3] = (uint8_t) ( ( servo_address & 0x00ff ) );
			can_msg[CAN_MSG_CS2_0x16][D5] = 0x01;
	
			// Stellung GRUEN
	
			if ( servo_direction == 0x01 ) can_msg[CAN_MSG_CS2_0x16][D4] = 0x01;
	
			// Stellung ROT
	
			if ( servo_direction == 0x02 ) can_msg[CAN_MSG_CS2_0x16][D4] = 0x00;
		
			// Sende Stellung auf dem MBCAN-Bus
		
			mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
			
			// Wenn es sich um ein Switchboard-Ereignis handelt, dann setze die Servo-ID auf 3
			// damit beim naechsten Durchlauf nur noch die entsprechende Rueckmeldung
			// zum Strom aus an die CSx/MSx gesendet wird
			
			if ( one_shot ) 
			{
				servo = 3;
				event_is_active = TRUE;
			}
		}
		
		// Erhoehe den Zaehler fuer die Servos
		// Wenn alle vier Servos sich zurueckgemeldet haben
		// Dann setze Flag fuer die automatisierte Rueckmeldung zurueck
		// Gilt auch fuer das Switchboard-Event, da die Servo-ID auf 3 gestellt wurde
		// Erlaube jetzt auch wieder Switchboard-Ereignisse

		if ( ++servo > 4 )
		{
			event_is_active = FALSE;
				
			one_shot = FALSE;
					
			switchboard_is_active = FALSE;
					
			servo = 0;
		}
	}
}

//*******************************************************************************
//* Ausgabe der Servostellung auf die LED										*
//* Die LED-Anschluesse koennen je nach Platinenlayout anders zugeordnet werden *
//*******************************************************************************

void mbc_servo_state_show( void )
{
	// Array mit den PIN-Zuordnungen fuer die Servostellung
		
	uint8_t led_stellung [8] = { 7,6,5,4,3,2,1,0 };
	
	uint8_t index = 0;
	uint8_t dec_led_out = 0xff;
	
	for ( index = 0; index < 8; index++ )
	{
			// Teste auf aktuelle Stellung der Servos
			// Gebe die Stellung dann auf den LED aus
			
			if ( MBC_84_MM & ( 0x01 << index ) )
			{
				dec_led_out = dec_led_out &  ~( 0x01 << led_stellung[index]);
			}			
	}
	
	SERVO_LED_PORT = dec_led_out;
}

//*******************************************************************************
//* Ausgabe der Servostellung auf die LED initialisieren						*
//* Die LED-Anschluesse koennen je nach Platinenlayout anders zugeordnet werden *
//*******************************************************************************

void mbc_servo_state_init( void )
{
	// LED-Ausgabe initialisieren
	
	SERVO_LED_DDR  = 0xff;		// Servo-Stellung-LEDs auf Ausgang
	SERVO_LED_PORT = 0xff;		// Servo-Stellung-LEDs loeschen
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Servo-Funktionen														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Stellpult-Funktionen												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Bereite die Ports fuer das Stellpult vor     								*
//* Die Definition der I/O erfolgt in der Datei mbc_defs.h					    *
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
	uint8_t	servo = 0;		
	static uint8_t R1,G1,R2,G2,R3,G3,R4,G4 = 1;
	uint8_t servo_direction = 0;
	
	// Pruefe ob Schaltbefehl per Stellpult gegeben wurde
	// Fange dabei auch eine dauerhaft gedrueckte Taste ab
	// Dies geschieht über die Zustandsvariablen Rx und Gx

	// Tastengruppe 1

	// Stellung Rot
			
	if ( !GET(IN_1_R) && (R1 == 1) ) 
	{
	    switchboard_is_active = 1;
		servo = 0;
		servo_direction = 0;
		R1 = 0;
	}
	
	if ( GET(IN_1_R) && (R1 == 0) )
	{
		R1 = 1;
	}

	// Stellung Gruen

	if ( !GET(IN_1_G) && (G1 == 1) )
	{
	    switchboard_is_active = 1;
	    servo = 0;
	    servo_direction = 1;
		G1 = 0;
	}

	if ( GET(IN_1_G) && (G1 == 0) )
	{
		G1 = 1;
	}	
				
	// Tastengruppe 2

	// Stellung Rot
			
	if ( !GET(IN_2_R) && (R2 == 1) )
	{
	    switchboard_is_active = 1;
	    servo = 1;
	    servo_direction = 0;
		R2 = 0;
	}
	
	if ( GET(IN_2_R) && (R2 == 0) )
	{
		R2 = 1;
	}

	// Stellung Gruen

	if ( !GET(IN_2_G) && (G2 == 1) )
	{
	    switchboard_is_active = 1;
	    servo = 1;
	    servo_direction = 1;
		G2 = 0;
	}

	if ( GET(IN_2_G) && (G2 == 0) )
	{
		G2 = 1;
	}
	
	// Tastengruppe 3

	// Stellung Rot
	
	if ( !GET(IN_3_R) && (R3 == 1) )
	{
	    switchboard_is_active = 1;
	    servo = 2;
	    servo_direction = 0;
		R3 = 0;
	}
	
	if ( GET(IN_3_R) && (R3 == 0) )
	{
		R3 = 1;
	}

	// Stellung Gruen

	if ( !GET(IN_3_G) && (G3 == 1) )
	{
	    switchboard_is_active = 1;
	    servo = 2;
	    servo_direction = 1;
		G3 = 0;
	}

	if ( GET(IN_3_G) && (G3 == 0) )
	{
		G3 = 1;
	}
	
	// Tastengruppe 4

	// Stellung Rot
	
	if ( !GET(IN_4_R) && (R4 == 1) )
	{
	    switchboard_is_active = 1;
	    servo = 3;
	    servo_direction = 0;
		R4 = 0;
	}
	
	if ( GET(IN_4_R) && (R4 == 0) )
	{
		R4 = 1;
	}

	// Stellung Gruen

	if ( !GET(IN_4_G) && (G4 == 1) )
	{
	    switchboard_is_active = 1;
	    servo = 3;
	    servo_direction = 1;
		G4 = 0;
	}

	if ( GET(IN_4_G) && (G4 == 0) )
	{
		G4 = 1;
	}
	
	// Taste gedrueckt? Dann uebernehme hoechste gedrueckte Taste
	
	if ( switchboard_is_active )
	{
		// Servostellung sichern fuer Rueckmeldung
	
		MBC_84_MM = ~ MBC_84_MM;
		MBC_84_MM = MBC_84_MM & ~( 0x03 << ( servo * 2 ) );
		MBC_84_MM = MBC_84_MM | ( 0x01 << (servo * 2 + servo_direction));
		MBC_84_MM = ~ MBC_84_MM;
		
		// Sichere geschaltetes Servo fuer die automatische Rueckmeldung auf dem CAN-Bus

		switchboard_servo = servo;

		// Servostellung im EEPROM sichern
	
		mbc_eeprom_write_para(EE_84_AKTOR);
	
		// Stellungsanzeige der Servos auf die LED ausgeben
	
		mbc_servo_state_show();
	
	}
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Stellpult-Funktionen													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Modulvariablen und Parameter										+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Parameterdaten der Modulstruktur zuweisen								    *
//*******************************************************************************

void mbc_para_save()
{
	uint8_t servo;
	uint8_t *ptr_servo_max;						// Hilfspointer Maxwerte
	
	ptr_servo_max = &MBC_84_SVMAX;
	
	// MMAddr
	
	servo_baseaddress = ( ((uint16_t) MBC_84_MM_H) << 8 ) | (uint16_t) MBC_84_MM_L;
    
	// Range der Servos neu einstellen
					
	for ( servo = 0; servo < 4; servo++ )
	{
		// Basis fuer ROT
						
		if ( * ( ptr_servo_max + servo * 2 ) <= 60 )
		{
			servo_steps[servo][SERVO_MAX_ROT] = CENTER - * ( ptr_servo_max + servo * 2 );
		}
						
		// Basis fuer GRUEN
						
		if ( * ( ptr_servo_max + servo * 2 + 1 ) <= 60 )
		{
			servo_steps[servo][SERVO_MAX_GRUEN] = CENTER + * ( ptr_servo_max + servo * 2 + 1);
		}
						
		// Basis fuer Verzoegerungen
						
		servo_steps[servo][SERVO_VZ] = * ( ptr_servo_max + servo + 9);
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

//-------------------------------------------------------------------------------

//*******************************************************************************
//*  Hauptprogramm																*
//*******************************************************************************

int main (void)
{	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//= Definition von lokalen Decoder-Variablen							 +
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	uint16_t 	servo_address  		= 0;		// Adresse des Decoderausgangs
	uint8_t		servo        		= 0;		// Servonummer

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Hardware (PIO, ADC, 1-Wire)			        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_hw_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Lese Modulparameter aus dem EEPROM aus						++++++
	//++++++ und in den Modulvariablen speichern						++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_eeprom_read_para();
	mbc_para_save();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Konfiguration des Servowegs als linearer Uebergang	        ++++++
	//++++++ wenn noch kein anderer Servoweg festgelegt wurde           ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_servo_curve_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gespeicherte Servostellung ausgeben (LED)			        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_servo_state_init();
	mbc_servo_state_show();
	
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
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_can_init(CAN_MBCAN);
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gebe globale Interrupts frei 								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	sei();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Servoroutine initialisieren und Zyklus starten  			++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_servo_init();
	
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
		//++++++ Modulparameter geaendert? Dann aktualisiere des EEPROM		++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		mbc_para_check();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Zaehle Index hoch fuer das entsprechende Servo nach        ++++++
		//++++++ jedem Servoevent und gebe Wert gemaess hinterlegtem 		++++++
		//++++++ Servoweg aus												++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++		
		
		if ( mbc_servo_event() && ( servo_id < 4 ) ) 
		{
			mbc_servo_event_act ();
		}
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Rueckmeldungsanfrage an die CSx/MBCAN abarbeiten			++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		if ( switchboard_is_active || event_is_active ) mbc_servo_state_event_check();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Auswerten des Stellpults									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		if ( !switchboard_is_active ) mbc_switchboard_check();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ CAN-Nachricht empfangen?									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		// Hole Nachricht vom CAN-Baustein
			
		if ( mbc_can_get_message(can_msg[CAN_MSG_UV],CAN_MBCAN) )
		{
			// Pruefe ob Anfrage vom PC oder der CS2 zu Status und Parameter
							
			mbc_connect_check( can_msg[CAN_MSG_UV] );
			
			// Pruefe ob Schaltbefehl empfangen wurde			
					
			if ( ( can_msg[CAN_MSG_UV][CAN_ID] == 0x16 ) && ( ( can_msg[CAN_MSG_UV][D2] & 0x30 ) == 0x30 ) )
			{
				// Angefragte MM-Adresse feststellen
				
				servo_address  =    (uint16_t) ( can_msg[CAN_MSG_UV][D2] << 8 );
				servo_address  |= ( (uint16_t) ( can_msg[CAN_MSG_UV][D3] ));
				
				// Gueltige MM-Decoderadresse
				
				if ( ( servo_address >= servo_baseaddress ) && ( servo_address <= ( servo_baseaddress+3 ) ) )
				{
					// Nein, dann kommt ein gueltiges Kommado von aussen
					// Einschaltkommando?
							
					if  (can_msg[CAN_MSG_UV][D5])
					{
						// Ja, dann fuehre Befehl aus
						// Servo auswaehlen
					
						servo = (uint8_t) (servo_address - servo_baseaddress);
					
						// Servostellung sichern fuer Rueckmeldung
	
						MBC_84_MM = ~ MBC_84_MM;
						MBC_84_MM = MBC_84_MM & ~( 0x03 << ( servo * 2 ) );
						MBC_84_MM = MBC_84_MM | ( 0x01 << (servo * 2 + can_msg[CAN_MSG_UV][D4]));
						MBC_84_MM = ~ MBC_84_MM;
												
						// Servostellung im EEPROM sichern
					
						mbc_eeprom_write_para(EE_84_AKTOR);						
							
						// Stellungsanzeige der Servos auf die LED ausgeben
							
						mbc_servo_state_show();
						
					}
					
					// Bestaetigung an die CSx/MS2 senden
					
					can_msg[CAN_MSG_UV][HASH_H] = can_msg[CAN_MSG_CS2_0x16][HASH_H];
					can_msg[CAN_MSG_UV][HASH_L] = can_msg[CAN_MSG_CS2_0x16][HASH_L];
					can_msg[CAN_MSG_UV][CAN_ID] = 0x17;
					
					mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_MBCAN);
			
				}
						
			}
			
			// Rueckmeldeaufforderung vom vorgelagerten LinkS88 erhalten?
			
			if( ( can_msg[CAN_MSG_UV][D2] == 0x18 ) && (can_msg[CAN_MSG_UV][D3] == MD_ZYKLUS ) && MBC_84_RUECK )
			{
				// Angefragte MM-Adresse feststellen
				
				servo_address  =    (uint16_t) ( can_msg[CAN_MSG_UV][D6] << 8 );
				servo_address  |= ( (uint16_t) ( can_msg[CAN_MSG_UV][D7] ));
				
				// Wenn Aufruf zur Base-Adresse des Moduls passt, dann Automat starten
				
				if ( servo_address == ( servo_baseaddress - 0x3000 ) )
				{
					event_is_active = TRUE;
				}
			}

		}
				
	}	
					
return (0);

}

 