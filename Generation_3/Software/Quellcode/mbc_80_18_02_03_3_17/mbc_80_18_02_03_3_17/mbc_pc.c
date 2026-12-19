//*******************************************************************************
//* RS232-Funktionen															*
//* fuer PC-Interface beim ATMega644-Controller fuer MBCAN			       		*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_pc.c												*
//* Erstelldatum:		01.10.2021												*
//* Aenderungen:		-/-														*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_pc.h"

//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von Variablen												    =
//===============================================================================

// Nachrichtenringspeicher
// TX-Ringspeichertiefe				TX_MAX
// RX-Ringspeichertiefe     		RX_MAX
// FRAME-Laenge im Ringspeicher		FRAME
// Zeiger auf TX-Ringspeicher		SER_txd_aktuell
	
#define				TX_MAX					95	
#define				RX_MAX					5		
#define				FRAME					28	
#define             READY                   3
volatile uint8_t	SER_txd_aktuell			= 0;	

// WLAN-Variablen

volatile uint8_t	txd[TX_MAX][FRAME];
volatile uint8_t	WLAN_auto_send			= 0;
volatile uint8_t	WLAN_txd_interrupt		= 0;
volatile uint8_t	WLAN_txd_aktuell		= 0;

volatile uint8_t	WLAN_rxd[RX_MAX][FRAME];
volatile uint8_t	WLAN_rxd_interrupt		= 0;
volatile uint8_t	WLAN_rxd_aktuell		= 0;

//uint8_t hexascii[256][2];

//===============================================================================
//= Serielle Schnittstellen	RS232												=
//===============================================================================

// RS232-Datenregister

#define WLAN_DATA		UDR0

// RS232 - RX-Interrupt

#define WLAN_UART_RX	USART0_RX_vect

// RS232 - TX-Interrupt

#define WLAN_UART_TX	USART0_TX_vect

// RS232 - Doppelte Geschwindigkeit

#define WLAN_UCSRA 		(UCSR0A|=(1<<U2X0))

// RS232 - USART TX+RX und Interrupt TX+RX einschalten

#define WLAN_UCSRB		(UCSR0B|=(1<<TXCIE0)|(1<<TXEN0)|(1<<RXEN0)|(1<<RXCIE0))

// RS232 - Asynchron 8N1

#define WLAN_UCSRC		(UCSR0C|=(1<<UCSZ00)|(1<<UCSZ01))

// RS232 - Baudrate 125 kBit/s

#define WLAN_UBRR		(UBRR0 = 15)

//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von internen Funktionen										    =
//===============================================================================

//*******************************************************************************
//*  Interruptroutinen RS232-Kanal												*
//*******************************************************************************

SIGNAL(WLAN_UART_RX)
{  	
	static uint8_t frame_byte_index = 0;

	// Speichere Byte in aktuelle Nachricht ab

	WLAN_rxd[WLAN_rxd_interrupt][frame_byte_index] = WLAN_DATA;
	
	// Erhoehe Byte-Zaehler der Nachricht
	
	frame_byte_index++;
	
	// Wenn LineFeed uebertragen wurde und 28 Zeichen angekommen sind,
	// dann setze den Ringspeicher einen Step weiter
	// Die doppelte Abfrage ist notwendig, da der ESP8266 bei der Initialisierung
	// uninterpretierbaren Muell auf der UARt ausgibt den es gilt abzufangen

	if ( WLAN_rxd[WLAN_rxd_interrupt][frame_byte_index-1] == '\n' )
	{
		// CAN-Nachrichten-Frame erhalten
		
		if ( frame_byte_index == FRAME )
		{
			if ( ++WLAN_rxd_interrupt == RX_MAX) WLAN_rxd_interrupt = 0;
		}
		
		// READY-Frame erhalten
		
		if ( frame_byte_index == READY )
		{
			// Wenn der TX-INTERRUPT-Zeiger kleiner als TX_MAX ist, dann
			// erhoehe um eins, ansonsten setze Zeiger auf 0
			
			if ( ++WLAN_txd_interrupt == TX_MAX ) WLAN_txd_interrupt = 0;
			
			// Liegen neue Nachrichten im TX-Ringspeicher vor?
			// Dann fuehre AUTO-SEND-Funktion weiter aus, ansonsten stoppe
			// die AUTO-SEND-Funktion
			
			if ( WLAN_txd_interrupt != WLAN_txd_aktuell )
			{
				// Gebe erstes Zeichen aus, ab jetzt agiert der Interrupt weiter
				// AUTO-SEND-Funktion ist ON

				WLAN_DATA = txd[WLAN_txd_interrupt][0];
				
			}
			else
			{
				// Keine weiteren Daten vorhanden, setze TX-Flag auf 0
				// Eine neue Uebertragung kann aus der CHECK-Routine gestartet werden
				// AUTO-SEND-Funktion ist OFF
				
				WLAN_auto_send = FALSE;
			}
		}
		
		frame_byte_index = 0;
	}
	
	// Wenn 28 Zeichen beim Byte-Zaehler erreicht sind
	// ohne LineFeed dann setze Byte-Zaehler zurueck.
	// Damit werden Uebertragungsfehler abgefangen.
	// Die fehlerhafte Nachricht ist aber verloren.

	if ( frame_byte_index == FRAME ) frame_byte_index = 0;
   
}

