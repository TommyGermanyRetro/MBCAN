//*******************************************************************************
//* TRACK-Funktionen															*
//* fuer Gleis-Interface mit ATMega644P-Controller fuer MBCAN	   				*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_gleis.c											    *
//* Erstelldatum:		22.12.2013												*
//* Aenderungen:		---								  						*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_gleis.h"
#include "mbc_cu.h"
#include <util/atomic.h>

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ interne	Variablen															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//*  TIMER1-Konstanten fuer das Timing des MM2-Signals							*
//*******************************************************************************
//*  Das Magnetsignal (18 Bit) ist 1,87 ms lang, das bei Loks 3,74 ms.			*
//*  Bei einem Zaehlertakt der eingehenden Bits auf der COM-Leitung				*
//*  von 64 us ist die Zaehldifferenz zwischen Timer-INIT und gueltigem			*
//*  TIMER maximal 30 beiMagnetartikeln resp. 60 bei Loks.						*
//*  Es wird bei Magnetartikeln 35 und Loks 70 gewaehlt, um Toleranzen zu		*
//*  erlauben.																	*
//*	 Bei einem Ueberlauf des Zaehlers (Differenz > 45/90) werden alle			*
//*	 Indexbits zurueckgesetzt. Dadurch wird der Befehl auf dem Track			*
//*  synchronisiert. Dies ist notwendig, da neben den Magnetartikel- und		*
//*  Loksignalen in MM auch mfx- und DCC-Signale auf dem Gleis liegen können. 	*
//*******************************************************************************

#define CNTMAX (65535 - 90)
#define CNTSIGLOK 70
#define CNTSIGMAGNET 35

//*******************************************************************************
//*  Struktur fuer INFRA/TRACK-Funktion											*
//*******************************************************************************

infra_t infra;

//*******************************************************************************
//* Definition der CAN-Nachrichten											    *
//*******************************************************************************

// {PRIO,CAN_ID,HASH_H,HASH_L,DLC,D0,D1,D2,D3,D4,D5,D6,D7}

