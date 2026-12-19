//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm fuer das Modul mbc80											*
//* Schnittstelle Maerklin-Bus und WLAN											*
//*******************************************************************************
//* Version:			V3.17													*
//* Hardware:			18.02.03												*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			main.c											        *
//* Erstelldatum:		01.10.2021												*
//* Aenderungen:		05.03.2017 - Baudraten BT und RS  						*
//*                     03.02.2018 - Neue Hardwareversion                       *
//*						29.01.2020 - CS3-Funktionalitaet als L88 ergaenzt		*
//*						22.12.2020 - L88-SW-Version aenderbar                   *
//*                     15.10.2021 - Protokollverbesserungen					*
//*                     06.11.2021 - WLAN-Addon-Versionb erstellt               *
//*						16.01.2022 - Rueckmeldeprozess opimiert                 *
//*						04.02.2022 - Zentralenerkennung                         *
//*                     17.10.2022 - DS18B20 integriert                         *
//*						24.02.2023 - Rocrail-Funktionen ergaenzt				*
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>

#include "mbc_lib.h"

//-------------------------------------------------------------------------------

//*******************************************************************************
//* Funktion zur Auswertung der CS2-Anfrage zum s88-Automatikmodus				*
//* *msg:  Nachricht der CS2													*
//*******************************************************************************

void mbc_cs2_s88( uint8_t *msg )
{
	uint8_t IsGUiD = 0;
	uint8_t IsGeraet = 0;
	
	// Pruefe zunaechst ob die Nachricht passend ist zum Modul (GUiD)
	// Dazu muessten die ersten 4 Byte der Nachricht als Geraete-UiD mit der GUiD
	// des Moduls uebereinstimmen
	
	if ( ( msg[D0] == MBC_UiD_1 ) && ( msg[D1] == MBC_UiD_2 ) && ( msg[D2] == MBC_UiD_3 ) && ( msg[D3] == MBC_UiD_4 )  )
	{
		IsGUiD = 1;
	}
	
	// Pruefe ob die Nachricht passend zur Geraetekennung passt
	// Dazu muessten die ersten 2 Byte der Nachricht als mit dem Kenner des Moduls uebereinstimmen
	
	if ( ( msg[D0] == can_msg[CAN_MSG_CS2_0x22_R][D0] ) && ( msg[D1] == can_msg[CAN_MSG_CS2_0x22_R][D1] )  )
	{
		IsGeraet = 1;
	}
	
	// Nachricht von der CS2 mit dem Geraetekenner erhalten nach Anfrage durch das Modul
	// Speichere Geraetekenner in S88-CAN-Nachricht
	// Antworte mit dem Geraetekenner und setze das Automatisierungsflag

	if ( ( msg[CAN_ID] == CAN_ID_SYSTEM_BEFEHLE ) && ( msg[D4] == CAN_ID_SYSTEM_BEFEHLE_SUB_KN ) && IsGUiD )
	{
		// Anfrage nach gueltiger Kennung mit DLC = 5 nach Anmeldung
		
		if ( ( msg[DLC] == 0x05 ) && com.cs.f_auto )
		{
			// Antworte der CS2 mit der Modul-Geraetekennung
			
			mbc_can_send_message(can_msg[CAN_MSG_CS2_0x00_R_7_0x0C],CAN_CS2);
		}
	}
	
	if ( ( msg[CAN_ID] == CAN_ID_SYSTEM_BEFEHLE_RESPONSE ) && ( msg[D4] == CAN_ID_SYSTEM_BEFEHLE_SUB_KN ) && IsGUiD )
	{
		// Uebergabe einer Kennung oder Loeschung derselbigen
		
		if ( ( msg[DLC] == 0x07 ) )
		{
			if ( ( msg[D5] != 0xff ) && ( msg[D6] != 0xff ) )
			{
				// Uebernehme Geraetekennung fuer die CS2-Kommunikation
				
				can_msg[CAN_MSG_CS2_0x22_R][D0] = msg[D5];
				can_msg[CAN_MSG_CS2_0x22_R][D1] = msg[D6];
				
				can_msg[CAN_MSG_CS2_0x00_R_7_0x0C][D5] = msg[D5];
				can_msg[CAN_MSG_CS2_0x00_R_7_0x0C][D6] = msg[D6];
				
				MBC_AK_H = msg[D5];
				MBC_AK_L = msg[D6];
				
				// Gebe die Automatisierungsfunktion frei
				
				com.cs.f_auto = 1;
				
				// Antworte der CS2 mit der Modul-Geraetekennung
				
				mbc_can_send_message(can_msg[CAN_MSG_CS2_0x00_R_7_0x0C],CAN_CS2);
			}
			else
			{
				// Setze Automatisierungsflag zurueck da Modul aus Liste geloescht wurde
				
				com.cs.f_auto = 0;
			}
		}
	}

	// Nachricht von der CS2 zur Uebermittlung einer Kontaktstellung erhalten
	// Sende Abfrage an den MBCAN-Bus, wenn der Automatikkenner stimmt
	// Damit wird sichergestellt, dass auch nur auf dem MBCAN-Bus befindliche
	// Module antworten die zum Terminaladapter mit seiner Automatikkennung passt
	
	if ( ( msg[CAN_ID] == CAN_ID_S88_EVENT ) && IsGeraet && com.cs.f_auto )
	{
		mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_MBCAN);
	}
}


