//*******************************************************************************
//* CU-Funktionen																*
//* fuer CU-Interface mit ATMega644P-Controller fuer MBCAN	   					*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_cu.c											    *
//* Erstelldatum:		22.02.2022												*
//* Aenderungen:		---								  						*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_cu.h"
#include "mbc_gleis.h"
#include <util/twi.h>
#include <avr/interrupt.h>
#include <stdio.h>

//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von Variablen													=
//===============================================================================

// CU - Zustandsstruktur

cu_t cu;

// CU - Tastensteuerung STOP/GO

#define RESET_CU_STEP_1				3
#define RESET_CU_STEP_2				4
#define RESET_CU_STEP_3				5

// CU - I2C-Sniffer

#define SWITCH_ROT					0
#define SWITCH_GRUEN				1
#define SWITCH_AN					1
#define SWITCH_AUS					0
#define LOK_FRAME					16
#define LOK_VORWAERTS				1
#define LOK_RUECKWAERTS				2
#define	TWI_RX_MAX					30
#define TWI_RX_FRAME				6
#define TWI_TX_FRAME				6
#define TWI_BUSY					(!GET(CU_SCL)||!GET(CU_SDA))
#define TWI_MASTER                  1
#define TWI_SLAVE					0
#define TWI_SEND_STARTSTOP			0
#define TWI_SEND_KB					1
#define TWI_SEND_STARTSTOPCONTROL   2
#define TWI_SEND_ALLESNULL			3

// CU - I2C-Nachrichten

volatile uint8_t	TWI_rxd[TWI_RX_MAX][TWI_RX_FRAME];
volatile uint8_t	TWI_rxd_interrupt		= 0;
volatile uint8_t	TWI_rxd_aktuell			= 0;
volatile uint8_t    TWI_txd[TWI_TX_FRAME];
volatile uint8_t    TWI_Mode                = TWI_SLAVE;

uint8_t TWI_fx_is_active = 0;
uint8_t TWI_f0_is_active = 0;

// CU - CAN-Nachrichten