uint8_t msg_speed[13] = {0x00,0x08,0x03,0x00,0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
uint8_t msg_dir[13]   = {0x00,0x0a,0x03,0x00,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
uint8_t msg_fx[13]    = {0x00,0x0c,0x03,0x00,0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};

//===============================================================================
//= Signalerfassung															    =
//===============================================================================

// Signalbuffer

#define B_CMD				200				// Signale im Buffer

volatile uint8_t  cmd_b_level[B_CMD+1];		// Signallevel
volatile uint16_t cmd_b_length[B_CMD+1];	// Signallaenge
volatile uint8_t  cmd_nr = 0;				// Signalzaehler

// Indizes fuer die Signalerkennung

#define MAGNET				1
#define LOK					2
#define TRI0PART1			1
#define TRI0PART2			2
#define TRI1PART1			3
#define TRI1PART2			4
#define TRIEND              5
#define TRI0				1
#define TRI1				2
#define TRIN0				0x00
#define TRIN1				0x11
#define TRINZ				0x01

// PIN fuer die Signalerkennung definieren, entspricht dem PIN von INT0
// Definition von PIN erfolgt in der Datei mbc_def.h

#define GLEIS       TRACKPORT,TRACKPIN		// TRACK-Signal
#define GLEISINTPIN (1<<TRACKPIN)

uint8_t infra_is_present = 0;

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ interne Funktionen													        +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von internen Funktionen										    =
//===============================================================================

//*******************************************************************************
//*  Interruptroutine INT0														*
//*  Mit INT0 wird das Tracksignal ausgewertet wenn eine MM-Zentrale  		    *
//*  ueber den TRACK-Eingang angeschlossen ist.									*
//*******************************************************************************

SIGNAL(INT0_vect)
{
	static uint8_t cmd_p_write = 0;
	uint16_t length = TCNT1;
	static uint8_t level = 0xff;
	
	// Setze Timer1 zurueck
	
	TCNT1 = 0UL;
	
	// Sichere Pegel und Laenge im Signalbuffer
	
	cmd_b_level[cmd_p_write] = level;
	cmd_b_length[cmd_p_write] = length;
		
	// erhoehe Pointer auf Signalbuffer
	// Beim Erreichen des Maximums setze Pointer auf Null 	
		
	cmd_p_write++;
	
	if (cmd_p_write == B_CMD ) cmd_p_write = 0;

	// Erhoehe Signalzaehler 

	cmd_nr++;
	
	// Stelle Flanke des Interrupts um
	
	if (level)
	{
		// Steigende Flanke
		
		EICRA = (1<<ISC01) | (1<<ISC00);
		level = 0;
	}
	else
	{
		// Fallende Flanke
		
		EICRA = (1<<ISC01);
		level = 0xff;
	}
}

//*******************************************************************************
//*  Interruptroutine TIMER0 fuer die MM2-Weichensignalsynchronisierung			*
//*******************************************************************************

SIGNAL(TIMER1_OVF_vect)
{   
	// Bei Zeitueberschreitung waehrend der Befehlserkennung liegt ein
	// ungueltiger Befehlsframe vor. Dieser entsteht durch das Loksignal in MM2
	// dem mfx-Signal und dem DCC-Signal
	
	TCNT1 		= 1000UL;
}

//*******************************************************************************
//* Automat fuer die Magnetartikelbefehlserkennung							    *
//* cmd_level:		PIN-Level HIGH/LOW											*
//* cmd_value:		Zeitdauer des anstehenden Levels							*
//* cmd_befehl:     Befehlsspeicher fuer die Magnetartikeldaten					*
//*******************************************************************************

uint8_t mbc_automat_magnet (uint8_t cmd_level, uint8_t cmd_value, uint32_t *cmd_befehl)
{
	static uint8_t	 cmd_step		= 0;	// Bitzaehler
	static uint8_t	 cmd_trinaer	= 0;	// Trinaerart
	static uint32_t  cmd 			= 0UL;	// Teilbefehl in der Erfassung
	static uint32_t  cmd_bit 		= 1UL;	// Bitnummer im Teilbefehl
	static uint8_t   cmd_count		= 0;	// Teilbefehlszaehler
	static uint32_t  cmd_prev 		= 0UL;	// Befehl - erster Teil
	uint8_t			 cmd_flag       = 0;	// Befehl komplett
	uint8_t			 cmd_error		= 0;	// Signalfehler

	// Trit-Ende erreicht? Dann setze Trinaer-Ende-Flag

	if ( (cmd_bit == 0x20000UL) & (cmd_step == 3) )
	{
		cmd_value = TRIEND;
	}

	// Gueltiges Signal erhalten? Dann gehe in die Automaten

	if ( cmd_value > 0 )
	{
		// Automat fuer Befehlserkennung auswerten
	
		switch ( cmd_step )
		{
			case 0:
					// Teste auf den ersten Teil des TRITs, Part 1
		
					if (cmd_value == TRI0PART1)
					{
						// Erster Teil, Part 1 entspricht TRINAER0
				
						cmd_trinaer = TRI0;
						cmd_step++;
			
					}
					else if (cmd_value == TRI1PART1)
					{
						// Erster Teil, Part 1 entspricht TRINAER1
			
						cmd_trinaer = TRI1;
						cmd_step++;
					}
					else
					{
						// Impulslaenge entspricht nicht Automatenstand. Setze alles zurueck
			
						cmd_error = 1;
					}
			break;

			case 1:
			
					// Teste auf den ersten Teil des TRITs, Part 2
		
					if ( (cmd_value == TRI0PART2) & (cmd_trinaer == TRI0) )
					{
						// Erster Teil, Part 2  entspricht TRINAER0
			
						cmd_step++;
						cmd_bit*=2UL;
					}
					else if ( (cmd_value == TRI1PART2) & (cmd_trinaer == TRI1) )
					{
						// Erster Teil, Part 2 entspricht TRINAER1
			
						cmd_step++;
						cmd = cmd | cmd_bit;
						cmd_bit*=2UL;
					}
					else
					{
						// Impulslaenge entspricht nicht Automatenstand. Setze alles zurueck
			
						cmd_error = 1;
					}
			break;

			case 2:
					// Teste auf den zweiten Teil des TRITs, Part 1
					// Da es sich um eine trinaere Uebertragung handelt kann es sein,
					// dass die zunaechst nach Part 1 identifizierte Trinaer-Art
					// sich aendert, also nicht 11 sondern 10 ist, dem Z-Zustand
					// Dann setze die Trinaer-Art fuer den zweiten Teil des Trits auf TRINAER0
		
					if ( (cmd_value == TRI0PART1) & (cmd_trinaer == TRI0) )
					{
						// Zweiter Teil, Part 1 entspricht TRINAER0
			
						cmd_step++;
					}
					else if ( (cmd_value == TRI1PART1) & (cmd_trinaer == TRI1) )
					{
						// Zweiter Teil, Part 1 entspricht TRINAER1
			
						cmd_step++;
					}
					else if ( (cmd_value == TRI0PART1) & (cmd_trinaer == TRI1) )
					{
						// Zweiter Teil, Part 1 entspricht TRINAERZ
						// Dann setze den TRINAER-Indikator auf TRINAER0
			
						cmd_step++;
						cmd_trinaer = TRI0;
					}
					else
					{
						// Impulslaenge entspricht nicht Automatenstand. Setze alles zurueck
			
						cmd_error = 1;
					}
		
			break;

			case 3:
					// Teste auf den zweiten Teil des TRITs, Part 2
					// Wenn das Ende der Uebertragung erreicht ist, ist die letzte Laengenmessung falsch.
					// Das liegt daran, dass der Interrupt bei fallender Flanke eine zu lange Level-1-Angabe erzeugt
					// Setze dann das CMD-Bit entsprechend der Info aus Part 1 zum zweiten Teil des TRITs
		
					if (cmd_value == TRIEND)
					{
						// Ende der Uebertragung von 9 TRITs erreicht
			
						if (cmd_trinaer == TRI1) cmd =  cmd | cmd_bit;
						cmd_step = 0;
						cmd_trinaer = 0;
						cmd_bit*=2UL;
					}
					else if ( (cmd_value == TRI0PART2) & (cmd_trinaer == TRI0) )
					{
						// Ende der Uebertragung eines TRITs mit dem Wert TRINAER0 erreicht
			
						cmd_step = 0;
						cmd_trinaer = 0;
						cmd_bit*=2UL;
					}
					else if ( (cmd_value == TRI1PART2) & (cmd_trinaer == TRI1) )
					{
						// Ende der Uebertragung eines TRITs mit dem Wert TRINAER1 erreicht
			
						cmd_step = 0;
						cmd_trinaer = 0;
						cmd = cmd | cmd_bit;
						cmd_bit*=2UL;
					}
					else
					{
						// Impulslaenge entspricht nicht Automatenstand. Setze alles zurueck
			
						cmd_error = 1;
					}
			break;
		
		} // Ende switch ( cmd_step )
	}
	else
	{
		// Impulslaenge entspricht nicht Automatenstand. Setze alles zurueck.
	
		cmd_error = 1;
		
	} // Ende if ( cmd_value > 0 )

	// Impulslaenge entspricht nicht Automatenstand. Setze alles zurueck

	if (cmd_error)
	{
		cmd_step	= 0;
		cmd_trinaer = 0;
		cmd_bit 	= 1UL;
		cmd_count   = 0;
		cmd 		= 0UL;
		cmd_prev 	= 0UL;
	}

	// Nach 9 TRITs ist eine gueltige Kette zum Auswerten bereit
	// Es wird immer ein Doppelkommando fuer einen Befehl uebertragen
	// Darum wird gestestet, ob Kommando 1 und Kommando 2 identisch sind.

	if ( cmd_bit == 0x40000UL ) 
	{
		// Teste, ob TRIT 5 = 0 ist.
		// TRIT 5 ist bei Weichenbefehlen immer Null

		if ( (cmd & 0x300UL) == 0x0UL )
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
					*cmd_befehl = cmd;
					cmd_flag = 1;
				}
			
				cmd_count = 0;
				cmd_prev = 0UL;
			}
		}
	
		// Setze Bit-Indexzaehler und Befehls-Indexregister zurueck

		cmd_bit = 1UL;
		cmd = 0UL;
	}
	
	return (cmd_flag);
}


