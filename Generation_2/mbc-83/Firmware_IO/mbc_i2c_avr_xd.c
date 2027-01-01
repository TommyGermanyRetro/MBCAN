//*******************************************************************************
//* Steuerungsprogramm fuer das MBCAN-System									*
//* ATMega8 als Ersatz fuer zwei PCF8574									    *
//* 8-Bit-Input auf Port B+C													*
//* 8-Bit-Output auf Port D														*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_i2c_avr_xd.c										*
//* Erstelldatum:		03.08.2010												*
//* Aenderungen:		20.09.2010						  						*
//*******************************************************************************

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/twi.h>
#include <avr/wdt.h>
#include <stdio.h>
#include <stdlib.h>

//*******************************************************************************
//*  Definition TWCR-Register													*
//*******************************************************************************

#define TWCR_ACK   TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(1<<TWEA);  
#define TWCR_NACK  TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT);
#define TWCR_RESET TWCR = (1<<TWEN)|(1<<TWIE)|(1<<TWINT)|(1<<TWEA)|(1<<TWSTO); 

//*******************************************************************************
//*  Ein-/Ausgabe																*
//*******************************************************************************

volatile unsigned char input = 0; 
volatile unsigned char output = 0;

//*******************************************************************************
//*  Interruptroutine fuer das I2C-Interface									*
//*******************************************************************************

SIGNAL (TWI_vect)  
{
	// TWI-Statusregister prüfen und nötige Aktion bestimmen
	
	switch (TW_STATUS) 
	{
		// Slave Receiver 

		case 	TW_SR_SLA_ACK: 				// 0x60 Slave im Schreibmodus adressiert	
								TWCR_ACK;	// empfangsbereit mit ACK
								break;
	
		case 	TW_SR_DATA_ACK: 			// 0x80 Datenbyte wurde empfangen
								output=TWDR; // Daten auslesen
								TWCR_ACK;	
								break;

		// Slave transmitter

		case 	TW_ST_SLA_ACK: 				// 0xA8 Slave im Lesemodus adressiert
		case 	TW_ST_DATA_ACK: 			// 0xB8 Daten wurden angefordert
								TWDR=input;	// Daten eintragen
								TWCR_NACK;  // sendebereit ohne ACK
								break;

		case 	TW_ST_DATA_NACK: 			// 0xC0 Keine Daten mehr gefordert 
		case 	TW_SR_DATA_NACK: 			// 0x88 Keine Daten mehr gefordert
		case 	TW_ST_LAST_DATA: 			// 0xC8 Umschalten zum not addressed Slave Modus
		case 	TW_SR_STOP:      			// 0xA0 STOP empfangen
								TWCR_ACK;
								break;

		default: 	
    							TWCR_RESET;
								break;
	}
}

//*******************************************************************************
//*  Hauptprogramm																*
//*******************************************************************************

int main(void)
{
  	// Port D ist Output
	
	DDRD = 0xFF;

	// Port B ist Input
	
	DDRB = 0x00;

	DDRC = 0x00;
	
	// 100 kHz Busfrequenz

	TWBR = 32;
	
	// Vorteiler fuer I2C-Takt

	TWSR = 0;
	
	// Slave-Adresse

	TWAR = 64; 		
	
	// Control-Register parametrieren

	TWCR = (1<<TWEA) | (1<<TWEN) | (1<<TWIE);
	
	// Interrupt freigeben

	sei();

	// Watchdog initialisieren	

	wdt_enable(6);
	
	// Endlosschleife
	
	while(1)
	{
		input = ( PINC & 0x0f ) | ( ( PINB & 0x03 ) << 4 ) |  ( PINB & 0xc0 ) ;

		PORTD = output;

		if ( output == 0x0 ) wdt_reset(); 
	};

}




