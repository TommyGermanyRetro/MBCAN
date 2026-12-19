//*******************************************************************************
//* RS232- und Bluetooth-Funktionen												*
//* fuer PC-Interface beim ATMega644-Controller fuer MBCAN			       		*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_pc.c												*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		17.01.2017 - Bluetooth ergaenzt							*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_pc.h"

//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von Variablen												    =
//===============================================================================

volatile uint8_t	txd[TX_MAX][42];
uint8_t				txd_index			    = 0;
volatile uint8_t	rs_f_txd				= 0;
volatile uint8_t	rs_txd_interrupt		= 0;
uint8_t				rs_txd_actual			= 0;
volatile uint8_t	bt_f_txd				= 0;
volatile uint8_t	bt_txd_interrupt		= 0;
uint8_t				bt_txd_actual			= 0;

volatile uint8_t	rs_rxd[RX_MAX][42];
volatile uint8_t	rs_f_rxd				= 0;
volatile uint8_t	rs_rxd_interrupt		= 0;
uint8_t				rs_rxd_index			= 0;
uint8_t				rs_rxd_actual			= 0;

volatile uint8_t	bt_rxd[RX_MAX][42];
volatile uint8_t	bt_f_rxd				= 0;
volatile uint8_t	bt_rxd_interrupt		= 0;
uint8_t				bt_rxd_index			= 0;
uint8_t				bt_rxd_actual			= 0;

//===============================================================================
//= Serielle Schnittstellen	RS232 und Bluetooth									=
//===============================================================================

// BT - Datenregister

#define BT_DATA			UDR1

// BT - RX-Interrupt

#define BT_UART_RX		USART1_RX_vect

// BT - TX-Interrupt

#define BT_UART_TX		USART1_TX_vect

// BT - Doppelte Geschwindigkeit

#define BT_UCSRA 	(UCSR1A|=(1<<U2X1))

// BT - Flag Zeichen empfangen

#define BT_RXC		RXC1

// BT - Flag Sendepuffer frei

#define BT_UDRE		UDRE1

// BT - USART TX+RX und Interrupt TX+RX einschalten fuer Normalmode

#define BT_UCSRB	(UCSR1B=(1<<TXCIE1)|(1<<RXCIE1)|(1<<TXEN1)|(1<<RXEN1))

// BT - USART TX+RX einschalten fuer Progmode

#define BT_UCSRB_PROG	(UCSR1B=(1<<TXEN1)|(1<<RXEN1))

// BT - Asynchron 8N1

#define BT_UCSRC	(UCSR1C|=(1<<UCSZ10)|(1<<UCSZ11))

// BT - Baudrate 230400 fuer Normalmode (8)

#define BT_UBRR		(UBRR1 = 8)

// BT - Baudrate 38400 fuer Progmode (51)

#define BT_UBRR_PROG	(UBRR1 =  51)

// RS232-Datenregister

#define RS_DATA		UDR0

// RS232 - RX-Interrupt

#define RS_UART_RX	USART0_RX_vect

// RS232 - TX-Interrupt

#define RS_UART_TX	USART0_TX_vect

// RS232 - Doppelte Geschwindigkeit

#define RS_UCSRA 	(UCSR0A|=(1<<U2X0))

// RS232 - USART TX+RX und Interrupt TX+RX einschalten

#define RS_UCSRB	(UCSR0B|=(1<<TXCIE0)|(1<<TXEN0)|(1<<RXEN0)|(1<<RXCIE0))

// RS232 - Asynchron 8N1

#define RS_UCSRC	(UCSR0C|=(1<<UCSZ00)|(1<<UCSZ01))

// RS232 - Baudrate 250k

#define RS_UBRR		(UBRR0 = 7)

//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von internen Funktionen										    =
//===============================================================================

//*******************************************************************************
//*  Interruptroutinen RS232-Kanal												*
//*******************************************************************************