//*******************************************************************************
//* Automat fuer die Lokomotivbefehlserkennung								    *
//* cmd_level:		PIN-Level HIGH/LOW											*
//* cmd_value:		Zeitdauer des anstehenden Levels							*
//* cmd_befehl:     Befehlsspeicher fuer die Lokomotivdaten						*
//*******************************************************************************

uint8_t mbc_automat_lok (uint8_t cmd_level, uint8_t cmd_value, uint32_t *cmd_befehl)
{
	static uint8_t	 cmd_step		= 0;	// Bitzaehler
	static uint8_t	 cmd_trinaer	= 0;	// Trinaerart
	static uint32_t  cmd 			= 0UL;	// Teilbefehl in der Erfassung
	static uint32_t  cmd_bit 		= 1UL;	// Bitnummer im Teilbefehl
	static uint8_t   cmd_count		= 0;	// Teilbefehlszaehler
	static uint32_t  cmd_prev 		= 0UL;	// Befehl - erster Teil
	uint8_t			 cmd_flag       = 0;	// Befehl komplett
	uint8_t			 cmd_error		= 0;	// Signalfehler

	// Trit-Ende erreicht? Dann setze Trinaer-Ende-Flag

	if ( (cmd_bit == 0x20000UL) & (cmd_step == 3) )
	{
		cmd_value = TRIEND;
	}

	// Gueltiges Signal erhalten? Dann gehe in die Automaten

	if ( cmd_value > 0 )
	{
		// Automat fuer Befehlserkennung auswerten
		
		switch ( cmd_step )
		{
			case 0:
					// Teste auf den ersten Teil des TRITs, Part 1
			
					if (cmd_value == TRI0PART1)
					{
						// Erster Teil, Part 1 entspricht TRINAER0
				
						cmd_trinaer = TRI0;
						cmd_step++;
				
					}
					else if (cmd_value == TRI1PART1)
					{
						// Erster Teil, Part 1 entspricht TRINAER1
						
						cmd_trinaer = TRI1;
						cmd_step++;
					}
					else
					{
						// Impulslaenge entspricht nicht Automatenstand. Setze alles zurueck
				
						cmd_error = 1;
					}
			break;

			case 1:
			
					// Teste auf den ersten Teil des TRITs, Part 2
			
					if ( (cmd_value == TRI0PART2) & (cmd_trinaer == TRI0) )
					{
						// Erster Teil, Part 2  entspricht TRINAER0
				
						cmd_step++;
						cmd_bit*=2UL;
					}
					else if ( (cmd_value == TRI1PART2) & (cmd_trinaer == TRI1) )
					{
						// Erster Teil, Part 2 entspricht TRINAER1
				
						cmd_step++;
						cmd = cmd | cmd_bit;
						cmd_bit*=2UL;
					}
					else
					{
						// Impulslaenge entspricht nicht Automatenstand. Setze alles zurueck
				
						cmd_error = 1;
					}
			break;

			case 2:
					// Teste auf den zweiten Teil des TRITs, Part 1
					// Da es sich um eine trinaere Uebertragung handelt kann es sein,
					// dass die zunaechst nach Part 1 identifizierte Trinaer-Art
					// sich aendert, also nicht 11 sondern 10 ist, dem Z-Zustand
					// Dann setze die Trinaer-Art fuer den zweiten Teil des Trits auf TRINAER0
					// Gleiches gilt auch umgekehrt. Gilt fuer den erweiterten MM2-Modus
			
					if ( (cmd_value == TRI0PART1) & (cmd_trinaer == TRI0) )
					{
						// Zweiter Teil, Part 1 entspricht TRINAER0
				
						cmd_step++;
					}
					else if ( (cmd_value == TRI1PART1) & (cmd_trinaer == TRI1) )
					{
						// Zweiter Teil, Part 1 entspricht TRINAER1
				
						cmd_step++;
					}
					else if ( (cmd_value == TRI0PART1) & (cmd_trinaer == TRI1) )
					{
						// Zweiter Teil, Part 1 entspricht TRINAERZ0
						// Dann setze den TRINAER-Indikator auf TRINAER0
				
						cmd_step++;
						cmd_trinaer = TRI0;
					}
					else if ( (cmd_value == TRI1PART1) & (cmd_trinaer == TRI0) )
					{
						// Zweiter Teil, Part 1 entspricht TRINAERZ1
						// Dann setze den TRINAER-Indikator auf TRINAER1
				
						cmd_step++;
						cmd_trinaer = TRI1;
					}
					else
					{
						// Impulslaenge entspricht nicht Automatenstand. Setze alles zurueck
				
						cmd_error = 1;
					}
			
			break;

			case 3:
					// Teste auf den zweiten Teil des TRITs, Part 2
					// Wenn das Ende der Uebertragung erreicht ist, ist die letzte Laengenmessung falsch.
					// Das liegt daran, dass der Interrupt bei fallender Flanke eine zu lange Level-1-Angabe erzeugt
					// Setze dann das CMD-Bit entsprechend der Info aus Part 1 zum zweiten Teil des TRITs
			
					if (cmd_value == TRIEND)
					{
						// Ende der Uebertragung von 9 TRITs erreicht
						
						if (cmd_trinaer == TRI1) cmd =  cmd | cmd_bit;
						cmd_step = 0;
						cmd_trinaer = 0;
						cmd_bit*=2UL;
					}
					else if ( (cmd_value == TRI0PART2) & (cmd_trinaer == TRI0) )
					{
						// Ende der Uebertragung eines TRITs mit dem Wert TRINAER0 erreicht
				
						cmd_step = 0;
						cmd_trinaer = 0;
						cmd_bit*=2UL;
					}
					else if ( (cmd_value == TRI1PART2) & (cmd_trinaer == TRI1) )
					{
						// Ende der Uebertragung eines TRITs mit dem Wert TRINAER1 erreicht
				
						cmd_step = 0;
						cmd_trinaer = 0;
						cmd = cmd | cmd_bit;
						cmd_bit*=2UL;
					}
					else
					{
						// Impulslaenge entspricht nicht Automatenstand. Setze alles zurueck
				
						cmd_error = 1;
					}
			break;
			
		} // Ende switch ( cmd_step )
	}
	else
	{
		// Impulslaenge entspricht nicht Automatenstand. Setze alles zurueck.
		
		cmd_error = 1;
		
	} // Ende if ( cmd_value > 0 )

	// Impulslaenge entspricht nicht Automatenstand. Setze alles zurueck

	if (cmd_error)
	{
		cmd_step	= 0;
		cmd_trinaer = 0;
		cmd_bit 	= 1UL;
		cmd_count   = 0;
		cmd 		= 0UL;
		cmd_prev 	= 0UL;
	}

	// Nach 9 TRITs ist eine gueltige Kette zum Auswerten bereit
	// Es wird immer ein Doppelkommando fuer einen Befehl uebertragen
	// Darum wird gestestet, ob Kommando 1 und Kommando 2 identisch sind.

	if ( cmd_bit == 0x40000UL )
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
				*cmd_befehl = cmd;
				cmd_flag = 1;
			}
				
			cmd_count = 0;
			cmd_prev = 0UL;
			
		} // Ende if (cmd_count == 0)
	
		
		// Setze Bit-Indexzaehler und Befehls-Indexregister zurueck

		cmd_bit = 1UL;
		cmd = 0UL;
		
	} // Ende if ( cmd_bit == 0x40000UL )
	
	return (cmd_flag);
}

