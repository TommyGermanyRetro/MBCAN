//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc-87  										*
//*******************************************************************************
//* Version:			V3.00													*
//* Hardware:			19.11.17												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			main.c													*
//* Erstelldatum:		17.11.2019				  								*
//* Aenderungen:		29.01.2020 - Vorbereitung auf CS3-Kommunikation			*
//*						29.11.2021 - Kommunikationsfunktionen verbessert        *
//*						05.02.2022 - CAN-Empfindlichkeit angepasst				*
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*                     18.02.2024 - Umstellung auf Funktionsdecoder            *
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
//= Definition von globalen Decoder-Variablen									=
//===============================================================================

uint8_t function_value		= 0;	// Funktionszustand
uint8_t function_address	= 0;	// Funktionsnummer
uint8_t baseaddress			= 0;	// Moduladresse
uint8_t function_status     = 0;    // Status
uint8_t function_startup    = 0;    // Flag fuer Sync

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ interne Funktionen													        +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Deklaration von internen Funktionen										    =
//===============================================================================

void mbc_crane_act( uint8_t out, uint8_t on );
void mbc_crane_init( void );
void mbc_switchboard_init( void );
void mbc_switchboard_check( void );
void mbc_para_save( void );
void mbc_para_check( void );
void mbc_para_init( void );

//===============================================================================
//= Definition von internen Funktionen										    =
//===============================================================================

//*******************************************************************************
//* Bereite die Ports fuer den Kran vor		     								*
//* Die Definition der I/O erfolgt in der Datei mbc_defs.h					    *
//*******************************************************************************

void mbc_crane_init ()
{
	// Relaisausgaenge
	
	SET_OUTPUT(KRAN_LINKS);
	SET(KRAN_LINKS);
	SET_OUTPUT(KRAN_RECHTS);
	SET(KRAN_RECHTS);
	SET_OUTPUT(KRAN_RAUF);
	SET(KRAN_RAUF);
	SET_OUTPUT(KRAN_RUNTER);
	SET(KRAN_RUNTER);
	SET_OUTPUT(KRAN_MAGNET);
	SET(KRAN_MAGNET);
}

//*******************************************************************************
//* Ansteuern des Krans															*
//* Je nach Richtung (on = 0 oder 1) und dem Relaisindex 0..5 wird der			*
//* entsprechende Motor oder der Magnet ein- oder ausgeschaltet					*
//* Die Definition der Krananschluesse erfolgt in der Datei mbc_defs.h			*
//* out:			Ausgangsnummer												*
//* on:				0 = AUS, 1 = EIN											*
//*******************************************************************************

void mbc_crane_act(uint8_t out, uint8_t on)
{
	// Der Kran hat vier Impulsausgaenge die nur so lange aktiv sind
	// wie die Taste am Stellpult gedrueckt wird
	// Der Magnet wird durch unterschiedlcihe Tasten ein- und ausgeschaltet
	// Daher wird hier nur der EIN-Impuls der Tasten 5 und 6 ausgewertet
	
	if (on)
	{
		if ( out == 0 ) RESET(KRAN_LINKS);
		if ( out == 1 ) RESET(KRAN_RECHTS);
		if ( out == 2 ) RESET(KRAN_RAUF);
		if ( out == 3 ) RESET(KRAN_RUNTER);
		if ( out == 4 ) RESET(KRAN_MAGNET);
		if ( out == 5 ) SET(KRAN_MAGNET);
	}
	else
	{
		if ( out == 0 ) SET(KRAN_LINKS);
		if ( out == 1 ) SET(KRAN_RECHTS);
		if ( out == 2 ) SET(KRAN_RAUF);
		if ( out == 3 ) SET(KRAN_RUNTER);
	}
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Kran-Funktionen													    +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Switchboard															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Stellpult initialisieren													*
//*******************************************************************************

void mbc_switchboard_init()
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
}

//*******************************************************************************
//* Auswerten des Stellpults													*
//*******************************************************************************

