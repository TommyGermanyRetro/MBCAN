//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc-81											*
//*******************************************************************************
//* Version:			V2.16													*
//* Hardware:			18.02.12												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			main.c											        *
//* Erstelldatum:		02.10.2016			  									*
//*	Aenderungen:		31.03.2018 - Anpassungen zu Auto-Aus und Meldezyklus	*
//*						28.11.2019 - AUS-Befehl beim loslassen der Taste        *
//*						29.01.2020 - Vorbereitung auf CS3-Kommunikation			*
//*						09.07.2021 - BUS-0-Matrixfunktion ergaenzt              *
//*						05.02.2022 - CAN-Empfindlichkeit angepasst				*
//*                     18.10.2022 - DS 18B20 adaptiert                         *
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

uint8_t	count;							// Zaehlvariable
uint8_t bitpos;							// Zaehlvariable
uint8_t bitrotate;						// Hilfsvariable;
uint8_t integrator[32];					// Speicher zum Tasterentprellen
uint8_t memory[32];                     // Speicher fuer Tasterstellung
uint16_t dec_baseaddr		= 0;		// Basisadresse des Decoders
uint16_t dec_addr         	= 0;		// Adresse des Decoderausgangs
uint8_t dec_direction    	= 0;		// Index Rot/Gruen fuer dec_relay
uint8_t dec_relay        	= 0;		// Index Spulennummer
uint8_t dec_taster			= 0;		// Tasterstellungen
uint8_t dec_taster_pins[8]  = TASTER;	// Tasterzuordnung
	
//-------------------------------------------------------------------------------
	
//===============================================================================
//= Deklaration von internen Funktionen										    =
//===============================================================================

void mbc_led_displ ( uint8_t relais, uint8_t dir );
void mbc_led_displ_init ( void );
void mbc_para_save( void );
void mbc_para_check( void );

//===============================================================================
//= Definition von internen Funktionen										    =
//===============================================================================

//*******************************************************************************
//* LED-Display ausgeben														*
//* relais:   Gibt an, welcherAusgang (0...15) angezeigt werden soll			*
//* dir:      ROT = 0 / GRUEN = 1												*
//*******************************************************************************

void mbc_led_displ ( uint8_t relais, uint8_t dir )
{
	switch (relais)
	{
		case 0:		
					if (dir)
					{	
						SET(L01);
					}
					else
					{   
						RESET(L01);
					}
		break;	
		
		case 1:		
					if (dir)
					{
						SET(L02);
					}
					else
					{
						RESET(L02);
					}		
		break;
		
		case 2:		
					if (dir)
					{
						SET(L03);
					}
					else
					{
						RESET(L03);
					}		
		break;
		
		case 3:		
					if (dir)
					{
						SET(L04);
					}
					else
					{
						RESET(L04);
					}
		break;
		
		case 4:
					if (dir)
					{
						SET(L05);
					}
					else
					{
						RESET(L05);
					}		
		break;
		
		case 5:
					if (dir)
					{
						SET(L06);
					}
					else
					{
						RESET(L06);
					}		
		break;
		
		case 6:
					if (dir)
					{
						SET(L07);
					}
					else
					{
						RESET(L07);
					}		
		break;
		
		case 7:
					if (dir)
					{
						SET(L08);
					}
					else
					{
						RESET(L08);
					}				
		break;
		
		case 8:	
					if (dir)
					{
						SET(L09);
					}
					else
					{
						RESET(L09);
					}		
		break;
		
		case 9:
					if (dir)
					{
						SET(L10);
					}
					else
					{
						RESET(L10);
					}		
		break;
		
		case 10:
					if (dir)
					{
						SET(L11);
					}
					else
					{
						RESET(L11);
					}		
		break;
		
		case 11:
					if (dir)
					{
						SET(L12);
					}
					else
					{
						RESET(L12);
					}		
		break;
		
		case 12:
					if (dir)
					{
						SET(L13);
					}
					else
					{
						RESET(L13);
					}		
		break;
		
		case 13:
					if (dir)
					{
						SET(L14);
					}
					else
					{
						RESET(L14);
					}		
		break;
		
		case 14:
					if (dir)
					{
						SET(L15);
					}
					else
					{
						RESET(L15);
					}		
		break;
		
		case 15:
					if (dir)
					{
						SET(L16);
					}
					else
					{
						RESET(L16);
					}		
		break;
	}
	
}

//*******************************************************************************
//* LED-Display initialisieren													*
//*******************************************************************************