uint8_t can_msg_speed[13] = {0x00,0x08,0x03,0x00,0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
uint8_t can_msg_dir[13]   = {0x00,0x0a,0x03,0x00,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
uint8_t can_msg_fx[13]    = {0x00,0x0c,0x03,0x00,0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
uint8_t can_msg_test[13]  = {0x00,0x16,0x03,0x00,0x08,0x00,0x00,0x18,0xee,0x00,0x00,0x00,0x00};

//-------------------------------------------------------------------------------

//===============================================================================
//= Deklaration von internen Funktionen										    =
//===============================================================================

static void		mbc_cu_tasten_check( void );
static uint8_t	mbc_cu_i2c_check( void );
static void		mbc_i2c_send_cu( uint8_t index, uint8_t addr, uint8_t funktion );

//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von internen Funktionen										    =
//===============================================================================


//*******************************************************************************
//* Interruptroutine fuer den I2C-Bus im SLAVE-Modus							*
//*******************************************************************************

// General TWI Master status codes
#define TWI_START					0x08  // START has been transmitted
#define TWI_REP_START				0x10  // Repeated START has been transmitted
#define TWI_ARB_LOST				0x38  // Arbitration lost

// TWI Master Transmitter status codes
#define TWI_MTX_ADR_ACK				0x18  // SLA+W has been transmitted and ACK received
#define TWI_MTX_ADR_NACK			0x20  // SLA+W has been transmitted and NACK received
#define TWI_MTX_DATA_ACK			0x28  // Data byte has been transmitted and ACK received
#define TWI_MTX_DATA_NACK			0x30  // Data byte has been transmitted and NACK received

// TWI Master Receiver status codes
#define TWI_MRX_ADR_ACK				0x40  // SLA+R has been transmitted and ACK received
#define TWI_MRX_ADR_NACK			0x48  // SLA+R has been transmitted and NACK received
#define TWI_MRX_DATA_ACK			0x50  // Data byte has been received and ACK transmitted
#define TWI_MRX_DATA_NACK			0x58  // Data byte has been received and NACK transmitted

// TWI Slave Transmitter status codes
#define TWI_STX_ADR_ACK				0xA8  // Own SLA+R has been received; ACK has been returned
#define TWI_STX_ADR_ACK_M_ARB_LOST	0xB0  // Arbitration lost in SLA+R/W as Master;
													  // own SLA+R has been received; ACK has been returned
#define TWI_STX_DATA_ACK			0xB8  // Data byte in TWDR has been transmitted;
                                         // ACK has been received
#define TWI_STX_DATA_NACK			0xC0  // Data byte in TWDR has been transmitted;
                                         // NOT ACK has been received
#define TWI_STX_DATA_ACK_LAST_BYTE	0xC8  // Last data byte in TWDR has been transmitted (TWEA = “0”);
                                         // ACK has been received

// TWI Slave Receiver status codes
#define TWI_SRX_ADR_ACK				0x60  // Own SLA+W has been received ACK has been returned
#define TWI_SRX_ADR_ACK_M_ARB_LOST	0x68  // Arbitration lost in SLA+R/W as Master; own SLA+W has been received;
													  // ACK has been returned
#define TWI_SRX_GEN_ACK				0x70  // General call address has been received; ACK has been returned
#define TWI_SRX_GEN_ACK_M_ARB_LOST	0x78  // Arbitration lost in SLA+R/W as Master; General call address has been received;
													  // ACK has been returned
#define TWI_SRX_ADR_DATA_ACK		0x80  // Previously addressed with own SLA+W; data has been received;
                                         // ACK has been returned
#define TWI_SRX_ADR_DATA_NACK		0x88  // Previously addressed with own SLA+W; data has been received;
                                         // NOT ACK has been returned
#define TWI_SRX_GEN_DATA_ACK		0x90  // Previously addressed with general call; data has been received;
                                         // ACK has been returned
#define TWI_SRX_GEN_DATA_NACK		0x98  // Previously addressed with general call; data has been received;
                                         // NOT ACK has been returned
#define TWI_SRX_STOP_RESTART		0xA0  // A STOP condition or repeated START condition has been received
                                         // while still addressed as Slave

// TWI Miscellaneous status codes
#define TWI_NO_STATE				0xF8  // No relevant state information available; TWINT = “0”
#define TWI_BUS_ERROR				0x00  // Bus error due to an illegal START or STOP condition

SIGNAL (TWI_vect)
{
	static uint8_t TWI_frame_byte_index_rx = 0x01;
	static uint8_t TWI_frame_byte_index_tx = 0x01;
	static uint8_t TWI_ResStart = 0;

	uint8_t status = TWSR & 0xF8;
	
	// CU ist anwesend
	
	switch (status)
	{
		// ***********************************************
		// BUS-FEHLER
		// ***********************************************
		
		case TWI_BUS_ERROR://				0x00  // Bus error due to an illegal START or STOP condition
		
				// Wenn im MASTER-SEND-Modus dann initiiere Restart nach abschalten des Busses
				// Sonst setze internes Statusregister zurueck und gehe in den SLAVE-Modus
				
				if (TWI_Mode == TWI_MASTER)
				{
					TWCR = 0;
					TWI_ResStart = 0;
					TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(0<<TWEA)|(1<<TWSTA)|(0<<TWSTO)|(0<<TWWC);
				}
				else
				{
					TWI_ResStart = 0;
					TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(1<<TWEA)|(0<<TWSTA)|(1<<TWSTO)|(0<<TWWC);

				}

		break;
		
		// ***********************************************
		// MASTER sendet Daten
		// ***********************************************
				
		case TWI_ARB_LOST://                0x38  // Arbitration lost
		
				// Neustart. Dazu einmal Bus ausschalten und wieder anschalten

				TWCR = 0;
				TWI_ResStart = 0;
				TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(0<<TWEA)|(1<<TWSTA)|(0<<TWSTO)|(0<<TWWC);
		
		break;

		case TWI_START://					0x08  // START has been transmitted  
		case TWI_REP_START://				0x10  // Repeated START has been transmitted
			
			if (TWI_ResStart == 0) TWI_frame_byte_index_tx = 1; 
			
	    	// Wenn das Memory die Nachrichten abgearbeitet hat wartet es auf Busfreigabe
			// Fuehre daher einmal START-STOP aus.
			
			if ( TWI_txd[0] == 0 )
			{
				TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(1<<TWEA)|(0<<TWSTA)|(1<<TWSTO)|(0<<TWWC);
				
				TWI_ResStart = 0;
				
				TWI_Mode = TWI_SLAVE;
				
    			break;
			}

		case TWI_MTX_ADR_ACK://				0x18  // SLA+W has been transmitted and ACK received
		case TWI_MTX_DATA_ACK://			0x28  // Data byte has been transmitted and ACK received
							
			if ( TWI_frame_byte_index_tx < ( TWI_txd[0] + 1 ) )
			{
				TWDR = TWI_txd[TWI_frame_byte_index_tx++];			// Adresse bzw. Daten nach TWDR schreiben
				TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(0<<TWEA)|(0<<TWSTA)|(0<<TWSTO)|(0<<TWWC);	
				
			}
			else                                      // Send STOP after last byte
			{
								
				if (TWI_ResStart == 0)
				{
					TWCR = 0;
					TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(0<<TWEA)|(1<<TWSTA)|(0<<TWSTO)|(0<<TWWC);
					
					TWI_ResStart = 1;
				}
				else
				{
					TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(1<<TWEA)|(0<<TWSTA)|(1<<TWSTO)|(0<<TWWC);
					
					TWI_ResStart = 0;
					
					TWI_Mode = TWI_SLAVE;
					
				}
			}
			
		break;
		
		case TWI_MTX_ADR_NACK://			0x20  // SLA+W has been transmitted and NACK received
		case TWI_MTX_DATA_NACK://           0x30  // Data byte has been transmitted and NACK received
			
			TWI_frame_byte_index_tx = ( TWI_txd[0] + 1 );
			
			TWCR = 0;
			
			TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(0<<TWEA)|(1<<TWSTA)|(0<<TWSTO)|(0<<TWWC);
			
			TWI_ResStart = 1;
		
		break;
		
		// ***********************************************
		// SLAVE empfaengt Daten
		// ***********************************************
				
		case TWI_SRX_ADR_ACK://				0x60  // Slave address has been received; ACK has been returned
		case TWI_SRX_ADR_ACK_M_ARB_LOST://	0x68  // Arbitration lost in SLA+R/W as Master;Slave address has been received;
		
				TWI_frame_byte_index_rx = 2;
				
				TWI_rxd[TWI_rxd_interrupt][1] = TWAR;
			
				TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(1<<TWEA)|(0<<TWSTA)|(0<<TWSTO)|(0<<TWWC);
			
		break;

		case TWI_SRX_ADR_DATA_ACK://		0x80  // Previously addressed with Slave; data has been received;
												 // ACK has been returned
		case TWI_SRX_ADR_DATA_NACK://       0x88  // Previously addressed with own SLA+W; data has been received;
		
			// Hole Datum und speichere es im Ringspeicher
			
			TWI_rxd[TWI_rxd_interrupt][TWI_frame_byte_index_rx] = TWDR;
			
			// Befehl von der CU erhalten
			
			if ( TWI_frame_byte_index_rx == 4 )
			{
				if ( ( TWI_rxd[TWI_rxd_interrupt][2]  < 0x20 )  && ( ( TWI_rxd[TWI_rxd_interrupt][4] & 0x0f ) == 0x01 ) )
				{
					TWAR = TWI_rxd[TWI_rxd_interrupt][2];
				}
				else
				{
					TWAR = 0xfe;
				}
				
				TWI_rxd[TWI_rxd_interrupt][0] = 3;
				
				if ( ++TWI_rxd_interrupt == TWI_RX_MAX) TWI_rxd_interrupt = 0;

				TWI_frame_byte_index_rx = 2;
			}
			
			// Befehl vom Keyboard erhalten

			if ( ( TWI_frame_byte_index_rx == 3 ) && ( TWI_rxd[TWI_rxd_interrupt][2] > 0x1f ) && ( TWI_rxd[TWI_rxd_interrupt][2]  < 0x40 ) )
			{
				TWI_rxd[TWI_rxd_interrupt][0] = 2;
				
				TWAR = 0xfe;
				
				if ( ++TWI_rxd_interrupt == TWI_RX_MAX) TWI_rxd_interrupt = 0;

				TWI_frame_byte_index_rx = 2;
				
			}
						
			// Erhoehe Byte-Zaehler der Nachricht
			
			if ( ++TWI_frame_byte_index_rx == TWI_RX_FRAME ) TWI_frame_byte_index_rx = TWI_RX_FRAME - 1;
			
			TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(1<<TWEA)|(0<<TWSTA)|(0<<TWSTO)|(0<<TWWC);

		break;
		
		case TWI_SRX_STOP_RESTART://		0xA0  // A STOP condition or repeated START condition has been received
												  // while still addressed as Slave
												  
												  
    		TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(1<<TWEA)|(0<<TWSTA)|(0<<TWSTO)|(0<<TWWC);
												  
		break;
		
    	// ***********************************************
		// Alle anderen Status
		// ***********************************************
		
		default:
	
			TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(1<<TWEA)|(0<<TWSTA)|(0<<TWSTO)|(0<<TWWC);
		
	}
}

//*******************************************************************************
//* Interruptroutine fuer das Tastentiming										*
//*******************************************************************************

SIGNAL (TIMER2_COMPA_vect)
{	
	static uint16_t output_pulse_count = 0;
	uint8_t release = 0;
	
	output_pulse_count++;
	
	// Pruefe, ob 100 ms bei GO/STOPP-Taste / 1,5 s bei RESET abgelaufen sind
	
	if ( ( output_pulse_count == 100 ) && ( cu.go != RESET_CU_STEP_1 ) && ( cu.go != RESET_CU_STEP_2 ) ) release = 1;
	if ( ( output_pulse_count == 1500 ) && ( ( cu.go == RESET_CU_STEP_1 ) || ( cu.go == RESET_CU_STEP_2 ) ) ) release = 1;
	
	if ( release )
	{
		// Nehme Steuersignal STOP/GO zurueck
					
		SET(CU_GO_OUT);
		SET(CU_STOP_OUT);
		
		// RESET 1. Stufe?
					
		if ( cu.go == RESET_CU_STEP_1 )
		{
			// Impulszeit zuruecksetzen
						
			output_pulse_count = 0;
			
			// Gebe STOPP-Kommando an CU
			
			RESET(CU_STOP_OUT);
			
			// Stelle RESET-Automat einen Schritt weiter
			
			cu.go = RESET_CU_STEP_2;
				
		}
		else
		
		// RESET 2. Stufe?
		
		if ( cu.go == RESET_CU_STEP_2 )
		{
			// Stoppe Timer 2
			
			TIMSK2 &= ~(1<<OCIE2A);
			
			// Impulszeit zuruecksetzen
			
			output_pulse_count = 0;
			
			// Nehme STOPP-Kommando an CU zurueck
			
			SET(CU_STOP_OUT);
			
			// Setze Status der CU auf STOPP
			
			cu.go = FALSE;
			
			// Setze Flag zurueck dass Timing laeuft
			
			cu.taste_on = FALSE;
			
			// Setze Flag, dass Modul zurueckgesetzt wurde
			
			cu.is_reset = TRUE;
			
		}
		else
		
		// GO/STOPP-Taste gedrueckt
		
		{
			// Stoppe Timer 2
					
			TIMSK2 &= ~(1<<OCIE2A);
					
			// Impulszeit zuruecksetzen
					
			output_pulse_count = 0;
					
			// Setze Flag zurueck dass Timing laeuft
					
			cu.taste_on = FALSE;
		}
	}
}

//*******************************************************************************
//* Sende anliegende CSx/MS2-Nachrichten an CU via I2C-Bus						*
//* uint8_t index:			I2C-Botschaftsindex									*
//* uint8_t addr:			Kennung Keyboard/Decoder							*
//* uint8_t funktion:		Kennung Taste/Funktion								*
//*******************************************************************************

static void mbc_i2c_send_cu( uint8_t index, uint8_t addr, uint8_t funktion )
{
	switch(index)
	{
		// Schaltbefehl von CSx/MS2 an CU uebergeben
		
		case TWI_SEND_KB:
				TWI_txd[1] = addr;
				TWI_txd[2] = 0xfe;
				TWI_txd[3] = funktion;
				TWI_txd[0] = 3;
		break;
		
		// Start/Stop-Kombination zur Freigabe des Busses
		
		case TWI_SEND_STARTSTOP:
				TWI_txd[0] = 0;
		break;
		
		// Start/Stop-Kombination mit Steuerpult zur Umgehung eines Freeze
		
		case TWI_SEND_STARTSTOPCONTROL:
				TWI_txd[1] = addr;
				TWI_txd[0] = 1;
		break;
		
		// Start/Stop-Kombination mit Steuerpult zur Umgehung eines Freeze
		
		case TWI_SEND_ALLESNULL:
				TWI_txd[1] = 0xfe;
				TWI_txd[2] = 0x02;
				TWI_txd[3] = addr;
				TWI_txd[4] = 0x20;
				TWI_txd[0] = 4;
		break;
	}
	
    // Sende START-Kondition
	
	TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(0<<TWEA)|(1<<TWSTA)|(0<<TWSTO)|(0<<TWWC);
	
	// Setze TWI-Modus
	
	TWI_Mode = TWI_MASTER;
	
	// Warte bis Senden abgeschlossen ist
	
	while(TWI_Mode == TWI_MASTER);
	
}

//*******************************************************************************
//* Teste, ob STOP/GO-Taste an CU gedrueckt wurde								*
//*******************************************************************************

static void mbc_cu_tasten_check( void )
{
	if ( !GET(CU_STOP_IN) && cu.go && !cu.taste_on)
	{
		mbc_cu_tasten_on(CU_STOP);
				
		mbc_can_send_message(can_msg_booster_stop,CAN_MBCAN);
				
		cu.go = FALSE;
	}
			
	if ( !GET(CU_GO_IN) && !cu.go && !cu.taste_on)
	{
		mbc_cu_tasten_on(CU_GO);
				
		mbc_can_send_message(can_msg_booster_go,CAN_MBCAN);
				
		cu.go = TRUE;
	}
}

//*******************************************************************************
//* Pruefe anliegende CU-Nachrichten ueber I2C 									*
//*******************************************************************************

static uint8_t mbc_cu_i2c_check( void )
{
	uint16_t		mm_keyboard		= 0;
	static uint16_t	mm_keyboard_old	= 0;
	uint8_t			mm_taste		= 0;
	uint16_t		mm_block		= 0;
	uint8_t			mm_lok_addr		= 0;
	uint8_t			mm_lok_dir		= 0;
	uint8_t			mm_lok_speed	= 0;
	uint8_t			mm_lok_f0		= 0;
	uint8_t			mm_lok_f1		= 0;
	uint8_t			mm_lok_f2		= 0;
	uint8_t			mm_lok_f3		= 0;
	uint8_t			mm_lok_f4		= 0;
	uint8_t			mm_lok_fx		= 0;
	uint8_t			*mm_lok			= 0;
	uint16_t		cs2_lok_speed	= 0;
	uint8_t			index			= 0;
	uint8_t			funktion_H      = 0;
	uint8_t			funktion_L      = 0;
	uint8_t			*mm_magnet      = 0;
	
	// Pruefe empfangene Streams vom I2C-Bus
	
	if ( TWI_rxd_interrupt != TWI_rxd_aktuell )
	{
		// Control 80f hat Nachricht gesendet zu Lok-Speed und F0 und es handelt sich um einen gueltigen Befehl
		
		// Format der Lok/F0-Nachricht
		// z.B. sFEa02a18aA0ap
		//       F ------------> Zentrale
		//        E -----------> Zentrale
		//			0 ---------> Control 80f
		//			 2 --------> Nr des Control 80f
		//             1 ------> Lokadresse
		//              8 -----> Lokadresse 0x18 = 24
		//				  2 ---> 2 = F0 aus, 3 = F0 an
		//				   0 --> Fahrstufe 0 = 0, 1 = Umschalten, 2 = 2, .... F = 16
		
		if ( ( TWI_rxd[TWI_rxd_aktuell][0] == 3 ) && ( TWI_rxd[TWI_rxd_aktuell][2] > 0x01 ) && ( TWI_rxd[TWI_rxd_aktuell][2] < 0x15 ) )
		{
			// Bestimme Lok-Adresse
			
			mm_lok_addr = TWI_rxd[TWI_rxd_aktuell][3];
			
			// Zeiger auf die adressierte Lok im Lokspeicher setzen
			
			mm_lok = &MBC_89_LOKS;

			mm_lok += ( MBC_89_LOKS_ITEMS * mm_lok_addr );
			
			// Es sind nur MM-Adresse von 0 (80) bis 79 zulaessig
			// Wenn sich eine Infrarot-Bedienung am mbc-89 befindet, dann sperre die Aktualisierung
			// fuer die Loks, welche die INFRA bedient
			
			// LOK-Adresse gueltig, keine INFRA angeschlossen und kein Fehler bei Steuerpult?
			
			if ( ( mm_lok_addr < 80 ) && !MBC_89_LOK_INFRA && ( TWI_rxd[TWI_rxd_aktuell][4] < 0xC0 ) ) 
			{
				// Bestimme Bestandteile der Funktion

				funktion_H =  (TWI_rxd[TWI_rxd_aktuell][4] & 0xf0) >> 4;
				funktion_L =   TWI_rxd[TWI_rxd_aktuell][4] & 0x0f;
				
				// Berechne CS2-Geschwindigkeit
				// Fahrstufenanpassung bei Speed = 0
				// Lok-Geschwindigkeit an CS2 senden
				// Sichere Aenderung in der mbc-89-Datenbank
				
				mm_lok_speed = funktion_L;

				if (mm_lok_speed > 1)
				{
					cs2_lok_speed = ( (uint16_t) (mm_lok_speed - 1) ) * MBC_89_STEP;
				}
				else
				{
					cs2_lok_speed = 0;
				}
				
				if (mm_lok_speed != MBC_89_LOK_SPEED )
				{
					can_msg_speed[D0] = MBC_89_LOK_ADDR_4;
					can_msg_speed[D1] = MBC_89_LOK_ADDR_3;
					can_msg_speed[D2] = MBC_89_LOK_ADDR_2;
					can_msg_speed[D3] = MBC_89_LOK_ADDR_1;
					can_msg_speed[D4] = (uint8_t) ( (cs2_lok_speed & 0xff00) >> 8 );
					can_msg_speed[D5] = (uint8_t) ( cs2_lok_speed & 0xff);
					MBC_89_LOK_SPEED  = mm_lok_speed;
					
					// Sende, wenn Lok gemappt					
					
					if (MBC_89_LOK_MAPPED) while(!mbc_can_send_message(can_msg_speed,CAN_MBCAN));
				}
				
				// Funktion F0 bei Aenderung an CS2 senden
				// Sichere Aenderung in der mbc-89-Datenbank
				
				if ( funktion_H == 0x03 ) mm_lok_f0 = 1;
				if ( funktion_H == 0x02 ) mm_lok_f0 = 0;
				
				if (mm_lok_f0 != MBC_89_LOK_F0 )
				{
					can_msg_fx[D0] = MBC_89_LOK_ADDR_4;
					can_msg_fx[D1] = MBC_89_LOK_ADDR_3;
					can_msg_fx[D2] = MBC_89_LOK_ADDR_2;
					can_msg_fx[D3] = MBC_89_LOK_ADDR_1;
					can_msg_fx[D4] = 0;
					can_msg_fx[D5] = mm_lok_f0;
					MBC_89_LOK_F0  = mm_lok_f0;
					
					// Sende, wenn Lok gemappt					
					
					if (MBC_89_LOK_MAPPED) while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));
				}
				
				// Wake-Up setzen zur Freigabe des I2C-Busses
				
				mbc_i2c_send_cu(TWI_SEND_STARTSTOPCONTROL,TWI_rxd[TWI_rxd_aktuell][2],0);
			}

		}
		
		// Zentrale hat Nachricht gesendet zu Lok-Richtung
		// Da die echte Info zur Richtung nur von der Zentrale gesendet wird
		// muss die Bestaetigung der Zentrale an das ausloesende Control 80f ausgewertet werden
		// Das Control 80f dendet nur eine Aufforderung zum Richtungswechsel
		
		// Format der Lok-Richtung-Nachricht
		// z.B. s02aFEa18aA1ap
		//		 0 ------------> Control 80f
		//		  2 -----------> Nr des Control 80f
		//          F ---------> Zentrale
		//           E --------> Zentrale
		//             1 ------> Lokadresse
		//              8 -----> Lokadresse 0x18 = 24
		//				  A ---> Fahrrichtung A/B = vorwaerts, 8/9 = rueckwaerts
		//				   1 --> 1 = Umschalten
		
		if ( ( TWI_rxd[TWI_rxd_aktuell][0] == 3 ) && ( TWI_rxd[TWI_rxd_aktuell][2] == 0xfe )  && ( (TWI_rxd[TWI_rxd_aktuell][4] & 0x0f) == 0x01 ) )
		{
			// Bestimme Lok-Adresse
			
			mm_lok_addr = TWI_rxd[TWI_rxd_aktuell][3];
			
			// Zeiger auf die adressierte Lok im Lokspeicher setzen
			
			mm_lok = &MBC_89_LOKS;

			mm_lok += ( MBC_89_LOKS_ITEMS * mm_lok_addr );
			
			// Es sind nur MM-Adresse von 0 (80) bis 79 zulaessig
			// Wenn sich eine Infrarot-Bedienung am mbc-89 befindet, dann sperre die Aktualisierung
			// fuer die Loks, welche die INFRA bedient
			
			if ( ( mm_lok_addr < 80 ) && !MBC_89_LOK_INFRA ) 
			{
				// Lok-Richtung an CS2 bei Aenderung senden
				// Sichere Aenderung in der mbc-89-Datenbank
					
				funktion_H =  (TWI_rxd[TWI_rxd_aktuell][4] & 0xf0) >> 4;
				funktion_L =   TWI_rxd[TWI_rxd_aktuell][4] & 0x0f;
					
				if ( ( ( funktion_H == 0x08 ) || ( funktion_H == 0x09 ) ) && ( funktion_L == 0x01 ) ) mm_lok_dir = LOK_RUECKWAERTS;
				if ( ( ( funktion_H == 0x0a ) || ( funktion_H == 0x0b ) ) && ( funktion_L == 0x01 ) ) mm_lok_dir = LOK_VORWAERTS;
					
				if ( mm_lok_dir !=  MBC_89_LOK_DIR )
				{
					can_msg_dir[D0] = MBC_89_LOK_ADDR_4;
					can_msg_dir[D1] = MBC_89_LOK_ADDR_3;
					can_msg_dir[D2] = MBC_89_LOK_ADDR_2;
					can_msg_dir[D3] = MBC_89_LOK_ADDR_1;
					can_msg_dir[D4] = mm_lok_dir;
					MBC_89_LOK_DIR	= mm_lok_dir;
					
					// Sende, wenn Lok gemappt					
					
					if (MBC_89_LOK_MAPPED) while(!mbc_can_send_message(can_msg_dir,CAN_MBCAN));
				}
			}
		}
		
		// Control 80f hat Nachricht gesendet zu Funktionen F1...F4
		
		// Format der F1/F2/F3/F4-Nachricht
		// z.B. sFEa42a18a00ap
		//       F ------------> Zentrale
		//        E -----------> Zentrale
		//			4 ---------> Control 80f F1...F4
		//			 2 --------> Nr des Control 80f
		//             1 ------> Lokadresse
		//              8 -----> Lokadresse 0x18 = 24
		//				  0 ---> F-Taste gedrueckt
		//				   0 --> Funktion an/aus
		
		if ( ( TWI_rxd[TWI_rxd_aktuell][0] == 3 ) && ( TWI_rxd[TWI_rxd_aktuell][2] > 0x3f ) && ( TWI_rxd[TWI_rxd_aktuell][2] < 0x55) && ( TWI_rxd[TWI_rxd_aktuell][4] < 0x10) )
		{
			// Bestimme Lok-Adresse
			
			mm_lok_addr = TWI_rxd[TWI_rxd_aktuell][3];
			
			// Zeiger auf die adressierte Lok im Lokspeicher setzen
			
			mm_lok = &MBC_89_LOKS;

			mm_lok += ( MBC_89_LOKS_ITEMS * mm_lok_addr );
			
			// Trage Lok-Adresse in die CAN-Nachricht fuer F1...F4 ein
			
			can_msg_fx[D0] = MBC_89_LOK_ADDR_4;
			can_msg_fx[D1] = MBC_89_LOK_ADDR_3;
			can_msg_fx[D2] = MBC_89_LOK_ADDR_2;
			can_msg_fx[D3] = MBC_89_LOK_ADDR_1;

			// Es sind nur MM-Adresse von 0 (80) bis 79 zulaessig
			// Wenn sich eine Infrarot-Bedienung am mbc-89 befindet, dann sperre die Aktualisierung
			// fuer die Loks, welche die INFRA bedient

			if ( ( mm_lok_addr < 80 ) && !MBC_89_LOK_INFRA )
			{
				// Bestimme gedrueckte Fx-Taste
				
				mm_lok_fx = TWI_rxd[TWI_rxd_aktuell][4] & 0x0f;
				
				if ( mm_lok_fx & 0x01 ) mm_lok_f1 = 1;
				if ( mm_lok_fx & 0x02 ) mm_lok_f2 = 1;
				if ( mm_lok_fx & 0x04 ) mm_lok_f3 = 1;
				if ( mm_lok_fx & 0x08 ) mm_lok_f4 = 1;
				
				// Bei Aenderung setze Fx-Nachricht an CS2 ab
				// Sichere neuen Status in der mbc-89-Lokdatenbank
				
				if (mm_lok_f1 != ( MBC_89_LOK_FX & 0x01 ) )
				{
					can_msg_fx[D4] = 0x01;
					can_msg_fx[D5] = mm_lok_f1;
					MBC_89_LOK_FX &= 0xfe;
					MBC_89_LOK_FX |= ( mm_lok_f1 * 0x01 );
					
					// Sende, wenn Lok gemappt
					
					if (MBC_89_LOK_MAPPED) while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));
				}

				if (mm_lok_f2 != ( ( MBC_89_LOK_FX & 0x02 ) >> 1 ) )
				{
					can_msg_fx[D4] = 0x02;
					can_msg_fx[D5] = mm_lok_f2;
					MBC_89_LOK_FX &= 0xfd;
					MBC_89_LOK_FX |= ( mm_lok_f2 * 0x02 );
					
					// Sende, wenn Lok gemappt
					
					if (MBC_89_LOK_MAPPED) while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));
				}
				
				if (mm_lok_f3 != ( ( MBC_89_LOK_FX & 0x04 ) >> 2 ) )
				{
					can_msg_fx[D4] = 0x03;
					can_msg_fx[D5] = mm_lok_f3;
					MBC_89_LOK_FX &= 0xfb;
					MBC_89_LOK_FX |= ( mm_lok_f3 * 0x04 );
					
					// Sende, wenn Lok gemappt					
					
					if (MBC_89_LOK_MAPPED) while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));
				}
				
				if (mm_lok_f4 != ( ( MBC_89_LOK_FX & 0x08 ) >> 3 ) )
				{
					can_msg_fx[D4] = 0x04;
					can_msg_fx[D5] = mm_lok_f4;
					MBC_89_LOK_FX &= 0xf7;
					MBC_89_LOK_FX |= ( mm_lok_f4 * 0x08 );
					
					// Sende, wenn Lok gemappt					
					
					if (MBC_89_LOK_MAPPED) while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));
				}
				
				// Wake-Up setzen zur Freigabe des I2C-Busses
								
				mbc_i2c_send_cu(TWI_SEND_STARTSTOPCONTROL,TWI_rxd[TWI_rxd_aktuell][2] & 0xbf,0);
			}
		}
		
		// Memory 6043 hat Nachricht gesendet zum Abschluss der Fahrstrasse
		
		// Format der Memory-Nachricht
		// sFEaFEaFEa00p
		
		if ( ( TWI_rxd[TWI_rxd_aktuell][0] == 3 ) && ( TWI_rxd[TWI_rxd_aktuell][2] == 0xfe ) && ( TWI_rxd[TWI_rxd_aktuell][3] == 0xfe ) && ( TWI_rxd[TWI_rxd_aktuell][4] == 0x00 ) )
		{
			// Warte bis der BUS frei ist
			
			SET(CU_SCL);
			SET(CU_SDA);
			
			while( TWI_BUSY );
			
			// Sende START/STOP um Bus wieder freizugeben
			
			mbc_i2c_send_cu(TWI_SEND_STARTSTOP,0,0);
		}
		
		// Keyboard 6040 hat Nachricht gesendet
		
		// Format der Keyboard-Nachricht
		// z.B. sFEa20a09ap
		//       F ------------> Zentrale
		//        E -----------> Zentrale
		//			2 ---------> Keyboard 6040
		//			 0 --------> Tastenpaare 1 bis 16
		//             0 ------> Stellpultblock 1 von 4
		//              9 -----> Taste GRUEN der ersten Taste des Stellpultblocks
		
		if ( ( TWI_rxd[TWI_rxd_aktuell][0] == 2 ) && ( TWI_rxd[TWI_rxd_aktuell][2] > 0x1f ) && ( TWI_rxd[TWI_rxd_aktuell][2] < 0x40 ) )
		{
			// Antworte auf Anfrage wenn CU nicht da ist (Solobetrieb 6040/6043)
										
			if (!cu.is_present)
			{
				// Warte bis der BUS frei ist
				
				SET(CU_SCL);
				SET(CU_SDA);
						
				while( TWI_BUSY );
		
				mbc_i2c_send_cu( TWI_SEND_KB, TWI_rxd[TWI_rxd_aktuell][2], TWI_rxd[TWI_rxd_aktuell][3] );	
			}
						
			// Keyboardnummer bestimmen
			
			mm_keyboard = (uint16_t)  ( TWI_rxd[TWI_rxd_aktuell][2] - 0x20 ) * 8ul;
			
			// Pruefe auf MM oder DCC
			
			index = ( TWI_rxd[TWI_rxd_aktuell][2] - 0x20 ) * 2 + ( ( TWI_rxd[TWI_rxd_aktuell][3] & 0xf0 ) >> 4 );
			
			mm_magnet = &MBC_89_MAGNET; 
			
			if ( *( mm_magnet + index ) == 1 )
			{
				mm_keyboard+=0x3800;
			}
			else
			{
				mm_keyboard+=0x3000;
			}
			
			// Stellpultnummer bestimmen
			
			mm_block = (uint16_t) ( TWI_rxd[TWI_rxd_aktuell][3] & 0xf0 ) / 4ul;

			// Stellpulttaste bestimmen
			
			mm_taste = TWI_rxd[TWI_rxd_aktuell][3] & 0x0f;
			
			// Weise die SWITCH-Nummer und die Richtung zu

			switch (mm_taste)
			{
				case 8:
				can_msg[CAN_MSG_CS2_0x16][D4] = SWITCH_ROT;
				break;
				
				case 9:
				can_msg[CAN_MSG_CS2_0x16][D4] = SWITCH_GRUEN;
				break;
				
				case 10:
				mm_block += 1;
				can_msg[CAN_MSG_CS2_0x16][D4] = SWITCH_ROT;
				break;
				
				case 11:
				mm_block += 1;
				can_msg[CAN_MSG_CS2_0x16][D4] = SWITCH_GRUEN;
				break;
				
				case 12:
				mm_block += 2;
				can_msg[CAN_MSG_CS2_0x16][D4] = SWITCH_ROT;
				break;
				
				case 13:
				mm_block += 2;
				can_msg[CAN_MSG_CS2_0x16][D4] = SWITCH_GRUEN;
				break;
				
				case 14:
				mm_block += 3;
				can_msg[CAN_MSG_CS2_0x16][D4] = SWITCH_ROT;
				break;
				
				case 15:
				mm_block += 3;
				can_msg[CAN_MSG_CS2_0x16][D4] = SWITCH_GRUEN;
				break;
			}
			
			// Trage die restlichen Daten in die CAN-Message ein
			
			if (mm_taste > 7)
			{
				// Bestimme die MM-Adresse
				// Addiere auch die Basis 1 aus 4 da 4 mbc89 moeglich fuer alle 1024 Adressen
				
				mm_keyboard += ( mm_block + (uint16_t) (MBC_89_BASIS - 1) * 256UL);
				
				can_msg[CAN_MSG_CS2_0x16][D2] = (uint8_t) (mm_keyboard >> 8);
				can_msg[CAN_MSG_CS2_0x16][D3] = (uint8_t) (mm_keyboard & 0x00ff);
				can_msg[CAN_MSG_CS2_0x16][D5] = SWITCH_AN;
				mm_keyboard_old = mm_keyboard;
				
			}
			else
			{
				can_msg[CAN_MSG_CS2_0x16][D2] = (uint8_t) (mm_keyboard_old >> 8);
				can_msg[CAN_MSG_CS2_0x16][D3] = (uint8_t) (mm_keyboard_old & 0x00ff);
				can_msg[CAN_MSG_CS2_0x16][D5] = SWITCH_AUS;
			}
			
			// Sende die CAN-Message, es sei denn, die CS2 hat eine Nachricht gesendet
			// Dann unterdruecke Echo
			
			while(!mbc_can_send_message(can_msg[CAN_MSG_CS2_0x16],CAN_MBCAN));
			
		}
		
		// Bereinige RX-Ringspeicher-Nachricht
		
		for ( index = 0; index < TWI_RX_FRAME; index++ )
		{
			TWI_rxd[TWI_rxd_aktuell][index] = 0;
		}
		
		// Erhoehe Zeiger auf den RX-Ringspeicher
		
		if ( ++TWI_rxd_aktuell == TWI_RX_MAX ) TWI_rxd_aktuell = 0;
	}
	
	return(1);
}