SIGNAL(RS_UART_RX)
{  	
	static uint8_t index_max = 0;

	// Speichere Byte in aktuelle Nachricht ab

	rs_rxd[rs_rxd_interrupt][index_max] = RS_DATA;
	
	// Erhoehe Byte-Zaehler der Nachricht
	
	index_max++;
	
	// Wenn LineFeed uebertragen wurde,
	// dann setze FLAG fuer neue Nachricht und
	// setze den Ringspeicher einen Step weiter

	if (rs_rxd[rs_rxd_interrupt][index_max-1] == 0x0a)
	{
		index_max = 0;
		
		rs_f_rxd = 1;

		rs_rxd_interrupt++;

		if (rs_rxd_interrupt == RX_MAX-1) rs_rxd_interrupt = 0;
	}
	
	// Wenn 40 Zeichen beim Byte-Zaehler erreicht sind
	// ohne LineFeed dann setze Byte-Zaehler zurueck.
	// Damit werden Uebertragungsfehler abgefangen.
	// Die fehlerhafte Nachricht ist aber verloren.

	if ( index_max == 40 ) index_max = 0;
   
}

SIGNAL(RS_UART_TX)
{ 
	static uint8_t index_max = 1;
	 	
   // Wenn der Byte_Zaehler < 40 ist, dann gebe neues Zeichen aus.
   // Es wird mit Byte_Zaehler = 1 gestartet da das erste Byte von der
   // CHECK-Routine gesendet wurde um den Interrupt-Zyklus fuer die
   // Nachrichtenweitergabe zu starten.
   
   if ( index_max < 40 ) RS_DATA = txd[rs_txd_interrupt][index_max];

   // Erhoehe Byte-Zaehler

   index_max++;

   // Wenn 40 Zeichen erfolgreich uebertragen wurden
   // dann setze FLAG fuer neue Zeichenkette
   
   if ( index_max == 41 )
   {
	   rs_f_txd = 0;
	   
	   index_max = 1;
   }
}

//*******************************************************************************
//*  Interruptroutinen BT-Kanal													*
//*******************************************************************************

SIGNAL(BT_UART_RX)
{  	
	static uint8_t index_max = 0;
	
	// Speichere Byte in aktuelle Nachricht ab

	bt_rxd[bt_rxd_interrupt][index_max] = BT_DATA;
	
	// Erhoehe Byte-Zaehler der Nachricht
	
	index_max++;
	
	// Wenn LineFeed uebertragen wurde, 
	// dann setze FLAG fuer neue Nachricht und
	// setze den Ringspeicher einen Step weiter

	if (bt_rxd[bt_rxd_interrupt][index_max-1] == 0x0a)
	{
		index_max = 0;
	
		bt_f_rxd = 1;

		bt_rxd_interrupt++;

		if (bt_rxd_interrupt == RX_MAX-1) bt_rxd_interrupt = 0;
	}
	
	// Wenn 40 Zeichen beim Byte-Zaehler erreicht sind 
	// ohne LineFeed dann setze Byte-Zaehler zurueck.
	// Damit werden Uebertragungsfehler abgefangen.
	// Die fehlerhafte Nachricht ist aber verloren.

	if ( index_max == 40 ) index_max = 0;
   
}

SIGNAL(BT_UART_TX)
{  	
   static uint8_t index_max = 1;
   
   // Wenn der Byte_Zaehler < 40 ist, dann gebe neues Zeichen aus.
   // Es wird mit Byte_Zaehler = 1 gestartet da das erste Byte von der
   // CHECK-Routine gesendet wurde um den Interrupt-Zyklus fuer die
   // Nachrichtenweitergabe zu starten.
   
   if ( index_max < 40 ) BT_DATA = txd[bt_txd_interrupt][index_max];

   // Erhoehe Byte-Zaehler

   index_max++;

   // Wenn 40 Zeichen erfolgreich uebertragen wurden
   // dann setze FLAG fuer neue Zeichenkette
   
   if ( index_max == 41 )
   {
   	 bt_f_txd = 0;
		
   	 index_max = 1;
   }
}

//*******************************************************************************
//*  BT-Hilfsfunktion zum Schreiben eines Nachrichten-Bytes						*
//*******************************************************************************

static void mbc_bt_uart_putchar(const uint8_t data) 
{
	while(BitIsClear(BT_UCSRA, BT_UDRE));
	
	BT_DATA = data;
}
	
