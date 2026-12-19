//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc-91											*
//*******************************************************************************
//* Version:			V1.01													*
//* Hardware:			24.04.01												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			main.c													*
//* Erstelldatum:		01.04.2024				  								*
//*	Aenderungen:		Rueckmeldung angepasst                                  *
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>

#include "mbc_lib.h"
#include "mbc_i2c_port.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Variablendefinition													        +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von Decoder-Variablen											=
//===============================================================================

uint16_t	base_addr    	= 0;			// Basisadresse des Decoders
uint16_t	addr         	= 0;			// Adresse des Decoderausgangs
uint8_t		stellung		= 0;			// Hilfsvariable Rueckmeldung
uint8_t		stellpult		= 0;			// Stellpult
uint8_t		current			= 0;			// Stromkommando an/aus
uint8_t		relaisstrom		= 0;			// Spulenstrom eingeschaltet
uint8_t		direction    	= 0;			// Index Rot/Gruen fuer relais
uint8_t		relais        	= 0;			// Relais 1-4
uint8_t		relais_spule	= 0;			// Relaisspule Links/Rechts
uint8_t		relais_time[4];					// Impulszeit
uint8_t		zyklusstep		= 0;			// Zwangsrueckmeldung
mcp23017_t	mcp;							// LEDs+RM MCP23017
uint8_t		switchboard_is_active = 0;		// Stellpult ist aktiv

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Relais-Funktionen															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von Variablen												    =
//===============================================================================

volatile uint8_t relais_timing_complete = 0;
volatile uint16_t relais_timing_max = 20;

//===============================================================================
//= Deklaration von internen Funktionen										    =
//===============================================================================

void     mbc_relais_state_act( uint8_t index, uint8_t on );
uint8_t  mbc_relais_state_get( uint8_t index );
void     mbc_relais_state_init( void );
void	 mbc_relais_state_display( void );
void	 mbc_relais_state_display_init( void );
void     mbc_relais_timing_init( void );
uint8_t  mbc_relais_timing_check( void );
uint8_t  mbc_relais_on( uint8_t relais_spule, uint8_t relais_time );
uint8_t  mbc_relais_off( uint8_t zyklusstep );
uint16_t mbc_relais_sync( void );
void	 mbc_switchboard_init( void );
void	 mbc_switchboard_check( void );

//===============================================================================
//= Definition von internen Funktionen										    =
//===============================================================================

//*******************************************************************************
//* Interruptroutine fuer das Relaistiming										*
//* Wenn die Spule-Ein-Zeit fuer eine Spule abgelaufen ist,						*
//* dann stoppe Timer2															*
//*******************************************************************************

SIGNAL (TIMER1_COMPA_vect)
{	
	static uint16_t relais_timing = 0;

	relais_timing++;

	// Pruefe, ob die fuer die entsprechende Spule voreingestellte Impulszeit
	// erreicht ist oder Zwangsruecksetzung der Relais um nicht endabgeschaltete
	// Magnetartikel zu schuetzen

	if ( ( relais_timing == relais_timing_max ) || ( relais_timing > ( ((uint16_t) MBC_91_AUS )) * 10 ) )
	{
		// Stoppe Timer1
	
		TIMSK1 &= ~(1<<OCIE1A);
	
		// Setze Flag, dass Impulszeit abgelaufen ist
	
		relais_timing_complete = 1;
	
		// Impulszeit zuruecksetzen
	
		relais_timing = 0;
	}

}

//*******************************************************************************
//* Relaistiminginterrupt initialisieren										*
//*******************************************************************************

void mbc_relais_timing_init( void )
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
//* Pruefen ob Relaistiming abgelaufen ist										*
//*******************************************************************************

uint8_t mbc_relais_timing_check( void )
{
	// Pruefe, ob Flag zur Spule-Ein-Zeit-abgelaufen gesetzt ist 
	
	if (relais_timing_complete == 1)
	{
		// Wenn ja, dann setze Flag zurueck und gebe 1 an Hauptprogramm zurueck 
		
		relais_timing_complete = 0;

		return(1);
	}
	
	return(0);
}