//-------------------------------------------------------------------------------

//===============================================================================
//= Definition von externen Funktionen										    =
//===============================================================================

//*******************************************************************************
//* Initialisiere CU-to-mbc-89-Schnittstelle				       				*
//*******************************************************************************

void mbc_cu_init( void )
{
	uint8_t index;
	uint8_t *mm_lok;
	
	// Aus-/Eingänge definieren
	
	// STOP-Taste
	
	SET(CU_STOP_IN);
	SET_INPUT(CU_STOP_IN);
	RESET(CU_STOP_OUT);
	SET_OUTPUT(CU_STOP_OUT);
	
	// CU ist anwesend
	// OHNE PullUp, da Grundzustand LOW sein soll und erst bei einer CU der
	// Pegel auf HIGH gezogen wird. Ansonsten entsteht ein Spannungsteiler mit einem unerlaubten Pegel 
	
	SET_INPUT(CU_EXT);
	
	// GO-Taste
	
	SET(CU_GO_IN);
	SET_INPUT(CU_GO_IN);
	RESET(CU_GO_OUT);
	SET_OUTPUT(CU_GO_OUT);
	
	// I2C-Bus mit Terminierung
	
	SET(CU_SCL);
	SET_INPUT(CU_SCL);
	SET(CU_SDA);
	SET_INPUT(CU_SDA);
	
	// Timer2 Compareregister fuer Taster-Periode auf 1,024 ms setzen
	
	OCR2A = 15;
	
	// Timer2 auf CTC Modus konfigurieren und Vorteiler auf 1024 einstellen
	
	TCCR2A = 0;
	
	TCCR2B = ( 1 << WGM22 ) | ( 1 << CS22 ) | ( 1 << CS20 );
	
	// Timer2 auf Null setzen
	
	TCNT2 = 0;
	
	// Setze Lok-Speicher zurueck
	// Die Lokadresse als GUiD entspricht dabei der MM-Adresse
	// Die Fahrtrichtung wird auf VORWAERTS gestellt
	// Das Mappingflag auf den Zentralentyp vorbelegt, d.h. 0 bei CSx (Mappingflag wird ueber CAN gesetzt)
	// oder 1 bei MS2, dann werden alle Loks als MM-Adresse an die MS2 geroutet da sie ja keine Mapping-GUI
	// besitzt

	mm_lok = &MBC_89_LOKS;

	for ( index = 0; index < 80; index++ )
	{
		MBC_89_LOK_SPEED	= 0x00;				// Speed
		MBC_89_LOK_DIR		= LOK_VORWAERTS;	// Dir
		MBC_89_LOK_F0		= 0x00;				// F0
		MBC_89_LOK_FX		= 0x00;				// F1...F4
		MBC_89_LOK_ADDR_4	= 0x00;				// GUiD 4
		MBC_89_LOK_ADDR_3	= 0x00;				// GUiD 3
		MBC_89_LOK_ADDR_2	= 0x00;				// GUiD 2
		MBC_89_LOK_ADDR_1	= index;			// GUiD 1
		MBC_89_LOK_MAPPED	= MBC_89_ZENTRALE;	// 6021Connect
		MBC_89_LOK_INFRA    = 0x00;             // INFRAConnect
	
		mm_lok += MBC_89_LOKS_ITEMS;
	}
	
	// Lok-Adresse 0 auf dem I2C-Bus entspricht Lok-Adresse 80 bei CSx/MS2
	
	mm_lok = &MBC_89_LOKS;
						
	MBC_89_LOK_ADDR_1 = 80;
	
	// Struktur zum Zustand der CU initialisieren
	
	cu.go = FALSE;
	cu.is_init = TRUE;
	cu.is_present = GET(CU_EXT);
	cu.taste_on = FALSE;
	cu.is_connected = FALSE;
	cu.is_reset = FALSE;
	
	// Initialisiere den I2C-Bus
	// I2C-Frequenz einstellen auf 50 kHz
	// Setze die SLAVE-Adresse als CU
	
	TWBR = (uint8_t) ( ((F_CPU / ( MBC_89_I2C * 1000UL)) - 16UL) / 8UL );
	
	TWAR = 0xfe;
	TWDR = 0xff;
	TWCR = (1<<TWEN)|(1<<TWEA)|(1<<TWIE);
		
	// Resette CU 
	 					 
	while(cu.taste_on);
	mbc_cu_tasten_on(CU_RESET);

}