//*******************************************************************************
//* Auswerten des ueber INT0 empfangenen Befehls								*
//* und Versenden ueber den CAN-Bus bei einem Magnetartikelbefehl				*
//*******************************************************************************

void mbc_track_check_magnet( uint32_t track_cmd )
{
	uint16_t  track_addr			= 0;			// Adresse des Empfangsdecoder
	uint8_t   track_direction 		= 0;			// Rechts oder Links
	uint8_t   track_current   		= 0;			// Strom an oder aus
	uint8_t   track_monoid	  		= 0;			// Nummer der Spule
	uint8_t   track_error     		= 0;			// Fehlerflag
	uint8_t   track_trit0     		= 0;			// TRIT0
	uint8_t   track_trit1     		= 0;			// TRIT1
	uint8_t   track_trit2     		= 0;			// TRIT2
	uint8_t   track_trit3     		= 0;			// TRIT3
	static uint8_t msg_D2_prev		= 0;			// Zwischenspeicher D2	
	static uint8_t msg_D3_prev		= 0;			// Zwischenspeicher D3
	static uint8_t msg_D4_prev		= 0;			// Zwischenspeicher D4
		
	// Flag fuer gueltigen Befehl gesetzt?


		// Initialisiere Hilfsvariablen

		track_error     = 0;
		track_addr      = 0;
		track_direction = (unsigned char) ( (track_cmd & 0x0fc00) >> 10 );
		track_current   = (unsigned char) ( (track_cmd & 0x30000) >> 16 );
		
		// Wenn track_direction = 1 - Strom an - dann fuehre Befehlsdecodierung durch
		// Bei track_current = 0 - Strom aus - ueberspringe und nutze die vorhergehenden Adressinfos um 
		// den Strom auszuschalten

		if (track_current)
		{
			// Address-TRITs auswerten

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
				
			} // Ende switch (track_trit0)

			switch (track_trit1)
			{
				case 1:		track_addr += 6;
				break;

				case 3:		track_addr += 3;
				break;
				
			} // Ende switch (track_trit1)

			switch (track_trit2)
			{
				case 1:		track_addr += 18;
				break;

				case 3:		track_addr += 9;
				break;
				
			} // Ende switch (track_trit2)

			switch (track_trit3)
			{
				case 1:		track_addr += 54;
				break;

				case 3:		track_addr += 27;
				break;
				
			} // Ende switch (track_trit3)
				
			// Decoder 80 wird im Motorola-Format als Adresse 0 uebertragen

			if (track_addr == 0) track_addr = 80;

			track_addr = ( track_addr - 1 ) << 2;
				
			track_addr += 0x3000;

			// Bestimmung der Spulennummer fuer die Adresse

			switch (track_direction)
			{
				case 0x00: 	can_msg[CAN_MSG_CS2_0x16][D4] = 0;
							track_monoid = 0;
				break;

				case 0x03: 	can_msg[CAN_MSG_CS2_0x16][D4] = 1;
							track_monoid = 0;
				break;

				case 0x0c: 	can_msg[CAN_MSG_CS2_0x16][D4] = 0;
							track_monoid = 1;
				break;

				case 0x0f: 	can_msg[CAN_MSG_CS2_0x16][D4] = 1;
							track_monoid = 1;
				break;

				case 0x30: 	can_msg[CAN_MSG_CS2_0x16][D4] = 0;
							track_monoid = 2;
				break;

				case 0x33: 	can_msg[CAN_MSG_CS2_0x16][D4] = 1;
							track_monoid = 2;
				break;

				case 0x3c: 	can_msg[CAN_MSG_CS2_0x16][D4] = 0;
							track_monoid = 3;
				break;

				case 0x3f: 	can_msg[CAN_MSG_CS2_0x16][D4] = 1;
							track_monoid = 3;
				break;

				default:    track_error = 1;
				
			} // Ende switch (track_direction)
		
			// Setze Basisadresse und Monoid-Nummer zusammen
			// Wenn keine Adress-, Daten- oder Formatsfehler vorliegen
			// sende Nachricht auf dem CAN-Bus

			if (track_error == 0)
			{
				// Adresse zusammensetzen und in Nachricht speichern
				
				track_addr += track_monoid;
				can_msg[CAN_MSG_CS2_0x16][D2] = (unsigned char) ( ( track_addr & 0xff00 ) >> 8);
				can_msg[CAN_MSG_CS2_0x16][D3] = (unsigned char) (track_addr & 0xff);
		
				// Zwischenspeicher fuellen
				
				msg_D2_prev = can_msg[CAN_MSG_CS2_0x16][D2];
				msg_D3_prev = can_msg[CAN_MSG_CS2_0x16][D3];
				msg_D4_prev = can_msg[CAN_MSG_CS2_0x16][D4];
		
			    // Strom an
				
				can_msg[CAN_MSG_CS2_0x16][D5] = 1;
				
				// Nachricht senden
				
				mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
				
				// Nachricht auf dem I2C-Bus senden
				
				mbc_cu_send_kb(can_msg[CAN_MSG_CS2_0x16]);
				
			} // Ende if (track_error == 0)
			
		}
		else
		{
				// Zwischenspeicher auslesen
								
				can_msg[CAN_MSG_CS2_0x16][D2] = msg_D2_prev;
				can_msg[CAN_MSG_CS2_0x16][D3] = msg_D3_prev;
				can_msg[CAN_MSG_CS2_0x16][D4] = msg_D4_prev;
				
				// Strom aus
				
				can_msg[CAN_MSG_CS2_0x16][D5] = 0;
				
				// Nachricht senden
				
				mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN);
				
				// Nachricht auf dem I2C-Bus senden
				
				mbc_cu_send_kb(can_msg[CAN_MSG_CS2_0x16]);
					
		} // Ende if (track_current)
}

