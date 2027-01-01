//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc-89											*
//*******************************************************************************
//* Version:			V2.17													*
//* Hardware:			22.03.01												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			main.c													*
//* Erstelldatum:		02.04.2018				  								*
//* Aenderungen:		09.11.2021 - Neue Hardwareversion						*
//*                     20.08.2022 - Korrektur I2C-Kommunikation				*
//*						04.09.2022 - Veraenderbare I2C-Frequenz eingefuegt		*
//*                     18.10.2022 - DS 18B20 adaptiert                         *
//*                     01.01.2027 - Decoder 80 am Gleis korrigiert             *
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>

#include "mbc_lib.h"
#include "mbc_cu.h"
#include "mbc_gleis.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Variablendefinition													        +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Deklaration von globalen Variablen										    =
//===============================================================================

// Flags fuer die GUiD-Identifikation
		
uint8_t isGUiD_modul;
uint8_t isGUiD_universal;
		
//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ interne Funktionen													        +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

void		mbc_para_save( void );
void		mbc_para_check( void );

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START - Modulvariablen zuweisen												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Parameterdaten der Modulstruktur zuweisen								    *
//*******************************************************************************

void mbc_para_save( void )
{
   if (com.io.block == EE_I2C)
   {
		TWCR = 0;
		TWBR = (uint8_t) ( ((F_CPU / ( MBC_89_I2C * 1000UL)) - 16UL) / 8UL );
		TWCR = (1<<TWEN)|(1<<TWEA)|(1<<TWIE);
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
	uint8_t  index;
	uint8_t  *mm_lok;
	uint8_t  mm_lok_speed     = 0;
	uint16_t cs2_lok_speed    = 0;
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Hardware (PIO, ADC, 1-Wire)			        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_hw_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Lese Modulparameter aus dem internen EEPROM aus			++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_eeprom_read_para();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere SPI-Interface							    ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_spi_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere CAN-Controller und setze ihn auf Normal-Mode ++++++
	//++++++ (m) = Kanalnummer 0 bis 1									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_can_init(CAN_MBCAN);
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gebe globale Interrupts frei 								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++	

	sei();
	
	mbc_track_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Warte, bis alle Register einmal beschrieben wurden			++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_hw_filled();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Kommunikation initialisieren								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
	mbc_connect_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Synchronisiere CSx/MS2 mit mbc-89 							++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	// CU auf STOPP setzen

	while(cu.taste_on);
	mbc_cu_tasten_on(CU_STOP);

	// System auf STOPP setzen
		
	mbc_can_send_message(can_msg_booster_stop,CAN_MBCAN);
	
	mbc_cu_init();
	
	while(cu.taste_on);
	mbc_cu_tasten_on(CU_GO);
	
	// System auf STOPP setzen
	
	mbc_can_send_message(can_msg_booster_go,CAN_MBCAN);
	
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
		//++++++ Pruefe die Anwesenheit einer Infra-Fernsteuerung			++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		if ( com.init.f_init ) mbc_track_check();
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Pruefe die Anwesenheit einer CU							++++++
		//++++++ Wenn vorhanden, dann arbeite I2C-Nachrichten sowie Tasten  ++++++
		//++++++ STOPP/GO ab												++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		if ( com.init.f_init ) mbc_cu_present();
				
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ CAN-Nachricht empfangen?									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		// Hole Nachricht vom CAN-Baustein
			
		if ( mbc_can_get_message(can_msg[CAN_MSG_UV],CAN_MBCAN))
		{
			// Pruefe ob Anfrage vom PC
			
			mbc_connect_check( can_msg[CAN_MSG_UV] );
			
			// ****************************************************************************************
			// *** Pruefe auf Schaltkommando														***
			// ****************************************************************************************
			
			// Sende Aenderung des Keyboards auf dem I2C-Bus wenn CU anwesend ist
			
			if (com.init.f_init && ( can_msg[CAN_MSG_UV][CAN_ID] == 0x16 ) && ( can_msg[CAN_MSG_UV][D2] != 0x18 ) )
			{
				mbc_cu_send_kb( can_msg[CAN_MSG_UV] );
			}
			
			
			// ****************************************************************************************
			// *** Sperren der Aenderung von Geschwindigkeit, Richtung und Funktionen wenn eine		***
			// *** CU erkannt wurde																	***
			// ****************************************************************************************
			
			// Pruefe auf Lokkommando Richtung 
			// Aenderung für Lokkommando Richtung bei allen MM2-Loks und den zugewiesenen mfx-Loks
			// wenn eine CU oder eine INFRA erkannt wurde
			
			if ( ( can_msg[CAN_MSG_UV][CAN_ID] == 0x0A ) && ( cu.is_present || infra.is_present ) )
			{
				// Durchlaufe Lokdatenbank und suche aufgerufene Adresse
				
				mm_lok = &MBC_89_LOKS;

				for ( index = 0; index < 80; index++ )
				{
					// Lok gefunden?
					// Dann gebe Daten aus der Lokdatenbank an die CS2/3 zurueck
					// wenn die Lok gemappt wurde
					
					if ( ( MBC_89_LOK_ADDR_4 == can_msg[CAN_MSG_UV][D0] )
					  && ( MBC_89_LOK_ADDR_3 == can_msg[CAN_MSG_UV][D1] )
				      && ( MBC_89_LOK_ADDR_2 == can_msg[CAN_MSG_UV][D2] )
					  && ( MBC_89_LOK_ADDR_1 == can_msg[CAN_MSG_UV][D3] )
					  &&   MBC_89_LOK_MAPPED )
					{
						// Hole aktuelle Richtung der Lok
						
						can_msg[CAN_MSG_UV][D4] = MBC_89_LOK_DIR;
						
						mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_MBCAN);	
							
						// Da bei Richtungsanpassungen immer auch die GEschwindigkeit zurueckgesetzt wird
						// Sende auch alte Geschwindigkeit an CS2/3
						
						mm_lok_speed = MBC_89_LOK_SPEED;
							
						if (mm_lok_speed == 0) mm_lok_speed = 1;
						cs2_lok_speed = ( (uint16_t) (mm_lok_speed - 1) ) * (uint16_t) MBC_89_STEP;
						can_msg[CAN_MSG_UV][D4] = (uint8_t) ( (cs2_lok_speed & 0xff00) >> 8 );
						can_msg[CAN_MSG_UV][D5] = (uint8_t) ( cs2_lok_speed & 0xff);
							
						// Gebe alten Zustand zurueck an die CSx/MS2
						// wenn die Lok gemappt wurde
							
						can_msg[CAN_MSG_UV][CAN_ID] = 0x08;
						can_msg[CAN_MSG_UV][DLC] = 6;
						
						mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_MBCAN);
							
					}
					
					mm_lok += MBC_89_LOKS_ITEMS;
				}
			}
			
			// Pruefe auf Lokkommando Funktion
			// Aenderung für Lokkommando Funktion bei allen MM2-Loks und den zugewiesenen mfx-Loks
			// wenn eine CU oder eine INFRA erkannt wurde
						
			if ( ( can_msg[CAN_MSG_UV][CAN_ID] == 0x0C )  && ( cu.is_present || infra.is_present ) )
			{
				mm_lok = &MBC_89_LOKS;
				
				// Durchlaufe Lokdatenbank und suche aufgerufene Adresse

				for ( index = 0; index < 80; index++ )
				{
					// Lok gefunden?
					// Dann gebe Daten aus der Lokdatenbank an die CS2/3 zurueck
					// wenn die Lok gemappt wurde
										
					if ( ( MBC_89_LOK_ADDR_4 == can_msg[CAN_MSG_UV][D0] )
					  && ( MBC_89_LOK_ADDR_3 == can_msg[CAN_MSG_UV][D1] )
					  && ( MBC_89_LOK_ADDR_2 == can_msg[CAN_MSG_UV][D2] )
					  && ( MBC_89_LOK_ADDR_1 == can_msg[CAN_MSG_UV][D3] )
					  &&   MBC_89_LOK_MAPPED )
					{
						switch(can_msg[CAN_MSG_UV][D4])
						{
							case 0:
									can_msg[CAN_MSG_UV][D5] = MBC_89_LOK_F0;
							break;
							
							case 1:
									can_msg[CAN_MSG_UV][D5] = MBC_89_LOK_FX  & 0x01;
							break;
							
							case 2:
									can_msg[CAN_MSG_UV][D5] = ( MBC_89_LOK_FX  & 0x02 ) >> 1;
							break;
							
							case 3:
									can_msg[CAN_MSG_UV][D5] = ( MBC_89_LOK_FX  & 0x04 ) >> 2;
							break;
							
							case 4:
									can_msg[CAN_MSG_UV][D5] = ( MBC_89_LOK_FX  & 0x08 ) >> 3;
							break;
						}
						
						while(!mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_MBCAN));
					}
					
					mm_lok += MBC_89_LOKS_ITEMS;
				}
			}
			
			// Pruefe auf Lokkommando Geschwindigkeit
			// Sperre Aenderung für Lokkommando Geschwindigkeit bei allen MM2-Loks und den zugewiesenen mfx-Loks
			// wenn eine CU oder eine INFRA erkannt wurde
						
			if ( ( can_msg[CAN_MSG_UV][CAN_ID] == 0x08 )  && ( cu.is_present || infra.is_present ) )
			{
				mm_lok = &MBC_89_LOKS;

				// Durchlaufe Lokdatenbank und suche aufgerufene Adresse
				
				for ( index = 0; index < 80; index++ )
				{
					// Lok gefunden?
					// Dann gebe Daten aus der Lokdatenbank an die CS2/3 zurueck					
					
					if ( ( MBC_89_LOK_ADDR_4 == can_msg[CAN_MSG_UV][D0] )
					  && ( MBC_89_LOK_ADDR_3 == can_msg[CAN_MSG_UV][D1] )
					  && ( MBC_89_LOK_ADDR_2 == can_msg[CAN_MSG_UV][D2] )
					  && ( MBC_89_LOK_ADDR_1 == can_msg[CAN_MSG_UV][D3] ) 
					  &&   MBC_89_LOK_MAPPED )
					{
						mm_lok_speed = MBC_89_LOK_SPEED;
							
						if (mm_lok_speed == 0) mm_lok_speed = 1;
						cs2_lok_speed = ( (uint16_t) (mm_lok_speed - 1) ) * (uint16_t) MBC_89_STEP;
						can_msg[CAN_MSG_UV][D4] = (uint8_t) ( (cs2_lok_speed & 0xff00) >> 8 );
						can_msg[CAN_MSG_UV][D5] = (uint8_t) ( cs2_lok_speed & 0xff);
								
						while(!mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_MBCAN));
					}
					
					mm_lok += MBC_89_LOKS_ITEMS;
				}
			}

			// ****************************************************************************************
			// *** 6021-Tastensynchro																***
			// ****************************************************************************************
			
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
			
			// System HALT angefordert
			
			if ( com.init.f_init && ( can_msg[CAN_MSG_UV][CAN_ID] == 0x00 ) && ( isGUiD_universal | isGUiD_modul ) && ( can_msg[CAN_MSG_UV][D4] == 0x00 ) )
			{
				while(cu.taste_on);
				mbc_cu_tasten_on(CU_STOP);
				
				cu.go = FALSE;
				
				// Antworte der CS/MS die STOPP-Anfrage mit GUiD und HASH
				
				mbc_can_send_message(can_msg_booster_stop_response,CAN_MBCAN);
			}
			
			// System GO angefordert
			
			if ( com.init.f_init && ( can_msg[CAN_MSG_UV][CAN_ID] == 0x00 ) && ( isGUiD_universal | isGUiD_modul ) && ( can_msg[CAN_MSG_UV][D4] == 0x01 ) )
			{
				while(cu.taste_on);
				mbc_cu_tasten_on(CU_GO);
				
				cu.go = TRUE;
				 
				// Antworte der CS/MS die GO-Freigabe mit GUiD und HASH
				
				mbc_can_send_message(can_msg_booster_go_response,CAN_MBCAN);
				
			}
			
			// ****************************************************************************************
			// *** CONNECT-6021-Synchronisierung													***
			// ****************************************************************************************
			
			// Uebernahme von Loks durch CS2/3 angefordert bei DLC = 6
			
			if ( ( can_msg[CAN_MSG_UV][CAN_ID] == CAN_ID_CONNECT6021 ) && ( can_msg[CAN_MSG_UV][DLC] == 6 ) )
			{
				// Start Stream D4 = 0x00, D5 = 0x00
				
				if ( ( can_msg[CAN_MSG_UV][D4] == 0x00 ) && ( can_msg[CAN_MSG_UV][D5] == 0x00 ) )
				{
					// Setze Lok-Adress-Speicher zurueck wenn Kommando 0x0000 erhalten wurde
					// Bei 0xffff wird die Uebernahme von der CS2/3 beendet

					mm_lok = &MBC_89_LOKS;

					for ( index = 0; index < 80; index++ )
					{
						MBC_89_LOK_ADDR_4 = 0x00;				 // GUiD 4
						MBC_89_LOK_ADDR_3 = 0x00;				 // GUiD 3
						MBC_89_LOK_ADDR_2 = 0x00;				 // GUiD 2
						MBC_89_LOK_ADDR_1 = index;				 // GUiD 1
						MBC_89_LOK_MAPPED = MBC_89_LOK_MAPPED;	 // 6021Connect, entsprechend der Auswahl aus dem Parametriercenter
						
						mm_lok += MBC_89_LOKS_ITEMS;
					}
					
					// Lok-Adresse 0 auf dem I2C-Bus entspricht Lok-Adresse 80 bei CSx/MS2
					
					mm_lok = &MBC_89_LOKS;
					
					MBC_89_LOK_ADDR_1 = 80;
							
				}

				// Stop Stream  D4 = 0xff, D5 = 0xff
				
				if ( ( can_msg[CAN_MSG_UV][D4] == 0xff ) && ( can_msg[CAN_MSG_UV][D5] == 0xff ) )
				{
						// Setze Flag, dass Modul verbunden ist und
						// Mapping-Adressen erhalten hat
							
						cu.is_connected = TRUE;
				}

				// Bereite Antwort an die CS2/3 vor

				can_msg[CAN_MSG_UV][CAN_ID] = CAN_ID_CONNECT6021_RESPONSE;
				
				// Bestaetige der CS2/3 die Bereitschaft, Loks zu uebernehmen / zu beenden
				
				mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_MBCAN);
				
			}
			
			// Uebernahme Lokdaten bei DLC = 5
			// GUiD = D0 ... D3
			// MM-Adresse = D4
			
			if ( ( can_msg[CAN_MSG_UV][CAN_ID] == CAN_ID_CONNECT6021 ) && ( can_msg[CAN_MSG_UV][DLC] == 5 ) )
			{
				// Setze Lok-Adress-Speicher

				mm_lok = &MBC_89_LOKS;
				
				// Lok-Adresse 0 auf dem I2C-Bus entspricht Lok-Adresse 80 bei CSx/MS2
				
				if ( can_msg[CAN_MSG_UV][D4] != 80 )
				{
					mm_lok += MBC_89_LOKS_ITEMS * (can_msg[CAN_MSG_UV][D4]) ;
				}
				
				// Weise Adresse der aus der CAN-Nachricht der Lokdatenbank zu
				// und signalisiere, dass sie gemappt ist

				MBC_89_LOK_ADDR_4 = can_msg[CAN_MSG_UV][D0];	// GUiD 4
				MBC_89_LOK_ADDR_3 = can_msg[CAN_MSG_UV][D1];	// GUiD 3
				MBC_89_LOK_ADDR_2 = can_msg[CAN_MSG_UV][D2];	// GUiD 2
				MBC_89_LOK_ADDR_1 = can_msg[CAN_MSG_UV][D3];	// GUiD 1
				MBC_89_LOK_MAPPED = TRUE;						// 6021Connect
				
				// Bereite Antwort an die CS2/3 vor
						
				can_msg[CAN_MSG_UV][CAN_ID] = CAN_ID_CONNECT6021_RESPONSE;
				
				// Bestaetige der CS2/3 die erfolgreiche Uebernahnme der Lokdaten
				
				mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_MBCAN);
				
			}
			
			// Modul zurueckgesetzt und Mapping-Adressen erhalten sowie CU praesent und keine INFRA vorhanden?
			// Dann einmalig alle gemappten LOKS auf STOPP, VORWAERTS und KEINE FUNKTION setzen
			
			if ( cu.is_reset && cu.is_connected && cu.is_present )
			{
				// Setze Flags zurueck
				
				cu.is_reset = FALSE;
				cu.is_connected = FALSE;
					
				// Loesche alle Daten der CU zur Synchronisierung
				
				mbc_cu_reset();
				
				// Alle Loks auf der CSx zuruecksetzen
				
				mm_lok = &MBC_89_LOKS;

				// Durchlaufe Lokdatenbank und suche aufgerufene Adresse

				for ( index = 0; index < 80; index++ )
				{
					// Lok gemappt? Dann setze alle Infos der Lok in der CS2/3 zurueck
					// Damit wird die CU synchronisiert. Ist ein INFRA angeschlossen, werden danach automatisch
					// die zyklisch eingespeisten TRACK-Infos an die CS2/3 gegeben, womit der alte Betriebszustand
					// wiederhergestellt wird
					
					if ( MBC_89_LOK_MAPPED )
					{
					
						// Geschwindigkeit 0
					
						can_msg_speed[D0] = MBC_89_LOK_ADDR_4;
						can_msg_speed[D1] = MBC_89_LOK_ADDR_3;
						can_msg_speed[D2] = MBC_89_LOK_ADDR_2;
						can_msg_speed[D3] = MBC_89_LOK_ADDR_1;							
						can_msg_speed[D4] = 0;
						can_msg_speed[D5] = 0;
						
						while(!mbc_can_send_message(can_msg_speed,CAN_MBCAN));
						_delay_ms(50);
						
											
						// Richtung VORWAERTS
					
						can_msg_dir[D0] = MBC_89_LOK_ADDR_4;
						can_msg_dir[D1] = MBC_89_LOK_ADDR_3;
						can_msg_dir[D2] = MBC_89_LOK_ADDR_2;
						can_msg_dir[D3] = MBC_89_LOK_ADDR_1;
						can_msg_dir[D4] = MBC_89_LOK_DIR;
					
						while(!mbc_can_send_message(can_msg_dir,CAN_MBCAN));
						_delay_ms(50);
															
						// Funktion F0 aus
					
						can_msg_fx[D0] = MBC_89_LOK_ADDR_4;
						can_msg_fx[D1] = MBC_89_LOK_ADDR_3;
						can_msg_fx[D2] = MBC_89_LOK_ADDR_2;
						can_msg_fx[D3] = MBC_89_LOK_ADDR_1;
						can_msg_fx[D4] = 0;
						can_msg_fx[D5] = 0;
						
						while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));
						_delay_ms(50);
			
						// Funktion F0 aus
					
						can_msg_fx[D4] = 1;
						can_msg_fx[D5] = 0;
						
						while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));
						_delay_ms(50);
	
						// Funktion F1 aus
					
						can_msg_fx[D4] = 2;
						can_msg_fx[D5] = 0;
						
						while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));
						_delay_ms(50);
			
						// Funktion F2 aus
					
						can_msg_fx[D4] = 3;
						can_msg_fx[D5] = 0;
						
						while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));
						_delay_ms(50);
	
						// Funktion F3 aus
					
						can_msg_fx[D4] = 4;
						can_msg_fx[D5] = 0;
						
						while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));	
						_delay_ms(50);
			
					}
					
					// Naechste Lok
					
					mm_lok += MBC_89_LOKS_ITEMS;
				}				
				
			}
			
		}
		
	}	
		
	return (0);
}

//-------------------------------------------------------------------------------