//*******************************************************************************
//*  Hauptprogramm																*
//*******************************************************************************

int main (void)
{
	uint16_t base_addr = 0;   // Basisadresse der Schaltdecoder fuer Rueckmeldung
	
	// Beim Stream auf dem MBUS schalte alle zusaetzlichen Kommunikationswege aus
	
	uint8_t streaming = FALSE;
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Hardware (PIO, ADC, 1-Wire)			        ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_hw_init();
	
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
	mbc_can_init(CAN_CS2);
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gebe globale Interrupts frei 								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	sei();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Warte, bis alle Register einmal beschrieben wurden			++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_hw_filled();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere WLAN-Uebertragung							++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_wlan_init();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Kommunikation mit PC und CS2					++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_connect_init();
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Terminierung									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	SET(MBC_TERM_IN0);
	SET_INPUT(MBC_TERM_IN0);
	SET(MBC_TERM_IN1);
	SET_INPUT(MBC_TERM_IN1);
	SET_OUTPUT(MBC_TERM_OUT);
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Verbindungsanzeige   						++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	RESET(MBC_BT_STATE);
	SET_INPUT(MBC_BT_STATE);
	SET_OUTPUT(MBC_BT_CONNECT);
	RESET(MBC_BT_CONNECT);
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gehe in die Endlosschleife 								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	while (1)
	{
		// Nur ausfuehren wenn kein Stream anliegt

		if (!streaming)
		{		
		
			//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
			//++++++ TIMER-Events auswerten   									++++++
			//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

			mbc_hw_check();
		
			//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
			//++++++ Pruefe Terminierung   										++++++
			//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
				
			if (!GET(MBC_TERM_IN0) & !GET(MBC_TERM_IN1))
			{
				SET(MBC_TERM_OUT);
			}
			else
			{
				RESET(MBC_TERM_OUT);
			}
				
			//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
			//++++++ Pruefe Bluetooth-Status									++++++
			//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
				
			if (GET(MBC_BT_STATE))
			{
				SET(MBC_BT_CONNECT);
			}
			else
			{
				RESET(MBC_BT_CONNECT);
			}
		
			//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
			//++++++ Rueckmelde-Event auswerten									++++++
			//++++++ Jede Sekunde wird eine Adresse der LOC-ID zwischen         ++++++
			//++++++ 0x3000 und 0x33ff aufgerufen um sich zurueckzumelden       ++++++
			//++++++ Dient der Synchronisierung zwischen Aktoren und GUI der    ++++++
			//++++++ CSx/MS2, mbc-81 und z.B. Rocrail                           ++++++
			//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
			if ( mbc_event_sekunde() )
			{	
				// Fordere den Schaltdecoder mit der base-addr auf, seine
				// Stellung auf den CAN-Bus auszugeben
			
				can_msg[CAN_MSG_ZYKLUS][D6] = (uint8_t) ( (base_addr & 0xff00) >> 8 );
				can_msg[CAN_MSG_ZYKLUS][D7] = (uint8_t) ( (base_addr & 0x00ff) );
			
				mbc_can_send_message(can_msg[CAN_MSG_ZYKLUS],CAN_MBCAN);
			
				base_addr += 4;
			
				if (base_addr == 0x400) base_addr = 0;
			}
		
			//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
			//++++++ Automatik-Kenner abfragen wenn noch nicht vergeben			++++++
			//++++++ Hierzu eine Verzoegerung einfuegen um den CAN-Bus nicht zu ++++++
			//++++++ ueberlasten                                                ++++++
			//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
			if ( com.init.f_init && com.cs.f_connect && !com.cs.f_auto )
			{
				com.cs.auto_cnt++;
			
				if (com.cs.auto_cnt == 65535)
				{
					// Wenn die Automatikfunktion noch nicht freigegben oder geloescht wurde dann
					// frage bei der CS2 nach einem neuen Kenner an
				
					mbc_can_send_message( can_msg[CAN_MSG_CS2_0x00_5_0x0C], CAN_CS2 );
				
					// Gebe MBCAN-Botschaft auf WLAN aus
				
					mbc_ser_add( can_msg[CAN_MSG_CS2_0x00_5_0x0C] );
				
					com.cs.auto_cnt = 0;
				}
			}
		
			//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
			//++++++ 1. MBCAN-Bus												++++++
			//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

			// Nachricht abrufen von Baustein zum MBCAN-Bus
		
			if ( mbc_can_get_message(can_msg[CAN_MSG_UV],CAN_MBCAN) )
			{
			
				// Pruefe, ob es sich um ein s88-Kommando handelt
				// wenn ja, dann ergaenze den Automatikkenner
			
				if ( can_msg[CAN_MSG_UV][CAN_ID] == CAN_ID_S88_EVENT_RESPONSE )
				{
					can_msg[CAN_MSG_UV][D0]=MBC_AK_H;
					can_msg[CAN_MSG_UV][D1]=MBC_AK_L;
				}
			
				// Gebe MBCAN-Botschaft auf WLAN aus
			
				mbc_ser_add(can_msg[CAN_MSG_UV]);
			
				// Gebe Nachricht an die CS2 weiter
				// Tue dies nur, wenn es sich nicht um einen Schaltbefehl 0x16 im Loc-ID-Bereich 0x18xx handelt und eine CS anwesend ist
				// die ueber TCP mit dem Parametriercenter von MBCAN verbunden ist
				// Verhindert Not-Stopp der MS2
			
				if ( ( can_msg[CAN_MSG_UV][D2] == CAN_LOCID_MBCAN ) && ( can_msg[CAN_MSG_UV][CAN_ID] == CAN_ID_ZUBEHOER_SCHALTEN ) )
				{
					if ( com.cs.f_cs_mbcan ) mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_CS2);
				}
				else
				{
					mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_CS2);
				}
			
			}
		
		} // Ende if (!streaming)
				
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ 2. CS2-CAN-Bus												++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		// Nachricht abrufen von Baustein CS2-Bus
		
		if ( mbc_can_get_message(can_msg[CAN_MSG_UV],CAN_CS2) )
		{
			// Wenn die CAN_ID ein Streaming anzeigt dann setze Flag und schalte damit
			// alle erweiterten Kommunikationswege und Auswertungen aus
			
			if (can_msg[CAN_MSG_UV][CAN_ID]==0x42)
			{
				streaming = TRUE;
			}
			else
			{
				streaming = FALSE;
			}
			
			// Gebe CS2-Botschaft auf WLAN aus
			
			mbc_ser_add(can_msg[CAN_MSG_UV]);
			
			// Kein Streaming? Dann fuehre erweiterte Kommunikation aus
			
			if (!streaming)
			{
				
				// Pruefe, ob es sich um ein s88-Kommando handelt
				// Dies gilt fuer das Kommando 0x11 sowie fuer das Kommando 0x00 _ 0x0C
				// Wenn nein, dann gebe die Nachricht ungeprueft auf den MBCAN-Bus aus
				
				if ( ( can_msg[CAN_MSG_UV][CAN_ID] == CAN_ID_S88_EVENT ) || ( ( ( can_msg[CAN_MSG_UV][CAN_ID] & 0xfe ) == 0x00 ) && ( can_msg[CAN_MSG_UV][D4] == CAN_ID_SYSTEM_BEFEHLE_SUB_KN ) ) )
				{
					// Werte das empfangene s88-Kommando aus
					
					mbc_cs2_s88(can_msg[CAN_MSG_UV]);
				}
				else
				{
					// Gebe CS2-Botschaft auf dem MBCAN-Bus aus

					mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_MBCAN);
				}
				
				// Empfangene Nachricht auf Wichtigkeit fuer das Modul testen
				// hinsichtlich Konfigurationsdaten
				
				mbc_connect_check(can_msg[CAN_MSG_UV]);
				
				// Wenn Schaltbefehle im Loc-ID-Bereich 0x18xx angekommen sind, dann ist eine CS anwesend die mit dem Parametriercenter verbunden ist
				// Setze die Verbindungsart dann auf CS. Verhindert Not-Stopp der MS2
				
				if ( ( can_msg[CAN_MSG_UV][CAN_ID] == CAN_ID_ZUBEHOER_SCHALTEN ) && ( can_msg[CAN_MSG_UV][D2] == CAN_LOCID_MBCAN ) )
				{
					com.cs.f_cs_mbcan = 1;
				}
				
			} // if (!streaming)
			
		} // if ( mbc_can_get_message(can_msg[CAN_MSG_UV],CAN_CS2) )
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ WLAN-Nachricht empfangen?									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		if ( mbc_wlan_check(can_msg[CAN_MSG_UV]) )
		{
			// Die WLAN-Kommunikation muss ausgelesen werden da ansonsten die automatische
			// Datenuebertragung bei Timelacks nicht wieder startet wenn neue Daten
			// in den TX-Buffer geschrieben wurden
			// Des Weiteren fordert der PC über 0x40 eine weitere Datenuebertragung als Stream ggf.
			// an und dies wird nicht erkannt wenn am WLAN auf einkommende Nachrichtennicht geachtet
			// wird
			
			if ( !streaming || ( can_msg[CAN_MSG_UV][CAN_ID] == 0x40) )
			{
				// CAN_ID nicht 0x40? Dann gebe Nachricht an den MBCAN-Bus weiter
				// Und werte die NAchricht ggf. fuer das Modul aus
				
				if ((can_msg[CAN_MSG_UV][CAN_ID]!=0x40))
				{
					// Gebe Nachricht auf dem MBCAN-Bus aus
					
					mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_MBCAN);
					
					// Empfangene Nachricht auf Wichtigkeit fuer das Modul testen
					
					mbc_connect_check(can_msg[CAN_MSG_UV]);
				}
				
				// Gebe Nachricht an die CS weiter, es sei denn, es handelt sich um einen
				// Schaltbefehl 0x16 aus dem Loc-ID-Bereich 0x18xx. Dann ist der
				// PC mit WLAN zu MBCAN verbunden und die Daten brauchen nicht ueber die CS geroutet werden.
				// Setze in diesem Fall die Verbindungsart zurueck
				
				if ( !( ( can_msg[CAN_MSG_UV][D2] == CAN_LOCID_MBCAN ) && ( can_msg[CAN_MSG_UV][CAN_ID] == CAN_ID_ZUBEHOER_SCHALTEN ) ) )
				{
					mbc_can_send_message(can_msg[CAN_MSG_UV],CAN_CS2);
				}
				else
				{
					com.cs.f_cs_mbcan = 0;
				}
				
			} // Ende if ( !streaming || ( can_msg[CAN_MSG_UV][CAN_ID] == 0x40) )
			
		} // if ( mbc_wlan_check(can_msg[CAN_MSG_UV]) )
		
	} // while(1)
	
	return (0);
}

//-------------------------------------------------------------------------------
