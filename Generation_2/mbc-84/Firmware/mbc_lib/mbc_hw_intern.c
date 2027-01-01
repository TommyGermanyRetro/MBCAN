//*******************************************************************************
//* Hardware-Funktionen												   			*
//* Funktion zum Umgang mit den AVR-internen Hardwarekomponenten				*
//*******************************************************************************																								      */
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_hw_intern.c											*
//* Erstelldatum:		04.03.2010												*
//* Aenderungen:		01.01.2027													*
//*******************************************************************************

#include "mbc_lib.h"

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Variable-Definitionen														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Statische Variable fuer das EEPROM											=
//===============================================================================

static unsigned int    EEPROM dec_base_addr;		// Basisadresse

//===============================================================================
//= Volatile Variable fuer den TIMER1											=
//===============================================================================

volatile unsigned char led_colour_on 			= AUS;	// LED-Farbe Toggle=1
volatile unsigned char led_colour_off			= AUS;	// LED-Farbe Toggle=0

volatile unsigned int  cnt_periode 				= 0;	// Teilerfaktor fuer Timer 1

volatile unsigned int  led_block_count 			= 0;	// Zaehler bei Blinken im Block
volatile unsigned int  led_block_count_max 		= 0;	// Maximalwert Blinken im Block	

volatile unsigned int  event_tag 				= 0;	// Ereigniszaehlerwert
volatile unsigned int  event_tag_max 			= 0;	// Maximalwert Ereigniszaehler

volatile unsigned char flag_led_display 		= 0;	// LED soll Status anzeigen
volatile unsigned char flag_led_block 			= 0;	// LED soll im Block blinken
volatile unsigned char flag_led_toggle_state 	= 0;    // Togglewert 1 oder 0
volatile unsigned char flag_led_traffic         = 0;	// LED-Traffic

//===============================================================================
//= Volatile Variable fuer den A/D-Wandler										=
//===============================================================================

volatile unsigned int adc_wert;							// Wandlerwert

//===============================================================================
//= Statusflags																	= 									    		
//===============================================================================

flag_t f_cnt;											// TIMER1
flag_t f_led;											// LED-Traffic
flag_t f_adc;											// A/D-Wandler
flag_t f_owi;											// 1-Wire-Interface

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE Variable-Definitionen													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ TIMER-/EVENT-/LED-Funktionen												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Deklaration von internen Funktionen zum TIMER1							    =
//===============================================================================

//*******************************************************************************
//*  Interruptroutine für Timer1 zur Steuerung der LED-Frequenz und der 		*
//*  Zeitereignisse fuer die Systemkomponenten ADC, 1-Wire und CAN				*
//*******************************************************************************

