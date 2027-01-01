//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//* Schnittstelle S88 + Maerklin-Bus zum MBCAN-Bus und MM-Tracksignal		    *
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_s88can.c											*
//* Erstelldatum:		03.08.2010												*
//* Aenderungen:		01.01.2027						  						*
//*******************************************************************************
//* Hardwareversion:    mbc-interface											*
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>
#include "mbc_lib.h"


//*******************************************************************************
//*  Definitionsteil															*
//*******************************************************************************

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
//* Statusflags																    *
//*******************************************************************************

flag_t f_cs2;									// Kommunikation mit der CS2

//*******************************************************************************
//*  Definition Modultyp														*
//*  80 = mbc-80 Interface														*
//*  83 = mbc-83																*
//*  84 = mbc-84																*
//*  85 = mbc-85																*
//*  88 = mbc-88																*
//*******************************************************************************

#define MODTYP          0

//*******************************************************************************
//*  Definition Artikelnummer													*
//*******************************************************************************

#define ARTIKELNR   0x38303031ul


//*******************************************************************************
//*  TIMER0-Konstanten fuer das Timing des MM2-Signals							*
//*******************************************************************************
//*  Das Weichensignal (18 Bit) ist 1,87 ms lang.								*
//*  Bei einem Zaehlertakt der eingehenden Bits auf der COM-Leitung				*
//*  von 64 us ist die Zaehldifferenz zwischen Timer-INIT und gueltigem			*
//*  TIMER maximal 30, ansonsten handelt es sich um einen anderen Befehl.		*
//*  Es wird 35 gewaehlt, um Toleranzen zu erlauben.							*
//*	 Bei einem Ueberlauf des Zaehlers (Differenz > 45) werden alle				* 
//*	 Indexbits zurueckgesetzt. Dadurch wird der Befehl auf dem Track			*
//*  synchronisiert. Dies ist notwendig, da neben den Weichensignalen			*
//*  auch Loksignale in MM sowie das mfx- als auch DCC-Signale auf dem Gleis 	*
//*  liegen.																	*
//*******************************************************************************

#define CNTMAX 210								
#define CNTSIG 35

//*******************************************************************************
//* mbc-Modulstruktur															*
//*******************************************************************************

#define MAX_MBC_NR    20			// Maximale Anzahl von Modulen im System

typedef struct
{
	unsigned char used;				// Nummer vergeben
	unsigned char snr[6];    		// Seriennummer des mbc-Moduls

} mbc_t;

//*******************************************************************************
//*  UART-Konstanten															*
//*******************************************************************************
//*  Das Weichensignal wird mit 76800 Baud übertragen (38,4 kHz)				*
//*******************************************************************************

#define BAUD 76800UL      						// Baudrate

#define UBRR_VAL ((F_CPU+BAUD*8)/(BAUD*16)-1)	
#define BAUD_REAL (F_CPU/(16*(UBRR_VAL+1)))     // Reale Baudrate
#define BAUD_ERROR ((BAUD_REAL*1000)/BAUD) 		// Fehler in Promille
 
#if ((BAUD_ERROR<990) || (BAUD_ERROR>1010))
  #error Systematischer Fehler der Baudrate grösser 1% und damit zu hoch! 
#endif

//*******************************************************************************
//*  Volatile Variablen für INT0, INT1, RxD und TIMER0							*
//*******************************************************************************

volatile unsigned char modul 		= 1;	// S88-Modulnummer
volatile unsigned char modul_bit 	= 1;	// S88-Bitnummer im Modul
volatile unsigned char rm_modul[64];		// S88-Modularray
volatile unsigned char s88_reset 	= 0;	// Anforderung einer s88-Rueckmeldung
volatile unsigned long track 		= 0UL;	// gueltiger TRACK-Befehl
volatile unsigned char track_flag 	= 0;	// gueltiger TRACK-Befehl liegt vor
volatile unsigned long cmd 			= 0UL;	// TRACK-Teilbefehl in der Erfassung 
volatile unsigned long cmd_bit 		= 1UL;	// TRACK-Bitnummer
volatile unsigned char cmd_count 	= 0;	// TRACK-Teilbefehlszaehler
volatile unsigned long cmd_prev 	= 0UL;  // TRACK-Teilbefehl - erster Teil