//*******************************************************************************
//*  BT-Hilfsfunktion zum Schreiben einer Nachrichten-Zeile						*
//*******************************************************************************

static void mbc_bt_uart_print(char *data) 
{
	while (*data != '\0') mbc_bt_uart_putchar(*data++);

}
	
//*******************************************************************************
//*  BT-Hilfsfunktion zum Lesen eines Nachrichten-Bytes							*
//*******************************************************************************	

static uint8_t mbc_bt_uart_getchar() 
{
	// Warte bis ein Zeichen empfangen wurde
	
	while(BitIsClear(BT_UCSRA, BT_RXC));
	
	// Gebe Zeichen zurueck
		
	return BT_DATA;
}
	
//*******************************************************************************
//*  BT-Hilfsfunktion zum Lesen einer Nachrichten-Zeile							*
//*******************************************************************************

static uint8_t mbc_bt_uart_read_line(uint8_t *data, uint8_t size) 
{
	uint8_t i;
		
	for (i = 0; i < size; i++) 
	{
		// Hole Byte vom BT-Modul
		
		data[i] = mbc_bt_uart_getchar();

		// Wenn LINE FEED gesendet wurde dann breche das Lesen der Zeilennachricht ab
		// Formatiere eine C-String mit \0
		
		if (data[i] == '\n') {
			data[i] = '\0';
			data[i-1] = '\0';
			break;
		}
	}
	
	// Gebe Laenge der Nachricht zurueck
	
	return(i);
}

//===============================================================================
//= Definition von externen Funktionen										    =
//===============================================================================

//*******************************************************************************
//* Initialisiere CAN-to-PC-Schnittstelle RS232				       				*
//*******************************************************************************

void mbc_rs232_init( void )
{
	RS_UCSRA;
	RS_UCSRB;   	
	RS_UCSRC;					
	RS_UBRR;
}

//*******************************************************************************
//* Initialisiere CAN-to-PC-Schnittstelle BLUETOOTH			       				*
//* btrenew: Neuinitialisierung nach Parameteranpassung							*
//*******************************************************************************