void mbc_led_displ_init ( void )
{
	SET_OUTPUT(L01);
	SET(L01);
	SET_OUTPUT(L02);
	SET(L02);
	SET_OUTPUT(L03);
	SET(L03);
	SET_OUTPUT(L04);
	SET(L04);
	SET_OUTPUT(L05);
	SET(L05);
	SET_OUTPUT(L06);
	SET(L06);
	SET_OUTPUT(L07);
	SET(L07);
	SET_OUTPUT(L08);
	SET(L08);
	SET_OUTPUT(L09);
	SET(L09);
	SET_OUTPUT(L10);
	SET(L10);
	SET_OUTPUT(L11);
	SET(L11);
	SET_OUTPUT(L12);
	SET(L12);
	SET_OUTPUT(L13);
	SET(L13);
	SET_OUTPUT(L14);
	SET(L14);
	SET_OUTPUT(L15);
	SET(L15);
	SET_OUTPUT(L16);
	SET(L16);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Relais-Funktionen													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - S88-Funktionen														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//*	Rueckmelder einlesen														*
//*******************************************************************************

void mbc_s88_pins_check( void )
{
	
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
	uint16_t s88_base_msg;
	
    // Pruefe, ob die Abfrage zum Modul gehoert
	// Dazu gehoert auch die Pruefung auf die Busnummer
	// Bestimme dann durch Subtraktion die Kontaktnummer und bestimme die Modulnummer
	// Wenn eines von dreien nicht passt dann verlasse die Funktion
	
	s88_base_msg = ( ( (uint16_t) msg[D2] ) << 8 ) | (uint16_t) msg[D3];
	
	// Bus 0 Pinnummern liegen zwischen 101 und 164
	
	if ( (s88_base_msg < 101) || (s88_base_msg > 164) ) return(0);
	
	// Setze Kontaktnummer in die Antwort ein
	
	can_msg[CAN_MSG_CS2_0x22_R][D2] = msg[D2];
	can_msg[CAN_MSG_CS2_0x22_R][D3] = msg[D3];
	
	// Bestimme Kontaktnummer
	// Beruecksichtige dabei die Busnummer
	
	pin = ( ( (uint16_t) msg[D2] << 8 ) | (uint16_t) msg[D3] ) - 100;
	
	// Wenn die Kontaktnummer max. 64 ist dann melde an die CS2/3 zurueck
	
	if ( pin < 64 )
	{
		// Pruefe DLC der Anfrage
		
		switch(msg[DLC])
		{
			// Abfrage des aktuellen Status eines Eingangs, Antwort mit DLC = 8
			
			case 0x04:
			
			// Speichere s88-Wert in s88-CAN-Nachricht
			
			can_msg[CAN_MSG_CS2_0x22_R][D4] = 0x00;
			can_msg[CAN_MSG_CS2_0x22_R][D5] = 0x00;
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
//+ START - Modulparameter aendern												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Parameterdaten der Modulstruktur zuweisen								    *
//*******************************************************************************

void mbc_para_save()
{
	dec_baseaddr = ( ((uint16_t) MBC_81_MM_H) << 8 ) | (uint16_t) MBC_81_MM_L;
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
//+ ENDE - Modulparameter aendern												+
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
	//++++++ Lese Modulparameter aus dem EEPROM aus				        ++++++
	//++++++ und speichere sie in den Modulvariablen					++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_eeprom_read_para();
	mbc_para_save();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere LED fuer die Stellungsanzeige		        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_led_displ_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere SPI-Interface							    ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_spi_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere CAN-Controller und setze ihn auf Normal-Mode ++++++
	//++++++ m = Kanalnummer 0 bis 3									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_can_init(CAN_MBCAN);
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gebe globale Interrupts frei 								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++	

	sei();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere I2C-Bus fuer die Taster				        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_i2c_init(100);
	
	// Leseports fuer Taster initialisieren
	
	mbc_i2c_8574out(0, 0xff, 0);
	mbc_i2c_8574out(0, 0xff, 1);
	mbc_i2c_8574out(0, 0xff, 2);
	mbc_i2c_8574out(0, 0xff, 3);
	
	// Array der Tasterstellungen vorbereiten
	
	for ( count = 0; count < 32; count++ )
	{
		integrator[count] = 0;
		memory[count] = 0;
	}
	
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
		//++++++ Taster gedrueckt?											++++++
		//++++++ Dann melde Stellungsaenderung ueber CAN an PC und CS2		++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
			
		if ( ( dec_baseaddr >= 0x3000 )  & ( dec_baseaddr <= 0x33ff ) )
		{
			// Zaehle je Relaisblock (4x je Block)
			
			for ( count = 0 ; count < 4 ; count++ )
			{
				// Hole den aktuellen Schaltzustand des ausgewaehlten Ausgangs 
				// Bereite die Rueckmeldung entsprechend des Hardwaredesigns auf
				
				mbc_i2c_8574in(0,&dec_taster,count);
				
				bitrotate = ~dec_taster;
				
				dec_taster = 0;
				
				if ( bitrotate & 0x01 ) dec_taster |= ( 1 << dec_taster_pins[0] );
				if ( bitrotate & 0x02 ) dec_taster |= ( 1 << dec_taster_pins[1] );
				if ( bitrotate & 0x04 ) dec_taster |= ( 1 << dec_taster_pins[2] );
				if ( bitrotate & 0x08 ) dec_taster |= ( 1 << dec_taster_pins[3] );
				if ( bitrotate & 0x10 ) dec_taster |= ( 1 << dec_taster_pins[4] );
				if ( bitrotate & 0x20 ) dec_taster |= ( 1 << dec_taster_pins[5] );
				if ( bitrotate & 0x40 ) dec_taster |= ( 1 << dec_taster_pins[6] );
				if ( bitrotate & 0x80 ) dec_taster |= ( 1 << dec_taster_pins[7] );
				
				// Teste auf gedrueckten Taster
				
				for ( bitpos = 0 ; bitpos < 4 ; bitpos++ )
				{
					if (MBC_81_STATUS == 0)
					{
						// Adresse im MM-Adressraum festlegen
					
						dec_addr = dec_baseaddr + (uint16_t) ( 4 * count ) + (uint16_t) bitpos;
					
						can_msg[CAN_MSG_CS2_0x16][D2] = (uint8_t) ( ( dec_addr & 0xff00 ) >> 8 );
						can_msg[CAN_MSG_CS2_0x16][D3] = (uint8_t) ( ( dec_addr & 0x00ff ) );
					}
					else
					{
						// Adresse des Moduls für die Bus 0 Nutzung festlegen
						
						dec_addr = (MBC_81_STATUS - 1) * 32;	
					}
					
					// Taste ROT auswerten
					
					if ( dec_taster & ( 1 << ( bitpos * 2  ) ) )
					{
						// Taste Rot gedrueckt? Dann sende ROT-Ein an die CS2
							
						if ( memory[(8 * count) + bitpos * 2] == 0 )
						{
							if (++integrator[( 8 * count ) + bitpos * 2] == 255)
							{
								if (MBC_81_STATUS == 0)
								{
									can_msg[CAN_MSG_CS2_0x16][D4] = 0x00;
									can_msg[CAN_MSG_CS2_0x16][D5] = 0x01;
						
									mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
						
									// Stellung anzeigen
							
									mbc_led_displ( bitpos + count * 4, 0 );
								}
								else
								{
									can_msg[CAN_MSG_CS2_0x22_R][D2] = 0;
									can_msg[CAN_MSG_CS2_0x22_R][D3] = 101 + dec_addr + (8 * count) + bitpos * 2;
									can_msg[CAN_MSG_CS2_0x22_R][D4] = 0x00;
									can_msg[CAN_MSG_CS2_0x22_R][D5] = 0x01;
									can_msg[CAN_MSG_CS2_0x22_R][D6] = 0;
									can_msg[CAN_MSG_CS2_0x22_R][D7] = 0;
									
									mbc_can_send_message(can_msg[CAN_MSG_CS2_0x22_R],CAN_MBCAN);
								}
							
								// Stellungswechsel speichern
						
								memory[(8 * count) + bitpos * 2] = 1;
							}
						}
					}
					else
					{
						// Taste Rot losgelassen? Dann sende ROT-Aus an die CS2
						
						if ( memory[(8 * count) + bitpos * 2] == 1 )
						{
							if (--integrator[( 8 * count ) + bitpos * 2] == 0)
							{
								if (MBC_81_STATUS == 0)
								{
									can_msg[CAN_MSG_CS2_0x16][D4] = 0x00;
									can_msg[CAN_MSG_CS2_0x16][D5] = 0x00;
											
									mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
								}
								else
								{
									can_msg[CAN_MSG_CS2_0x22_R][D2] = 0;
									can_msg[CAN_MSG_CS2_0x22_R][D3] = 101 + dec_addr + (8 * count) + bitpos * 2;
									can_msg[CAN_MSG_CS2_0x22_R][D4] = 0x01;
									can_msg[CAN_MSG_CS2_0x22_R][D5] = 0x00;
									can_msg[CAN_MSG_CS2_0x22_R][D6] = 0;
									can_msg[CAN_MSG_CS2_0x22_R][D7] = 0;
									
									mbc_can_send_message(can_msg[CAN_MSG_CS2_0x22_R],CAN_MBCAN);
								}
									
								// Stellungswechsel speichern
											
								memory[(8 * count) + bitpos * 2] = 0;
							}
						}
					}
										
					// Taste GRUEN auswerten
					
					if ( dec_taster & ( 1 << ( bitpos * 2 + 1 ) ) )
					{
						// Taste GRUEN gedrueckt? Dann sende GRUEN-Ein an die CS2
						
						if ( memory[(8 * count) + bitpos * 2 + 1] == 0 )
						{
							if (++integrator[( 8 * count ) + bitpos * 2 + 1] == 255)
							{
								if (MBC_81_STATUS == 0)
								{
									can_msg[CAN_MSG_CS2_0x16][D4] = 0x01;
									can_msg[CAN_MSG_CS2_0x16][D5] = 0x01;
							
									mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
							
									// Stellung anzeigen
							
									mbc_led_displ( bitpos + count * 4, 1 );
							
								}
								else
								{
									can_msg[CAN_MSG_CS2_0x22_R][D2] = 0;
									can_msg[CAN_MSG_CS2_0x22_R][D3] = 101 + dec_addr + (8 * count) + bitpos * 2 + 1;
									can_msg[CAN_MSG_CS2_0x22_R][D4] = 0x00;
									can_msg[CAN_MSG_CS2_0x22_R][D5] = 0x01;
									can_msg[CAN_MSG_CS2_0x22_R][D6] = 0;
									can_msg[CAN_MSG_CS2_0x22_R][D7] = 0;
									
									mbc_can_send_message(can_msg[CAN_MSG_CS2_0x22_R],CAN_MBCAN);
								}
							
								// Stellungswechsel speichern
							
								memory[(8 * count) + bitpos * 2 + 1] = 1;
							}
						}
					}
					else
					{
						// Taste GRUEN losgelassen? Dann sende GRUEN-Aus an die CS2
						
						if ( memory[(8 * count) + bitpos * 2 + 1] == 1 )
						{
							if (--integrator[( 8 * count ) + bitpos * 2 + 1] == 0)
							{
								if (MBC_81_STATUS == 0)
								{
									can_msg[CAN_MSG_CS2_0x16][D4] = 0x01;
									can_msg[CAN_MSG_CS2_0x16][D5] = 0x00;
							
									mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
							
								}
								else
								{
									can_msg[CAN_MSG_CS2_0x22_R][D2] = 0;
									can_msg[CAN_MSG_CS2_0x22_R][D3] = 101 + dec_addr + (8 * count) + bitpos * 2 + 1;
									can_msg[CAN_MSG_CS2_0x22_R][D4] = 0x01;
									can_msg[CAN_MSG_CS2_0x22_R][D5] = 0x00;
									can_msg[CAN_MSG_CS2_0x22_R][D6] = 0;
									can_msg[CAN_MSG_CS2_0x22_R][D7] = 0;
									
									mbc_can_send_message(can_msg[CAN_MSG_CS2_0x22_R],CAN_MBCAN);
								}
							
								// Stellungswechsel speichern
							
								memory[(8 * count) + bitpos * 2 + 1] = 0;
							}
						}
					}
				}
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
				
			// Pruefe auf CS2-Automatikfunktion wenn Modul initialisiert ist
			// Ist nur von Interesse wenn der Bus 0 genutzt wird
								
			if ( com.init.f_init && com.cs.f_connect && ( MBC_81_STATUS != 0 ) )
			{
				// Werte die empfange Nachricht aus ob es sich um ein s88-Kommando handelt
									
				mbc_cs2_s88(can_msg[CAN_MSG_UV]);
									
			}
				
			// Pruefe ob Schaltbefehl empfangen wurde	
			// Setze Schaltbefehl um wenn das Modul nicht fuer den Bus 0 genutzt wird		
				
			if ( ( can_msg[CAN_MSG_UV][CAN_ID] == 0x16 ) && ( ( can_msg[CAN_MSG_UV][D2] & 0x30 ) == 0x30 ) && ( MBC_81_STATUS != 0 ) )
			{
				// MM-Adresse feststellen
				
				dec_addr     		=    (uint16_t) ( can_msg[CAN_MSG_UV][D2] << 8 );
				dec_addr            |= ( (uint16_t) ( can_msg[CAN_MSG_UV][D3] ));
				
				// Schaltrichtung feststellen
				
				dec_direction		= can_msg[CAN_MSG_UV][D4];
				
				// Einschaltkommando gegeben fuer gueltige MM-Decoderadresse
				// Das Switchboard umfasst 4 Decoder, hat also 16 Spulen im Zugriff
				
				if ( ( dec_addr >= dec_baseaddr ) & ( dec_addr <= ( dec_baseaddr + 15 ) ) )
				{
					// Relais auswaehlen
					
					dec_relay = (uint8_t) (dec_addr - dec_baseaddr);
					
					// Stellung anzeigen
						
					mbc_led_displ(dec_relay,dec_direction);
												
				}
			}
		}			
	}
		
	return (0);
}

//-------------------------------------------------------------------------------
