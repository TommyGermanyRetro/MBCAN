//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc85											*
//*******************************************************************************
//* Version:			V1.00													*
//* Hardware:			31.07.2022												*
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
#include "mbc_i2c_port.h"
#include "mbc_94.h"
#include "mbc_drehscheibe.h"
#include "mbc_s88.h"

//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von Variablen												    =
//===============================================================================

//===============================================================================
//= Deklaration von internen Funktionen											=
//===============================================================================

void		mbc_para_save( void );
void		mbc_para_check( void );

//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von internen Funktionen											=
//===============================================================================

//*******************************************************************************
//* Parameterdaten der Modulstruktur zuweisen								    *
//*******************************************************************************

void mbc_para_save( void )
{
	uint8_t index;
	uint8_t *sys;
	uint8_t *ptr;
	uint16_t gleis_erlaubt;
	
	switch ( com.io.block )
	{
		// Weise Integrationskonstaten fuer die Eingaenge zu
		
		case EE_85_S88Timing:
		
			sys = &MBC_85_INTS88;

			for ( index = 0; index < MBC_85_L_INTS88; index++ )
			{
				s88.parameter[index][2] = (uint16_t) ( *( sys + index ) ) * 10;
			}
			
		break;
		
		// Geaenderte Lokadress auf LCD ausgeben
		
		case EE_85_MM_LOK:
		
			mbc_94_lcd_wstr(1,14,mbc_num2string ((uint16_t) MBC_85_MMLOK));
		
		break;
		
		// Zielwinkel nach Aenderung anpassen
		
		case EE_85_WINKEL:
		
			ptr = &MBC_85_ANG;

			for ( index = 1; index < 17; index++ )
			{
				ds.gleis_winkel[index] = (((uint16_t) *( ptr )) << 8) | ((uint16_t) *( ptr + 1 ));
			
				ptr += 2;
			}
		
		break;
		
		// Befahrbare Gleise nach Aenderung anpassen
		
		case EE_85_ISTGLEIS:
		
			gleis_erlaubt = ( ( (uint16_t) MBC_85_ISTGLEIS_H ) << 8 ) | ( (uint16_t) MBC_85_ISTGLEIS_L );
			
			for ( index = 0; index < 16; index++ )
			{
				// Gebe Maske fuer die Gleissperrsignale fuer befahre Gleise vor
				
				if ( gleis_erlaubt & ( 1 << index ) )
				{
					ds.gleis_befahrbar[index+1] = 1;
				}
				else
				{
					ds.gleis_befahrbar[index+1] = 0;
				}
				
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

//-------------------------------------------------------------------------------

//*******************************************************************************
//*  Hauptprogramm																*
//*******************************************************************************

int main (void)
{	
	char modul_parameter[17] = {'H',':',HW_1,HW_2,HW_3,HW_4,HW_5,HW_6,' ','F',':',SW_1,'.',SW_2,SW_3,' ',0};
		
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
	//++++++ Initialisiere I2C-Bus fuer das LCD-Display, Tastatur, Sensor ++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	// I2C-Bus
	
	mbc_i2c_init (100);		
		
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Pins fuer die Rueckmeldeeingaenge	        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_s88_init();  
	
	// mbc-94
	
	mbc_94_init(7);
	
	// LCD-Display Begruessung
	
	mbc_94_lcd_wstr(1,1,"MBCAN -> mbc-85");
	mbc_94_lcd_wstr(2,1,"  Th. Wiesner");
	mbc_94_lcd_wchr(2,1,MBC94_LCD_GC_CHAR4);
	mbc_94_lcd_wstr(3,1,"  Ch. Laguigner");
	mbc_94_lcd_wchr(3,1,MBC94_LCD_GC_CHAR4);
	mbc_94_lcd_wstr(4,1,&modul_parameter[0]);
	mbc_94_lcd_command(MBC94_LCD_CURSOR_OFF);
		
	// AS5600
	
	mbc_i2c_AS5600_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Warte, bis alle Register einmal beschrieben wurden			++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_hw_filled();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Kommunikation initialisieren								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_connect_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Display auf Menue stellen									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	// LCD-Display Menue anzeigen
	
	mbc_94_lcd_command(MBC94_LCD_DISPLAY_CLR);
	mbc_94_lcd_wstr(1,1,"Mae7186 Lok:    ");
	mbc_94_lcd_wstr(2,1,"S: xx Z: xx D: x");
	mbc_94_lcd_wstr(3,1,"W: xxx.x  P: xxx");
	mbc_94_lcd_wchr(3,9,0xdf);
	mbc_94_lcd_wstr(4,1,"S1: x S2: x L: x");	
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Drehscheibenautomaten initialisieren						++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	mbc_drehscheibe_init();
	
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
		//++++++ Tastatur einlesen und Aktion ausfuehren					++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		mbc_drehscheibe_keyboard();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Drehscheibenautomat weiterschalten falls aktiv				++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
			
		if ( mbc_event_100ms() ) mbc_drehscheibe_automat();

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
					
				mbc_s88_cs2_check(can_msg[CAN_MSG_UV]);
	
			}
			
			// Pruefe auf Drehscheibensteuerungsanforderung via CAN-Bus
			
			mbc_drehscheibe_can(can_msg[CAN_MSG_UV]);
		}			
	}
		
	return (0);
}

//-------------------------------------------------------------------------------
