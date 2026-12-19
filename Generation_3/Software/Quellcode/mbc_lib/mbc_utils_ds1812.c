//*******************************************************************************
//* Hardware-Funktionen												   			*
//* Funktionen zum Umgang mit dem DS1812										*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_utils_ds1812.c										*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		08.10.2022 - DS-Typ-Erkennung Temperaturberechnung		*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_utils_ds1812.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ 1-Wire fuer Seriennummer und Tempertur										+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Deklaration von Keywords zum DS1820										    =
//===============================================================================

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

// DS1820 Typenkennung

#define DS18S20			0x10		// 85 °C Typ (Faktor 1 bei Temperaturberechnung)
#define DS18B20			0x28		// 125 °C Typ (Faktor 16 bei Temperaturberechnung)


//===============================================================================
//= Deklaration von internen Funktionen											=
//===============================================================================

static uint8_t mbc_owi_reset ( void );
static uint8_t mbc_owi_bit_io ( uint8_t b );
static uint8_t mbc_owi_byte_wr ( uint8_t b );
static uint8_t mbc_owi_byte_rd ( void );
static uint8_t mbc_owi_rom_search( uint8_t diff, uint8_t *id );

//===============================================================================
//= Definition von internen Funktionen											=
//===============================================================================

//*******************************************************************************
//* Reset-Command senden													    *
//* Return:		Wenn Fehler dann 1												*
//*******************************************************************************

static uint8_t mbc_owi_reset ( void )
{
  	uint8_t err;

  	RESET(OWIPIN);							// PIN zuruecksetzen
  	SET_OUTPUT(OWIPIN);						// Datenrichtung auf Ausgang
	  
  	_delay_us( 480 );						// Warte 480 us
	  
	SET(OWIPIN);
  	SET_INPUT(OWIPIN);						// Datenrichtung auf Eingang
	  
  	_delay_us( 66 );						// Warte 66 us

  	err = GET(OWIPIN);						// Keine 1-Wire-Peripherie gefunden

  	_delay_us( 480 - 66 );					// Warte 414 us

  	if( GET(OWIPIN) == 0 )					// Kurzschluss identifiziert
  	{  
  		err = 1;
	}

  return err;
}

//*******************************************************************************
//* Kommunikationsschicht BIT auf dem 1-WIRE-Bus							    *
//* Return:		gelesenes Bit vom Bus											*
//*******************************************************************************

static uint8_t mbc_owi_bit_io ( uint8_t b )
{

  	RESET(OWIPIN);
	SET_OUTPUT(OWIPIN);						// Datenrichtung auf Ausgang

  	_delay_us( 1 );							// Warte 1 us

  	if( b )
	{
		SET(OWIPIN);
		SET_INPUT(OWIPIN);					// Datenrichtung auf Eingang
	}

  	_delay_us( 14 );						// Warte 14 us

  	if( GET(OWIPIN) == 0 )
	{
	   	b = 0;								// Sollte 0 gelesen werden
											// dann speicher eine 0
											// ansonsten bleibt es bei einer 1
	}

  	_delay_us( 45 );	   				    // Warte 45 us

	SET(OWIPIN);							// PULL-UP aktivieren
  	SET_INPUT(OWIPIN);						// Datenrichtung auf Eingang

  return b;
}

//*******************************************************************************
//* Kommunikationsschicht BYTE auf dem 1-WIRE-Bus							    *
//* Return:		zu schreibendes Byte auf den Bus								*
//*******************************************************************************

