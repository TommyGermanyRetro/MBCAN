//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//* mbc83:	4-fach-Weichendecoder mit Rueckmeldung					    		*
//* mbc84:	4-fach-Schaltdecoder mit Rueckmeldung					    		*
//* mbc85:	4-fach-Mischdecoder mit Rueckmeldung					    		*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_83.c												*
//* Erstelldatum:		03.08.2010												*
//* Aenderungen:		20.09.2010						  						*
//*******************************************************************************
//* Hardwareversion:    mbc_83_84_85.brd										*
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/eeprom.h>
#include <avr/wdt.h>
#include <util/delay.h>
#include <stdio.h>
#include <stdlib.h>
#include "mbc_lib.h"

//*******************************************************************************
//*  Definition Modultyp														*
//*  0 = Interface																*
//*  1 = mbc-83																	*
//*  2 = mbc-84																	*
//*  3 = mbc-85																	*
//*  4 = mbc-88																	*
//*******************************************************************************

#define MODTYP          4

//*******************************************************************************
//*  Definition Artikelnummer													*
//*******************************************************************************

#define ARTNUM_4    0x38	// 8
#define ARTNUM_3    0x38	// 8
#define ARTNUM_2    0x30	// 0
#define ARTNUM_1    0x31	// 1

//*******************************************************************************
//*  Definition I2C-Adressen zur Adressierung des ATMEL-I2C-Ersatz				*
//*******************************************************************************

#define I2CADR   		7
#define I2CS88   		0

//*******************************************************************************
//*  Definition Rueckmeldefilter												*
//*******************************************************************************

#define RM_HYST_LOW		2000
#define RM_HYST_HIGH    ( RM_HYST_LOW * 2 )
#define RM_HYST_MAX     ( RM_HYST_LOW * 3 )

//*******************************************************************************
//*  Datenstruktur fuer CAN-Message												*
//*******************************************************************************

can_t msg;							// CAN-Struktur Empfangsnachricht
can_t msg_s88;						// CAN-Struktur s88_Rueckmeldung mbc-Zentrale
can_t msg_s88_can;					// CAN-Struktur s88_Rueckmeldung direkt CS2
can_t msg_snr;						// CAN-Struktur Seriennummer
can_t msg_mbcmd;					// CAN-Struktur Moduldatenrueckmeldung

//*******************************************************************************
//*  Fehleranzeige per LED														*
//*******************************************************************************

void mbc_error(unsigned char err_nr)
{	
	mbc_led_toggle_on(ROT,AUS,err_nr);
	while(1);
}

//*******************************************************************************
//*  Hauptprogramm																*
//*******************************************************************************