void mbc_bt_init( uint8_t btrenew )
{
	static uint8_t  EEPROM ee_bt;   
	
	uint8_t	  BT;
	uint8_t   data[5];
	uint8_t   *ptr;

	// Das Passwort fuer die BT-Module verlangt folgende Zeichenkette bei der Programmierung:

	char btpassword[15] = "AT+PSWD=1234\r\n\0";

	// Der Name fuer die BT-Module verlangt folgende Zeichenkette bei der Programmierung:

	char btname[16] = "AT+NAME=MBCAN\r\n\0";

	// Die Baudrate fuer die BT-Module verlangt folgende Zeichenkette bei der Programmierung:  

	char btbaudrate[21] = "AT+UART=230400,1,0\r\n\0";

	// Weise die ggf. geaenderten Parameter den Meldetexten an das BT-Modul zu

	ptr = &MBC_80_BT_PW;

	btpassword[8] = *ptr;
	btpassword[9] = *(ptr + 1);
	btpassword[10] = *(ptr + 2);
	btpassword[11] = *(ptr + 3);

	ptr = &MBC_80_BT_NAME;

	btname[8] = *ptr;
	btname[9] = *(ptr + 1);
	btname[10] =  *(ptr + 2);
	btname[11] =  *(ptr + 3);
	btname[12] =  *(ptr + 4);
	
	// Reinitialisierung anstossen wenn das BT-Modul
	// ueber den PC neu programmiert werden soll

if (btrenew)
	{
		eeprom_write_byte(&ee_bt,0xff);
		
		// Nehme Spannungsversorgung vom BT-Modul
		// und setze WAKEUP zurueck
		
		SET(MBC_BT_VCC);
		RESET(MBC_BT_WAKE);
				
		mbc_event_led_traffic();
		_delay_ms(2000);
		
		// Resete das Modul
		
		SET_INPUT(MBC_RESET);
		SET(MBC_RESET);
		SET_OUTPUT(MBC_RESET);
		RESET(MBC_RESET);
		while(1);
		
	}
	
	// Initialisiere Bluetooth-Statusanzeige
		
	RESET(MBC_BT_STATE);
	SET_INPUT(MBC_BT_STATE);
	SET_OUTPUT(MBC_BT_CONNECT);
	SET(MBC_BT_CONNECT);
	
	// Hole Bluetooth-Flag aus dem EEPROM-Speicher
	// Wenn das Modul neu programmiert wurde dann aktualisiere das BT-Modul
	
	BT = eeprom_read_byte(&ee_bt);

	if ( BT != 0 ) 
	{
		
		// Wenn noch nicht initialisiert,
		// konfiguriere die UART und programmiere das BT-Modul
		
		// Konfiguriere die UART fuer die BT-Modul-Programmierung
		
		BT_UCSRA;
		BT_UCSRB_PROG; 
		BT_UCSRC;				
		BT_UBRR_PROG;
		
		// Setze das WAKEUP-Signal 
				
		SET_OUTPUT(MBC_BT_WAKE);
		SET(MBC_BT_WAKE);

		_delay_ms(1000);
		
		// Lege Spannungsversorgung an das BT-Modul an
				
		SET_OUTPUT(MBC_BT_VCC);
		RESET(MBC_BT_VCC);

		_delay_ms(1000);	
		
		// BT-Modul: RESET
		
		mbc_bt_uart_print("AT+RESET\r\n");
		if (mbc_bt_uart_read_line(data,4)==3) mbc_event_led_traffic();
    	_delay_ms(1000);
		
		
		// BT-Modul: Name 
		
		mbc_bt_uart_print( btname );
		if (mbc_bt_uart_read_line(data,4)==3) mbc_event_led_traffic();
		_delay_ms(1000);

		
		// BT-Modul: Baudrate
		
		mbc_bt_uart_print( btbaudrate );
		if (mbc_bt_uart_read_line(data,4)==3) mbc_event_led_traffic();
		_delay_ms(1000);
		
	
		// BT-Modul: Passwort
		
		mbc_bt_uart_print( btpassword ); 
		if (mbc_bt_uart_read_line(data,4)==3) mbc_event_led_traffic();
		_delay_ms(1000);
		
		// Sichere im EEPROM das Konfig-Flag zum BT-Modul

		eeprom_write_byte(&ee_bt,0);
		mbc_event_led_traffic();
		_delay_ms(1000);
		
		// Nehme Spannungsversorgung vom BT-Modul
		// und setze WAKEUP zurueck
		
		SET(MBC_BT_VCC);
		RESET(MBC_BT_WAKE);
		
		mbc_event_led_traffic();		
		_delay_ms(1000);
		
		// Resete das Modul
		
		SET_INPUT(MBC_RESET);
		SET(MBC_RESET);
		SET_OUTPUT(MBC_RESET);
		RESET(MBC_RESET);
		while(1);
	}
	else
	{
		// Wenn schon initialisiert, 
		// konfiguriere die UART
		
		BT_UCSRA;
		BT_UCSRB;
		BT_UCSRC;
		BT_UBRR;

		// Lege Spannungsversorgung an das BT-Modul an
		
		SET_OUTPUT(MBC_BT_VCC);
		RESET(MBC_BT_VCC);
	}
}



//*******************************************************************************
//* Initiiere die Sendung von RS232-Nachrichten				       				*
//* msg:			Nachrichtenarray											*
//* Return:			0 = Keine Nachricht											*
//*					1 = Nachricht liegt vor										*
//*******************************************************************************