SIGNAL(SIG_OVERFLOW1)
{	
	static unsigned char intervall = 0;
	static unsigned char intsig_count = 0;
	static unsigned char led_toogle_ok = 0;
	static unsigned char led_traffic_on = 0;
		
	// Auswahl der Interruptfrequenz

	TCNT1 = cnt_periode;

	// Flag fuer Zeitereignisse erhoehen 
	
	intsig_count++;

	// Teste alle 0,1 s, ob das Traffic-LED
	// angezeigt werden soll - aber nur, wenn
	// Blinken nicht aktiv ist
	
    if (!flag_led_display)
	{
		if ( led_traffic_on )
		{
			LED(GRUEN);	

			led_traffic_on = 0;
			flag_led_traffic = 0;
		}
		
		if ( flag_led_traffic )
		{
			LED(ORANGE);
						
			led_traffic_on  = 1;
			flag_led_traffic = 0;
		}
		
	}    

	switch (intsig_count)
	{
		case 5:
				// Wenn 0,5 Sekunden vergangen dann togglen der LED
				// zulassen
				
				led_toogle_ok = 1;
				
				break;

      	case 10:
	
				// Wenn 1 Sekunde vergangen dann Eventzaehler erhoehen,
				// Interruptsignalzaehler zuruecksetzen unnd togglen
				// der LED zulassen
	
				intsig_count = 0;

				// Wenn Maximalwert des Eventzaehlers erreicht
				// dann zuruecksetzen
				
				if ( f_cnt.count <  event_tag_max ) 
				{ 
					f_cnt.count++;
					f_cnt.ready = 1;
				}
				else
				{
					f_cnt.count = 0;
				}

				led_toogle_ok = 1;
				
				break;
	}

	// LED soll Blinken und togglen ist erlaubt?
	
	if ( flag_led_display & led_toogle_ok )
	{
		
		// LED soll in Bloecken blinken um unterschiedliche Stati anzuzeigen?
		// Dann pruefe, ob die maximale Anzahl der Blinksequenz erreicht ist

		if (flag_led_block) 
		{	
			led_block_count++;
			
			// Neustart des Blocks?
			// Dann aktive Anzeige mit intervall = 1

			if (led_block_count == 1)
			{ 
				intervall = 1;
			}

			// Blockanzahl erreicht?
			// Dann passive Anzeige mit intervall = 0

			if (led_block_count > led_block_count_max)
			{
				intervall = 0;
			}

			// Blockpause von 2 Zyklen abgeschlossen?
			// Dann Neustart des Blocks initiieren

			if (led_block_count > led_block_count_max + 1)
			{
				led_block_count = 0;
			}
			
		}

		// LED soll nur blinken

		else
		{
			intervall = 1;

		}

		// Toggle das LED 

		if (flag_led_toggle_state)
		{	
			LED(led_colour_off);
			flag_led_toggle_state = 0;
		}
		else
		{	
			if (intervall)
			{	
				LED(led_colour_on);
			}
			else
			{
				LED(led_colour_off);
			}

			flag_led_toggle_state = 1;
		}

		// Toggleflag zuruecksetzen
		
		led_toogle_ok = 0;
	
	}

}

//===============================================================================
//= Deklaration von externen Funktionen zum TIMER1							    =
//===============================================================================

//*******************************************************************************
//* Timer1 starten																*
//* event:		Maximalwert zum Eventzaehler									*
//*******************************************************************************

unsigned char mbc_counter_init (unsigned char event)
{
    // LED-Anzeigen initialisieren
	
	led_colour_on    			= GRUEN;
    led_colour_off   			= AUS;

	// Alle Flags loeschen

    flag_led_display      		= 0;
    flag_led_block	    		= 0;
	flag_led_toggle_state		= 0;
	flag_led_display 			= 0;
	
	// Countregister setzen in ms
	
	TCNT1 = TEILER_100;

	cnt_periode = TEILER_100;
	
	// Interrupt freigeben

	#ifdef _AVR_IOM8_H_
	
	   TCCR1B = 0x5;
	   TIMSK |= ( 1 << TOIE1 );

	#endif

	#ifdef _AVR_IOM168_H_

	   TCCR1B = 0x5;
	   TIMSK1 |= ( 1 << TOIE1 );

	#endif

	#ifdef _AVR_IOM644_H_

	   TCCR1B = 0x5;
	   TIMSK1 |= ( 1 << TOIE1 );

	#endif

	// Maximalwert des Eventzaehlers

	event_tag_max = event;

	// Timer als initialisiert kennzeichnen
	
	f_cnt.init = 1;
	f_cnt.busy = 0;
	f_cnt.ready = 0;
	f_cnt.count = 0;

	return (f_cnt.init);	
}

//*******************************************************************************
//* Timer1 LED-Blinken ein														*
//* colour_on:		Farbe wenn Toggle = 1									    *
//* colour_off:		Farbe wenn Toggle = 0									    *
//* blockanzeige:	Anzahl der Wiederholungen, bei 0 kontinuierlich			    *
//*******************************************************************************