int main (void)
{	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Variablensatz definieren								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	// Datenstruktur fuer Decoderparameter

	eeprm_t para_ee;								// Decoderparameter

	// Statusflags der Systemeinheiten
	
	flag_t f_sys;									// Decoder initialisiert
	flag_t f_com;									// Kommunikation mit der MBC-Zentrale
	flag_t f_cs2;									// Kommunikation mit der CS2-Zentrale
	flag_t f_s88;									// Rueckmeldung fuer s88-Bus

	// Hilfsvariable Allgemein

	unsigned char   sys_index			= 0;		// Zaehlregister
	unsigned char   sys_index_1			= 0;		// Hilfsregister
	unsigned char   sys_index_2			= 0;		// Hilfsregister

	// Hilfsvariable System

	unsigned int    sys_hash         	= 0x0300;	// Hash-Wert fuer die CAN-Kommunikation 
	unsigned char   sys_initial         = 0xff;     // Initialwert fuer I2C-Bausteine
	unsigned int    sys_adc          	= 0;		// Versorgungsspannung
	unsigned int    sys_temperatur	 	= 0;		// Temperatur des Moduls
	unsigned char   sys_sernum[8];					// Seriennummer
	unsigned char   sys_mbcmd[6][4]     = { {1,0,0,0},{2,0,0,0},{3,0,0,0},{4,0,0,0},{5,0,0,0},{6,0,0,0} };
	 
	// Hilfsvariable fuer Schaltdecoder

	unsigned int 	dec_base_addr    	= 0;	// Basisadresse des Decoders
	unsigned char 	dec_pin_in    	    = 0;	// IST-Spulenstellung gesamt
	unsigned char 	dec_pin_change	    = 0;	// Anzeige Spulenstellung geaendert
	
	// Hilfsvariable fuer Rueckmeldeeinheit

	unsigned char   s88_modul_teil 	 = 0;		// s88-Teilmodulnummer high/low
	unsigned char   s88_modul_nr 	 = 0;		// s88-Modulnummer
	unsigned char	s88_bus_nr       = 0;		// s88-Rueckmeldenummer
	unsigned char	s88_cs2_nr       = 0;		// s88-Rueckmeldenummer CS2 
	unsigned int    s88_pin[8][2];				// s88-Pins

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ EEPROM auslesen										++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	mbc_eeprom_read(&para_ee);

	dec_base_addr = para_ee.dec_base_addr;

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Flag-Initialisierung									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	// Decoder initialisiert
	
	f_sys.init  = 0;
	f_sys.busy  = 0;
	f_sys.ready = 0;
	f_sys.count = 0;
	
	// Kommunikation mit der MBC-Zentrale
	
	f_com.init  = 0;
	f_com.busy  = 0;
	f_com.ready = 0;
	f_com.count = 0;

	// Kommunikation mit der CS2-Zentrale
	
	f_cs2.init  = 0;
	f_cs2.busy  = 0;
	f_cs2.ready = 0;
	f_cs2.count = 0;

	// Rueckmeldung fuer Spulenstellung auf s88-Bus

	f_s88.init  = 0;
	f_s88.busy  = 0;
	f_s88.ready = 0;
	f_s88.count = 0;

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisierung der CAN-Kommunikation					++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	// CAN-Nachricht fuer die S88-Rueckmeldung formatieren an mbc-Zentrale
	
	mbc_mcp2515_header_build(&msg_s88,0x00,0x0b,0x00,sys_hash,8,0x18,0x00);

	// CAN-Nachricht fuer die Seriennummer formatieren an mbc-Zentrale
	
	mbc_mcp2515_header_build(&msg_snr,0x00,0x0b,0x00,sys_hash,8,0x18,0x11);

	// Initialisiere CAN-Nachricht zur Moduldatenuebertragung
		
	mbc_mcp2515_header_build(&msg_mbcmd,0x00,0x0b,0x00,sys_hash,8,0x18,0x13);

	// CAN-Nachricht fuer die Rueckmeldung der s88-Melder 
	// an die GUI der CS2 formatieren
	
	mbc_mcp2515_header_build(&msg_s88_can,0x00,0x11,0x00,sys_hash,8,0x00,0x00);

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Hardwareinitialisierung								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++	
	
	// Initialisierung der allgemeinen Ports

	// Port C

	// PC0 und PC1 sind Ausgaenge und steuern das DUO-LED
	// PC0 = Low
	// PC1 = Low

	DDRC = DDRC | 0x03;
	PORTC = PINC & 0xfc;
	
	LED(GRUEN);

	// Port D 

	// Port ist 8-Bit-Eingang fuer s88-Bus 
	 
	DDRD = 0x00;

 	// Globale Interrupts freigeben

	sei(); 

	// Initialisiere den Timer 1 auf 500 ms 
	
	mbc_counter_init(10); 

	// Initialisiere den I2C-Bus auf 100 kHz
	
	mbc_i2c_init(100);

	mbc_i2c_8574(0,&sys_initial,I2CADR,0);
	
	// Initialisiere den CAN-Controller mit Filter
	
	mbc_mcp2515_init(1); 

	// Initialisiere den ADC

	mbc_adc_init(); 
	
	// Initialisiere den 1-Wire und lese Seriennummer aus
	
	mbc_owi_init(sys_sernum);

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ s88-Initialisierung									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	// Modul-Basisnummer auslesen. Dies ist die Modulnummer im Maerklin-s88-Bus
	// Maerklin unterstuetzt 31 Module, demnach nur die ersten 5 DIP-Schalter.
	// Das erweiterte System kann 127 Module a 16 Rueckmelder verwalten.
	// DIP Schalter 6 und DIP Schalter 7 unterscheiden in die 4 moeglichen
	// s88-Bus-Straenge (A, B, C, D). Strang A ist der Maerklin-s88-Bus
	// ( DIP Schalter 6 OFF , DIP Schalter 7 OFF )
    
	mbc_i2c_8574(0,&s88_modul_nr,I2CADR,1);

	// Werte DIP-Schalter aus und weise Kennbuchstaben zum s88-Bus zu
	
	sys_index = s88_modul_nr & 0x60;
	
	switch( sys_index )
	{
		case 0x00:
					s88_bus_nr = 0x41;

					break;
		case 0x20:
					s88_bus_nr = 0x42;

					break;
		case 0x40:
					s88_bus_nr = 0x43;

					break;
		case 0x60:
					s88_bus_nr = 0x44;

					break;
	}

	// Des Weiteren ist beim Betrieb wichtig, welches Halbmodul der Decoder 
	// im Maerklin-s88-Bus (standardmaessig 16 Rueckmeldungen pro Modul) darstellt. 
	// Dies wird ueber die Variable s88_modul_teil unterschieden:
	// s88_modul_teil = 1  ->  unterer Teil (DIP Schalter 8 OFF)
	// s88_modul_teil = 2  ->  oberer Teil	(DIP Schalter 8 ON)

	s88_modul_teil =  ( ( s88_modul_nr & 0x80 ) >> 7) + 1;

	// Initialisiere s88-Meldung an mbc-Zentrale fuer Ausgabe ueber s88-Bus (1...64)
	
	msg_s88.data[6] = ( ( s88_modul_nr & 0x7f ) << 1 ) + s88_modul_teil;

	// Initialisiere s88-Modulnummer fuer die Maerklin-s88-Modulnummermeldung (1...32)
	
	s88_modul_nr = ( s88_modul_nr & 0x1f ) + 1;

	// Initialisiere s88-Meldung an CS2-Zentrale fuer Ausgabe ueber CAN

	s88_cs2_nr = ( ( s88_modul_nr - 1 ) << 4) + 0x01 + ( 8 * ( s88_modul_teil - 1 ));

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Modulrueckmeldung fuer externe Abfragen initialisieren	++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	sys_mbcmd[0][1] = MODTYP;
	sys_mbcmd[0][2] = s88_bus_nr;
	sys_mbcmd[0][3] = msg_s88.data[6];
	sys_mbcmd[1][1] = sys_sernum[6];
	sys_mbcmd[1][2] = sys_sernum[5];
	sys_mbcmd[1][3] = sys_sernum[4];
	sys_mbcmd[2][1] = sys_sernum[3];
	sys_mbcmd[2][2] = sys_sernum[2];
	sys_mbcmd[2][3] = sys_sernum[1];

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ System initialisiert									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	f_sys.ready = 1;
	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gehe in die Endlosschleife								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	while (1)
	{ 
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Adresszuordnung										++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
		if (f_sys.ready)
		{	
			// Enable den Watchdog, damit bei einem Programmabsturz
			// der Decoder neu gestartet wird. Watchdog-Zeit = 1s

			wdt_enable(6);
				
			// Flags setzen
			
			f_sys.ready = 0;

			f_sys.init = 1;
		}

		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Watchdog												++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		// Beruhige den Watchdog, es sei denn das Programm hat sich aufgehaengt
		
		if ( f_sys.init ) 
		{
			wdt_reset();
		}

		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Werte Eventzaehler aus									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		if ( f_cnt.ready & f_sys.init )
		{
			switch (f_cnt.count)
			{
				// Interne Wertewandlung starten
				
				case 1:	
						// Starte Temperaturmessung
			
						mbc_owi_start_tempmess();

						// Starte Versorgungsspannungsmessung 

						mbc_adc_start_vspg();

						f_cnt.ready = 0;

						break;

				// Versorgungsspannungswert auslesen
				
				case 6:

						sys_adc = mbc_adc_read_vspg();
						
						sys_mbcmd[3][1] = (unsigned char) (  (sys_adc & 0xff00) >> 8);; 
						sys_mbcmd[3][2] = (unsigned char) (   sys_adc & 0xff );

						f_cnt.ready = 0;

						break;

				// Temperaturwert auslesen
				
				case 7:
					
						sys_temperatur = mbc_owi_read_tempmess();

						sys_mbcmd[4][1] = (unsigned char) (  (sys_temperatur & 0xff00) >> 8);; 
						sys_mbcmd[4][2] = (unsigned char) (   sys_temperatur & 0xff );

						f_cnt.ready = 0;

						break;

				// Zwangsrueckmeldung an die CS2 wenn Direktanschluss alle 60s
				
				case 8:
					
						if (f_cs2.init)
						{
							f_cs2.count++;

							if (f_cs2.count == 3)
							{
								f_cs2.busy = 1;
								f_cs2.count = 0;
							}
						}

						f_cnt.ready = 0;

						break;

				default:

						f_cnt.ready = 0;

			}
		}


		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Rueckmelder auswerten und ggf. an CS2   	      		++++++
		//++++++ sowie auf dem s88-Bus melden							++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
				
		if ( f_sys.init ) 
		{
			// Hole Rueckmelder
	
			dec_pin_in = ~PIND;

    		// Modulnummer in s88-Nachricht an CS2 initialisieren

			msg_s88_can.data[3] = s88_cs2_nr;

			// Digitaler Filter fuer die einzelnen Eingaenge

			for (sys_index = 0; sys_index < 8; sys_index++)
			{
				if ( dec_pin_in & ( 0x01 << sys_index ) )
				{
					// Bei Rueckmelder = 1 erhoehe Zaehlregister wenn
					// Registerwert < Max-Wert
							
					if ( s88_pin[sys_index][0] < RM_HYST_MAX )
					{
						s88_pin[sys_index][0]++;
					}

					// Hysterese erreicht und vorher noch nicht 1?
					// Dann Aenderung auf CAN senden

					if ( s88_pin[sys_index][0] > RM_HYST_HIGH )
					{
						if ( ( s88_pin[sys_index][1] != 1 ) | f_cs2.busy )
						{
							s88_pin[sys_index][1] = 1;

							msg_s88_can.data[5] =  1;
							msg_s88_can.data[4] =  0;

							// Wenn Kommunikation mit der CS2 freigegeben dann 
							// Rueckmelder senden
					
							if ( f_cs2.init ) 
							{
								
								while(!mbc_mcp2515_send_message(&msg_s88_can));

							}

							// Signalisiere eine Statusaenderung fuer eine s88-Bus-Meldung

							dec_pin_change = 1;

							f_cs2.busy = 0;
						}
					}
				}
				else
				{
					// Bei Rueckmelder = 0 verringere Zaehlregister wenn
					// Registerwert > 0
							
					if ( s88_pin[sys_index][0] > 1 )
					{
						s88_pin[sys_index][0]--;
					}

					// Hysterese erreicht und vorher noch nicht 0?
					// Dann Aenderung auf CAN senden
							
					if ( s88_pin[sys_index][0] < RM_HYST_LOW )
					{
						if ( ( s88_pin[sys_index][1] != 0 ) | f_cs2.busy )
						{
							s88_pin[sys_index][1] = 0;

							msg_s88_can.data[5] =  0;
							msg_s88_can.data[4] =  1;

							// Wenn Kommunikation mit der CS2 freigegeben dann 
							// Rueckmelder senden
					
							if ( f_cs2.init ) 
							{
								
								while(!mbc_mcp2515_send_message(&msg_s88_can));

							}

							// Signalisiere eine Statusaenderung fuer eine s88-Bus-Meldung

							dec_pin_change = 1;

							f_cs2.busy = 0;
						}
					}
				}
			
				msg_s88_can.data[3]++;
			}

			// Versende s88-CAN-Nachricht wenn sich eine Aenderung eingestellt hat 
			// oder nach zehn Aufforderungen durch die mbc-Zentrale
				
			if ( ( f_s88.busy & dec_pin_change ) | ( f_s88.count == 10 ) ) 
			{	
				msg_s88.data[7] = dec_pin_in;
				
				mbc_mcp2515_send_message(&msg_s88);

				f_s88.count = 0;

				// Statusanzeige fuer Rueckmelder zuruecksetzen
			
				dec_pin_change = 0;
			}

			// Setze Flags zur Initialisierung der Rueckmeldung an die CS2 zurueck;
			
			f_cs2.busy = 0;

			f_s88.busy = 0;
		}		
		
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ CAN-Nachrichten empfangen ?							++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		if (mbc_mcp2515_check_message()) 
		{
			// Nachricht abrufen, falls vorhanden
			
			if (mbc_mcp2515_get_message(&msg))
			{
				// Teste, ob die CS2 eine Anforderung geschickt hat zur Meldung
				// von Stati oder Anmeldeinformationen
				// Voraussetzung ist, dass die Kommunikation initialisiert ist
				
				if ( f_cs2.init ) mbc_cs2_check(&msg);
				
				// Wenn das Kommando 0x0b lautet, dann handelt es sich um einen
				// Befehl für Magnetartikeldecoder
				// Es werden nur Kommandos akzeptiert, die keine Antwort sind

				if ( (msg.command == 0x0b) & (msg.response == 0x00) )
				{	
					// Steuerkommandos (0x18xx) von der Zentrale auswerten

					if ( msg.data[2] == 0x18 )
					{
						switch( msg.data[3] )
						{
							// Nachricht ggf. Ruecksetzbefehl für s88-Modul durch Zentrale?
							// Liegt vor, wenn bei Adresse 0x1800 das msg.data[4] == 0 ist
							// Nach 10 Reset-Signalen wird eine Zwangsaktualisierung durchgefuehrt
							// Rueckkanal ist 0x1800
							
							case 0x00:
					
										if ( msg.data[4] == 0 )
										{
											f_s88.busy = 1;

											f_s88.count++;
										}
										
										break;

							// Nachricht ggf. Adressbefehl von externem Programm?
							// Liegt vor, wenn Adresse 0x1801 ist
							
							case 0x01:
					
										if ( msg.data[4] == msg_s88.data[4] )
										{
											if ( msg.data[5] == msg_s88.data[5] ) 
											{
												if ( f_com.init )
												{										
													dec_base_addr     		= (unsigned int) ( msg.data[6]<<8 ); 
													dec_base_addr          |= ((unsigned int) ( msg.data[7] ));
													sys_mbcmd[5][1] 		= msg.data[6];
													sys_mbcmd[5][2] 		= msg.data[7];
												}
											}
										}
										
										break;

							// Nachricht ggf. Aufruf sich bei der MBC-Zentrale anzumelden?
							// Liegt vor, wenn Adresse 0x1810 ist
							// Rueckkanal ist 0x1811
							
							case 0x10:										

										// Wenn gesendete mbc-Modulnummer 0xffff
										// dann liegt ein Reset der Zentrale vor

										if (!f_sys.init) break;
										
										if ( msg.data[4] == 0xff ) 
										{
											if ( msg.data[5] == 0xff )
											{
												if ( msg.data[6] == 0xff )
												{
													if ( msg.data[7] == 0xff )
													{
														f_com.init  = 0;

														f_com.busy  = 0;

														f_com.ready = 0;

														f_com.count = 0;
													}
												}
											}
										}
										
										// Wenn Modul bereits angemeldet dann Ende

										if ( f_com.init ) break;
										
										// Wenn Datenbereich = Null dann Annahme, dass
										// Zentrale Anmeldung abfragt
										// Sollte die Meldung von einem anderen Modul kommen
										// dann ist meist bei der naechsten Meldung
										// Schluss da nur der Master die richtige
										// Seriennummernteile zurueckmeldet
										
										if ( msg.data[6] == 0 )
										{
											if ( msg.data[7] == 0 ) 
											{
												if ( f_com.count == 0 ) 
												{
													// Meldung passt zum Step? Dann weiter, ansonsten alles
													// auf Anfang
											
													f_com.count++;

													// CAN-Nachricht fuer Teilnummer 1 initialisieren
												
													msg_snr.data[5] = 0;
													msg_snr.data[6] = sys_sernum[6];
													msg_snr.data[7] = sys_sernum[5];

													f_com.busy = 1;
													
													mbc_mcp2515_send_message(&msg_snr);
											
													break;
												}
											}
										}
										
										// Rueckmeldung war Teilnummer 1? Dann weiter, ansonsten alles
										// auf Anfang									

										if ( msg.data[6] == sys_sernum[6] )
										{
											if ( msg.data[7] == sys_sernum[5] ) 
											{
												if ( f_com.count == 1)
												{
													// Rueckmeldung passt zum Step? Dann weiter, ansonsten alles
													// auf Anfang
									
													f_com.count++;

													// CAN-Nachricht fuer Teilnummer 2 initialisieren
												
													msg_snr.data[5] = 1;
													msg_snr.data[6] = sys_sernum[4];
													msg_snr.data[7] = sys_sernum[3];

													if ( f_com.busy ) mbc_mcp2515_send_message(&msg_snr);
												
													break;
												}
											}
										}

										// Rueckmeldung war Teilnummer 2? Dann weiter, ansonsten alles
										// auf Anfang

										if ( msg.data[6] == sys_sernum[4] )
										{
											if ( msg.data[7] == sys_sernum[3] ) 
											{
												if ( f_com.count == 2)
												{
													// Rueckmeldung passt zum Step? Dann weiter, ansonsten alles
													// auf Anfang
											
													f_com.count++;

													// CAN-Nachricht fuer Teilnummer 3 initialisieren
												
													msg_snr.data[5] = 2;
													msg_snr.data[6] = sys_sernum[2];
													msg_snr.data[7] = sys_sernum[1];

													if ( f_com.busy ) mbc_mcp2515_send_message(&msg_snr);
											
													break;
												}
											}
										}

										// Rueckmeldung war Teilnummer 3? Dann weiter, ansonsten alles
										// auf Anfang

										if ( msg.data[6] == sys_sernum[2] )
										{
											if ( msg.data[7] == sys_sernum[1] )
											{
												if ( f_com.count == 3 )
												{
													// Rueckmeldung passt zum Step? Dann weiter, ansonsten alles
													// auf Anfang
											
													f_com.count++;
				
													// mbc-Modulnummer in CAN-Nachrichten speichern
											
													msg_s88.data[4]    	= msg.data[4];
													msg_s88.data[5]    	= msg.data[5];
																													
													// CS2-Anmeldung als Steuergeraet initialisieren

													if ( !f_cs2.init )
													{
														mbc_cs2_init(msg.data[4],msg.data[5],ARTNUM_4,ARTNUM_3,ARTNUM_2,ARTNUM_1,&sys_sernum[0],dec_base_addr,s88_bus_nr,s88_modul_nr,s88_modul_teil,&sys_adc,&sys_temperatur);

														f_cs2.init   = 1;

														f_cs2.busy   = 1;

														f_cs2.ready  = 0;

														f_cs2.count  = 0;
													}
												
													// Flags setzen
												
													f_com.init = 1;

													f_com.busy = 0;
												
													break;
												}
											}
										}

										// Keine erfolgreiche Rueckmeldung durch Zentrale?
										// Dann setze erst mal alles auf Anfang

										f_com.count = 0;

										f_com.busy = 0;

										break;

							// Nachricht ggf. Aufruf die Moduldaten zu uebertragen?
							// Liegt vor, wenn Adresse 0x1812 ist
							// Rueckkanal ist 0x1813

							case 0x12:			
										// Moduldaten uebertragen an Extern
																				
										if ( msg.data[6] == msg_s88.data[4] )
										{
											if ( msg.data[7]  == msg_s88.data[5] ) 
											{
												if ( f_com.init )
												{
													for( sys_index_1 = 0; sys_index_1 < 6; sys_index_1++ )
													{
														for( sys_index_2 = 0; sys_index_2 < 4; sys_index_2++)
														{
															msg_mbcmd.data[sys_index_2+4] = sys_mbcmd[sys_index_1][sys_index_2];												
													
														}

														while(!mbc_mcp2515_send_message(&msg_mbcmd));
													}
												}
											}
										}

										break;

						}
					}
				}
			}
			else
			{	
				// Wenn zwar eine CAN-Nachricht vorliegt, diese aber nicht 
				// gueltig ist liegt eine Stoerung des CAN-Bus vor
				// Neustart initiieren

				while(1);
			}
		}
	}

	return (0);
}