//*******************************************************************************
//* Loesche alle Daten der CU								       				*
//*******************************************************************************

void mbc_cu_reset( void )
{
	mbc_i2c_send_cu(TWI_SEND_ALLESNULL,91,0);
	_delay_ms(500);
	mbc_i2c_send_cu(TWI_SEND_ALLESNULL,93,0);
}


//*******************************************************************************
//* CU anwesend?											       				*
//*******************************************************************************

void mbc_cu_present( void )
{
	// Noch nicht initialisiert?
		
	//if (!cu.is_init ) mbc_cu_init();
	
	// Pruefe I2C-Bus ob Nachrichten vorliegen
		
	mbc_cu_i2c_check();
		
	// Werte CU-Tasten STOP/GO aus wenn CU anwesend ist
		
	if (cu.is_present) mbc_cu_tasten_check();
	
	// Hole aktuelle Praesenz
	
	cu.is_present = GET(CU_EXT);
}

//*******************************************************************************
//* STOP/GO-Ausgang einschalten													*
//* uint8_t taste:  CU_GO    -> GO-Taste gedrueckt								*
//*					CU_STOP  -> STOPP-Taste gedrueckt							*
//*					CU_RESET -> GO und STOPP-Taste gedrueckt					*
//* Wird nur ausgefuehrt, wenn eine CU anwesend ist								*
//*******************************************************************************