uint8_t mbc_rs232_check(uint8_t *msg)
{
	uint8_t rx_received = 0;	

	// Wenn TX-FLAG = 0 und 
	// Index-Zeiger "aktuell" ungleich
	// Index-Zeiger "neu" dann neue Uebertragung
	// initialisieren
	
	if ( !rs_f_txd & (txd_index != rs_txd_actual) )
	{
		// Setze FLAG fuer die RS232-Uebertragung
			
		rs_f_txd = 1;

		// Setze Index-Zeiger der Interruptroutine auf den
		// auszugebende Index-Zeiger "aktuell"

		rs_txd_interrupt = rs_txd_actual;
		
		// Gebe erstes Zeichen aus
		// Ab jetzt agiert der Interrupt

		RS_DATA = txd[rs_txd_actual][0];

		// Wenn der Index-Zeiger "aktuell" kleiner 20 ist dann
		// erhoehe um eins, ansonsten setze Zeiger auf 0

		if (rs_txd_actual < TX_MAX-1) 
		{
			rs_txd_actual++;
		}
		else
		{
		    rs_txd_actual = 0;
		}
	}

	// Wenn RX-FLAG = 1 dann  
	// ueber RS232 empfangene Nachricht
	// auf CAN-Bus ausgeben
	
	if ( rs_f_rxd | (rs_rxd_interrupt != rs_rxd_actual) )
	{
		// Lese-Ringspeicher verwalten
		
		msg[CAN_ID]   = ( mbc_ascii2hex(rs_rxd[rs_rxd_actual][3]) << 4 ) + mbc_ascii2hex(rs_rxd[rs_rxd_actual][4]);
		msg[PRIO] = ( mbc_ascii2hex(rs_rxd[rs_rxd_actual][0]) << 4 ) + mbc_ascii2hex(rs_rxd[rs_rxd_actual][1]);
		msg[HASH_H] =  (mbc_ascii2hex(rs_rxd[rs_rxd_actual][6]) << 4 ) + mbc_ascii2hex(rs_rxd[rs_rxd_actual][7]);
		msg[HASH_L] =  (mbc_ascii2hex(rs_rxd[rs_rxd_actual][9]) << 4 ) + mbc_ascii2hex(rs_rxd[rs_rxd_actual][10]);

		msg[DLC] = mbc_ascii2hex(rs_rxd[rs_rxd_actual][13]);

		msg[D0] = ( mbc_ascii2hex(rs_rxd[rs_rxd_actual][15]) << 4 ) + mbc_ascii2hex(rs_rxd[rs_rxd_actual][16]);				
		msg[D1] = ( mbc_ascii2hex(rs_rxd[rs_rxd_actual][18]) << 4 ) + mbc_ascii2hex(rs_rxd[rs_rxd_actual][19]);  			
		msg[D2] = ( mbc_ascii2hex(rs_rxd[rs_rxd_actual][21]) << 4 ) + mbc_ascii2hex(rs_rxd[rs_rxd_actual][22]);
		msg[D3] = ( mbc_ascii2hex(rs_rxd[rs_rxd_actual][24]) << 4 ) + mbc_ascii2hex(rs_rxd[rs_rxd_actual][25]);
		msg[D4] = ( mbc_ascii2hex(rs_rxd[rs_rxd_actual][27]) << 4 ) + mbc_ascii2hex(rs_rxd[rs_rxd_actual][28]);	
		msg[D5] = ( mbc_ascii2hex(rs_rxd[rs_rxd_actual][30]) << 4 ) + mbc_ascii2hex(rs_rxd[rs_rxd_actual][31]);
		msg[D6] = ( mbc_ascii2hex(rs_rxd[rs_rxd_actual][33]) << 4 ) + mbc_ascii2hex(rs_rxd[rs_rxd_actual][34]);				
		msg[D7] = ( mbc_ascii2hex(rs_rxd[rs_rxd_actual][36]) << 4 ) + mbc_ascii2hex(rs_rxd[rs_rxd_actual][37]);		
		
		if (rs_rxd_actual < RX_MAX-2) 
		{
			rs_rxd_actual++;
		}
		else
		{
		    rs_rxd_actual = 0;
		}

		rs_f_rxd = 0;

		rx_received = 1;
	}

	return(rx_received);
}

//*******************************************************************************
//* Initiiere die Sendung von BT-Nachrichten				       				*
//* msg:			Nachrichtenarray											*
//* Return:			0 = Keine Nachricht											*
//*					1 = Nachricht liegt vor										*
//*******************************************************************************