SIGNAL(WLAN_UART_TX)
{ 
	static uint8_t frame_byte_index = 1;
	 	
   // Wenn der Byte-Zaehler < 28 ist, dann gebe neues Zeichen aus.
   // Es wird mit Byte-Zaehler = 1 gestartet da das erste Byte von der
   // CHECK-Routine gesendet wurde um den Interrupt-Zyklus fuer die
   // Nachrichtenweitergabe zu starten.
   
   if ( frame_byte_index < FRAME ) WLAN_DATA = txd[WLAN_txd_interrupt][frame_byte_index];

   // Erhoehe Byte-Zaehler

   frame_byte_index++;

   // Wenn 28 Zeichen erfolgreich uebertragen wurden
   // dann setze FLAG fuer neue Zeichenkette
   
   if ( frame_byte_index > FRAME )
   {
		
		// Wenn der TX-INTERRUPT-Zeiger kleiner als TX_MAX ist, dann
		// erhoehe um eins, ansonsten setze Zeiger auf 0
							
		if ( ++WLAN_txd_interrupt == TX_MAX ) WLAN_txd_interrupt = 0;
		
		// Liegen neue Nachrichten im TX-Ringspeicher vor?
		// Dann fuehre AUTO-SEND-Funktion weiter aus, ansonsten stoppe
		// die AUTO-SEND-Funktion
		
		if ( WLAN_txd_interrupt != WLAN_txd_aktuell )
		{
			// Gebe erstes Zeichen aus, ab jetzt agiert der Interrupt weiter
			// AUTO-SEND-Funktion ist ON

			WLAN_DATA = txd[WLAN_txd_interrupt][0];
		}
		else
		{
			// Keine weiteren Daten vorhanden, setze TX-Flag auf 0
			// Eine neue Uebertragung kann aus der CHECK-Routine gestartet werden
			// AUTO-SEND-Funktion ist OFF
			
			WLAN_auto_send = FALSE;
		}
		
		
		
		// Setze Byte-Zaehler auf 1, da das erste Byte bereits hier bei 
		// noch vorliegenden Nachrichten im Ringspeicher gesendet
		// oder aus der CHECk-Routine zum Start versandt wurde		
	   
		frame_byte_index = 1;

   }
}

//===============================================================================
//= Definition von externen Funktionen										    =
//===============================================================================

//*******************************************************************************
//* Initialisiere CAN-to-PC-Schnittstelle WLAN				       				*
//*******************************************************************************

void mbc_wlan_init( void )
{
	uint16_t index;
	
	WLAN_UCSRA;
	WLAN_UCSRB;   	
	WLAN_UCSRC;					
	WLAN_UBRR;
	
	for (index = 0; index<256; index++)
	{
		//hexascii[index][0]= mbc_hex2ascii((((uint8_t) index & 0xf0) >> 4));
		//hexascii[index][1]= mbc_hex2ascii((((uint8_t) index & 0x0f)));
	}
	
	
}

//*******************************************************************************
//* Pruefe anliegende oder zu sendende WLAN-Nachrichten 	       				*
//* msg:			Nachrichtenarray											*
//* Return:			0 = Keine Nachricht											*
//*					1 = Nachricht liegt vor										*
//*******************************************************************************