//*******************************************************************************
//* Auswerten des ueber INT0 empfangenen Befehls								*
//* und Versenden ueber den CAN-Bus bei einem Magnetartikelbefehl				*
//*******************************************************************************

static void mbc_track_check_lok( uint32_t track_cmd )
{
	uint8_t   lok_addr_dez          = 0;            // Adresse des Lokdecoders dezimal
	uint8_t   lok_speed				= 0;			// Lokgeschwindigkeit
	uint16_t  lok_speed_cs2         = 0;            // Lokgeschwindigkeit CS2
	uint16_t  lok_speed_step        = 0;			// Schrittweite CS2
	uint8_t   lok_dir_cs2           = 0;            // Lokrichtung CS2
	uint8_t   lok_filter            = 0;			// Filtervariable als Zwischenspeicher
	uint8_t   lok_f0 				= 0;			// Funktion F0
	uint8_t   lok_f1 				= 0;			// Funktion F1
	uint8_t   lok_f2 				= 0;			// Funktion F2
	uint8_t   lok_f3 				= 0;			// Funktion F3
	uint8_t   lok_f4 				= 0;			// Funktion F4
	uint8_t   track_trit0     		= 0;			// TRIT0
	uint8_t   track_trit1     		= 0;			// TRIT1
	uint8_t   track_trit2     		= 0;			// TRIT2
	uint8_t   track_trit3     		= 0;			// TRIT3
	uint8_t   track_trit4     		= 0;			// TRIT4
	uint8_t   track_trit5     		= 0;			// TRIT5
	uint8_t   track_trit6     		= 0;			// TRIT6
	uint8_t   track_trit7     		= 0;			// TRIT7
	uint8_t   track_trit8     		= 0;			// TRIT8
	uint8_t   *mm_lok			    = 0;			// Zeiger auf den Lokspeicher
	uint8_t   lok_step              = 0;			// Unterscheidung Speed/Dir und Func F1-F4
			
	// Schrittweite MM2 festlegen
		
	lok_speed_step = (uint16_t) MBC_89_STEP;
		
   	// TRITs auswerten

	track_trit0 = (unsigned char) ( track_cmd & 0x00003);
	track_trit1 = (unsigned char) ((track_cmd & 0x0000c)>>2);
	track_trit2 = (unsigned char) ((track_cmd & 0x00030)>>4);
	track_trit3 = (unsigned char) ((track_cmd & 0x000c0)>>6);
	track_trit4 = (unsigned char) ((track_cmd & 0x00300)>>8);
	track_trit5 = (unsigned char) ((track_cmd & 0x00c00)>>10);
	track_trit6 = (unsigned char) ((track_cmd & 0x03000)>>12);
	track_trit7 = (unsigned char) ((track_cmd & 0x0c000)>>14);
	track_trit8 = (unsigned char) ((track_cmd & 0x30000)>>16);
		
	// TRITs invertieren um Auswertung zu vereinfachen
		
	if ( (track_trit0 != 0) & (track_trit0 != 3) ) track_trit0 = (~track_trit0) & 0x03;
	if ( (track_trit1 != 0) & (track_trit1 != 3) ) track_trit1 = (~track_trit1) & 0x03;
	if ( (track_trit2 != 0) & (track_trit2 != 3) ) track_trit2 = (~track_trit2) & 0x03;
	if ( (track_trit3 != 0) & (track_trit3 != 3) ) track_trit3 = (~track_trit3) & 0x03;
	if ( (track_trit4 != 0) & (track_trit4 != 3) ) track_trit4 = (~track_trit4) & 0x03;
	if ( (track_trit5 != 0) & (track_trit5 != 3) ) track_trit5 = (~track_trit5) & 0x03;
	if ( (track_trit6 != 0) & (track_trit6 != 3) ) track_trit6 = (~track_trit6) & 0x03;
	if ( (track_trit7 != 0) & (track_trit7 != 3) ) track_trit7 = (~track_trit7) & 0x03;
	if ( (track_trit8 != 0) & (track_trit8 != 3) ) track_trit8 = (~track_trit8) & 0x03;
		
	// Lok-Adresse bestimmen
		
	// lok_addr = (track_trit3 << 6) | (track_trit2 << 4) | (track_trit1 << 2) | track_trit0;
		
	if (track_trit0 == 0x03) lok_addr_dez = 1;
	if (track_trit0 == 0x02) lok_addr_dez = 2;
	if (track_trit1 == 0x03) lok_addr_dez += 3;
	if (track_trit1 == 0x02) lok_addr_dez += 6;
	if (track_trit2 == 0x03) lok_addr_dez += 9;
	if (track_trit2 == 0x02) lok_addr_dez += 18;
	if (track_trit3 == 0x03) lok_addr_dez += 27;
	if (track_trit3 == 0x02) lok_addr_dez += 54;
		
	// Signalisiere, dass eine INFRA angeschlossen ist
	
	infra.is_present = TRUE;
		
	// Zeiger auf die adressierte Lok im Lokspeicher setzen
	// Bei eigener Speicherarchitektur muss MBC_89_LOKS vorher definiert werden
	// z.B. uint8_t Lokspeicher[567];  -> 81 Speicherplaetze a 7 Felder
		
	mm_lok = &MBC_89_LOKS;

	mm_lok += ( MBC_89_LOKS_ITEMS * lok_addr_dez );
	
	// Wenn die Lok gemappt ist, dann mache weiter, ansonsten ueberspringe die Auswertung
	
	if (MBC_89_LOK_MAPPED)
	{
		// Hinterlege Flag, dass gefundene LOK durch INFRA gesteuert wird
	
		MBC_89_LOK_INFRA = 1;
	
		// Lok-Werte vorbelegen aus dem Lokspeicher
		// resp. direkt aus dem Signalstream
	
		// Geschwindigkeit bestimmen
		
		lok_speed = ( (track_trit8 & 0x02) << 2 ) | ( (track_trit7 & 0x02) << 1 ) | ( track_trit6 & 0x02 ) | ( ( track_trit5 & 0x02 ) >> 1 );

		// Richtung vorbelegen	
		
		lok_dir_cs2 = MBC_89_LOK_DIR;	
		
		// Funktion F0 bestimmen
		
		lok_f0 = track_trit4;
		
		// Funktion F1 vorbelegen
		
		lok_f1 = MBC_89_LOK_FX & 0x01;		
		
		// Funktion F2 vorbelegen
		
		lok_f2 = ( MBC_89_LOK_FX & 0x02 ) >> 1;		
		
		// Funktion F3 vorbelegen
		
		lok_f3 = ( MBC_89_LOK_FX & 0x04 ) >> 2;	
		
		// Funktion F4 vorbelegen
		
		lok_f4 = ( MBC_89_LOK_FX & 0x08 ) >> 3;		
				
		// Richtung, Geschwindigkeitsstufe und Funktion F1 bis F4 bestimmen
		
		lok_filter = ( (track_trit5 & 0x01) << 3 ) | ( (track_trit6 & 0x01) << 2 ) | ( ( track_trit7 & 0x01 ) << 1 ) | ( track_trit8 & 0x01 );
		
		// Richtung, Geschwindigkeitsstufe und Funktionen F1 bis F4 festlegen
		// Bei den Filter-Ergebnissen 0x05 und 0x0a gibt es aus Kompatibilitaetsgruenden je nach erkannter Geschwindigkeit
		// Ausnahmen bei der Behandlung der Funktionen F1 bis F4. Diese muessen beim Parser beruecksichtigt werden.
		// 0 = Fahrtrichtung bleibt
		// 1 = Fahrtrichtung vorwärts
		// 2 = Fahrtrichtung rückwärts
		// 3 = Fahrtrichtung umschalten
		
		switch ( lok_filter )
		{
			case 0x04:
				lok_dir_cs2 = 1; 
				lok_step = 1;
			break;
			
			case 0x05:
				// Doppelbelegung aus Kompatibilitätsgruenden fuer Geschwindigkeit, Fahrstufenbereich und
				// Funktionen F1 - F4
						
				if ( (lok_speed != 0x0b) & (lok_speed != 0x0c) & (lok_speed != 0x0e) & (lok_speed != 0x0f) )
				{
					lok_dir_cs2 = 1;
					lok_step = 1;
				}
						
				// Funktion F1 festlegen
						
				if (lok_speed == 0x0b) 
				{	
					lok_f1 = 1; 
					lok_step = 2;
				}
						
				// Funktion F2 festlegen
						
				if (lok_speed == 0x0c) 
				{
					lok_f2 = 1;
					lok_step = 2;
				}
					
				// Funktion F3 festlegen
						
				if (lok_speed == 0x0e) 
				{
					lok_f3 = 1; 
					lok_step = 2;
				}
						
				// Funktion F4 festlegen
						
				if (lok_speed == 0x0f) 
				{
					lok_f4 = 1;
					lok_step = 2;
				}
			break;
						
			case 0x0a:
				// Doppelbelegung aus Kompatibilitätsgruenden fuer Geschwindigkeit, Fahrstufenbereich und
				// Funktionen F1 - F4
						
				if ( (lok_speed != 0x03) & (lok_speed != 0x04) & (lok_speed != 0x06) & (lok_speed != 0x07) )
				{
					lok_dir_cs2 = 2;
					lok_step = 1;
				}
						
				// Funktion F1 festlegen
							
				if (lok_speed == 0x03)
				{
					lok_f1 = 0;
					lok_step = 2;
				}
							
				// Funktion F2 festlegen
							
				if (lok_speed == 0x04)
				{
					lok_f2 = 0;
					lok_step = 2;
				}
							
				// Funktion F3 festlegen
							
				if (lok_speed == 0x06)
				{
					lok_f3 = 0;
					lok_step = 2;
				}
							
				// Funktion F4 festlegen
							
				if (lok_speed == 0x07)
				{
					lok_f4 = 0;
					lok_step = 2;
				}
			break;
									
			case 0x0b:
				lok_dir_cs2 = 2;
				lok_step = 1;
			break;
		
			case 0x0c:
				lok_f1 = 0; // Funktion F1 festlegen
				lok_step = 2;
			break;
			
			case 0x0d:
				lok_f1 = 1; // Funktion F1 festlegen
				lok_step = 2;
			break;
			
			case 0x02:
				lok_f2 = 0; // Funktion F2 festlegen
				lok_step = 2;
			break;
			
			case 0x03:
				lok_f2 = 1; // Funktion F2 festlegen
				lok_step = 2;
			break;
			
			case 0x06:
				lok_f3 = 0; // Funktion F3 festlegen
				lok_step = 2;
			break;
			
			case 0x07:
				lok_f3 = 1; // Funktion F3 festlegen
				lok_step = 2;
			break;
			
			case 0x0e:
				lok_f4 = 0; // Funktion F4 festlegen
				lok_step = 2;
			break;
			
			case 0x0f:
				lok_f4 = 1; // Funktion F4 festlegen
				lok_step = 2;
			break;
			
		} // ENDE switch (lok_filter)
		
		// LOK-Step 1
		// Fahrtrichtungsumschaltung angefordert? Dann aendere Richtung.
		// Bestimme auch Aenderungen der Geschwindigkeit und Finktion F0
		// Tue dies nur, wenn Lok gemappt ist
			
		if ( lok_step == 1 )
		{		
			if (lok_speed == 1) lok_dir_cs2 = 3;
			
			if ( lok_dir_cs2 != MBC_89_LOK_DIR )    
			{
				msg_dir[D0] = MBC_89_LOK_ADDR_4;
				msg_dir[D1] = MBC_89_LOK_ADDR_3;
				msg_dir[D2] = MBC_89_LOK_ADDR_2;
				msg_dir[D3] = MBC_89_LOK_ADDR_1;
				msg_dir[D4] = lok_dir_cs2;
				MBC_89_LOK_DIR = lok_dir_cs2;
				while(!mbc_can_send_message(msg_dir,CAN_MBCAN));
			}
		
			// Berechne CS2-Geschwindigkeit	
			// Fahrstufenanpassung bei Speed = 0
		
			if (lok_speed > 1)
			{
				lok_speed_cs2 = ( (uint16_t) (lok_speed - 1) ) * lok_speed_step;
			}
			else
			{
				lok_speed_cs2 = 0;
			}	
		
			if (lok_speed != MBC_89_LOK_SPEED )
			{
				msg_speed[D0] = MBC_89_LOK_ADDR_4;
				msg_speed[D1] = MBC_89_LOK_ADDR_3;
				msg_speed[D2] = MBC_89_LOK_ADDR_2;
				msg_speed[D3] = MBC_89_LOK_ADDR_1;
				msg_speed[D4] = (uint8_t) ( (lok_speed_cs2 & 0xff00) >> 8 );
				msg_speed[D5] = (uint8_t) ( lok_speed_cs2 & 0xff);
				MBC_89_LOK_SPEED = lok_speed;			
				while(!mbc_can_send_message(msg_speed,CAN_MBCAN));
			}
		
			// Funktionen F0
		
			if (lok_f0 > 0) lok_f0 = 1;
	
			if (lok_f0 != MBC_89_LOK_F0 )
			{
				msg_fx[D0] = MBC_89_LOK_ADDR_4;
				msg_fx[D1] = MBC_89_LOK_ADDR_3;
				msg_fx[D2] = MBC_89_LOK_ADDR_2;
				msg_fx[D3] = MBC_89_LOK_ADDR_1;
				msg_fx[D4] = 0;
				msg_fx[D5] = lok_f0;
				MBC_89_LOK_F0 = lok_f0;
				while(!mbc_can_send_message(msg_fx,CAN_MBCAN));
			}
	
		} // ENDE if (lok_step == 1)

		// LOK-Step 2
		// Aenderungen bei den Funktionen F1 bis F4 bestimmen

		if ( lok_step == 2 ) 
		{
			msg_fx[D0] = MBC_89_LOK_ADDR_4;
			msg_fx[D1] = MBC_89_LOK_ADDR_3;
			msg_fx[D2] = MBC_89_LOK_ADDR_2;
			msg_fx[D3] = MBC_89_LOK_ADDR_1;

			if (lok_f1 != ( MBC_89_LOK_FX & 0x01 ) )
			{
				msg_fx[D4] = 0x01;
				msg_fx[D5] = lok_f1;
				MBC_89_LOK_FX &= 0xfe;
				MBC_89_LOK_FX |= (lok_f1 * 0x01 );
				while(!mbc_can_send_message(msg_fx,CAN_MBCAN));
			}

			if (lok_f2 != ( ( MBC_89_LOK_FX & 0x02 ) >> 1 ) )
			{
				msg_fx[D4] = 0x02;
				msg_fx[D5] = lok_f2;
				MBC_89_LOK_FX &= 0xfd;
				MBC_89_LOK_FX |= (lok_f2 * 0x02 );
				while(!mbc_can_send_message(msg_fx,CAN_MBCAN));
			}
			
			if (lok_f3 != ( ( MBC_89_LOK_FX & 0x04 ) >> 2 ) )
			{	
				msg_fx[D4] = 0x03;
				msg_fx[D5] = lok_f3;
				MBC_89_LOK_FX &= 0xfb;
				MBC_89_LOK_FX |= (lok_f3 * 0x04 );
				while(!mbc_can_send_message(msg_fx,CAN_MBCAN));
			}
			
			if (lok_f4 != ( ( MBC_89_LOK_FX & 0x08 ) >> 3 ) )
			{
				msg_fx[D4] = 0x04;
				msg_fx[D5] = lok_f4;
				MBC_89_LOK_FX &= 0xf7;
				MBC_89_LOK_FX |= (lok_f4 * 0x08 );
				while(!mbc_can_send_message(msg_fx,CAN_MBCAN));
			}
		} // ENDE if (lok_step == 2)
	} // ENDE if (MBC_89_LOK_MAPPED)
}

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ externe Funktionen													        +
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von externen Funktionen											=
//===============================================================================