uint8_t mbc_bt_check(uint8_t *msg)
{
	uint8_t rx_received = 0;	

	// Wenn TX-FLAG = 0 und 
	// Index-Zeiger "aktuell" ungleich
	// Index-Zeiger "neu" dann neue Uebertragung
	// initialisieren
	
	if ( !bt_f_txd & (txd_index != bt_txd_actual) )
	{
		// Setze FLAG fuer die BT-Uebertragung
			
		bt_f_txd = 1;

		// Setze Index-Zeiger der Interruptroutine auf den
		// auszugebende Index-Zeiger "aktuell"

		bt_txd_interrupt = bt_txd_actual;
		
		// Gebe erstes Zeichen aus
		// Ab jetzt agiert der Interrupt

		BT_DATA = txd[bt_txd_actual][0];

		// Wenn der Index-Zeiger "aktuell" kleiner 20 ist dann
		// erhoehe um eins, ansonsten setze Zeiger auf 0

		if (bt_txd_actual < TX_MAX-1) 
		{
			bt_txd_actual++;
		}
		else
		{
		    bt_txd_actual = 0;
		}
	}

	// Wenn RX-FLAG = 1 dann  
	// ueber BT empfangene Nachricht
	// auf CAN-Bus ausgeben
	
	if ( bt_f_rxd | (bt_rxd_interrupt != bt_rxd_actual) )
	{
		// Lese-Ringspeicher verwalten
		
		msg[CAN_ID]   = ( mbc_ascii2hex(bt_rxd[bt_rxd_actual][3]) << 4 ) + mbc_ascii2hex(bt_rxd[bt_rxd_actual][4]);
		msg[PRIO] = ( mbc_ascii2hex(bt_rxd[bt_rxd_actual][0]) << 4 ) + mbc_ascii2hex(bt_rxd[bt_rxd_actual][1]);
		msg[HASH_H] =  (mbc_ascii2hex(bt_rxd[bt_rxd_actual][6]) << 4 ) + mbc_ascii2hex(bt_rxd[bt_rxd_actual][7]);
		msg[HASH_L] =  (mbc_ascii2hex(bt_rxd[bt_rxd_actual][9]) << 4 ) + mbc_ascii2hex(bt_rxd[bt_rxd_actual][10]);
		msg[DLC] = mbc_ascii2hex(bt_rxd[bt_rxd_actual][13]);
		msg[D0] = ( mbc_ascii2hex(bt_rxd[bt_rxd_actual][15]) << 4 ) + mbc_ascii2hex(bt_rxd[bt_rxd_actual][16]);				
		msg[D1] = ( mbc_ascii2hex(bt_rxd[bt_rxd_actual][18]) << 4 ) + mbc_ascii2hex(bt_rxd[bt_rxd_actual][19]);  			
		msg[D2] = ( mbc_ascii2hex(bt_rxd[bt_rxd_actual][21]) << 4 ) + mbc_ascii2hex(bt_rxd[bt_rxd_actual][22]);
		msg[D3] = ( mbc_ascii2hex(bt_rxd[bt_rxd_actual][24]) << 4 ) + mbc_ascii2hex(bt_rxd[bt_rxd_actual][25]);
		msg[D4] = ( mbc_ascii2hex(bt_rxd[bt_rxd_actual][27]) << 4 ) + mbc_ascii2hex(bt_rxd[bt_rxd_actual][28]);	
		msg[D5] = ( mbc_ascii2hex(bt_rxd[bt_rxd_actual][30]) << 4 ) + mbc_ascii2hex(bt_rxd[bt_rxd_actual][31]);
		msg[D6] = ( mbc_ascii2hex(bt_rxd[bt_rxd_actual][33]) << 4 ) + mbc_ascii2hex(bt_rxd[bt_rxd_actual][34]);				
		msg[D7] = ( mbc_ascii2hex(bt_rxd[bt_rxd_actual][36]) << 4 ) + mbc_ascii2hex(bt_rxd[bt_rxd_actual][37]);		
		
		if (bt_rxd_actual < RX_MAX-2) 
		{
			bt_rxd_actual++;
		}
		else
		{
		    bt_rxd_actual = 0;
		}

		bt_f_rxd = 0;

		rx_received = 1;
	}

	return(rx_received);
}