//*******************************************************************************
//* Bereite die Ports fuer die Relais vor										*
//* Ausgaenge ohne PULL-UP														*
//* Eingaenge ohne PULL-UP														*
//* Die Definition der Relais erfolgt in der Datei mbc_defs.h					*
//*******************************************************************************

void mbc_relais_state_init ()
{
	// Relaisausgaenge
	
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
	
	// Stellungsanzeige
	
	mbc_relais_state_display();
		
	// Bestueckung bestimmen
	
	MBC_91_MM_ART = 0;
	
	mbc_i2c_mcp23017_read_gpiob(&mcp);
	
	if (mcp.gpiob & 0x08) MBC_91_MM_ART |= 0x40;
	if (mcp.gpiob & 0x04) MBC_91_MM_ART |= 0x10;
	if (mcp.gpiob & 0x02) MBC_91_MM_ART |= 0x04;
	if (mcp.gpiob & 0x01) MBC_91_MM_ART |= 0x01;

}

//*******************************************************************************
//* Schalten von Relais															*
//* Je nach Richtung (on = 0 oder 1) und dem Relaisindex 0..7 wird das			*
//* entsprechende Relais ein oder alle Relais ausgeschaltet						*
//* Die Definition der Relais erfolgt in der Datei mbc_defs.h					*
//*******************************************************************************

