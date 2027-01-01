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
//*  Definition Parameterarray Decoder											*
//*  sys_array																    *
//*   0 = aktueller HIGH-Wert MM-Adresse										*
//*   1 = aktueller LOW-Wert  MM-Adresse										*
//*   2 = aktueller HIGH-Wert s88-Modulnummer									*
//*   3 = aktueller LOW-Wert  s88-Modulnummer									* 
//*   4 = s88-Teilmodul - / LOW / HIGH											*
//*   5 = SNR Byte 6															*
//*   6 = SNR Byte 5															*
//*   7 = SNR Byte 4															*
//*   8 = SNR Byte 3															*
//*   9 = SNR Byte 2															*
//*  10 = SNR Byte 1															*
//*  11 = aktueller HIGH-Wert Versorgungsspannung								*
//*  12 = aktueller LOW-Wert Versorgungsspannung								*
//*  13 = aktueller HIGH-Wert Stromaufnahme/Gleisstrom							*
//*  14 = aktueller LOW-Wert Stromaufnahme/Gleisstrom							*
//*  15 = aktueller HIGH-Wert Modultemperatur       							*
//*  16 = aktueller LOW-Wert Modultemperatur        							* 
//*  17 = mbc-Modulnummer														*
//*******************************************************************************



//*******************************************************************************
//*  Definition Modultyp														*
//*  0 = Interface																*
//*  1 = mbc-83																	*
//*  2 = mbc-84																	*
//*  3 = mbc-85																	*
//*  4 = mbc-88																	*
//*******************************************************************************

#define MODTYP          2

//*******************************************************************************
//*  Definition I2C-Adressen zur Adressierung des ATMEL-I2C-Ersatz				*
//*******************************************************************************

#define I2CADR   		7
#define I2CS88   		0

//*******************************************************************************
//*  Datenstruktur fuer CAN-Message												*
//*******************************************************************************