uint8_t mbc_cu_tasten_on( uint8_t taste )
{
	if (!cu.is_init) return(0);
	
	// Pruefe angeforderte Tastenkombination
	
	switch (taste)
	{
		case CU_GO:
					RESET(CU_GO_OUT);
					cu.go = TRUE;
		break;
		
		case CU_STOP:
					RESET(CU_STOP_OUT);
					cu.go = FALSE;
		break;
		
		case CU_RESET:
					RESET(CU_STOP_OUT);
					RESET(CU_GO_OUT);
					cu.go = RESET_CU_STEP_1;
		break;
	}
	
	// Timer2 auf Null setzen
	
	TCNT2 = 0;
	
	// Starte Timer2 im CTC-Mode
	
	TIMSK2 = (1<<OCIE2A);
	
	// Setze Flag dass Timing laeuft
	
	cu.taste_on = TRUE;
	
	return(1);
}

//*******************************************************************************
//* Sende anliegende CSx/MS2-Nachrichten zum Keyboard an CU						*
//* uint8_t *msg:  CAN-Nachricht an CU an Keyboard								*
//*******************************************************************************

uint8_t mbc_cu_send_kb( uint8_t *msg )
{
	uint16_t		mm_keyboard		= 0;
	uint8_t			mm_block		= 0;
	uint8_t			mm_taste		= 0;
	uint8_t			mm_kb			= 0;
	uint8_t         mm_basis        = 0;
	
	// mbc-89 als Control_f initialisiert? Wenn nein, beende Funktion
	
	if (!cu.is_init) return(0);
	
	mm_keyboard = ((uint16_t) msg[D2] << 8 | (uint16_t) msg[D3]);
	
	// Wenn MM, dann Basisadresse 0x3000 abziehen, bei DCC 0x3800
	
	if (mm_keyboard > 0x37ff)
	{
		mm_keyboard-=0x3800;
	} 
	else
	{
		mm_keyboard-=0x3000;	
	}
	
	mm_basis = (uint8_t) ((mm_keyboard & 0xf00) >> 8 ) + 1;
	
	// Pruefe, ob die ausgewaehlte Adresse des Keyboards zur Basis 1 aus 4 passt
	// Wenn ja, dann sende ANchricht af den I2C-Systembus
	
	if (mm_basis == MBC_89_BASIS)
	{
		mm_kb = ((uint8_t) ( ( mm_keyboard & 0xf0 ) >> 3 )) + 0x20;
	
		if ( msg[D5] )
		{
			mm_block = (uint8_t) ((mm_keyboard & 0x000C) << 2);
			mm_taste = (uint8_t) ((mm_keyboard & 0x0003) << 1);
			mm_taste = ( ( mm_block | mm_taste ) + 8 ) | msg[D4];
		}
		else
		{
			mm_taste = 0;
		}
	
		// Sende Nachricht an Keyboard wenn Keyboard 1 bis 16 ausgewaehlt
	
		if (mm_kb < 0x3f) mbc_i2c_send_cu(TWI_SEND_KB,mm_kb,mm_taste);
	}
	 
	return(1);
}

//-------------------------------------------------------------------------------