//*******************************************************************************
//*  Initialisiere INT0 zur Kommunikation mit dem Gleis							*
//*  ACHTUNG: Je nach ATMEL-Controller muessen die Register und die Flags       *
//*           anders initialisiert werden										*
//*******************************************************************************

void mbc_track_init()
{
	// Stelle TIMER1 auf 0,5 microsec ein
	// TIMER1 dient der Level-Zeitdauermessung ueber INT0
	
	TCCR1A = 0x00;
	TCCR1B = (1<<CS11);
	TCNT1 = 0UL;
	TIMSK1 |= (1<<TOIE1);

	// Bereite INT0 vor und gebe Interrupt frei
	// Schalte dabei auch den PULL-UP-Widerstand aus
	// Interrupt ist zunaechst auf fallende Flanke eingestellt
	
	RESET(GLEIS);
	SET_INPUT(GLEIS);
	EICRA = (1<<ISC01);
	EIMSK = (1<<INT0);
	
	// Flag zum Erkennen einer Infra-Steuerung am TRACK auf FALSE
	// Wird erst gesetzt, wenn Signale vom TRACK erkannt werden
	
	infra.is_present = FALSE;
}

//*******************************************************************************
//*  Auswerten des ueber RxD empfangenen Befehls								*
//*  und Versenden ueber den CAN-Bus											*
//*******************************************************************************