unsigned char mbc_led_toggle_on (unsigned char colour_on,unsigned char colour_off, unsigned int blockanzeige)
{
	if (f_cnt.init)
	{
		led_colour_on  		= colour_on;
		led_colour_off 		= colour_off;

		// Wenn Blockanzeige, dass Flag setzen und Zähler initialisieren
		// Sonst Flag loeschen
		
		if (blockanzeige > 0)
		{	
			led_block_count_max = blockanzeige * 2;
			led_block_count 	= 0;
			flag_led_block 		= 1;
		}
		else
		{
			flag_led_block      = 0;
		}		
		
		flag_led_toggle_state 	= 0;
		flag_led_display 	    = 1;

		LED(colour_off);

	}

	return (f_cnt.init);	
}

//*******************************************************************************
//* Timer1 LED-Blinken aus														*
//* colour_off:	Farbe wenn Toggle = 0										    *
//*******************************************************************************

unsigned char mbc_led_toggle_off (unsigned char colour_off)
{
	// Alle Flags zuruecksetzen
	
	flag_led_display 			= 0;
	flag_led_toggle_state		= 0;
	flag_led_block 				= 0;

	// LED ausschalten
	
	LED(colour_off);

	return (1);	
}

//*******************************************************************************
//* Traffic-Anzeige anfordern													*
//*******************************************************************************

unsigned char mbc_led_traffic (void)
{
	flag_led_traffic = 1;

	return (1);	
}


//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE TIMER-/EVENT-/LED-Funktionen											+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ EEPROM-Funktionen															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Deklaration von externen Funktionen zum EEPROM							    =
//===============================================================================

//*******************************************************************************
//* Daten aus dem EEPROM auslesen											    *
//* ee:	Datenstruktur mit Parametern										    *
//*******************************************************************************

unsigned char mbc_eeprom_read(eeprm_t *para_ee)
{
	while (!eeprom_is_ready());
   	para_ee->dec_base_addr = (unsigned int) eeprom_read_word (&dec_base_addr);

	return (1);

}

//*******************************************************************************
//* Daten in das EEPROM schreiben											    *
//* ee:	Datenstruktur mit Parametern										    *
//*******************************************************************************

unsigned char mbc_eeprom_write(eeprm_t *para_ee)
{
	while (!eeprom_is_ready());
	eeprom_write_word (&dec_base_addr,para_ee->dec_base_addr);

	return (1);

}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE EEPROM-Funktionen														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ A/D-Wandler																	+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Deklaration von internen Funktionen zum A/D-Wandler						    =
//===============================================================================

//*******************************************************************************
//*  Interruptroutine A/D-Wandler												*
//*******************************************************************************

volatile unsigned int adc_wert;

SIGNAL(SIG_ADC)
{	

	adc_wert = (unsigned int) ADC; 

	f_adc.busy  = 0;
	f_adc.ready = 1;

}

//===============================================================================
//= Deklaration von externen Funktionen zum A/D-Wandler						    =
//===============================================================================

//*******************************************************************************
//*  Initialisiere A/D-Wandler													*
//*******************************************************************************

unsigned char mbc_adc_init()
{
	#ifdef _AVR_IOM8_H_
	
	// Initialisiere ADC
	// 1-Shot-Wandlung, Teiler 128, Interrupt freigegeben
	// Input auf PC3, Referenz AREF (+5 V)

		ADCSRA = 0x8f;
		ADMUX  = 0x03;

	#endif

	#ifdef _AVR_IOM168_H_

	// Initialisiere ADC
	// 1-Shot-Wandlung, Teiler 128, Interrupt freigegeben
	// Input auf PC3, Externe AREF

		ADCSRA = 0x8f;
		ADCSRB = 0x00;
		ADMUX  = 0x03;

	#endif

	#ifdef _AVR_IOM644_H_

	// Initialisiere ADC
	// 1-Shot-Wandlung, Teiler 128, Interrupt freigegeben
	// Input auf PA0, Interne 2,56-V-Referenz

		ADCSRA = 0x8f;
		ADMUX  = 0xc0;

	#endif

	// Erste Wandlung starten um A/D-Wandler zu kalibrieren

	mbc_adc_start_vspg();

	f_adc.init =  1;
	f_adc.ready = 0;

	return(1);
}

//*******************************************************************************
//*  Hole Wandlungsergebnis ab													*
//*  Rueckgabe:	Wandlerergebnis													*
//*******************************************************************************

