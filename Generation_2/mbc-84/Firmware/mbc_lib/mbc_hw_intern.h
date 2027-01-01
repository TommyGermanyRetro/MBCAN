//*******************************************************************************
//* Hardware-Funktionen												   			*
//* Funktion zum Umgang mit den AVR-internen Hardwarekomponenten				*
//*******************************************************************************																								      */
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_hw_intern.h											*
//* Erstelldatum:		04.03.2010												*
//* Aenderungen:		---														*
//*******************************************************************************

#ifndef _mbc_hw_intern_h_
#define _mbc_hw_intern_h_   1

#include <avr/io.h>
#include <avr/interrupt.h>

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Allgemein																	+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//*  Definitionen																*
//*******************************************************************************

#ifndef F_CPU
 #define F_CPU  16000000UL
#endif

//*******************************************************************************
//* Struktur der Flags															*
//*******************************************************************************

typedef struct
{
	unsigned char init;				// Prio gemaess Maerklin-Protokoll
	unsigned char busy; 			// Command gemaess Maerklin-Protokoll
	unsigned char ready;			// Response gemaess Maerklin-Protokoll
	unsigned char change;			// Daten habne sich geaendert
	unsigned int  count;			// Universelles Zaehlregister

} flag_t;

//*******************************************************************************
//* HW-Flags der internen Komponeneten											*
//*******************************************************************************

extern flag_t f_cnt;				// TIMER1
extern flag_t f_led;				// LED-Traffic
extern flag_t f_adc;				// A/D-Wandler
extern flag_t f_owi;				// 1-Wire-Interface

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE Allgemein																+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ TIMER-/EVENT-/LED-Funktionen												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Definiert LED-Zustaende														*
//*******************************************************************************

#ifdef _AVR_IOM8_H_

#define AUS				0x0
#define EIN				0x1
#define GRUEN  			0x1
#define ROT    			0x2
#define ORANGE 			0x3
#define LED(a) 			PORTC = ( PINC & 0xfc ) | (a)

#endif

#ifdef _AVR_IOM168_H_

#define AUS				0x0
#define EIN				0x1
#define GRUEN  			0x1
#define ROT    			0x2
#define ORANGE 			0x3
#define LED(a) 			PORTC = ( PINC & 0xfc ) | (a)

#endif

#ifdef _AVR_IOM644_H_

#define AUS				0x0
#define EIN				0x4
#define GRUEN  			0x4
#define ROT    			0x8
#define ORANGE 			0xc
#define LED(a) 			PORTB = ( PINB & 0xf3 ) | (a)

#endif

//*******************************************************************************
//* Definiert die Taktlaenge für die Schaltzeit der LED							*
//*******************************************************************************

#define TEILER_4000 	( 65536UL - (  F_CPU / 256UL  ) )
#define TEILER_1000 	( 65536UL - (  F_CPU / 1024UL ) ) 
#define TEILER_500  	( 65536UL - (( F_CPU / 1024UL ) / 2UL ) )
#define TEILER_250  	( 65536UL - (( F_CPU / 1024UL ) / 4UL ) )
#define TEILER_100 	    ( 65536UL - (( F_CPU / 1024UL ) / 10UL ) )
#define TEILER_10  	    ( 65536UL - (( F_CPU / 1024UL ) / 100UL ) )

//*******************************************************************************
//* Definiert die externen Funktionen											*
//*******************************************************************************

unsigned char mbc_counter_init (unsigned char event);
unsigned char mbc_led_toggle_on  (unsigned char colour_on,unsigned char colour_off, unsigned int blockanzeige);
unsigned char mbc_led_toggle_off (unsigned char colour_off);
unsigned char mbc_time_tag (unsigned char init);
unsigned char mbc_led_traffic (void);

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE TIMER-/EVENT-/LED-Funktionen											+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ EEPROM-Funktionen															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//*  EEPROM-Inhalte																*
//*******************************************************************************

#define EEPROM 	__attribute__((section(".eeprom")))

//*******************************************************************************
//*  Nachrichtenstruktur im EEPROM												*
//*******************************************************************************

typedef struct
{
	unsigned int 	dec_base_addr;	// MM-Basisadresse des Decoders
	unsigned int 	dec_sys_type;	// Decodertyp 8/16 + m/o RM
	unsigned int	dec_mbc_type;	// Type der mbc-Decoder

} eeprm_t;

//*******************************************************************************
//*  Definition der externen Funktionen zum EEPROM								*
//*******************************************************************************

unsigned char mbc_eeprom_read(eeprm_t *para_ee);
unsigned char mbc_eeprom_write(eeprm_t *para_ee);

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE EEPROM-Funktionen														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ A/D-Wandler																	+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//*  Definition der externen Funktionen	zum A/D-Wandler							*
//*******************************************************************************

unsigned char mbc_adc_init();
unsigned int mbc_adc_read_vspg();
unsigned int mbc_adc_start_vspg();

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE A/D-Wandler															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ 1-Wire																		+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//*  Definition von Keywoertern fuer den 1-Wire-Bus								*
//*******************************************************************************

// DS1820-Kommandos

#define SKIP_ROM		0xCC		// Genereller Call aller DS-Einheiten
#define	SEARCH_ROM		0xF0		// DS suchen und ROM auslesen

// DS1820-Funktionen

#define CONVERT_T		0x44		// Temperaturmessung starten		
#define READ			0xBE		// RAM des DS auslesen
#define WRITE			0x4E		// RAM des DS beschreiben
#define EE_WRITE		0x48		// EEPROM des DS beschreiben
#define EE_RECALL		0xB8		// EEPROM des DS auslesen

// DS1820 Device-Handling

#define	SEARCH_FIRST	0xFF		// starte neue Suche
#define	PRESENCE_ERR	0xFF		// kein Sensor vorhanden
#define	DATA_ERR		0xFE		// Datenfehler
#define LAST_DEVICE		0x00		// letzter Sensor gefunden

// DS1820 PIN-Definition

#ifdef _AVR_IOM8_H_

	#define OWI_PIN	 PB0
	#define OWI_IN	 PINB
	#define OWI_OUT	 PORTB
	#define OWI_DDR	 DDRB

#endif

#ifdef _AVR_IOM168_H_

	#define OWI_PIN	 PB0
	#define OWI_IN	 PINB
	#define OWI_OUT	 PORTB
	#define OWI_DDR	 DDRB

#endif

#ifdef _AVR_IOM644_H_

	#define OWI_PIN	 PB0
	#define OWI_IN	 PINB
	#define OWI_OUT	 PORTB
	#define OWI_DDR	 DDRB

#endif


//*******************************************************************************
//*  Definition der externen Funktionen	zum 1-Wire-Interface					*
//*******************************************************************************

unsigned char mbc_owi_reset(void);
unsigned int mbc_owi_byte_wr( unsigned char b );
unsigned int mbc_owi_byte_rd( void );
unsigned char mbc_owi_rom_search( unsigned char diff, unsigned char *id );
unsigned int mbc_owi_read_tempmess( void );
unsigned int mbc_owi_start_tempmess( void );
unsigned char mbc_owi_init( unsigned char *id );

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE 1-Wire																	+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

#endif