//*******************************************************************************
//*  Interruptroutine INT0 fuer das LOAD-Signal vom S88-Bus						*
//*******************************************************************************

SIGNAL(SIG_INTERRUPT0)
{  	
	modul = 1;
   	modul_bit = 1;
   	
	if (rm_modul[modul]&modul_bit)
   	{	
		PORTD = PIND | 0x10;
   	}
   	else
   	{ 	
		PORTD = PIND & 0xef;
   	}
   	
   	modul_bit *= 2;

	s88_reset = 1;
}

//*******************************************************************************
//*  Interruptroutine INT1 fuer das SCK-Signal vom S88-Bus						*
//*******************************************************************************

SIGNAL(SIG_INTERRUPT1)
{  		
   	if (rm_modul[modul]&modul_bit)
   	{ 	
		PORTD = PIND | 0x10;
   	}
   	else
   	{ 	
		PORTD = PIND & 0xef;
   	}
   	
	if (modul_bit==128)
   	{   
		modul++;
   		modul_bit = 1;
	}
	else
	{	
		modul_bit*=2;
	}
}

//*******************************************************************************
//*  Interruptroutine RxD der UART												*
//*  Mit der UART wird das Tracksignal ausgewertet wenn eine MM-Zentrale  		*
//*  ueber den TRACK-Eingang angeschlossen ist.									*
//*******************************************************************************

SIGNAL(SIG_UART_RECV)
{  	
	static unsigned char rxd;

	// Hole Datum vom RxD-Buffer
	// Dadurch wird der RxD-Buffer wieder frei gegeben

	rxd = UDR;
		
	// Werte das empfangene Datum aus

	switch (rxd)
	{
		case 0:   	// 1-Bit empfangen
			  	  
					// Initiiere die Befehlslaengenmessung
					// wenn Neustart ueber Bitnummer angestossen				  

				  	if (cmd_bit == 0x1UL) TCNT0 = CNTMAX;
				  
				  	// Befehls-Indexregister an Bit-Stelle fuellen
					
					cmd |= cmd_bit;

					// Bitposition nach links schieben

			  	  	cmd_bit*=2UL;
				  
				  	break;

		case 63:  	// 0-Bit empfangen
			  	  
				  	// Initiiere die Befehlslaengenmessung
					// wenn Neustart ueber Bitnummer angestossen
				  
				  	if (cmd_bit == 0x1UL) TCNT0 = CNTMAX;

					// Bitposition nach links schieben
				  
				  	cmd_bit*=2UL;
				  
			  	  	break;
				  
		default:  	// Ungueltiges Zeichen, also ungueltige Kette
					// Setze alle Flags und Register zurueck und initiiere 
					// Neustart der Befehlslaengenmessung
			  	  	
					cmd_bit 	= 1UL; 
			  	  	cmd_count   = 0;
			  	  	cmd 		= 0UL;
				  	cmd_prev 	= 0UL;

			  	  	break;
	}

	// Nach 18 Bits ist eine gueltige Kette zum Auswerten bereit
	// Es wird immer ein Doppelkommando fuer einen Befehl uebertragen
	// Darum wird gestestet, ob Kommando 1 und Kommando 2 identisch sind.

	if ( (cmd_bit == 0x40000UL) )
	{
		// Teste, ob Bit 8 und 9 Null sind und das Timing eingehalten wird.
		// Bit 8 und 9 sind bei Weichenbefehlen immer Null

		if ( ( (TCNT0-CNTMAX) < CNTSIG ) & ( (cmd & 0x300UL) == 0x0UL ) )   
		{
			if (cmd_count == 0)
			{
				// Erster Teil eines Befehls erhalten?
				// Wenn ja, dann sichere Inhalt.
				
				cmd_prev = cmd;
				cmd_count++;
			}
			else
			{
				// Wenn nein, dann pruefe
				// ob erster und zweiter Teil des Befehls identisch sind.
				// Wenn ja, dann liegt ein gueltiger Befehl vor.
				
				if (cmd == cmd_prev)
				{
					track = cmd;
					track_flag = 1;
				}
			
				cmd_count = 0;
				cmd_prev = 0UL;
			}
				
		}

		// Setze Bit-Indexzaehler und Befehls-Indexregister zurueck

		cmd_bit = 1UL;
		cmd = 0UL;
	}
	
}