can_t msg;							// CAN-Struktur Empfangsnachricht
can_t msg_s88;						// CAN-Struktur s88_Rueckmeldung mbc-Zentrale
can_t msg_rm;						// CAN-Struktur Schaltzustandrueckmeldung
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
	flag_t f_cs2;									// Kommunikation mit der CS2
	flag_t f_cs2_rm;								// Kommunikation mit der CS2
	flag_t f_com;									// Kommunikation mit der MBC-Zentrale
	flag_t f_s88;									// Rueckmeldung fuer s88-Bus

	// Hilfsvariable Allgemein

	unsigned char   sys_index			= 0;		// Zaehlregister

	// Hilfsvariable System

	unsigned int    sys_hash         	= 0x0300;	// Hash-Wert fuer die CAN-Kommunikation
	unsigned char   sys_i2c_initial		= 0xff; 	// Initialwert fuer I2C-Busbausteine
	unsigned int    sys_vspg          	= 0;		// Versorgungsspannung
	unsigned int    sys_astr            = 0;        // Stromverbrauch
	unsigned int    sys_temp	 	    = 0;		// Temperatur des Moduls
	unsigned char   sys_sernum[8];					// Seriennummer
	unsigned char   sys_array[20]     = { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 };
	 
	// Hilfsvariable fuer Schaltdecoder

	unsigned int 	dec_base_addr    	= 0;		// Basisadresse des Decoders
	unsigned int 	dec_addr         	= 0;		// Adresse des Decoderausgangs
	unsigned char 	dec_current		 	= 0;		// Stromkommando an/aus
	unsigned char   dec_is_on        	= 0;		// Spulenstrom eingeschaltet
	unsigned char   dec_change       	= 0;		// Spulenstellung wurde geaendert
	unsigned char 	dec_direction    	= 0;		// Index Rot/Gruen fuer dec_relay 
	unsigned char   dec_contact      	= 0;		// Index Spulennummer fuer dec_relay
	unsigned char   dec_relay_nr    	= 0;		// Hardwareausgang zum Schalten
	unsigned char 	dec_relay_in    	= 0;		// IST-Spulenstellung gesamt
	unsigned char 	dec_relay_change	= 0;		// Anzeige Spulenstellung geaendert
	unsigned char   dec_relay_status    = 0;		// geaenderte Spulenstellung
	unsigned char   dec_relay_actual[4];			// IST-Weichenstellungsspeicher
	unsigned char   dec_relay_memory[4];	 		// SOLL-Weichenstellungsspeicher
	
	// Hardwarepin des Decoderausgangs

	unsigned char   dec_relay[4][2] 	= 	{ {128,64},{32,16},{8,4},{2,1} };
	
	// Hilfsvariable fuer Rueckmeldeeinheit

	unsigned char   s88_modul_teil 	 = 0;		// s88-Teilmodulnummer high/low
	unsigned char   s88_modul_nr 	 = 0;		// s88-Modulnummer
	unsigned char	s88_bus_nr       = 0;		// s88-Rueckmeldenummer 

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

	// Rueckmeldung mit der CS2-Zentrale
	
	f_cs2_rm.init  = 0;
	f_cs2_rm.busy  = 0;
	f_cs2_rm.ready = 0;
	f_cs2_rm.count = 0;

	// Rueckmeldung fuer Spulenstellung auf s88-Bus

	f_s88.init  = 0;
	f_s88.busy  = 0;
	f_s88.ready = 0;
	f_s88.count = 0;

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisierung der CAN-Kommunikation					++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	// CAN-Nachricht fuer die S88-Rueckmeldung formatieren an mbc-Zentrale
	
	mbc_mcp2515_header_build(&msg_s88,0x00,0x0b,0x00,sys_hash,8);

	msg_s88.data[0] = 0x00;			// n.c.
	msg_s88.data[1] = 0x00;  		// n.c.
	msg_s88.data[2] = 0x18;   		// Befehlsadresse Privatbereich
	msg_s88.data[3] = 0x00;			// Befehlsadresse Nummer
	msg_s88.data[4] = 0x00;			// Wert	
	msg_s88.data[5] = 0x00;			// Wert
	msg_s88.data[6] = 0x00;			// Wert
	msg_s88.data[7] = 0x00;			// Wert

	// CAN-Nachricht fuer die Seriennummer formatieren an mbc-Zentrale
	
	mbc_mcp2515_header_build(&msg_snr,0x00,0x0b,0x00,sys_hash,8);

	msg_snr.data[0] = 0x00;			// n.c.
	msg_snr.data[1] = 0x00;  		// n.c.
	msg_snr.data[2] = 0x18;   		// Befehlsadresse Privatbereich
	msg_snr.data[3] = 0x11;			// Befehlsadresse Nummer
	msg_snr.data[4] = 0x00;			// Wert	
	msg_snr.data[5] = 0x00;			// Wert
	msg_snr.data[6] = 0x00;			// Wert
	msg_snr.data[7] = 0x00;			// Wert

	// CAN-Nachricht zur Moduldatenuebertragung
		
	mbc_mcp2515_header_build(&msg_mbcmd,0x00,0x0b,0x00,sys_hash,8);

	msg_mbcmd.data[0] = 0x00;		// n.c.
	msg_mbcmd.data[1] = 0x00;  		// n.c.
	msg_mbcmd.data[2] = 0x18;   	// Befehlsadresse Privatbereich
	msg_mbcmd.data[3] = 0x13;		// Befehlsadresse Nummer
	msg_mbcmd.data[4] = 0x00;		// Wert	
	msg_mbcmd.data[5] = 0x00;		// Wert
	msg_mbcmd.data[6] = 0x00;		// Wert
	msg_mbcmd.data[7] = 0x00;		// Wert

	// CAN-Nachricht fuer die Rueckmeldung der Spulenstellung 
	// an die GUI der CS2 formatieren
	
	mbc_mcp2515_header_build(&msg_rm,0x00,0x0b,0x00,sys_hash,6);

	msg_rm.data[0] = 0x00;			// n.c.
	msg_rm.data[1] = 0x00;  		// n.c.
	msg_rm.data[2] = 0x00;   		// Befehlsadresse MM
	msg_rm.data[3] = 0x00;			// Befehlsadresse MM
	msg_rm.data[4] = 0x00;			// Wert	
	msg_rm.data[5] = 0x00;			// Wert
	msg_rm.data[6] = 0x00;			// n.c.
	msg_rm.data[7] = 0x00;			// n.c.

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

	// Port ist 8-Bit-Ausgang fuer Relaisansteuerung 
	 
	DDRD = 0xff;

	PORTD = 0x00;

 	// Globale Interrupts freigeben

	sei(); 

	// Initialisiere den Timer 1 auf 500 ms 
	
	mbc_counter_init(10); 

	// Initialisiere den I2C-Bus auf 100 kHz
	
	mbc_i2c_init(100);
	
	// Bereite I2C-Busbausteine als Input vor

	mbc_i2c_8574(0,&sys_i2c_initial,I2CS88,0);
	mbc_i2c_8574(0,&sys_i2c_initial,I2CADR,0);
	
	// Initialisiere den CAN-Controller mit Filter
	
	mbc_mcp2515_init(1); 

	// Initialisiere den ADC

	mbc_adc_init(); 
	
	// Initialisiere den 1-Wire und lese Seriennummer aus
	
	mbc_owi_init(sys_sernum);

	sys_array[5]  = sys_sernum[6];
	sys_array[6]  = sys_sernum[5];
	sys_array[7]  = sys_sernum[4];
	sys_array[8]  = sys_sernum[3];
	sys_array[9]  = sys_sernum[2];
	sys_array[10] = sys_sernum[1];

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

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Adressenvergabe										++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	// Programmiermodus, wenn Taste gedrueckt oder keine Base-Addr vorhanden
	// Liegt vor wenn Decoder neu programmiert wurde

	if ( ( PINC & 0x04 ) | (dec_base_addr == 0xffff) | (dec_base_addr == 0x0000) )
	{  
		dec_base_addr = 0;
		
		// Signalisiere mit blinkender orangener LED, dass Adresse
		// fehlt und der PROG-Modus aktiviert ist
		// Gebe außerdem eine Meldung auf dem LCD-Display aus

		mbc_led_toggle_on(ORANGE,AUS,AUS);
		
		// Wenn über Taste in Prog-Modus
		// Warte bis Taste wieder losgelassen wurde

		while ( PINC & 0x04 );
	}
	else 
	{
		f_sys.ready = 1;
	}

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
		
		// Beruhige den Watchdog, es sei denn eine Spule ist gerade aktiv
		
		if ( !dec_is_on & f_sys.init ) 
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

						sys_vspg = mbc_adc_read_vspg();
						
						sys_astr = 0x2f;

						sys_array[11] = (unsigned char) (  (sys_vspg & 0xff00) >> 8); 
						sys_array[12] = (unsigned char) (   sys_vspg & 0xff );

						sys_array[13] = (unsigned char) (  (sys_astr & 0xff00) >> 8); 
						sys_array[14] = (unsigned char) (   sys_astr & 0xff );

						f_cnt.ready = 0;

						break;

				// Temperaturwert auslesen
				
				case 7:
					
						sys_temp = mbc_owi_read_tempmess();

						sys_array[15] = (unsigned char) (  (sys_temp & 0xff00) >> 8);; 
						sys_array[16] = (unsigned char) (   sys_temp & 0xff );

						f_cnt.ready = 0;

						break;

				// Zwangsrueckmeldung an die CS2 wenn Direktanschluss alle 60s
				
				case 8:
					
						if (f_cs2_rm.init)
						{
							f_cs2_rm.count++;

							if (f_cs2_rm.count == 3)
							{
								f_cs2_rm.busy = 1;
								f_cs2_rm.count = 0;
							}
						}

						f_cnt.ready = 0;

						break;

				default:

						f_cnt.ready = 0;

			}
		}


		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Spulenstellung auswerten und ggf. an Zentrale      	++++++
		//++++++ sowie auf dem s88-Bus melden							++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
				
		if ( !dec_is_on & f_sys.init ) 
		{
			// Statusanzeige fuer Spulenstellung zuruecksetzen
			
			dec_relay_status = 0;
			dec_relay_change = 0;

			// Hole Spulenstellung
	
			mbc_i2c_8574(0,&dec_relay_in,I2CS88,1);

			// Bereite Schaltstellung fuer weitere Betrachtung auf
							
			for ( sys_index=0; sys_index<4; sys_index++ ) 
			{	
				// Wenn Aenderung nach Schaltbefehl setze Memory auf 0
				
				if ( dec_change & ( dec_contact == sys_index ) ) 
				{
					dec_relay_memory[sys_index] = 0;
					dec_change 					= 0;
				}
								
				// s88-Wert zerlegen nach Relais
				
				dec_relay_actual[sys_index] = ( ( dec_relay_in & ( 0x03 << (sys_index * 2) ) ) >> (sys_index * 2) );
			}
				
			// Pruefe ob sich eine Spulenstellung geaendert hat und bereite 
			// Meldung an die Zentrale vor
			// Die Meldung wird dann zweimal gesendet. Einmal auf dem s88-Bus und einmal direkt

			for ( sys_index=0; sys_index<4; sys_index++ )
			{
				if ( (dec_relay_memory[sys_index] != dec_relay_actual[sys_index]) | f_cs2_rm.busy )
				{
					// Decoderadresse initialisieren

					dec_base_addr+=sys_index;
					
					msg_rm.data[2] 				= (unsigned char) (( (dec_base_addr) & 0xff00) >> 8);
					msg_rm.data[3] 				= (unsigned char) (  (dec_base_addr) & 0xff );

					dec_base_addr-=sys_index;
						
					dec_relay_status 			= dec_relay_actual[sys_index];
						
					dec_relay_memory[sys_index]	= dec_relay_actual[sys_index];

					switch (dec_relay_status)
					{
						case 1:
								// Stellung GRUEN/Gerade
								
								msg_rm.data[4]   = 1;
								msg_rm.data[5]   = 1;
								dec_relay_change = 1;

								break;
						case 2:
								// Stellung ROT/Abbiegen
								
								msg_rm.data[4]   = 0;
								msg_rm.data[5]   = 1;
								dec_relay_change = 1;

								break;
						default:
								dec_relay_change = 0;
					}

					// Spulenstellung auf CAN-Bus an die GUI des CS2 senden wenn Aenderung vorliegt
					// und die Kommunikation mit der CS2 freigegeben ist
					
					if ( dec_relay_change & f_cs2_rm.init )
					{			
						// Spule virtuell ein
				
						while(!mbc_mcp2515_send_message(&msg_rm));

						wdt_reset();
								
						msg_rm.data[5] = 0;

						_delay_ms(200);

						// Spule virtuell aus

						while(!mbc_mcp2515_send_message(&msg_rm));

					}
				}
			}

			// Versende s88-CAN-Nachricht wenn sich eine Aenderung eingestellt hat 
			// oder nach zehn Aufforderungen durch die mbc-Zentrale
				
			if ( ( f_s88.busy & dec_relay_change ) | ( f_s88.count == 10 ) ) 
			{	
				msg_s88.data[7] = dec_relay_in;
				
				mbc_mcp2515_send_message(&msg_s88);

				f_s88.count = 0;
			}

			// Setze Flags zur Initialisierung der Spulenstellung an die CS2 zurueck;
			
			f_cs2_rm.busy = 0;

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
				
				if (f_cs2.ready)
				{				
					f_cs2 = mbc_cs2_check(&msg);

					if (f_cs2.init) 
					{
						f_cs2_rm.init = 1;
						f_cs2_rm.busy = 1;
					}
				}
				else
				{				
					f_cs2 = mbc_cs2_check(&msg);
				}

				// Wenn das Kommando 0x0b lautet, dann handelt es sich um einen
				// Befehl für Magnetartikeldecoder
				// Es werden nur Kommandos akzeptiert, die keine Antwort sind

				if ( (msg.command == 0x0b) & (msg.response == 0x00) )
				{	
					dec_addr     		= (unsigned int) ( msg.data[2]<<8 ); 
					dec_addr            |= ((unsigned int) ( msg.data[3] ));
					dec_direction		= msg.data[4];
					dec_current 		= msg.data[5];

					// Wenn Decoder noch nicht initialisiert, dann teste, ob dec_addr zu 
					// MM-Decodern passt und sichere die Decoderadresse

					if ( f_sys.init == 0 )
					{
						if ( dec_addr>=0x3000 )
						{
							if ( dec_addr<=0x33ff )
							{	
								dec_base_addr = dec_addr;

								// Schreibe Base-Addr und Decodertyp in das EEPROM

								para_ee.dec_base_addr = dec_base_addr;
					
								mbc_eeprom_write(&para_ee);
							
								// Signalisiere mit blinkender gruener LED, dass 
								// Adressierung erfolgreich war, warte 4 s und 
								// schalte dann die LED auf konstantes Leuchten in gruen
						
								mbc_led_toggle_on(GRUEN,AUS,AUS);

								_delay_ms (4000);
	
								mbc_led_toggle_off(GRUEN);

								// Zeige an, dass Adresse erkannt wurde

								f_sys.ready = 1;
							}
						}
					}
					else
					{
						// Einschaltkommando gegeben fuer gueltige Decoderadresse
				
						if ( dec_addr >= dec_base_addr )
						{
							if ( dec_addr <= ( dec_base_addr+3 ) ) 
							{	 
								dec_contact = (unsigned char) (dec_addr - dec_base_addr); 								
						
								dec_relay_nr = dec_relay[dec_contact][dec_direction];
						
								if ( dec_current )
								{	
									// Magnetartikel ein

									PORTD = dec_relay_nr;

									LED(ORANGE);

									// Setze Spule-An-Flag
							
									dec_is_on = 1;

									// Loesche Spulenaenderungsflag
							
									dec_change = 0;

									// Beruhige Watchdag und starte somit die Ueberwachung
									// des Ruecksetzbefehls durch die Zentrale
							
									wdt_reset();
								}
								else
								{
									// Magnetartikel aus

									PORTD = 0x00;

									LED(GRUEN);

									// Setze Spulenaenderungsflag
							
									dec_change = 1;
							
									// Loesche Spule-An-Flag
							
									dec_is_on = 0;
								}
							}
						}
					}		
					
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
										
										if ( msg.data[5] == 0 )
										{
											if ( msg.data[6] == 0 ) 
											{
												if ( msg.data[7] == 0 ) 
												{	
													if ( f_com.count == 0 ) 
													{
														// Meldung passt zum Step? Dann weiter, 
														// ansonsten alles auf Anfang
											
														f_com.count++;

														// CAN-Nachricht fuer Teilnummer 1 
														// initialisieren
												
														msg_snr.data[4] = 0;
														msg_snr.data[5] = sys_array[5];
														msg_snr.data[6] = sys_array[6];
														msg_snr.data[7] = sys_array[7];

														f_com.busy = 1;
													
														mbc_mcp2515_send_message(&msg_snr);

														break;
													}
												}
											}
										}
										
										// Rueckmeldung war Teilnummer 1? Dann weiter, ansonsten alles
										// auf Anfang									

										if ( msg.data[5] == sys_array[5] )
										{
											if ( msg.data[6] == sys_array[6] ) 
											{
												if ( msg.data[7] == sys_array[7] ) 
												{
													if ( f_com.count == 1)
													{
														// Rueckmeldung passt zum Step? Dann weiter, ansonsten alles
														// auf Anfang
									
														f_com.count++;

														// CAN-Nachricht fuer Teilnummer 2 initialisieren
												
														msg_snr.data[4] = 1;
														msg_snr.data[5] = sys_array[8];
														msg_snr.data[6] = sys_array[9];
														msg_snr.data[7] = sys_array[10];

														if ( f_com.busy ) 
														{
															mbc_mcp2515_send_message(&msg_snr);
														}

														break;
													}
												}
											}
										}

										// Rueckmeldung war Teilnummer 2? Dann weiter, ansonsten alles
										// auf Anfang

										if ( msg.data[5] == sys_array[8] )
										{
											if ( msg.data[6] == sys_array[9] ) 
											{
												if ( msg.data[7] == sys_array[10] ) 
												{
													if ( f_com.count == 2)
													{
														// Rueckmeldung passt zum Step? Dann weiter, ansonsten alles
														// auf Anfang
											
														f_com.count++;

														// CAN-Nachricht fuer Teilnummer 3 initialisieren
												
														msg_snr.data[4] = 2;
														msg_snr.data[5] = 0x6d;
														msg_snr.data[6] = 0x30 + ArtNum4;
														msg_snr.data[7] = 0x30 + ArtNum3;

														if ( f_com.busy ) 
														{
															mbc_mcp2515_send_message(&msg_snr);
														}
											
														break;
													}
												}
											}
										}

										// Rueckmeldung war Teilnummer 3? Dann weiter, ansonsten alles
										// auf Anfang

										if ( msg.data[5] == 0x6d )
										{
											if ( msg.data[6] == ( 0x30 + ArtNum4 ) ) 
											{
												if ( msg.data[7] == ( 0x30 + ArtNum3 ) ) 
												{
													if ( f_com.count == 3)
													{
																	
														// CS2-Anmeldung initialisieren
													
														sys_array[17]       = msg.data[4];
													
														f_cs2 = mbc_cs2_init(sys_array);
												
														// Flags setzen
												
														f_com.init = 1;

														f_com.busy = 0;
														
														// Rueckmeldung passt zum Step? Dann weiter, ansonsten alles
														// auf Anfang
											
														f_com.count++;

														// CAN-Nachricht fuer Teilnummer 4 initialisieren
												
														msg_snr.data[4] = 2;
														msg_snr.data[5] = 0x6d;
														msg_snr.data[6] = 0x30 + ArtNum4;
														msg_snr.data[7] = 0x30 + ArtNum3;

														if ( f_com.busy ) 
														{
															mbc_mcp2515_send_message(&msg_snr);
														}
											
														break;
													}
												}
											}
										}

										// Keine erfolgreiche Rueckmeldung durch Zentrale?
										// Dann setze erst mal alles auf Anfang

										f_com.count = 0;

										f_com.busy = 0;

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