static uint8_t mbc_owi_byte_wr ( uint8_t b )
{
  	uint8_t i = 8, j;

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
//* Return:		gelesenes Byte auf dem Bus										*
//*******************************************************************************

static uint8_t mbc_owi_byte_rd ( void )
{
  return mbc_owi_byte_wr( 0xFF );
}

//*******************************************************************************
//* ROM-Search ausfuehren													    *
//* diff:		Device															*
//* id[]:		8 Bytes vom Bus													*
//* Return:		Naechstes Device												*
//*******************************************************************************

static uint8_t mbc_owi_rom_search( uint8_t diff, uint8_t *id )
{
  uint8_t i, j, next_diff;
  uint8_t b;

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
//= Definition von externen Funktionen											=
//===============================================================================

//*******************************************************************************
//*  Starte Temperaturmessung													*
//*******************************************************************************

void mbc_owi_start_tempmess ( void )
{
   // 1-Wire-Bus vorbereiten
   
   mbc_owi_reset() ;
   
   // Da nur ein Device erwartet wird ROM-Kommando = SKIP_ROM			

   mbc_owi_byte_wr( SKIP_ROM );	
   
   // Convert-Kommando ausfuehren		
   
   mbc_owi_byte_wr( CONVERT_T );

   modul.owi.f_owi_busy = TRUE;

}

//*******************************************************************************
//*  Lese Temperatur aus														*
//*******************************************************************************

void mbc_owi_read_tempmess ( void )
{
	uint16_t tmp;
  	float dtmp;
	char stmp[5];
  
	// 1-Wire-Bus vorbereiten
  
	mbc_owi_reset() ;

	// Da nur ein Device erwartet wird ROM-Kommando = SKIP_ROM
  
    mbc_owi_byte_wr( SKIP_ROM );

    // Lese-Kommado ausgeben
      
    mbc_owi_byte_wr( READ );			
      
    // low byte lesen und im Systemarray speichern
	  
    tmp = (uint16_t) mbc_owi_byte_rd();	
	
    // high byte lesen und im Systemarray speichern

	tmp = tmp | ( ( (uint16_t)  mbc_owi_byte_rd() ) << 8 );
	
	modul.owi.f_owi_value = tmp;
	
	dtmp = ((float) tmp) * 0.5;
	
	// Wenn der Typ DS18B20 genutzt wird rechne Messergebnis nochmal um
	
	if ( modul.owi.type == DS18B20 )
	{
		dtmp /= 8.0;
	}
	
	modul.owi.f_owi_value = dtmp;
	
	// Wandle Messergebnis in einen String
	
    dtostrf(dtmp,4,1,stmp);
  
    // A/D-Wert im Systemarray speichern

    MBC_TMP_1 = stmp[0];
    MBC_TMP_2 = stmp[1];
    MBC_TMP_3 = stmp[3];
  
    // Flags zuruecksetzen	

    modul.owi.f_owi_ready = FALSE;
 
}

//*******************************************************************************
//* Initialisiere 1-Wire-Interface												*
//* Return:		0 = kein DS1812 vorhanden										*
//*				1 = Erfolg														*
//*******************************************************************************

uint8_t mbc_owi_init ( void )
{
	uint8_t index;
	uint8_t id[8];
	uint8_t *ptr;
	
	modul.owi.f_owi_init = FALSE;
	modul.owi.f_owi_busy = FALSE;
	modul.owi.f_owi_ready = FALSE;
	modul.owi.f_owi_count = FALSE;
	modul.owi.type = DS18S20;

	if (mbc_owi_rom_search(SEARCH_FIRST,id) == PRESENCE_ERR)
	{	
		modul.owi.f_owi_init = FALSE;
		
		return (FALSE);
	}

	// Starte Messung um Sensor zu kalibirieren
	
	mbc_owi_start_tempmess();
	
	_delay_ms(10);

	// Schnittstelle als initialisiert kennzeichen

	modul.owi.f_owi_init = TRUE;
	
	// Seriennummer auslesen und im Systemarray speichern
	// Wenn sich die Seriennummer geaendert hat (Wechsel DS1820) 
	// dann ist der Rueckgabewert 0, ansonsten 1
	
	ptr = &MBC_SNR;
	
	for ( index = 0; index < 8; index ++)
	{
		*( ptr + 7 - index) = id[index];
	}
	
	// Sichere DS-Type fuer die Temperaturberechnung
	
	if ( id[0] == DS18B20 ) modul.owi.type = DS18B20;
	
	// Wenn noch kein Name vergeben war, dann trage die
	// Seriennummer mit einem fuehrenden '0x' ein und speichere 
	// den Namem im EEPROM
	
	ptr = &MBC_NAME;
	
	if (*ptr == 0xff)
	{
		// Trage '0x' ein
		
		*(ptr++) = 0x30;
		*ptr = 0x78;
		
		// Trage Seriennummer ein
			
		for ( index = 0; index < 8; index++ )
		{
			ptr++;
			
			if ( ( id[7-index] >> 4 ) < 0x0a)
			{
				*ptr = (id[7-index] >> 4) + 0x30;
			}
			else
			{
				*ptr = (id[7-index] >> 4) + 0x37;
			}
			
			ptr++;
			
			if ( ( id[7-index] & 0x0f ) < 0x0a)
			{
				*ptr = (id[7-index] & 0x0f) + 0x30;
			}
			else
			{
				*ptr = (id[7-index] & 0x0f) + 0x37;
			}
		}
		
		ptr++;
		
		// Fuelle die freien Bytes des Namens (max. 20 Bytes) mit dem Wert 0x81 auf
		
		*(ptr++) = 0x81;
		*ptr = 0x81;
		
		mbc_eeprom_write(EE_NAME);	
		
	}
	return (TRUE);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE 1-Wire																	+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------