uint8_t mbc_wlan_check(uint8_t *msg)
{
	uint8_t rx_received = FALSE;	

	// Pruefe AUTO-SEND-Funktion des TX-Ringspeichers
	// Wenn TX-FLAG = 0 (TX-Ringspeicher ist leer, d.h. AUTO-SEND ist OFF) und 
	// Index-Zeiger "aktuell" ungleich Index-Zeiger "neu" dann neue Uebertragung
	// initialisieren
	
	if ( !WLAN_auto_send  & (WLAN_txd_interrupt != WLAN_txd_aktuell) )
	{
		// Setze FLAG fuer die RS232-Uebertragung
		// AUTO-SEND-Funktion ist ON
			
		WLAN_auto_send = TRUE;
		
		// Gebe erstes Zeichen aus, ab jetzt agiert der Interrupt
		// Der TX-Zeiger und der TX-Interrupt-Zeiger werden in der Interruptroutine verarbeitet bis
		// der TX-Ringspeicher leer ist. AUTO-SEND-Funktion ist dann OFF. Danach wird die AUTO-SEND-Funktion erst wieder ueber diese
		// Routine aktiviert.

		WLAN_DATA = txd[WLAN_txd_interrupt][0];
	}

	// Wenn die beiden RX-Ringspeicherzeiger ungleich sind,  
	// dann lese Nachricht in die CAN-Message ein und signalisiere neue CAN-Nachricht
		
	if ( WLAN_rxd_interrupt != WLAN_rxd_aktuell )
	{
		// Empfangene RS232-Nachricht in CAN-FRAME konvertieren
				
		msg[PRIO]	= ( mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][0] )  << 4 ) + mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][1] );
		msg[CAN_ID] = ( mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][2] )  << 4 ) + mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][3] );
		msg[HASH_H] = ( mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][4] )  << 4 ) + mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][5] );
		msg[HASH_L] = ( mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][6] )  << 4 ) + mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][7] );
		msg[DLC]	=   mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][9] );
		msg[D0]		= ( mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][10] ) << 4 ) + mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][11] );				
		msg[D1]		= ( mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][12] ) << 4 ) + mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][13] );  			
		msg[D2]		= ( mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][14] ) << 4 ) + mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][15] );
		msg[D3]		= ( mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][16] ) << 4 ) + mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][17] );
		msg[D4]		= ( mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][18] ) << 4 ) + mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][19] );	
		msg[D5]		= ( mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][20] ) << 4 ) + mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][21] );
		msg[D6]		= ( mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][22] ) << 4 ) + mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][23] );				
		msg[D7]		= ( mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][24] ) << 4 ) + mbc_ascii2hex(WLAN_rxd[WLAN_rxd_aktuell][25] );	
		
		// Erhoehe Zeiger auf den RX-Ringspeicher

		if ( ++WLAN_rxd_aktuell == RX_MAX ) WLAN_rxd_aktuell = 0;
		
		// neue CAN-Nachricht liegt vor
		
		rx_received = TRUE;
	}

	return(rx_received);
}

//*******************************************************************************
//*  Formatiere RS232-Nachricht und fuege sie in den TX-Ringspeicher ein		*
//*  Die Uebertragung ist genauso wie das UDP-Telegramm formatiert,             *
//*  es wird allerdings ein Terminal-konformes ASCII-FRAME-Format verwendet.    *
//*  Das ASCII-FRAME entspricht den 13 UDP-Bytes des Maerklin-UDP-Protokolls:	*
//*  13 Bytes UDP = 26 ASCII-Bytes + \r + \n									*
//*  msg:  Nachrichtenarray														*
//*******************************************************************************