//*******************************************************************************
//*  Formatiere RS232-/BT-Nachricht und fuege sie in Queue ein   				*
//*  Die Uebertragung ist genauso wie das UDP-Telegramm formatiert              *
//*  msg:  Nachrichtenarray														*
//*******************************************************************************

void mbc_ser_add(uint8_t *msg)
{
	txd[txd_index][0]  = mbc_hex2ascii(((msg[PRIO] & 0xf0) >> 4));
	txd[txd_index][1]  = mbc_hex2ascii(((msg[PRIO] & 0x0f)));
	txd[txd_index][2]  = 0x20;
	txd[txd_index][3]  = mbc_hex2ascii(((msg[CAN_ID] & 0xf0) >> 4));
	txd[txd_index][4]  = mbc_hex2ascii(((msg[CAN_ID] & 0x0f)));
	txd[txd_index][5]  = 0x20; 
    txd[txd_index][6]  = mbc_hex2ascii(((msg[HASH_H] & 0xf0) >> 4));
	txd[txd_index][7]  = mbc_hex2ascii(((msg[HASH_H] & 0x0f)));
	txd[txd_index][8]  = 0x20;
	txd[txd_index][9]  = mbc_hex2ascii(((msg[HASH_L] & 0xf0) >> 4 ));
	txd[txd_index][10] = mbc_hex2ascii(((msg[HASH_L] & 0x0f)));
    txd[txd_index][11] = 0x20;
	txd[txd_index][12] = mbc_hex2ascii(((msg[DLC] & 0xf0) >> 4));
    txd[txd_index][13] = mbc_hex2ascii(((msg[DLC] & 0x0f)));
	txd[txd_index][14] = 0x20;
	txd[txd_index][15] = mbc_hex2ascii(((msg[D0] & 0xf0) >> 4));
	txd[txd_index][16] = mbc_hex2ascii(((msg[D0] & 0x0f)));
	txd[txd_index][17] = 0x20;
	txd[txd_index][18] = mbc_hex2ascii(((msg[D1] & 0xf0) >> 4));
	txd[txd_index][19] = mbc_hex2ascii(((msg[D1] & 0x0f)));
	txd[txd_index][20] = 0x20;
	txd[txd_index][21] = mbc_hex2ascii(((msg[D2] & 0xf0) >> 4));
	txd[txd_index][22] = mbc_hex2ascii(((msg[D2] & 0x0f)));
	txd[txd_index][23] = 0x20;
	txd[txd_index][24] = mbc_hex2ascii(((msg[D3] & 0xf0) >> 4));
	txd[txd_index][25] = mbc_hex2ascii(((msg[D3] & 0x0f)));
	txd[txd_index][26] = 0x20;
	txd[txd_index][27] = mbc_hex2ascii(((msg[D4] & 0xf0) >> 4));
	txd[txd_index][28] = mbc_hex2ascii(((msg[D4] & 0x0f)));
	txd[txd_index][29] = 0x20;
	txd[txd_index][30] = mbc_hex2ascii(((msg[D5] & 0xf0) >> 4));
	txd[txd_index][31] = mbc_hex2ascii(((msg[D5] & 0x0f)));
	txd[txd_index][32] = 0x20;
	txd[txd_index][33] = mbc_hex2ascii(((msg[D6] & 0xf0) >> 4));
	txd[txd_index][34] = mbc_hex2ascii(((msg[D6] & 0x0f)));
	txd[txd_index][35] = 0x20;
	txd[txd_index][36] = mbc_hex2ascii(((msg[D7] & 0xf0) >> 4));
	txd[txd_index][37] = mbc_hex2ascii(((msg[D7] & 0x0f)));
    txd[txd_index][38] = 0x0d;
	txd[txd_index][39] = 0x0a;

	// Schreib-Ringspeicher verwalten
	
	if (txd_index < TX_MAX-1) 
	{
		txd_index++;
	}
		else
	{
	    txd_index = 0;
	}
	
	mbc_event_led_traffic();

}


//-------------------------------------------------------------------------------