unsigned int mbc_adc_read_vspg()
{
	#ifdef _AVR_IOM8_H_
		unsigned int vspg;
	#endif

	// Flag zuruecksetzen
	
	f_adc.ready = 0;

	// A/D-Wert zurueckgeben

	#ifdef _AVR_IOM8_H_
	
		// Spannungsteiler 9k1/1k1, AREF = 5 V
		// Skala der CS2: 0 = 9 V, 659 = 27 V

		vspg = (unsigned int) ( ( (unsigned long) adc_wert * 424UL ) / 256UL );

		if (vspg < 330) return (0);

		return ( vspg - 330 ); 

	#endif

	#ifdef _AVR_IOM168_H_
	
		return ( adc_wert - 30 ); 

	#endif

	#ifdef _AVR_IOM644_H_
	
		return ( ( ( adc_wert / 2 ) - 30 ) *2 ); 

	#endif

	return (0);


}

//*******************************************************************************
//*  Starte Wandlung															*
//*******************************************************************************

unsigned int mbc_adc_start_vspg()
{
	// Wandlung starten
	
	ADCSRA |= 0x40;

	f_adc.busy = 1;

	return (1); 
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE A/D-Wandler															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ 1-Wire																		+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Deklaration von internen Funktionen zum 1-Wire-Interface				    =
//===============================================================================

//*******************************************************************************
//* Reset-Command senden													    *
//*																				*
//* err:	Wenn Fehler dann 1													*
//*******************************************************************************

unsigned char mbc_owi_reset(void)
{
  	unsigned char err;

  	OWI_OUT &= ~(1<<OWI_PIN);				// PIN zuruecksetzen

  	OWI_DDR |= 1<<OWI_PIN;					// Datenrichtung auf Ausgang

  	_delay_us( 480 );						// Warte 480 us

  	OWI_DDR &= ~(1<<OWI_PIN);				// Datenrichtung auf Eingang

  	_delay_us( 66 );						// Warte 66 us

  	err = OWI_IN & (1<<OWI_PIN);			// Keine 1-Wire-Peripherie gefunden

  	_delay_us( 480 - 66 );					// Warte 414 us

  	if( (OWI_IN & (1<<OWI_PIN)) == 0 )		// Kurzschluss identifiziert
  	{  
  		err = 1;
	}

  return err;
}

//*******************************************************************************
//* Kommunikationsschicht BIT auf dem 1-WIRE-Bus							    *
//*																				*
//* b:		gelesenes Bit vom Bus												*
//*******************************************************************************

unsigned char mbc_owi_bit_io( unsigned char b )
{

  	OWI_DDR |= 1<<OWI_PIN;					// Datenrichtung auf Ausgang

  	_delay_us( 1 );							// Warte 1 us

  	if( b )
	{
		OWI_DDR &= ~(1<<OWI_PIN);			// Datenrichtung auf Eingang
	}

  	_delay_us( 15 - 1 );					// Warte 14 us

  	if( (OWI_IN & (1<<OWI_PIN)) == 0 )
	{
	   	b = 0;								// Sollte 0 gelesen werden
											// dann speicher eine 0
											// ansonsten bleibt es bei einer 1
	}

  	_delay_us( 60 - 15 );					// Warte 45 us

  	OWI_DDR &= ~(1<<OWI_PIN);				// Datenrichtung auf Eingang

  return b;
}

//*******************************************************************************
//* Kommunikationsschicht BYTE auf dem 1-WIRE-Bus							    *
//*																				*
//* b:		zu schreibendes Byte auf den Bus									*
//*******************************************************************************

unsigned int mbc_owi_byte_wr( unsigned char b )
{
  	unsigned char i = 8, j;

  	do
	{
    	j = mbc_owi_bit_io( b & 1 );

    	b >>= 1;

    	if( j )	b |= 0x80;

  	}while( --i );

  return b;
}

//*******************************************************************************
//* Kommunikationsschicht BYTE auf dem 1-WIRE-Bus							    *
//*																				*
//* b:		gelesenes Byte auf dem Bus											*
//*******************************************************************************

unsigned int mbc_owi_byte_rd( void )
{
  return mbc_owi_byte_wr( 0xFF );
}

//*******************************************************************************
//* ROM-Search ausfuehren													    *
//*																				*
//* diff:		Device															*
//* id[]:		8 Bytes vom Bus													*
//*******************************************************************************

unsigned char mbc_owi_rom_search( unsigned char diff, unsigned char *id )
{
  unsigned char i, j, next_diff;
  unsigned char b;

  if( mbc_owi_reset() )  return PRESENCE_ERR;	// Keine 1-Wire-Peripherie gefunden
  
  mbc_owi_byte_wr( SEARCH_ROM );				// ROM search Kommando
  
  next_diff = LAST_DEVICE;						// Peripheriezeiger auf Ende
  
  i = 8 * 8;									// 8 Bytes Seriennummer
  
  do
  {
    j = 8;										// 8 Bits
    
	do
	{
      b = mbc_owi_bit_io( 1 );					// Lese Bit
      
	  if( mbc_owi_bit_io( 1 ) )					// Lese complementaeres Bit
	  {			
		if( b )									// Beidesmal 1? Dann Datenfehler
	  	{
			return DATA_ERR;					
		}
      }

	  else
	  {

		if( !b )								// Beidesmal 0? Dann 2 Devices
		{				
	  		if( diff > i || ((*id & 1) && diff != i) )
			{
	    		b = 1;							// Nun 1
	    		next_diff = i;					// Naechster Durchlauf 0
	  		}
		}
      }

      mbc_owi_bit_io( b );     					// Schreibe Bit
      
	  *id >>= 1;
      
	  if( b )									// Speichere Bit
	  {
	  	*id |= 0x80;
	  }

      i--;

    }while( --j );
    
	id++;										// Naechstes Byte
  
  }while( i );
  
  return next_diff;								// zum weiteren Suchlauf
}

//===============================================================================
//= Deklaration von externen Funktionen zum 1-Wire-Interface				    =
//===============================================================================

//*******************************************************************************
//*  Starte Temperaturmessung													*
//*******************************************************************************

unsigned int mbc_owi_start_tempmess( void )
{
   // 1-Wire-Bus vorbereiten
   
   mbc_owi_reset() ;
   
   // Da nur ein Device erwartet wird ROM-Kommando = SKIP_ROM			

   mbc_owi_byte_wr( SKIP_ROM );	
   
   // Convert-Kommando ausfuehren		
   
   mbc_owi_byte_wr( CONVERT_T );

   f_owi.busy = 1;
   
   return (1);
}

//*******************************************************************************
//*  Lese Temperatur aus														*
//*******************************************************************************

unsigned int mbc_owi_read_tempmess( void )
{
  unsigned int temp = 0;

  // 1-Wire-Bus vorbereiten
  
  mbc_owi_reset() ;

  // Da nur ein Device erwartet wird ROM-Kommando = SKIP_ROM
  
  mbc_owi_byte_wr( SKIP_ROM );

  // Lese-Kommado ausgeben
      
  mbc_owi_byte_wr( READ );			
      
  // low byte lesen
	  
  temp = mbc_owi_byte_rd();			
      
  // high byte lesen

  temp |= (unsigned int) mbc_owi_byte_rd() << 8;		
      
  // Flags zuruecksetzen	

  f_owi.ready = 0;
  
  return (temp);
 
}

//*******************************************************************************
//*  Initialisiere 1-Wire-Interface												*
//*******************************************************************************

unsigned char mbc_owi_init( unsigned char *id )
{
	if (mbc_owi_rom_search(SEARCH_FIRST,id) == PRESENCE_ERR)
	{	
		f_owi.init = 0;
		
		return (0);
	}

	// Starte Messung um Sensor zu kalibirieren
	
	mbc_owi_start_tempmess();
	
	_delay_ms(10);

	// Schnittstelle als initialisiert kennzeichen

	f_owi.init = 1;
	
	return (1);

}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE 1-Wire																	+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