void mbc_track_check()
{
	static uint8_t	 cmd_p_read		= 0;	// Bufferindex
	uint8_t			 cmd_level		= 0;	// Signalpegel
	uint16_t		 cmd_length		= 0;	// Signallaenge aus Buffer
	uint8_t			 cmd_value		= 0;	// Signallaengentyp
	static uint32_t	 cmd_lok	    = 0UL;	// TRACK-Befehl Lokomotiven
	static uint32_t	 cmd_magnet	    = 0UL;	// TRACK-Befehl Magnetartikel
	
	// Liegt ein neues Signal vor?
	
	if  (cmd_nr > 0)
	{
		// Wenn ein Signal empfangen wurde, dann signalisiere dem Modul
		// dass eine MM-Zentrale am TRACK angeschlossen ist
		
		infra.is_present = TRUE;
		
		// Hole Signalinfos ab
		// Nutze ATOMIC-Funktion zum sicheren Auslesen des 16-Bit-Signalbuffers
		
		ATOMIC_BLOCK(ATOMIC_FORCEON)
		{
			cmd_level = cmd_b_level[cmd_p_read];
			cmd_length = cmd_b_length[cmd_p_read];
		}
		
		// Werte Signallaenge aus und weise TRIT-Infos zu fuer Magnetartikel
		
		cmd_value = 0;
		
		// Magnetartikel
		// Bestimme die empfangenen TRITS
		
		if ( ( !cmd_level ) && ( cmd_length > 155UL ) && ( cmd_length < 200UL ) )
		{
			cmd_value = TRI1PART1;
		}
		
		if ( ( cmd_level ) && ( cmd_length > 10UL ) && ( cmd_length < 36UL ) )
		{
			cmd_value = TRI1PART2;
		}
		
		if ( ( !cmd_level ) && ( cmd_length > 10UL ) && ( cmd_length < 36UL ) )
		{
			cmd_value = TRI0PART1;
		}
		
		if ( ( cmd_level ) && ( cmd_length > 155UL ) && ( cmd_length < 200UL ) )
		{
			cmd_value = TRI0PART2;
		}
		
		// Rufe Automaten fuer Magnetartikelbefehle auf und sende CAN-Nachricht falls vollstaendiger
		// Befehl erhalten wurde
		
		if ( mbc_automat_magnet (cmd_level, cmd_value, &cmd_magnet) ) mbc_track_check_magnet(cmd_magnet);
		
		// Werte Signallaenge aus und weise TRIT-Infos zu fuer Lokomotiven
		
		cmd_value = 0;
		
		// Lokomotive
		// Bestimme die empfangenen TRITS
		
		if ( ( !cmd_level ) && ( cmd_length > 300UL ) && ( cmd_length < 460UL ) )
		{
			cmd_value = TRI1PART1;
		}
		
		if ( ( cmd_level ) && ( cmd_length > 36UL ) && ( cmd_length < 90UL ) )
		{
			cmd_value = TRI1PART2;
		}
		
		if ( ( !cmd_level ) && ( cmd_length > 36UL ) && ( cmd_length < 90UL ) )
		{
			cmd_value = TRI0PART1;
		}
		
		if ( ( cmd_level ) && ( cmd_length > 300UL ) && ( cmd_length < 460UL ) )
		{
			cmd_value = TRI0PART2;
		}
		
		// Rufe Automaten fuer Magnetartikelbefehle auf und sende CAN-Nachricht falls vollstaendiger
		// Befehl erhalten wurde
		
		if ( mbc_automat_lok (cmd_level, cmd_value, &cmd_lok) ) mbc_track_check_lok(cmd_lok);
		
		// Verringere Signalzaehler
		
		cmd_nr--;
		
		// Erhoehe Pointer auf den Laengenbuffer
		// Wenn Maximum erreicht, dann auf 0 zuruecksetzen
		
		cmd_p_read++;
		
		if ( cmd_p_read == B_CMD ) cmd_p_read = 0;
	}
}

//-------------------------------------------------------------------------------