void mbc_ser_add(uint8_t *msg)
{
	// Empfangene CAN-Nachricht in RS232-FRAME konvertieren
	
	/*
	
	txd[SER_txd_aktuell][0]  = hexascii[msg[PRIO]][0];
	txd[SER_txd_aktuell][1]  = hexascii[msg[PRIO]][1];
	txd[SER_txd_aktuell][2]  = hexascii[msg[CAN_ID]][0];
	txd[SER_txd_aktuell][3]  = hexascii[msg[CAN_ID]][1];
	txd[SER_txd_aktuell][4]  = hexascii[msg[HASH_H]][0];
	txd[SER_txd_aktuell][5]  = hexascii[msg[HASH_H]][1];
	txd[SER_txd_aktuell][6]  = hexascii[msg[HASH_L]][0];
	txd[SER_txd_aktuell][7]  = hexascii[msg[HASH_L]][1];
	txd[SER_txd_aktuell][8]  = hexascii[msg[DLC]][0];
	txd[SER_txd_aktuell][9]  = hexascii[msg[DLC]][1];
	txd[SER_txd_aktuell][10] = hexascii[msg[D0]][0];
	txd[SER_txd_aktuell][11] = hexascii[msg[D0]][1];
	txd[SER_txd_aktuell][12] = hexascii[msg[D1]][0];
	txd[SER_txd_aktuell][13] = hexascii[msg[D1]][1];
	txd[SER_txd_aktuell][14] = hexascii[msg[D2]][0];
	txd[SER_txd_aktuell][15] = hexascii[msg[D2]][1];
	txd[SER_txd_aktuell][16] = hexascii[msg[D3]][0];
	txd[SER_txd_aktuell][17] = hexascii[msg[D3]][1];
	txd[SER_txd_aktuell][18] = hexascii[msg[D4]][0];
	txd[SER_txd_aktuell][19] = hexascii[msg[D4]][1];
	txd[SER_txd_aktuell][20] = hexascii[msg[D5]][0];
	txd[SER_txd_aktuell][21] = hexascii[msg[D5]][1];
	txd[SER_txd_aktuell][22] = hexascii[msg[D6]][0];
	txd[SER_txd_aktuell][23] = hexascii[msg[D6]][1];
	txd[SER_txd_aktuell][24] = hexascii[msg[D7]][0];
	txd[SER_txd_aktuell][25] = hexascii[msg[D7]][1];
	
	*/
		txd[SER_txd_aktuell][0]  = mbc_hex2ascii(((msg[PRIO] & 0xf0) >> 4));
		txd[SER_txd_aktuell][1]  = mbc_hex2ascii(((msg[PRIO] & 0x0f)));
		txd[SER_txd_aktuell][2]  = mbc_hex2ascii(((msg[CAN_ID] & 0xf0) >> 4));
		txd[SER_txd_aktuell][3]  = mbc_hex2ascii(((msg[CAN_ID] & 0x0f)));
		txd[SER_txd_aktuell][4]  = mbc_hex2ascii(((msg[HASH_H] & 0xf0) >> 4));
		txd[SER_txd_aktuell][5]  = mbc_hex2ascii(((msg[HASH_H] & 0x0f)));
		txd[SER_txd_aktuell][6]  = mbc_hex2ascii(((msg[HASH_L] & 0xf0) >> 4 ));
		txd[SER_txd_aktuell][7] = mbc_hex2ascii(((msg[HASH_L] & 0x0f)));
		txd[SER_txd_aktuell][8] = mbc_hex2ascii(((msg[DLC] & 0xf0) >> 4));
		txd[SER_txd_aktuell][9] = mbc_hex2ascii(((msg[DLC] & 0x0f)));
		txd[SER_txd_aktuell][10] = mbc_hex2ascii(((msg[D0] & 0xf0) >> 4));
		txd[SER_txd_aktuell][11] = mbc_hex2ascii(((msg[D0] & 0x0f)));
		txd[SER_txd_aktuell][12] = mbc_hex2ascii(((msg[D1] & 0xf0) >> 4));
		txd[SER_txd_aktuell][13] = mbc_hex2ascii(((msg[D1] & 0x0f)));
		txd[SER_txd_aktuell][14] = mbc_hex2ascii(((msg[D2] & 0xf0) >> 4));
		txd[SER_txd_aktuell][15] = mbc_hex2ascii(((msg[D2] & 0x0f)));
		txd[SER_txd_aktuell][16] = mbc_hex2ascii(((msg[D3] & 0xf0) >> 4));
		txd[SER_txd_aktuell][17] = mbc_hex2ascii(((msg[D3] & 0x0f)));
		txd[SER_txd_aktuell][18] = mbc_hex2ascii(((msg[D4] & 0xf0) >> 4));
		txd[SER_txd_aktuell][19] = mbc_hex2ascii(((msg[D4] & 0x0f)));
		txd[SER_txd_aktuell][20] = mbc_hex2ascii(((msg[D5] & 0xf0) >> 4));
		txd[SER_txd_aktuell][21] = mbc_hex2ascii(((msg[D5] & 0x0f)));
		txd[SER_txd_aktuell][22] = mbc_hex2ascii(((msg[D6] & 0xf0) >> 4));
		txd[SER_txd_aktuell][23] = mbc_hex2ascii(((msg[D6] & 0x0f)));
		txd[SER_txd_aktuell][24] = mbc_hex2ascii(((msg[D7] & 0xf0) >> 4));
		txd[SER_txd_aktuell][25] = mbc_hex2ascii(((msg[D7] & 0x0f)));
    txd[SER_txd_aktuell][26] = 0x0d;
	txd[SER_txd_aktuell][27] = 0x0a;

	// Zeiger auf den TX-Ringspeicher verwalten
	
	if ( ++SER_txd_aktuell == TX_MAX ) SER_txd_aktuell = 0;
	
	WLAN_txd_aktuell = SER_txd_aktuell;
	

}

//-------------------------------------------------------------------------------