//*******************************************************************************
//*  Interruptroutine TIMER0 fuer die MM2-Weichensignalsynchronisierung			*
//*******************************************************************************

SIGNAL(SIG_OVERFLOW0)
{   
	// Bei Zeitueberschreitung waehrend der Befehlserkennung liegt ein
	// ungueltiger Befehlsframe vor. Dieser entsteht durch das Loksignal in MM2
	// dem mfx-Signal und dem DCC-Signal
	
	TCNT0 		= CNTMAX;
	cmd_bit 	= 1UL; 
	cmd_count   = 0;
	cmd 		= 0UL;
	cmd_prev 	= 0UL;
}

//*******************************************************************************
//*  Freie Modulnummer suchen													*
//*  mbcmod:	Moduldatenbank													*
//*  Rueckgabe: 0 = Maximalwert erreicht, sonst neue Nummer					    *
//*******************************************************************************

unsigned char mbc_mod_free (mbc_t *mbcmod)
{
	unsigned char index;

	for (index = 2; index<MAX_MBC_NR ;index++)
	{
		if (mbcmod[index].used == 0) break;
	}

	if (index == (MAX_MBC_NR-1)) return (0);

	return (index);
}

//*******************************************************************************
//*  Neuanmeldung eines bekannten Moduls z.B. nach Reset des Moduls				*
//*  max_nr:	Bislang vergebene Modulnummern									*
//*  mbcmod:	Moduldatenbank													*
//*	 sernum:	Hilfsspeicher fuer Modulseriennummer							*
//*  Rueckgabe: 0 = noch nicht verhanden, sonst bereits registrierte Nummer     *
//*******************************************************************************

unsigned long mbc_mod_comp (unsigned long max_nr,mbc_t *mbcmod, unsigned char *sernum)
{
	unsigned long index;

	for (index = 2; index<=max_nr ;index++)
	{
		if ( (mbcmod[index].snr[0] == sernum[0]) 
			&(mbcmod[index].snr[1] == sernum[1])
			&(mbcmod[index].snr[2] == sernum[2])
			&(mbcmod[index].snr[3] == sernum[3])
			&(mbcmod[index].snr[4] == sernum[4])
			&(mbcmod[index].snr[5] == sernum[5]) )
		
		return (index);
	}

	return (0);
}

//*******************************************************************************
//*  Hauptprogramm																*
//*******************************************************************************