void mbc_relais_state_act(uint8_t index, uint8_t on)
{
	if (on)
	{
		if ( index == 0 ) SET(REL_1_L_OUT);
		if ( index == 1 ) SET(REL_1_R_OUT);
		if ( index == 2 ) SET(REL_2_L_OUT);
		if ( index == 3 ) SET(REL_2_R_OUT);
		if ( index == 4 ) SET(REL_3_L_OUT);
		if ( index == 5 ) SET(REL_3_R_OUT);
		if ( index == 6 ) SET(REL_4_L_OUT);
		if ( index == 7 ) SET(REL_4_R_OUT);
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
//* Relaisstellung ausgeben														*
//*******************************************************************************

void mbc_relais_state_display()
{
	uint8_t stellung = 0;
	
	if (MBC_91_MM & 0x01) stellung |= 0x80;
	if (MBC_91_MM & 0x02) stellung |= 0x40;
	if (MBC_91_MM & 0x04) stellung |= 0x20;
	if (MBC_91_MM & 0x08) stellung |= 0x10;
	if (MBC_91_MM & 0x10) stellung |= 0x08;
	if (MBC_91_MM & 0x20) stellung |= 0x04;
	if (MBC_91_MM & 0x40) stellung |= 0x02;
	if (MBC_91_MM & 0x80) stellung |= 0x01;	
	
	mcp.gpioa = stellung;
	mbc_i2c_mcp23017_write_gpioa( &mcp );
}

//*******************************************************************************
//* Magnetartikel einschalten													*
//* index:			Relaisausgang												*
//* relais_time:	Impulszeit des Magnetartikel								*
//* Return:			1												            *
//*******************************************************************************

uint8_t mbc_relais_on(uint8_t relais_spule, uint8_t relais_time)
{
	// Magnetartikel ein

	mbc_relais_state_act( relais_spule, 1 );
	
	// Initialisiere die Impulszeit fuer den Timer1
	
	relais_timing_max = (uint16_t) relais_time * 10;
	
	// Timer1 auf Null setzen
	
	TCNT1 = 0;
	
	// Starte Timer1 im CTC-Mode
	
	TIMSK1 = (1<<OCIE1A);

	// Setze Spule-ist-an-Flag
		
	return(1);
}


//*******************************************************************************
//* Magnetartikel ausschalten													*
//* Zyklusstep: Index fuer die automatische Rueckmeldung                        *
//* Return:		0													            *
//*******************************************************************************

uint8_t mbc_relais_off(uint8_t zyklusstep)
{
	// Magnetartikel aus
	
	mbc_relais_state_act( 0, 0 );

	// Sende Abschluss an die CS2 fuer vorangegangenes aktiviertes Relais
	// vom Rueckmeldezyklus
	
	if ( ( zyklusstep > 1 ) )
	{
		// Strom-Aus-Befehl
		
		can_msg[CAN_MSG_CS2_0x16][D5] = 0x00;
		
		// CAN-Botschaft zum Ausschalten des Magnetartikel senden
		
		mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
		
	}
	
	return (0);
}

//*******************************************************************************
//* Startbedingung setzen fuer externe Magnetartikel							*
//* return:		Decoder-Base-Adresse                                            *
//*******************************************************************************

uint16_t mbc_relais_sync()
{	
	uint8_t relais;
	uint8_t relais_spule;
	uint8_t *ptr;
	uint8_t stellung;

	// Setze Pointer auf das SystemArray mit den Impulszeiten
	
	ptr = &MBC_91_TIO;
	
	// Gebe die Stellung der bistabilen Relais nochmal aus
	// um die externen Magnetertikel zu synchronisieren
	// Hilft, manuell verstellte Magnetartikel wieder in den
	// Synchronbetrieb zu zwingen
	
	for ( relais = 0; relais < 4; relais++)
	{
		// Fuelle die Impulszeit des Relais
		
		relais_time[relais] = *(ptr + relais);
		
		// Hole Stellung des Relais
		
		stellung = ( MBC_91_MM & ( 0x03 << (relais * 2) ) ) >> (relais * 2);

		if (stellung == 2) stellung = 0;
		
		// Bestimme gespeicherte Stellung der Magnetartikel als 
		// anzusteuernde Spule
		
		relais_spule = relais * 2 + stellung;
		
		// Magnetartikel einschalten

		mbc_relais_on( relais_spule, relais_time[relais] );

		// Warte bis Impulszeit abgelaufen ist und Magnetartikel wieder aus

		while(!mbc_relais_timing_check());

		// Magnetartikel ausschalten
				
		mbc_relais_off( 0 );
	}

	// Stellung auf den LED ausgeben

	mbc_relais_state_display();

	// Decoder-Base-Adresse festlegen
	
	return ( ( ((uint16_t) MBC_91_MM_H) << 8 ) | (uint16_t) MBC_91_MM_L);

}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Relais-Funktionen													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - MCP23017-Funktionen													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* MCP23017 initialisieren														*
//* mcpadress:	Bausteinnummer 0...7 des MCP23017							    *
//*******************************************************************************

void mbc_relais_state_display_init()
{
	// PullUp I2C-Bus aktivieren
	
	SET(PIN_SCL);
	SET(PIN_SDA);
	
	// Basisadresse 0 fuer den MCP23017 vergeben
	
	mcp.adr =  MCP23017_BASE_ADDRESS;
	
	// GPIOA als Output
	// PullUp ON
	// Alle Pins auf LOW bis auf Backlight
	
	mcp.reg_adr = MCP23017_0_IODIRA;
	mcp.reg_data = 0x00;
	mbc_i2c_mcp23017_write_reg(&mcp);
	
	mcp.reg_adr = MCP23017_0_GPPUA;
	mcp.reg_data = 0xff;
	mbc_i2c_mcp23017_write_reg(&mcp);
		
	mcp.reg_adr = MCP23017_0_GPIOA;
	mcp.reg_data = 0x00;
	mbc_i2c_mcp23017_write_reg(&mcp);
	
	// GPIOB als Input
	// PullUp extern
	
	mcp.reg_adr = MCP23017_0_IODIRB;
	mcp.reg_data = 0xff;
	mbc_i2c_mcp23017_write_reg(&mcp);

}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - MCP23017-Funktionen													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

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
	uint16_t output_address = 0;
	
	// Pruefe ob Schaltbefehl per Stellpult gegeben wurde
	// Fuehre aber nur aus, wenn aktuell kein Decoder aktiv ist
	
	switchboard_is_active = FALSE;
	
	if ( relaisstrom == FALSE )
	{
		// Hole Stellpult

		// Stellung GRUEN Ausgang 1?
		
		if (!GET(IN_1_G))
		{
			relais= 0;
			direction = 0x00;
			switchboard_is_active = TRUE;
		}

		// Stellung ROT Ausgang 1?
		
		if (!GET(IN_1_R))
		{
			relais= 0;
			direction = 0x01;
			switchboard_is_active = TRUE;
		}

		// Stellung GRUEN Ausgang 2?
		
		if (!GET(IN_2_G))
		{
			relais= 1;
			direction = 0x00;
			switchboard_is_active = TRUE;
		}

		// Stellung ROT Ausgang 2?
		
		if (!GET(IN_2_R))
		{
			relais = 1;
			direction = 0x01;
			switchboard_is_active = TRUE;
		}

		// Stellung GRUEN Ausgang 3?

		if (!GET(IN_3_G))
		{
			relais = 2;
			direction = 0x00;
			switchboard_is_active = TRUE;
		}

		// Stellung ROT Ausgang 3?
		
		if (!GET(IN_3_R))
		{
			relais = 2;
			direction = 0x01;
			switchboard_is_active = TRUE;
		}

		// Stellung GRUEN Ausgang 4?
		
		if (!GET(IN_4_G))
		{
			relais = 3;
			direction = 0x00;
			switchboard_is_active = TRUE;
		}

		// Stellung ROT Ausgang 4?
		
		if (!GET(IN_4_R))
		{
			relais = 3;
			direction = 0x01;
			switchboard_is_active = TRUE;
		}

		// Sende CAN-Botschaft und schalte Magnetartikel
		
		if ( switchboard_is_active == TRUE )
		{
			// Konfiguriere CAN-Botschaft an die CS2
			
			output_address = base_addr + ( (uint16_t) relais);
			
			can_msg[CAN_MSG_CS2_0x16][D2] = (uint8_t) ( ( output_address & 0xff00 ) >> 8 );
			can_msg[CAN_MSG_CS2_0x16][D3] = (uint8_t) ( ( output_address & 0x00ff ) );
			can_msg[CAN_MSG_CS2_0x16][D5] = 0x01;
			
			// Stellung Rot/Gruen eintragen
			
			can_msg[CAN_MSG_CS2_0x16][D4] = direction;
			
			// CAN-Botschaft zum Einschalten der Magnetartikel senden
			
			mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
			
			// Relaisspule auswaehlen
			
			relais_spule = relais * 2 + direction;
			
			// Stellung anpassen, ausgeben und im EEPROM speichern

			if ( direction == 0 ) direction = 2;

			MBC_91_MM = ( MBC_91_MM & ~( 0x03 << (relais * 2) ) ) | ( direction << (relais * 2) );

			mbc_relais_state_display();

			mbc_eeprom_write_para( EE_91_AKTOR );
				
			// Magnetartikel aus, falls noch einer eingeschaltet ist
			// z.B. beim automatischen Rueckmelden oder bei laenger
			// andauernden Schaltungsimpulsen

			mbc_relais_off( zyklusstep );

			// Schalte adressierten Magnetartikel ein
				
			relaisstrom = mbc_relais_on(relais_spule, relais_time[relais]);
		}
	}
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Stellpult-Funktionen												    +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------


//*******************************************************************************
//*  Hauptprogramm																*
//*******************************************************************************

int main (void)
{	
	uint8_t	 index;					// Zaehlvariable
	uint8_t  *ptr;					// Hilfspointer
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Hardware (PIO, ADC, 1-Wire)			        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_hw_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Lese Modulparameter aus dem EEPROM aus						++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_eeprom_read_para();
	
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
	//++++++ Initialisiere I2C-Bus fuer LED und Bestueckung               ++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	// I2C-Bus
		
	mbc_i2c_init(100);
	
	// MCP23017 initialisieren
		
	mbc_relais_state_display_init();
		
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Relais-Ports vorbereiten									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_relais_state_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Relaistiming-Interrupt				        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_relais_timing_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Switchboard          				        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_switchboard_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Warte, bis alle Register einmal beschrieben wurden			++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_hw_filled();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Kommunikation initialisieren								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_connect_init();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Startbedingung setzen fuer externe Magnetartikel           ++++++
	//++++++ Ist notwendig um externe Magnetartikel und Stellungsanzeige +++++
	//++++++ zu synchronisieren											 +++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	base_addr = mbc_relais_sync();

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
		
		if (com.io.block != 0)
		{
			// Timing uebernehmen
			
			if ( com.io.block == EE_91_MM_TIMING )
			{
				ptr = &MBC_91_TIO;
				
				for ( index = 0; index < MBC_91_L_ZEIT; index++ )
				{
					relais_time[index] = *(ptr + index );
				}
			}

			// Decoder-Basisadresse uebernehmen
			
			if ( com.io.block == EE_91_MMAddr )
			{
				base_addr = ( ((uint16_t) MBC_91_MM_H) << 8 ) | (uint16_t) MBC_91_MM_L;
			}
			
			com.io.block = 0;
		}
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Impulszeit abgelaufen?   								    ++++++
		//++++++ Dann setze Flag zurueck und schalte Relais aus             ++++++
		//++++++ War der Ausloeser eine Zwangsrueckmeldung,                 ++++++
		//++++++ dann schliesse das Schaltkommande ggue. der CS2 ab			++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		if ( relaisstrom && mbc_relais_timing_check() )
		{
			relaisstrom = mbc_relais_off( zyklusstep );
		}

		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Rueckmeldezyklus aktiv?                                    ++++++
		//++++++ Dann arbeite naechsten Schritt ab                          ++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		if ( !relaisstrom && ( zyklusstep > 0 ) )
		{
			// Sende Stellung an die CS2 fuer aktuelles Relais
			// Wenn der Zyklus von 4 Relais (zwang = 6) erreicht ist
			// dann beende den Zwangsrueckmeldung
			
			if ( zyklusstep < 5 )
			{
				// Bestimme zu meldendes Relais
				
				relais = zyklusstep - 1;
				
				// Hole den zwischengespeicherten Schaltzustand des ausgewaehlten Relais
				// aus den Systemvariablen
						
				stellung = ( MBC_91_MM & ( 0x03 << (relais * 2) ) ) >> (relais * 2);
				
				// Konfiguriere CAN-Botschaft an die CS2
				
				addr = base_addr + ( (uint16_t) relais );
				
				can_msg[CAN_MSG_CS2_0x16][D2] = (uint8_t) ( ( addr & 0xff00 ) >> 8 );
				can_msg[CAN_MSG_CS2_0x16][D3] = (uint8_t) ( ( addr & 0x00ff ) );
				can_msg[CAN_MSG_CS2_0x16][D5] = 0x01;
				
				// Stellung Gruen
				
				if ( stellung == 0x01 ) 
				{	
					can_msg[CAN_MSG_CS2_0x16][D4] = 0x01;
  				    relais_spule = relais * 2 + 1;
				}
				
				// Stellung Rot
				
				if ( stellung == 0x02 ) 
				{	
					can_msg[CAN_MSG_CS2_0x16][D4] = 0x00;
					relais_spule = relais * 2;
				}
				
				// CAN-Botschaft zum Einschalten der Magnetartikel senden
				
				mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
						
				// Schalte adressierten Magnetartikel ein
				
				relaisstrom = mbc_relais_on(relais_spule, relais_time[relais]);
				
				// Erhoehe den Zykluszaehler
				
				zyklusstep++;
			}
			else
			{
				// Stoppe Rueckmeldezyklus
				
				zyklusstep = 0;
			}
		}
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Auswerten des Stellpults									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		if ( !relaisstrom ) mbc_switchboard_check();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ CAN-Nachricht empfangen?									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		// Hole Nachricht vom CAN-Baustein
			
		if ( mbc_can_get_message(can_msg[CAN_MSG_UV],CAN_MBCAN) )
		{
			// Pruefe ob Anfrage vom PC
			
			mbc_connect_check( can_msg[CAN_MSG_UV] );
				
			// Pruefe ob Schaltbefehl empfangen wurde			
			
			if ( ( can_msg[CAN_MSG_UV][CAN_ID] == 0x16 ) && ( can_msg[CAN_MSG_UV][D2] != 0x18 ) )
			{
				// MM-Adresse feststellen
				
				addr     		=    (uint16_t) ( can_msg[CAN_MSG_UV][D2] << 8 );
				addr            |= ( (uint16_t) ( can_msg[CAN_MSG_UV][D3] ));
				
				// Schaltrichtung feststellen
				
				direction		= can_msg[CAN_MSG_UV][D4];
				
				// Strom ja/nein feststellen
				
				current 		= can_msg[CAN_MSG_UV][D5];
				
				// Einschaltkommando gegeben fuer gueltige MM-Decoderadresse
				
				if ( ( addr >= base_addr ) && ( addr <= ( base_addr+3 ) ) )
				{
					// Relais auswaehlen
					
					relais = (uint8_t) (addr - base_addr);
					
					// Relaisspule auswaehlen
					
					relais_spule = relais * 2 + direction;

					// Relaisspule einschalten wenn das Kommando Strom = an lautet
					
					if ( current )
					{
						// Stellung anpassen, ausgeben und im EEPROM speichern

						if ( direction == 0 ) direction = 2;

						MBC_91_MM = ( MBC_91_MM & ~( 0x03 << (relais * 2) ) ) | ( direction << (relais * 2) );

						mbc_relais_state_display();

						mbc_eeprom_write_para( EE_91_AKTOR );
							
						// Magnetartikel aus, falls noch einer eingeschaltet ist
						// z.B. beim automatischen Rueckmelden oder bei laenger
						// andauernden Schaltungsimpulsen

						mbc_relais_off( zyklusstep );

						// Schalte adressierten Magnetartikel ein
						
						relaisstrom = mbc_relais_on(relais_spule, relais_time[relais]);
					}
					
					// Bestaetigung an die CSx/MS2 senden
					
					can_msg[CAN_MSG_UV][HASH_H] = can_msg[CAN_MSG_CS2_0x16][HASH_H];
					can_msg[CAN_MSG_UV][HASH_L] = can_msg[CAN_MSG_CS2_0x16][HASH_L];
					can_msg[CAN_MSG_UV][CAN_ID] = 0x17;
											
					mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_MBCAN);
				}
			}
			
			// Rueckmeldeaufforderung vom vorgelagerten LinkS88 erhalten?
			// Dann starte Rueckmeldeautomat, aber nur wenn gerade keine Spule aktiv ist und Rueckmeldung freigegeben ist
			
			if( ( can_msg[CAN_MSG_UV][D2] == 0x18 ) && (can_msg[CAN_MSG_UV][D3] == MD_ZYKLUS ) && MBC_91_RUECK && !relaisstrom )
			{
				 // MM-Adresse feststellen
				 
				 addr = (uint16_t) ( can_msg[CAN_MSG_UV][D6] << 8 );
				 addr |= ( (uint16_t) ( can_msg[CAN_MSG_UV][D7] ));
				 
				 // Wenn Aufruf zur Base-Adresse des Moduls passt, dann Automat starten
				 
				 if ( addr == ( base_addr - 0x3000 ) )
				 {
					zyklusstep = 1;
				 }
			}
		}			
	}	
		
	return (0);
}

//-------------------------------------------------------------------------------