void mbc_switchboard_check()
{
	static uint8_t R1,G1,R2,G2,G3 = 1;
	
	// Pruefe ob Schaltbefehl per Stellpult gegeben wurde
	// Damit die Motoren nicht blockieren setze ggf. gegenlaeufuge Richtungen
	// des betroffenen Motors zuerst zurueck
	// Gedrueckthalten des Tasters wird unterstuetzt. Erst nach Loslassen
	// des entsprechenden Tasters wird die entsprechende Funktion zurueckgenommen
	// Ausgenommen ist der Magnet, da es sich hierbei um eine Dauerfunktion handelt
			
	// Tastengruppe Motor links/rechts

	if ( !( function_status & 0x2 ) )
	{
	
		if ( !GET(IN_2_R) & (R1 == 1) )
		{
			mbc_crane_act(0, 0);
			mbc_crane_act(1, 1);
			R1 = 0;
		}

		if ( GET(IN_2_R) & (R1 == 0) )
		{
			mbc_crane_act(0, 0);
			mbc_crane_act(1, 0);
			R1 = 1;
		}

		if ( !GET(IN_2_G) & (G1 == 1) )
		{
			mbc_crane_act(1, 0);
			mbc_crane_act(0, 1);
			G1 = 0;
		}

		if ( GET(IN_2_G) & (G1 == 0) )
		{
			mbc_crane_act(0, 0);
			mbc_crane_act(1, 0);
			G1 = 1;
		}

	}

	// Tastengruppe Motor heben/senken

	if ( !( function_status & 0x8 ) )
	{

		if ( !GET(IN_1_R) & (R2 == 1) )
		{
			mbc_crane_act(2, 0);
			mbc_crane_act(3, 1);
			R2 = 0;
		}

		if ( GET(IN_1_R) & (R2 == 0) )
		{
			mbc_crane_act(2, 0);
			mbc_crane_act(3, 0);
			R2 = 1;
		}

		if ( !GET(IN_1_G) & (G2 == 1) )
		{	
			mbc_crane_act(3, 0);	
			mbc_crane_act(2, 1);
			G2 = 0;
		}	

		if ( GET(IN_1_G) & (G2 == 0) )
		{
			mbc_crane_act(2, 0);
			mbc_crane_act(3, 0);
			G2 = 1;
		}

	}

	// Tastengruppe Magnet

	if ( !GET(IN_3_G) & (G3 == 1) )
	{
		mbc_crane_act(4, 1);
		G3 = 0;
	}

	if ( GET(IN_3_G) & (G3 == 0) )
	{
		mbc_crane_act(5, 1);
		G3 = 1;
	}
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Switchboard														    +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Modulvariable zuordnen												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Parameterdaten der Modulstruktur zuweisen								    *
//*******************************************************************************

void mbc_para_save( void )
{
	uint8_t index;
	
	mbc_para_init();
	
	for(index=0;index<5;index++)
	{
		can_msg_7051[D4]=index;
		can_msg_7051[D5]=0;
		mbc_can_send_message(can_msg_7051,0);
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

//*******************************************************************************
//* Parameterdaten der Modulstruktur zuweisen								    *
//*******************************************************************************

void mbc_para_init( void )
{
	baseaddress = MBC_87_MM_L;
	can_msg_7051[D3] = MBC_87_MM_L;
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Modulvariable zuordnen											    +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//*******************************************************************************
//*  Hauptprogramm																*
//*******************************************************************************

int main (void)
{	
	uint8_t index;
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Hardware (PIO, ADC, 1-Wire)			        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_hw_init();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Lese Modulparameter aus dem EEPROM aus						++++++
	//++++++ und Modulavriable zuordnen								    ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_eeprom_read_para();
	mbc_para_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Kran-Funktionen vorbereiten								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_crane_init();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Stellpult vorbereiten										++++++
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

		mbc_switchboard_check();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Auswerten des Sync mit CSx um alle Funktionen abzuschalten  +++++
		//++++++ beim Start des Moduls                                       +++++               
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	    if (!function_startup)
		{
			if (com.cs.f_connect)
			{
				for(index=0;index<5;index++)
				{
					can_msg_7051[D4]=index;
					can_msg_7051[D5]=0;
					mbc_can_send_message(can_msg_7051,0);
				}
				function_startup = 1;
			}
		}
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ CAN-Nachricht empfangen?									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		// Hole Nachricht vom CAN-Baustein
			
		if ( mbc_can_get_message(can_msg[CAN_MSG_UV],CAN_MBCAN) )
		{
			// Pruefe ob Anfrage vom PC
			
			mbc_connect_check( can_msg[CAN_MSG_UV] );
				
			// Pruefe ob Funktionsbefehl empfangen wurde im Loc-ID-Bereich Maerklin-Motorola			
				
			if ( ( can_msg[CAN_MSG_UV][CAN_ID] == 0x0C ) & ( can_msg[CAN_MSG_UV][D3] == baseaddress ) & ( can_msg[CAN_MSG_UV][DLC] == 6 ) )
			{
				// angesprochene Funktion feststellen
				
				function_address = can_msg[CAN_MSG_UV][D4];  
				function_value = can_msg[CAN_MSG_UV][D5];
				
				// Schaltbefehl gegeben fuer gueltige MM-Decoderadresse
				
				switch (function_address)
				{
					// Magnet/Schaufel
					
					case 0:	if (function_value == 1)
							{
								mbc_crane_act(4, 1);
								function_status |= 0x10;
							}
							else
							{
								mbc_crane_act(5, 1);
								function_status &= 0xef;
							}
							break;
		
					// Kranrichtung links/rechts
			
					case 1:	if (function_value == 1)
							{
								function_status |= 1;
								if (function_status & 0x2) 
								{	
									mbc_crane_act(1, 0);
									mbc_crane_act(0, 1);
								}
							}
							else
							{
								function_status &= 0xfe;
								if (function_status & 0x2) 
								{
									mbc_crane_act(0, 0);
									mbc_crane_act(1, 1);
								}
							}
							break;
					
					// Kran drehen an/aus
				
					case 2:	if (function_value == 1)
							{
								function_status |= 2;
								if (function_status & 0x1) 
								{
									mbc_crane_act(0, 1);
								}
								else
								{
									mbc_crane_act(1, 1);
								}
							}
							else
							{
								function_status &= 0xfd;
								mbc_crane_act(0, 0);
								mbc_crane_act(1, 0);
							}
							break;

					// Kranhaken rauf/runter
			
					case 3:	if (function_value == 1)
					{
						function_status |= 4;
						if (function_status & 0x8)
						{
							mbc_crane_act(3, 0);
							mbc_crane_act(2, 1);
						}
					}
					else
					{
						function_status &= 0xfb;
						if (function_status & 0x8)
						{
							mbc_crane_act(2, 0);
							mbc_crane_act(3, 1);
						}
					}
					break;
					
					// Kranhaken an/aus
					
					case 4:	if (function_value == 1)
					{
						function_status |= 8;
						if (function_status & 0x4)
						{
							mbc_crane_act(2, 1);
						}
						else
						{
							mbc_crane_act(3, 1);
						}
					}
					else
					{
						function_status &= 0xf7;
						mbc_crane_act(2, 0);
						mbc_crane_act(3, 0);
					}
					break;
				}
			}
		}			
	}
		
	return (0);
}

//-------------------------------------------------------------------------------