int main (void)
{	
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Variable initialisieren									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	// Systemflags
	
	flag_t f_md;

	// Moduldatenbank

	mbc_t mbcmod[MAX_MBC_NR];
	
	// Datenstruktur fuer CAN-Message zum Schalten und Melden

	can_t msg;										// CAN-Nachricht empfangem
	can_t msg_s88;									// CAN-Nachricht s88-Reset
	can_t msg_track;								// CAN-Nachricht TRACK-to-CAN
	can_t msg_md;									// CAN-Nachricht Modulanmeldung
	can_t msg_mbcmd;								// CAN-Nachricht Moduldaten

	// Datenstruktur aus dem EEPROM

	eeprm_t para_ee;

	// Hilfsvariable fuer das System

	unsigned int    sys_index           = 0;		// Freie Indexvariable
	unsigned int    sys_hash        	= 0x0300UL;	// HASH-Wert fuer den CAN-Header
	unsigned int    sys_modul_nr		= 0UL;		// Zaehler fuer Module
	unsigned int    sys_modul_nr_help 	= 0UL;		// Zaehler fuer Module
	unsigned char   sys_sernum_help[6];				// Hilfszaehler fuer Modulanmeldung	
	unsigned char   sys_sernum[8]       = { 0,0,0,0,0,0,0,0 };	
	unsigned int    sys_vspg			= 0;
	unsigned int    sys_temp			= 0;
	unsigned char   sys_array[20]     = { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 };

	// Hilfsvariable fuer die TRACK-CAN-Umsetzung

	unsigned int 	track_addr      	= 0;		// Adresse des Empfangsdecoder
	unsigned char   track_direction 	= 0;		// Rechts oder Links
	unsigned char   track_current   	= 0;		// Strom an oder aus
	unsigned long   track_cmd       	= 0UL;		// TRACK-Befehl
	unsigned char   track_monoid	  	= 0;		// Nummer der Spule
	unsigned char   track_error     	= 0;		// Fehlerflag
	unsigned char   track_trit0     	= 0;		// TRIT0
	unsigned char   track_trit1     	= 0;		// TRIT1
	unsigned char   track_trit2     	= 0;		// TRIT2
	unsigned char   track_trit3     	= 0;		// TRIT3

	// Hilfsvariable fuer die s88_Rueckmeldung

	unsigned char   s88_bus_nr          = 0;
	unsigned char   s88_modul_nr        = 0;

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Decoderparameter aus dem EEPROM auslesen					++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	mbc_eeprom_read(&para_ee);

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Flags initialisieren										++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	f_md.init = 0;
	f_md.busy = 0;
	f_md.ready = 0;
	f_md.count = 0;

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Kommunikation ueber CAN-Bus initialisieren					++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	// Initialisiere S88-Message zum Reset der Module

	mbc_mcp2515_header_build(&msg_s88,0x00,0x0b,0x00,sys_hash,8);

	msg_s88.data[0] = 0x00;			// n.c.
	msg_s88.data[1] = 0x00;  		// n.c.
	msg_s88.data[2] = 0x18;   		// Befehlsadresse Privatbereich
	msg_s88.data[3] = 0x00;			// Befehlsadresse Nummer
	msg_s88.data[4] = 0x00;			// Wert	
	msg_s88.data[5] = 0x00;			// Wert
	msg_s88.data[6] = 0x00;			// Wert
	msg_s88.data[7] = 0x00;			// Wert

	// Initialisiere Modulanmeldenachricht

	mbc_mcp2515_header_build(&msg_md,0x00,0x0b,0x00,sys_hash,8);

	msg_md.data[0] = 0x00;			// n.c.
	msg_md.data[1] = 0x00;  		// n.c.
	msg_md.data[2] = 0x18;   		// Befehlsadresse Privatbereich
	msg_md.data[3] = 0x10;			// Befehlsadresse Nummer
	msg_md.data[4] = 0x00;			// Wert	
	msg_md.data[5] = 0x00;			// Wert
	msg_md.data[6] = 0x00;			// Wert
	msg_md.data[7] = 0x00;			// Wert

	// Initialisiere CAN-Nachricht zur Moduldatenuebertragung

	mbc_mcp2515_header_build(&msg_mbcmd,0x00,0x0b,0x00,sys_hash,8);

	msg_mbcmd.data[0] = 0x00;		// n.c.
	msg_mbcmd.data[1] = 0x00;  		// n.c.
	msg_mbcmd.data[2] = 0x18;   	// Befehlsadresse Privatbereich
	msg_mbcmd.data[3] = 0x13;		// Befehlsadresse Nummer
	msg_mbcmd.data[4] = 0x00;		// Wert	
	msg_mbcmd.data[5] = 0x00;		// Wert
	msg_mbcmd.data[6] = 0x00;		// Wert
	msg_mbcmd.data[7] = 0x00;		// Wert

	// Initialisiere Switch-Message wenn kein CAN-Bus sondern
	// das TRACK-Signal ausgewertet wird

	mbc_mcp2515_header_build(&msg_track,0x00,0x0b,0x00,sys_hash,6);

	msg_track.data[0] = 0x00;		// n.c.
	msg_track.data[1] = 0x00;  		// n.c.
	msg_track.data[2] = 0x30;   	// Befehlsadresse MM
	msg_track.data[3] = 0x00;		// Befehlsadresse MM
	msg_track.data[4] = 0x00;		// Wert	
	msg_track.data[5] = 0x00;		// Wert
	msg_track.data[6] = 0x00;		// n.c.
	msg_track.data[7] = 0x00;		// n.c.

	// Initialisiere CAN-Controller und setze ihn auf Normal-Mode
	// Aktiviere den Filter auf Schaltkommandos

	mbc_mcp2515_init(1);

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere Eventtimer									++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	mbc_counter_init (6);

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere die LED 										++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	// LED-Pins (PC0 und PC1) vorbereiten
	// PC0 und PC1 sind Ausgaenge
	// PC0 = Low
	// PC1 = Low

	DDRC = DDRC | 0x03;
	PORTC = PINC | 0x1;

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere die Datenpins fuer das s88-Interface 		++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	// DATA-Pin für den S88-Bus vorbereiten
	// PD4 ist Ausgang
	// PD4 = Low
	
	DDRD = DDRD | 0x10;
	PORTD = PIND & 0xef;

	// Freigabe INT0 für steigende Flanke vom LOAD-Pin des S88-Bus
	// Freigabe INT1 für fallende Flanke vom CLK-Pin des S88-Bus
	
	MCUCR |= ( (1 << ISC11) | (1 << ISC01) | (1 << ISC00)) ;
	GICR |=  ( (1 << INT0) | (1 << INT1));

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere s88-Bus-Nr							 		++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	s88_modul_nr = ( PINC & 0x30) >> 4;
	
	switch( s88_modul_nr )
	{
		case 0x0:
					s88_bus_nr = 0x41;

					break;
		case 0x1:
					s88_bus_nr = 0x42;

					break;
		case 0x2:
					s88_bus_nr = 0x43;

					break;
		case 0x3:
					s88_bus_nr = 0x44;

					break;
	}

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Initialisiere die TRACK-to-CAN-Schnittstelle 				++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	// Initialisiere UART zur Auswertung des TRACK-Signals

    UCSRB |= (1<<RXEN)|(1<<RXCIE);   	// UART RX und RX Interrupt einschalten
    UCSRC |= (1<<URSEL)|(1<<UCSZ0);  	// Asynchron 5N1 
 
    UBRRH = UBRR_VAL >> 8;
    UBRRL = UBRR_VAL & 0xFF;

	// Timer 0 konfigurieren fuer die Befehlslaengenmessung

  	TCCR0 = (1<<CS02) | (1<<CS00); 		// Prescaler 64
	TCNT0 = CNTMAX;
   	TIMSK |= (1<<TOIE0);				// Overflow Interrupt erlauben

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gebe globale Interrupts frei 								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++	

	sei();

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Reset aller externen Modulnummern						    ++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++	

	msg_md.data[4] = 0xff;
	msg_md.data[5] = 0xff;
	msg_md.data[6] = 0xff;
	msg_md.data[7] = 0xff;

	mbc_mcp2515_send_message(&msg_md);

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Reset aller MBC-Moduldaten    								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	for (sys_index = 0; sys_index < MAX_MBC_NR; sys_index++)
	{
		mbcmod[sys_index].used    = 0;
		mbcmod[sys_index].snr[0]  = 0;
		mbcmod[sys_index].snr[1]  = 0;
		mbcmod[sys_index].snr[2]  = 0;
		mbcmod[sys_index].snr[3]  = 0;
		mbcmod[sys_index].snr[4]  = 0;
		mbcmod[sys_index].snr[5]  = 0;
	}

	// Hole erste frei Modulnummer
	
	sys_modul_nr = mbc_mod_free(mbcmod);

	// CS2-Anmeldung als Steuergeraet initialisieren

	sys_vspg = 0x00bb * 2;
	sys_temp = 0x00aa;
	sys_sernum[1]=0x01;

	sys_array[17] = 0x01;
	
	f_cs2 = mbc_cs2_init(sys_array);

	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//++++++ Gehe in die Endlosschleife 								++++++
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	while (1)
	{ 
	
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Nach dem Load-Signal alle s88-Module auffordern,			++++++
		//++++++ Statusaenderungen zu melden 								++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		if (s88_reset)
		{
			// Sende s88-Abfragebefehl an die Module
			
			while(!mbc_mcp2515_send_message(&msg_s88));

			s88_reset = 0;

		}

		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ Auswerten des ueber RxD empfangenen Befehls				++++++
		//++++++ und Versenden ueber den CAN-Bus							++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		if (track_flag)
		{
			// Sichere empfangene TRACK-Nachricht

			track_cmd = track;

			// Gebe TRACK-Flag wieder frei

			track_flag = 0;

			// Initialisiere Hilfsvariablen

			track_error     = 0;
			track_addr      = 0;
			track_direction = (unsigned char) ( (track_cmd & 0x0fc00) >> 10 );
			track_current   = (unsigned char) ( (track_cmd & 0x30000) >> 16 );

			// Address-Trits auswerten

			track_trit0 = (unsigned char) (track_cmd & 0x00003);
			track_trit1 = (unsigned char) ((track_cmd & 0x0000c)>>2);
			track_trit2 = (unsigned char) ((track_cmd & 0x00030)>>4);
			track_trit3 = (unsigned char) ((track_cmd & 0x000c0)>>6);

			// Basisadresse des angesprochenen Decoders bestimmen

			switch (track_trit0)
			{
					case 1:		track_addr += 2;
								break;

					case 3:		track_addr += 1;
								break;
			}

			switch (track_trit1)
			{
					case 1:		track_addr += 6;
								break;

					case 3:		track_addr += 3;
								break;
			}

			switch (track_trit2)
			{
					case 1:		track_addr += 18;
								break;

					case 3:		track_addr += 9;
								break;
			}

			switch (track_trit3)
			{
					case 1:		track_addr += 54;
								break;

					case 3:		track_addr += 27;
								break;
			}
			
			track_addr = ( track_addr - 1 ) << 2;
			
			track_addr += 0x3000;

			// Bestimmung der Spulennummer fuer die Adresse

			switch (track_direction)
			{
				case 0x00: 	msg_track.data[4] = 0;
							track_monoid = 0; 
							break;

				case 0x03: 	msg_track.data[4] = 1;
							track_monoid = 0;
							break;

				case 0x0c: 	msg_track.data[4] = 0;
							track_monoid = 1;
							break;

				case 0x0f: 	msg_track.data[4] = 1;
							track_monoid = 1;
							break;

				case 0x30: 	msg_track.data[4] = 0;
							track_monoid = 2;
							break;

				case 0x33: 	msg_track.data[4] = 1;
							track_monoid = 2;
							break;

				case 0x3c: 	msg_track.data[4] = 0;
							track_monoid = 3;
							break;

				case 0x3f: 	msg_track.data[4] = 1;
							track_monoid = 3;
							break;

				default:    track_error = 1;
			}

			// Setze Basisadresse und Monoid-Nummer zusammen

			if (track_error == 0)
			{
				track_addr += track_monoid;
				msg_track.data[2] = (unsigned char) (track_addr >> 8);
				msg_track.data[3] = (unsigned char) (track_addr & 0xff);
			}

			// Bestimme, ob Strom ein oder ausgeschaltet werden soll

			switch (track_current)
			{
				case 3: 	msg_track.data[5] = 1;
							break;
				
				case 0: 	msg_track.data[5] = 0;
							break;

				default:    track_error = 1;
			}

			// Wenn keine Adress-, Daten- oder Formatsfehler vorliegen
			// sende Nachricht auf dem CAN-Bus

			if ( track_error == 0) 
			{
				
				mbc_mcp2515_send_message(&msg_track);

			}

		}

		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ TIMER-Event auswerten   									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

		if ( f_cnt.ready )
		{
			switch( f_cnt.count )
			{
				case 1: 
						// Neuanmeldung anfordern
						
						if ( !f_md.busy & !f_md.ready)
						{
							msg_md.data[4] = 0;
   	   						msg_md.data[5] = 0;
							msg_md.data[6] = 0;
   	   						msg_md.data[7] = 0;

         					mbc_mcp2515_send_message(&msg_md);

							f_md.busy = 1;
						}

						f_cnt.ready = 0;

						break;
				
				case 6:

						// Wenn Neuanmeldung gestartet aber nach 5s keine
						// erfolgreiche Initialisierung setze alles auf Anfang
						// Dies gilt auch wenn die Anmeldung zu langsam erfolgt ist
						
						if ( f_md.busy & (f_md.count!=4))
						{
							f_md.busy = 0;
								
							f_md.count = 0;
						}
						
						f_cnt.ready = 0;

						break;
			}
		}

		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//++++++ CAN-Nachricht empfangen?									++++++
		//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		
		if (mbc_mcp2515_check_message()) 
		{
			// Nachricht ausrufen
			
			if (mbc_mcp2515_get_message(&msg))
			{
				// Statusabfrage durch CS2 erhalten?
				
				f_cs2 = mbc_cs2_check(&msg);

				// SCHALT-Kommando erhalten?
				// Dann werte aus, ob es sich um internen Datenaustausch handelt
				
				if ( (msg.command == 0x0b) & (msg.response == 0x0) )
				{
					if ( msg.data[2] == 0x18 )
					{
						switch ( msg.data[3] )
						{
							case 0x00:			
										// Datum vom Rueckmeldemodul in das entsprechende Array schreiben
										// Es werden maximal 31 * 16 Rueckmeldekontakte verwaltet

										if ( ((msg.data[6] & 0xc0) >> 6) == s88_modul_nr)
										{
											rm_modul[msg.data[6] & 0x3f] = msg.data[7];
										}

										break;

							case 0x11: 
									
										// Anmeldeverfahren der mbc-Module an die mbc-Zentrale
										// Melde Teilseriennummer zurueck ueber CAN-Bus
										// Teste dabei, ob das Modul bereits mal angemeldet war
										// Dann vergebe wieder die alte Nummer
										
										if ( ( msg.data[4] == f_md.count ) & ( msg.data[4] < 3 ) )
										{
										
											// Sammle die gemeldete Seriennummer des Moduls
											
											if ( f_md.count < 3 )
											{
												sys_sernum_help[5 - (f_md.count * 2 + 1)] = msg.data[5];
												sys_sernum_help[4 - (f_md.count * 2 + 1)] = msg.data[6];
												sys_sernum_help[3 - (f_md.count * 2 + 1)] = msg.data[7];
											}
											
											// Initialisiere mbc-Modulnummer wenn der dritte Durchlauf 
											// bei der Anmeldung des Moduls erfolgt										
										
											if ( f_md.count == 2 )
											{	
												// Teste, ob Seriennummer schon mal gemeldet
												// Dann gab es einen Reset beim entsprechenden Modul
												
												sys_modul_nr_help = mbc_mod_comp (sys_modul_nr,mbcmod,sys_sernum_help);

												// Wenn 0 gemeldet, dann neues Modul und somit Zuordnung eines
												// freien Moduls in der Datenliste
												// Sonst wird die schon mal vergebene Modulnummer erneut gesendet
												
												if (sys_modul_nr_help == 0) sys_modul_nr_help = sys_modul_nr;
												
												msg_md.data[4] = sys_modul_nr_help;  
											}

											f_md.count++;
											
										}

										// Wenn 3x erfolgreich dann Modul angemeldet
										// Seriennummer speichern
										// Modulnummer erhoehen und Neuanmeldung zulassen

										if (f_md.count == 3) 
										{
						    				// Modulnummer als vergeben signieren
											
											mbcmod[sys_modul_nr_help].used = 1;

											// Hilsspeicher zur Seriennummer in Moduldatenbank speichern
											
											for( sys_index=0;sys_index<6;sys_index++)
											{
												mbcmod[sys_modul_nr_help].snr[sys_index] = sys_sernum_help[sys_index];
											}
											
											// Neue freie Modulnummer holen
											
											sys_modul_nr = mbc_mod_free(mbcmod);

											// Wenn Maximalzahl erreicht ist dann Neuanmeldung sperren
											
											if (sys_modul_nr == 0) f_md.ready = 1;

											// Setze Anmeldezaehler zurueck
											
											f_md.count = 0;

											// Setze Busy-Flag fuer Anmeldeprozess zurueck

											f_md.busy = 0;
										}

										msg_md.data[5] = msg.data[5];
										msg_md.data[6] = msg.data[6];
										msg_md.data[7] = msg.data[7];
											
										mbc_mcp2515_send_message(&msg_md);
						
     									break;
						}
					}
				}	
			}
		}
	}

	return (0);
}
