//*******************************************************************************
//* Drehscheiben-Funktionen													    *
//* ATMega644P-Controller fuer MBCAN	   										*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_drehscheibe.c									    *
//* Erstelldatum:		27.12.2022												*
//* Aenderungen:		---								  						*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_drehscheibe.h"
#include "mbc_i2c_port.h"
#include "mbc_94.h"
#include "mbc_s88.h"
#include <string.h>

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ extern verfuegbare Strukturvariable											+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

ds_t ds;

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ interne	Variablen															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Definition der CAN-Nachrichten zur Loksteuerung								*
//*******************************************************************************

// {PRIO,CAN_ID,HASH_H,HASH_L,DLC,D0,D1,D2,D3,D4,D5,D6,D7}

uint8_t can_msg_speed[13] = {0x00,0x08,0x03,0x00,0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
uint8_t can_msg_dir[13]   = {0x00,0x0a,0x03,0x00,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
uint8_t can_msg_fx[13]    = {0x00,0x0c,0x03,0x00,0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
	
#define BUEHNE_SPEED			0x08
#define BUEHNE_DIR				0x0A
#define BUEHNE_FX				0x0C
#define BUEHNE_VORWAERTS		1
#define BUEHNE_RUECKWAERTS		2
#define BUEHNE_F_LICHT			0
#define BUEHNE_F_VOR			17
#define BUEHNE_F_RUECK			18
#define BUEHNE_F_STOP			19
#define BUEHNE_F_MANUELL		20
#define BUEHNE_F_POS			21
#define BUEHNE_F_SIGNAL_1		22
#define BUEHNE_F_SIGNAL_2		23
#define BUEHNE_S_MAX			8
#define BUEHNE_S_MIN			1
#define BUEHNE_S_STOPP          0

#define OFF						0
#define ON						1
#define TOGGLE                  2

#define L_CAN					0
#define L_KEYBOARD              1

#define LCD_ONLY                0
#define LCD_CAN                 1

//*******************************************************************************
//* Keyboard Tastatur															*
//*******************************************************************************

#define TASTE_POS_MINUS			MBC94_KB_TASTE_1
#define TASTE_POS_PLUS			MBC94_KB_TASTE_2
#define TASTE_DOWN        		MBC94_KB_TASTE_3
#define TASTE_UP				MBC94_KB_TASTE_4
#define TASTE_START				MBC94_KB_TASTE_5
#define TASTE_STOP				MBC94_KB_TASTE_6
#define TASTE_INV				MBC94_KB_TASTE_7
#define TASTE_LICHT				MBC94_KB_TASTE_8


//*******************************************************************************
//* Buehnenparameter															*
//*******************************************************************************

// Ziel/Start-Anzeigestring LCD

char pos[17][3] = {{"  \0"},{" 1\0"},{" 2\0"},{" 3\0"},{" 4\0"},{" 5\0"},{" 6\0"},{" 7\0"},{" 8\0"},{" 9\0"},{"10\0"},{"11\0"},{"12\0"},{"13\0"},{"14\0"},{"15\0"},{"16\0"}};

// Stopp-Winkel
	
#define W_STOPP                 25
	
// Signalindikatoren

#define SIG_1_AN				1
#define SIG_2_AN				2
#define SIG_1_2_AN				3
#define SIG_1_2_AUS				4

// Automatensteps

#define STEP_AUS				0
#define STEP_SIGNAL_AUS			1
#define STEP_BUEHNE_RICHTUNG	5
#define STEP_BUEHNE_START		10
#define STEP_BUEHNE_FAHRT		30
#define STEP_BUEHNE_STOPP		32
#define STEP_BUEHNE_ZIEL		33

// Initiale Winkel der Gleisanschluesse

#define G01						0
#define G02						0x0f53
#define G03						0x0e87
#define G04						0x0dd9
#define G05						0x0d2c
#define G06						0x0bf2
#define G07						0x0956
#define G08						0x08ad
#define G09						0x0803
#define G10						0x0757
#define G11						0x068c
#define G12						0x05de
#define G13						0x0532
#define G14						0x03f6
#define G15						0x0155
#define G16						0x00aa

uint16_t gleis_winkel[17] = {0,G01,G02,G03,G04,G05,G06,G07,G08,G09,G10,G11,G12,G13,G14,G15,G16};

// Maske fuer befahrbare Gleise

uint8_t gleis_befahrbar[17] = {0,1,0,0,0,0,1,0,1,1,1,1,1,1,1,1,0};

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ interne Funktionen															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

void mbc_drehscheibe_signal(uint8_t index);
void mbc_drehscheibe_position();
uint8_t mbc_drehscheibe_gleis_erlaubt(uint8_t gleis);
uint8_t mbc_drehscheibe_gleisvorwahl(uint8_t gleis);
void mbc_drehscheibe_speed(double faktor);
void mbc_drehscheibe_dir(uint8_t send);
void mbc_drehscheibe_licht(uint8_t state, uint8_t mode);
void mbc_drehscheibe_fx_gui(uint8_t dir,uint8_t on);
void mbc_drehscheibe_winkel();

//*******************************************************************************
//* Signalbilder einstellen														*
//* index:	1 = Signal am Haeuschen freigeben									*
//*			2 = Signal an der gegeueberliegenden Seite freigeben				*
//*			3 = Beide Signale freigeben											*
//*			4 = Beide Signale sperren											*
//*******************************************************************************

void mbc_drehscheibe_signal(uint8_t index)
{
	switch(index)
	{
		// Signal am Haeuschen der Buehne freigeben
		
		case SIG_1_AN:
		
			mbc_drehscheibe_fx_gui(BUEHNE_F_SIGNAL_1,ON);
			
			mbc_94_lcd_wchr(4,5,MBC94_LCD_GC_CHAR1);
			mbc_94_lcd_wchr(4,11,MBC94_LCD_GC_CHAR0);
		
		break;
		
		// Signal an der gegeueberliegenden Seite freigeben
		
		case SIG_2_AN:
		
			mbc_drehscheibe_fx_gui(BUEHNE_F_SIGNAL_2,ON);
			
			mbc_94_lcd_wchr(4,5,MBC94_LCD_GC_CHAR0);
			mbc_94_lcd_wchr(4,11,MBC94_LCD_GC_CHAR1);
		
		break;
		
		// Beide Signale freigeben
		
		case SIG_1_2_AN:
		
			mbc_drehscheibe_fx_gui(BUEHNE_F_SIGNAL_1,ON);
			mbc_drehscheibe_fx_gui(BUEHNE_F_SIGNAL_2,ON);
			
			mbc_94_lcd_wchr(4,5,MBC94_LCD_GC_CHAR1);
			mbc_94_lcd_wchr(4,11,MBC94_LCD_GC_CHAR1);
			
		break;
		
		// Beide Signale sperren
		
		case SIG_1_2_AUS:
		
			mbc_drehscheibe_fx_gui(BUEHNE_F_SIGNAL_1,OFF);
			mbc_drehscheibe_fx_gui(BUEHNE_F_SIGNAL_2,OFF);
			
			mbc_94_lcd_wchr(4,5,MBC94_LCD_GC_CHAR0);
			mbc_94_lcd_wchr(4,11,MBC94_LCD_GC_CHAR0);
		
		break;
	}
}

//*******************************************************************************
//* Signale und Position an GUI senden											*
//*******************************************************************************

void mbc_drehscheibe_position()
{
	uint8_t index;
	uint8_t gegengleis;
	
	if ((MBC_85_POS + 8) > 16)
	{
		gegengleis = MBC_85_POS - 8;
	}
	else
	{
		gegengleis = MBC_85_POS + 8;
	}
	
	// Gleissperrsignale stellen entsprechend befahrbarer und belegter Gleise
	
	switch (MBC_85_POS)
	{
		case 1: 
				if ((!s88.parameter[0][0]) && ds.gleis_befahrbar[MBC_85_POS]) mbc_drehscheibe_signal(SIG_1_AN);  
				if ((!s88.parameter[3][0]) && ds.gleis_befahrbar[gegengleis]) mbc_drehscheibe_signal(SIG_2_AN); 
		break;
		
		case 2: 
				if ((!s88.parameter[4][0]) && ds.gleis_befahrbar[gegengleis]) mbc_drehscheibe_signal(SIG_2_AN); 
		break;
			
		case 3:	
				if ((!s88.parameter[5][0]) && ds.gleis_befahrbar[gegengleis]) mbc_drehscheibe_signal(SIG_2_AN); 
		break;
			
		case 4: 
				if ((!s88.parameter[6][0]) && ds.gleis_befahrbar[gegengleis]) mbc_drehscheibe_signal(SIG_2_AN); 
		break;
			
		case 5: 
				if ((!s88.parameter[7][0]) && ds.gleis_befahrbar[gegengleis]) mbc_drehscheibe_signal(SIG_2_AN); 
		break;
		
		case 6: 
				if ((!s88.parameter[1][0]) && ds.gleis_befahrbar[MBC_85_POS]) mbc_drehscheibe_signal(SIG_1_AN); 
				if ((!s88.parameter[8][0]) && ds.gleis_befahrbar[gegengleis]) mbc_drehscheibe_signal(SIG_2_AN); 
		break;
		
		case 7: 
				if ((!s88.parameter[9][0]) && ds.gleis_befahrbar[gegengleis]) mbc_drehscheibe_signal(SIG_2_AN); 
		break;
		
		case 8: 
				if ((!s88.parameter[2][0]) && ds.gleis_befahrbar[MBC_85_POS]) mbc_drehscheibe_signal(SIG_1_AN); 
		break;
		
		case 9: 
				if ((!s88.parameter[3][0]) && ds.gleis_befahrbar[MBC_85_POS]) mbc_drehscheibe_signal(SIG_1_AN); 
				if ((!s88.parameter[0][0]) && ds.gleis_befahrbar[gegengleis]) mbc_drehscheibe_signal(SIG_2_AN); 
		break;
		
		case 10:
				if ((!s88.parameter[4][0]) && ds.gleis_befahrbar[MBC_85_POS]) mbc_drehscheibe_signal(SIG_1_AN); 
		break;
			
		case 11:
				if ((!s88.parameter[5][0]) && ds.gleis_befahrbar[MBC_85_POS]) mbc_drehscheibe_signal(SIG_1_AN); 
		break;
			
		case 12:
				if ((!s88.parameter[6][0]) && ds.gleis_befahrbar[MBC_85_POS]) mbc_drehscheibe_signal(SIG_1_AN); 
		break;		
			
		case 13: 
				if ((!s88.parameter[7][0]) && ds.gleis_befahrbar[MBC_85_POS]) mbc_drehscheibe_signal(SIG_1_AN); 
		break;
		
		case 14: 
				if ((!s88.parameter[8][0]) && ds.gleis_befahrbar[MBC_85_POS]) mbc_drehscheibe_signal(SIG_1_AN); 
				if ((!s88.parameter[1][0]) && ds.gleis_befahrbar[gegengleis]) mbc_drehscheibe_signal(SIG_2_AN); 
		break;
		
		case 15: 
				if ((!s88.parameter[9][0]) && ds.gleis_befahrbar[MBC_85_POS]) mbc_drehscheibe_signal(SIG_1_AN); 
		break;
		
		case 16: 
				if ((!s88.parameter[2][0]) && ds.gleis_befahrbar[gegengleis]) mbc_drehscheibe_signal(SIG_2_AN); 
		break;
	}
		
	// Alle Positions-ICONS loeschen
	
	for ( index = 1; index < 17; index++ )
	{
		mbc_drehscheibe_fx_gui(index,OFF);
		_delay_ms(2);
	}
	
	// Letzte erreichte Position in GUI anzeigen
	
	mbc_drehscheibe_fx_gui(MBC_85_POS,ON);
	
}

//*******************************************************************************
//* Winkel auslesen																*
//* Rueckgabe: ausgelesener Winkel												*
//*******************************************************************************

void mbc_drehscheibe_winkel()
{
	uint16_t ang;
	char winkel[7];
	double gleis_deg;
	
	// Hole Rohdaten zum Winkel
	
	ang = mbc_i2c_AS5600_getRawAngle();
			
	// Wende Offset an um Position 0 auch Winkel 0 zuzuweisen
	
	if (ang < ds.gleis_offset)										
	{
		ds.gleis_ang = 4095 - ds.gleis_offset + ang;
	}
	else  
	{   
		ds.gleis_ang = ang - ds.gleis_offset;
	}
	
	gleis_deg = ((double) ds.gleis_ang * 0.087890625);
	
	// Gebe Winkel auf dem LCD-Display aus
	
	dtostrf(gleis_deg,6,1,winkel);
	mbc_94_lcd_wstr(3,3,winkel);
	mbc_94_lcd_wstr(3,14,mbc_num2hexstring(ds.gleis_ang,3));
}

//*******************************************************************************
//* Gleis vorhanden auf eine der beiden Seiten der Drehbuehne?					*
//* gleis:	Zielgleisanschluss													*
//*******************************************************************************

uint8_t mbc_drehscheibe_gleis_erlaubt(uint8_t gleis)
{
	uint8_t gegengleis;	
		
	// Gibt es am Zielgleis auch wirklich befahrbare Gleise?
	// Wenn nein, dann beende Funktion und gehe zurueck
		
	if ((gleis + 8) > 16)
	{
		gegengleis = gleis - 8;
	}
	else
	{
		gegengleis = gleis + 8;
	}
		
	if (!ds.gleis_befahrbar[gleis] && !ds.gleis_befahrbar[gegengleis])
	{
		return(0);
	}
	
	return(1);
}

//*******************************************************************************
//* Gleisvorwahlautomat starten													*
//* gleis:	Zielgleisanschluss													*
//*******************************************************************************

uint8_t mbc_drehscheibe_gleisvorwahl(uint8_t gleis)
{	
	// Gleis ausgewaehlt an dem sich die Buehne schon befindet? Dann
	// setze ICON in der GUI wieder zurueck
	
	if ( gleis == MBC_85_POS )
	{
		mbc_drehscheibe_fx_gui(MBC_85_POS,ON);
		
		return(0);
	}
	
	// Gibt es am Zielgleis auch wirklich befahrbare Gleise?
	// Wenn nein, dann beende Funktion und gehe zurueck
	
	if (!mbc_drehscheibe_gleis_erlaubt(gleis)) 
	{
		mbc_drehscheibe_fx_gui(MBC_85_POS,ON);
				
		return(0);
	}
	
	// Richtung bestimmen in der gedreht werden soll
	// Es wird immer der kürzeste Weg gefahren
	// Lege ausserdem den Zielwinkel fest sowie bei Mehrfachschritten die naechste Zielposition
	
	if ( gleis > MBC_85_POS )
	{
		if ( gleis - MBC_85_POS < 8 )
		{
			ds.buehne_dir = BUEHNE_VORWAERTS;
			ds.gleis_des = gleis;
			ds.gleis_des_ang = ds.gleis_winkel[gleis];
			ds.gleis_pos_next = MBC_85_POS;
			if (++ds.gleis_pos_next > 16) ds.gleis_pos_next = 1;
		}
		else
		{
			ds.buehne_dir = BUEHNE_RUECKWAERTS;
			ds.gleis_des_ang = ds.gleis_winkel[gleis];
			ds.gleis_des = gleis;
			ds.gleis_pos_next = MBC_85_POS;
			if (--ds.gleis_pos_next == 0) ds.gleis_pos_next = 16;
		}
	}
	
	if ( gleis < MBC_85_POS )
	{
		if (MBC_85_POS - gleis < 8 )
		{
			ds.buehne_dir = BUEHNE_RUECKWAERTS;
			ds.gleis_des_ang = ds.gleis_winkel[gleis];
			ds.gleis_des = gleis;
			ds.gleis_pos_next = MBC_85_POS;
			if (--ds.gleis_pos_next == 0) ds.gleis_pos_next = 16;
		}
		else
		{
			ds.buehne_dir = BUEHNE_VORWAERTS;
			ds.gleis_des_ang = ds.gleis_winkel[gleis];
			ds.gleis_des = gleis;
			ds.gleis_pos_next = MBC_85_POS;
			if (++ds.gleis_pos_next > 16) ds.gleis_pos_next = 1;
		}
		
	}
	
	// Gebe Drehrichtung zur Info an die GUI aus
	
	if (ds.buehne_dir == BUEHNE_VORWAERTS)
	{
		mbc_drehscheibe_fx_gui(BUEHNE_F_VOR,ON);
	}
	else
	{
		mbc_drehscheibe_fx_gui(BUEHNE_F_RUECK,ON);
	}
	
	// LCD-Anzeige aktualisieren
								
	mbc_94_lcd_wstr(2,10,pos[ds.gleis_des]);

	// Starte Automat
	
	ds.buehne_automat = STEP_SIGNAL_AUS;
	
	return(1);
}

//*******************************************************************************
//* Geschwindigkeit setzen														*
//* faktor: 8 = 100 %, 6 = 75 %, 4 = 50 %, 2 = 25 %								*
//*******************************************************************************

void mbc_drehscheibe_speed(double faktor)
{
	uint16_t speed;
	
	speed = (uint16_t) ((double) MBC_85_MMLOK_G * faktor/2);
	
	can_msg_speed[D2] = 0x40;
	can_msg_speed[D3] = MBC_85_MMLOK;
	can_msg_speed[D4] = (uint8_t) ( ( speed & 0xff00 ) >> 8 );
	can_msg_speed[D5] = (uint8_t) ( speed & 0x00ff );
	
	while(!mbc_can_send_message(can_msg_speed,CAN_MBCAN));
}

//*******************************************************************************
//* Richtung der Buehne setzen und im LCD-Display anzeigen						*
//* send: 0 = nur LCD  1 = CAN und LCD
//*******************************************************************************

void mbc_drehscheibe_dir(uint8_t send)
{
	if ( send )
	{
		can_msg_dir[D2] = 0x40;
		can_msg_dir[D3] = MBC_85_MMLOK;
		can_msg_dir[D4] = ds.buehne_dir;
	
		while(!mbc_can_send_message(can_msg_dir,CAN_MBCAN));
	}
	
	if ( ds.buehne_dir == BUEHNE_VORWAERTS )
	{
		mbc_94_lcd_wstr(2,16,">");
	}
	else
	{
		mbc_94_lcd_wstr(2,16,"<");
	}
}

//*******************************************************************************
//* Funktionssymbol in der GUI der CS2/3 und MS2 setzen/loeschen				*
//* fx:	Funktionsnummer															*
//* state: ON/OFF																*
//*******************************************************************************

void mbc_drehscheibe_fx_gui(uint8_t fx,uint8_t state)
{
	can_msg_fx[D2] = 0x40;
	can_msg_fx[D3] = MBC_85_MMLOK;
	can_msg_fx[D4] = fx;
	can_msg_fx[D5] = state;

	while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));
}

//*******************************************************************************
//* Funktionssymbol in der GUI der CS2/3 und MS2 setzen/loeschen				*
//* mode:  0 = CAN, 1 = KEYBOARD												*
//* state: ON/OFF																*
//*******************************************************************************

void mbc_drehscheibe_licht(uint8_t state, uint8_t mode)
{
	if ( mode )
	{
		can_msg_fx[D2] = 0x40;
		can_msg_fx[D3] = MBC_85_MMLOK;
		can_msg_fx[D4] = 0;
		
		if ( ds.buehne_licht == OFF )
		{
			can_msg_fx[D5] = ON;
			ds.buehne_licht = ON;
			mbc_94_lcd_wchr(4,16,MBC94_LCD_GC_CHAR2);
		}
		else
		{
			can_msg_fx[D5] = OFF;
			ds.buehne_licht = OFF;
			mbc_94_lcd_wchr(4,16,MBC94_LCD_GC_CHAR3);
		}
		
		while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));
	}
	else
	{
		if ( state )
		{
			ds.buehne_licht = ON;
			mbc_94_lcd_wchr(4,16,MBC94_LCD_GC_CHAR2);
		}
		else
		{
			ds.buehne_licht = OFF;
			mbc_94_lcd_wchr(4,16,MBC94_LCD_GC_CHAR3);
		}
	}
}

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ externe Funktionen															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Drehscheibenstatus initialisieren											*
//*******************************************************************************

void mbc_drehscheibe_init()
{
	uint8_t index;
	uint8_t *ptr;
	uint16_t gleis_erlaubt;
	
	// Fuelle die Struktur mit den Parametern
	
	ds.buehne_dir = BUEHNE_VORWAERTS;
	ds.buehne_automat = STEP_AUS;
	ds.buehne_manuell = FALSE;
	ds.buehne_licht = OFF;
	ds.buehne_busy = FALSE;
	ds.gleis_des = MBC_85_POS;
	ds.gleis_pos = MBC_85_POS;
	ds.gleis_pos_next = MBC_85_POS;	
	ds.gleis_ang = 0;
	ds.gleis_offset = ((uint16_t) MBC_85_OFFSET_H << 8) |  (uint16_t) MBC_85_OFFSET_L;
	
	// Zielwinkel festlegen
	// Weise zunaechst Default-Werte zu

	ds.gleis_winkel = gleis_winkel;
	
	// Zielwinkel schon mal programmiert wenn die ersten beiden Speicherzelle 0 sind
	// Ansonsten Erstprogrammierung. Dann uebernehme Initialwerte in das EEPROM

	ptr = &MBC_85_ANG;

	if ( ( *(ptr) == 0 ) && ( *(ptr+1) == 0 ) )
	{
		for ( index = 1; index < 17; index++ )
		{
			ds.gleis_winkel[index] = (((uint16_t) *( ptr )) << 8) | ((uint16_t) *( ptr + 1 ));
				
			ptr += 2;
		}
	}
	else
	{
		for ( index = 1; index < 17; index++ )
		{
			*( ptr )      =  (uint8_t) ( ( ds.gleis_winkel[index] & 0xff00 ) >> 8 );
			* ( ptr + 1 ) =  (uint8_t) ( ds.gleis_winkel[index] & 0xff );
				
			ptr += 2;
		}
		
		mbc_eeprom_write_para(EE_85_WINKEL);
	}
	
	// Initialisiere befahrbare Gleise
	
	ds.gleis_befahrbar = gleis_befahrbar;
	
	gleis_erlaubt = ( ( (uint16_t) MBC_85_ISTGLEIS_H ) << 8 ) | ( (uint16_t) MBC_85_ISTGLEIS_L );
	
	for ( index = 0; index < 16; index++ )
	{
		// Gebe Maske fuer die Gleissperrsignale und fuer befahre Gleise vor
					
		if ( gleis_erlaubt & ( 1 << index ) )
		{
			ds.gleis_befahrbar[index+1] = 1;
		}
		else
		{
			ds.gleis_befahrbar[index+1] = 0;
		}
				
	}
	
	// Gueltige Lokadresse vorhanden?
	
	if (MBC_85_MMLOK != 0)
	{
		// Position an die GUI uebergeben und Signale stellen
		
		mbc_drehscheibe_position();
			
		// Alle Steuer-Fx aus
			
		mbc_drehscheibe_fx_gui(BUEHNE_F_VOR,OFF);
		mbc_drehscheibe_fx_gui(BUEHNE_F_RUECK,OFF);
		mbc_drehscheibe_fx_gui(BUEHNE_F_STOP,OFF);
		mbc_drehscheibe_fx_gui(BUEHNE_F_MANUELL,OFF);
		
		// Licht an der Kabine
		
		mbc_drehscheibe_licht(OFF, L_CAN);
		
	}
	
	// LCD-Anzeige aktualisieren
	
	mbc_94_lcd_wstr(1,14,mbc_num2string ((uint16_t) MBC_85_MMLOK));
	
	mbc_94_lcd_wstr(2,4,pos[MBC_85_POS]);
	
	mbc_94_lcd_wstr(2,10,pos[ds.gleis_des]);
	
	mbc_drehscheibe_dir(LCD_ONLY);
}

//*******************************************************************************
//* Pruefung auf Lok-Befehle													*
//* *msg:	CAN-Nachricht vom Bus												*
//*******************************************************************************

void mbc_drehscheibe_can( uint8_t *msg )
{	
	// Hole neuen Winkel

	mbc_drehscheibe_winkel();
	
	// CAN-Nachricht erhalten?
		
	if ( ( msg[D3] == MBC_85_MMLOK ) && ( msg[D0] == 0 ) && ( msg[D1] == 0 ) && ( msg[D2] == 0x40 ) )
	{
		// Kommandos fuer die Drehscheibe erhalten
	
		switch (msg[CAN_ID])
		{
			// Geschwindigkeitsnachricht erhalten
			// Uebernehme zur Synchronisation und stoppe Automat falls noch aktiv und MANUELL ausgewaehlt
			// Sonst nehme CSx/MS2-Befehl zurueck
			
			case BUEHNE_SPEED:
			
				if ( ds.buehne_manuell )
				{
					ds.buehne_automat = STEP_AUS;
				}
				else
				{
					if ( ds.buehne_busy )
					{
						if (ds.buehne_automat > STEP_BUEHNE_FAHRT)
						{
							mbc_drehscheibe_speed(BUEHNE_S_MIN);
						}
						else
						{
							mbc_drehscheibe_speed(BUEHNE_S_MAX);
						}
					}
					else
					{
						mbc_drehscheibe_speed(BUEHNE_S_STOPP);
					}
				}
				
			break;
			
			// Richtungsnachricht erhalten
			// Uebernehme zur Synchronisation und stoppe Automat falls noch aktiv und MANUELL ausgewaehlt
			// Sonst nehme CSx/MS2-Befehl zurueck
			
			case BUEHNE_DIR:
						
				if ( ds.buehne_manuell )
				{
					ds.buehne_dir = msg[D4];
					
					ds.buehne_automat = STEP_AUS;
					
					// LCD-Anzeige aktualisieren
					
					mbc_drehscheibe_dir(LCD_ONLY);
				}
				else
				{
					_delay_ms(2);
					
					mbc_drehscheibe_dir(LCD_CAN);
					
					_delay_ms(2);
					
					if ( ds.buehne_busy )
					{
						if (ds.buehne_automat > STEP_BUEHNE_FAHRT)
						{
							mbc_drehscheibe_speed(BUEHNE_S_MIN);
						}
						else
						{
							mbc_drehscheibe_speed(BUEHNE_S_MAX);
						}
					}
					else
					{
						mbc_drehscheibe_speed(BUEHNE_S_STOPP);
					}
					
				}
				
			break;
			
			// Funktionstastennachricht erhalten
			// Uebernehme zur Synchronisation und stoppe Automat falls noch aktiv
			// respektive starte Automat je nach gewaehlter Taste
		
			case BUEHNE_FX:
				
				// Drehscheibe angesprochen?
				// Dann werte Info zur aufrufenden ICON-Funktion aus
					
				switch( msg[D4] )
				{
					// Schalte Licht an der Kabine ein/aus
					
					case 0:
					
						mbc_drehscheibe_licht( msg[D5], L_CAN );
					
					break;
					
					// Gleisvorwahl ausgefuehrt wenn Automatik aktiviert und Buehne in Ruhestellung
					// Die Funktionstasten F1 bis F16 entsprechen den jeweiligen Gleisanschluessen
						
					case 1:
					case 2:
					case 3:
					case 4:
					case 5:
					case 6:
					case 7:
					case 8:
					case 9:
					case 10:
					case 11:
					case 12:
					case 13:
					case 14:
					case 15:
					case 16:
						
						if ( ( ds.buehne_manuell == FALSE ) && ( ds.buehne_automat == STEP_AUS ) ) 
						{
							mbc_drehscheibe_gleisvorwahl(msg[D4]);
						}
						
						// Aktiviere das ICON der aktuellen Position
						// Reagiert damit auch auf das manuelle Auswaehlen
						
						if ( msg[D4] == MBC_85_POS ) mbc_drehscheibe_fx_gui(MBC_85_POS,ON);
						
					break;
						
					// Einzelschritt Vorwaertsfahrt angefordert?
					// Ausfuehren wenn Automatik aktiviert, ansonsten ICON zuruecksetzen
							
					case BUEHNE_F_VOR:
				
						if ( ds.buehne_manuell == FALSE )
						{
							if ( msg[D5] && ( ds.buehne_automat == STEP_AUS ) )
							{
								// Starte naechstes Gleis bestimmen
												
								ds.gleis_des = MBC_85_POS;
								if (++ds.gleis_des > 16) ds.gleis_des = 1;
								
								// Suche naechstes erlaubtes Gleis
								
								while(!mbc_drehscheibe_gleisvorwahl(ds.gleis_des))
								{
									if (++ds.gleis_des > 16) ds.gleis_des = 1;
								}
							}
							
							// GUI aktualisieren unabhaengig ob ICON aktiviert oder deaktiviert wurde
							// wenn Buehne sich dreht
									
							if ( ( ds.buehne_dir == BUEHNE_VORWAERTS ) && ds.buehne_busy ) mbc_drehscheibe_fx_gui(BUEHNE_F_VOR,ON);
						}
						else
						{
							mbc_drehscheibe_fx_gui(BUEHNE_F_VOR,OFF);
						}
					
					break;
	
					// Einzelschritt Rueckwaertsfahrt angefordert?
					// Ausfuehren wenn Automatik aktiviert, ansonsten ICON zuruecksetzen
	
					case BUEHNE_F_RUECK:
					
						if ( ds.buehne_manuell == FALSE )
						{
							if ( msg[D5] && ( ds.buehne_automat == STEP_AUS ) )
							{
								// Starte naechstes Gleis bestimmen
								
								ds.gleis_des = MBC_85_POS;
								if (--ds.gleis_des < 1) ds.gleis_des = 16;
								
								// Suche naechstes erlaubtes Gleis
																
								while(!mbc_drehscheibe_gleisvorwahl(ds.gleis_des))
								{
									if (--ds.gleis_des < 1) ds.gleis_des = 16;
								}
							}
							
							// GUI aktualisieren unabhaengig ob ICON aktiviert oder deaktiviert wurde
							// wenn Buehne sich dreht
															
							if ( ( ds.buehne_dir == BUEHNE_RUECKWAERTS ) && ds.buehne_busy ) mbc_drehscheibe_fx_gui(BUEHNE_F_RUECK,ON);
						}
						else
						{
							mbc_drehscheibe_fx_gui(BUEHNE_F_RUECK,OFF);
						}
						
					break;
					
					// Position 1 angesprochen?
					// Wenn auf Manuell gestellt, dann uebernehme die aktuelle Position als Position 1
					// und aktualisiere alle Anzeigen
					
					case BUEHNE_F_POS:
										
						if ( msg[D5] && ds.buehne_manuell )
						{
							// Position auf 1 setzen
							
							MBC_85_POS = 1;
					
							mbc_eeprom_write_para(EE_85_POS);
								
							mbc_drehscheibe_position();
								
							ds.gleis_des = 1;
							
							// Offset festlegen
							
							ds.gleis_offset = mbc_i2c_AS5600_getRawAngle();
												
							MBC_85_OFFSET_H = (uint8_t) ( ( ds.gleis_offset & 0xff00 ) >> 8);
							MBC_85_OFFSET_L = (uint8_t) ( ( ds.gleis_offset & 0xff ) );
												
							mbc_eeprom_write_para(EE_85_OFFSET);
							
							// LCD-Anzeige aktualisieren
							
							mbc_94_lcd_wstr(2,4,pos[MBC_85_POS]);
							mbc_94_lcd_wstr(2,10,pos[ds.gleis_des]);
							
							// GUI aktualisieren
					
							mbc_drehscheibe_fx_gui(BUEHNE_F_VOR,OFF);
							mbc_drehscheibe_fx_gui(BUEHNE_F_RUECK,OFF);
							mbc_drehscheibe_fx_gui(BUEHNE_F_STOP,OFF);
						}
							
					break;
						
					// Automatik stoppen?
					// Wenn Buehne sich dreht und Anforderung gesetzt
					// dann stoppe Buehne am naechsten erlaubten Gleis
					// Ansonsten nehme Anforderung zurueck indem das ICON in der GUI gelöscht wird
												
					case BUEHNE_F_STOP:
									
						if ( msg[D5] && ( ds.buehne_automat > STEP_AUS ) )
						{
							mbc_drehscheibe_fx_gui(ds.gleis_des,OFF);
							
							// Stoppe am naechsten erlaubten Gleisanschluss
							
							if (ds.buehne_dir == BUEHNE_VORWAERTS)
							{
								ds.gleis_des = MBC_85_POS;
								if ( ++ds.gleis_des > 16 ) ds.gleis_des = 1;
								
								while(!mbc_drehscheibe_gleis_erlaubt(ds.gleis_des))
								{
									if ( ++ds.gleis_des > 16 ) ds.gleis_des = 1;
								}
							}
							else
							{
								ds.gleis_des = MBC_85_POS;
								if ( --ds.gleis_des == 0 ) ds.gleis_des = 16;
								
								while(!mbc_drehscheibe_gleis_erlaubt(ds.gleis_des))
								{
									if ( --ds.gleis_des == 0 ) ds.gleis_des = 16;
								}
							}
						
							ds.gleis_des_ang = ds.gleis_winkel[ds.gleis_des];
						
							// LCD-Anzeige aktualisieren
													
							mbc_94_lcd_wstr(2,10,pos[ds.gleis_des]);
						}
						else
						{
							// ICON STOP zuruecksetzen
							
							mbc_drehscheibe_fx_gui(BUEHNE_F_STOP,OFF);
						}
						
					break;
					
					// Manuelle Steuerung der Buehne zulassen?
					// Dann beende aktuelle Fahrt und sperre alle anderen Tasteneingaben ausser
					// der POS-1-Tasten
					// Ansonsten gebe die Automatik wieder frei
					
					case BUEHNE_F_MANUELL:
					
						if (msg[D5])
						{
							// Setze Flag damit alle anderen Automatikfunktionen gesperrt werden
							
							ds.buehne_manuell = TRUE;
							
							// Stoppe Automat
							
							ds.buehne_automat = STEP_AUS;
							
						}
						else
						{
							// Nehme Flag zurueck, Automatik funktioniert wieder
							
							ds.buehne_manuell = FALSE;					
						}
						
					break;
				
				} // switch(msg[D4])
						
			break;
		
		} // switch (msg[CAN_ID])
		
	} // if (mode == 0)
	
}
	
	
//*******************************************************************************
//* Keyboard auswerten															*
//*******************************************************************************

void mbc_drehscheibe_keyboard(void)
{
	static uint8_t taste = 0;
	uint8_t kb_taste;
	
	// Hole Taste
	
	kb_taste = mbc_94_kb_read();
	
	// Werte Taste aus
	
	if ( taste != kb_taste ) 
	{
		taste = kb_taste;
		
		//-----------------------------------------------------------------
		
		// Wenn Automatikbetrieb und Buehne im Stillstand
		// werte Taste aus
		
		if ( ( ds.buehne_manuell == FALSE ) && ( ds.buehne_automat == STEP_AUS ) )
		{
			switch(taste)
			{
				// TASTE RECHTSDREHEN
				
				case TASTE_POS_MINUS:

					// Starte naechstes Gleis bestimmen
				
					ds.gleis_des = MBC_85_POS;
					if (--ds.gleis_des < 1) ds.gleis_des = 16;
						
					// Suche naechstes erlaubtes Gleis in Drehrichtung links
						
					while(!mbc_drehscheibe_gleisvorwahl(ds.gleis_des))
					{
						if (--ds.gleis_des < 1) ds.gleis_des = 16;
					}
					
				break;	
	
				// TASTE LINKSDREHEN
	
				case TASTE_POS_PLUS:
			
					// Starte naechstes Gleis bestimmen
			
					ds.gleis_des = MBC_85_POS;
					if (++ds.gleis_des > 16) ds.gleis_des = 1;
						
					// Suche naechstes erlaubtes Gleis in Drehrichtung rechts
						
					while(!mbc_drehscheibe_gleisvorwahl(ds.gleis_des))
					{
						if (++ds.gleis_des > 16) ds.gleis_des = 1;
					}
					
				break;
			
				// POSITIONSVORWAHL verringern
			
				case TASTE_DOWN:
			
					if (--ds.gleis_des < 1) ds.gleis_des = 16;
					ds.gleis_des_ang = ds.gleis_winkel[ds.gleis_des];
					
					mbc_94_lcd_wstr(2,10,pos[ds.gleis_des]);
					
				break;
				
				// POSITIONSVORWAHL erhoehen
			
				case TASTE_UP:

					if (++ds.gleis_des > 16) ds.gleis_des = 1;
					ds.gleis_des_ang = ds.gleis_winkel[ds.gleis_des];

					mbc_94_lcd_wstr(2,10,pos[ds.gleis_des]);
					
				break;
				
				// POSITIONSVORWAHL starten wenn sich Zielposition
				// und aktuelle Position unterscheiden

				case TASTE_START:
			
					if ( ( ds.gleis_des != MBC_85_POS ) ) mbc_drehscheibe_gleisvorwahl(ds.gleis_des);
			
				break;
				
				// Buehne um 180° drehen
				
				case TASTE_INV:
								
					ds.gleis_des = MBC_85_POS + 8;
						
					if ( ds.gleis_des > 16) ds.gleis_des = ds.gleis_des - 16;
						
					mbc_drehscheibe_gleisvorwahl(ds.gleis_des);

				break;
				
			} // switch(taste)
			
		} // if ( !ds.buehne_manuell && ( ds.buehne_automat == STEP_AUS ) )
		
		//-----------------------------------------------------------------
		
		// POSITIONSVORWAHL stoppen wenn Automatikbetrieb aktiviert
		
		if ( ( ds.buehne_manuell == FALSE ) && ( taste == TASTE_STOP ) )
		{
			mbc_drehscheibe_fx_gui(ds.gleis_des,OFF);
			
			// Stoppe am naechsten erlaubten Gleisanschluss
			
			if (ds.buehne_dir == BUEHNE_VORWAERTS)
			{
				ds.gleis_des = MBC_85_POS;
				if ( ++ds.gleis_des > 16 ) ds.gleis_des = 1;
				
				while(!mbc_drehscheibe_gleis_erlaubt(ds.gleis_des))
				{
					if ( ++ds.gleis_des > 16 ) ds.gleis_des = 1;
				}
			}
			else
			{
				ds.gleis_des = MBC_85_POS;
				if ( --ds.gleis_des == 0 ) ds.gleis_des = 16;
				
				while(!mbc_drehscheibe_gleis_erlaubt(ds.gleis_des))
				{
					if ( --ds.gleis_des == 0 ) ds.gleis_des = 16;
				}
			}

			ds.gleis_des_ang = ds.gleis_winkel[ds.gleis_des];
			
			// LCD-Anzeige aktualisieren
			
			mbc_94_lcd_wstr(2,10,pos[ds.gleis_des]);
			
			// ICON STOP zsetzen
			
			mbc_drehscheibe_fx_gui(BUEHNE_F_STOP,ON);
			
		} // if ( !ds.buehne_manuell && ( taste == TASTE_STOP ) )
		
		//-----------------------------------------------------------------
		
		// LICHT an Kabine an/aus unabhaengig bearbeiten
		
		if ( taste == TASTE_LICHT ) mbc_drehscheibe_licht(TOGGLE,L_KEYBOARD);
		
	} // if ( taste != kb_taste )

}

//*******************************************************************************
//* Pruefe den Schaltzustand des Automaten										*
//*******************************************************************************

void mbc_drehscheibe_automat()
{	
	// ICON des Ziels blinken lassen wenn Automat aktiv
	
	if ( ds.buehne_automat > STEP_AUS )
	{
		if ( ds.gleis_pos_icon == 5 ) mbc_drehscheibe_fx_gui(ds.gleis_des,ON);
		if ( ds.gleis_pos_icon == 10 ) mbc_drehscheibe_fx_gui(ds.gleis_des,OFF);
		if ( ++ds.gleis_pos_icon == 11 ) ds.gleis_pos_icon = 0;
	}
		
	// Hole neuen Winkel

	mbc_drehscheibe_winkel();
	
	// Werte den Automaten fuer den automatischen Ablauf der Drehung aus
	
	switch (ds.buehne_automat)
	{
		// Signale auf ROT und  Buehne als in Bewegung melden
		
		case STEP_SIGNAL_AUS:
		
			mbc_drehscheibe_signal(SIG_1_2_AUS);
			
			// Drehscheibe in Bewegung als Signal an den S88-Bus
						
			ds.buehne_busy = TRUE;
			
			// Zaehler fuer ICON-Blinken auf Null setzen
			
			ds.gleis_pos_icon = 0;
			
			// Automat weiterstellen
		
			ds.buehne_automat++;
		
		break;
		
		// Fahrtrichtung einstellen
				
		case STEP_BUEHNE_RICHTUNG: 
				
			// Richtungsfunktions-Icon in GUI setzen
			
			if ( ds.buehne_dir == BUEHNE_VORWAERTS )
			{
				mbc_drehscheibe_fx_gui(BUEHNE_F_VOR,ON);
			}
			else
			{
				mbc_drehscheibe_fx_gui(BUEHNE_F_RUECK,ON);
			}
			
			// Richtung an Decoder uebergeben
			
			mbc_drehscheibe_dir(LCD_CAN);
				
			// Automat weiterstellen
				
			ds.buehne_automat++;
				
		break;
				
		// Starte Drehscheibe
		
		case STEP_BUEHNE_START:
		
			// Starte Drehscheibe und nutze die Anfahrverzoegerung des Decoders 
			
			mbc_drehscheibe_speed(BUEHNE_S_MAX);
			
			// Automat weiterstellen
					
			ds.buehne_automat++;
		
		break; 
		
		// Pruefe aktuelle Position
		// Wenn ein Mehrfachschritt vorgenommen werden soll, dann fuehre Positionen die erreicht wurden nach
		// Wenn Zielposition angefahren wird dann reduziere Geschwindigkeit auf 75 % 
		
		case STEP_BUEHNE_FAHRT:
		
			// Mehrfachschritt hat gueltige Position passiert?
			// Dann fuehre Position nach
			// Da bei Position 1 ein Wechsel des Winkels 4096 <-> 0 erfolgt, muss diese Position gesondert bewertet werden
			
			if ( ds.gleis_pos_next != 1 )
			{
				if (ds.buehne_dir == BUEHNE_VORWAERTS)
				{
					if ( ( ds.gleis_ang < ds.gleis_winkel[ds.gleis_pos_next] ) )
					{
						mbc_drehscheibe_fx_gui(MBC_85_POS,OFF);
						if ( ++MBC_85_POS > 16 ) MBC_85_POS = 1;
						mbc_drehscheibe_fx_gui(MBC_85_POS,ON);
						mbc_eeprom_write_para(EE_85_POS);	
						if ( ++ds.gleis_pos_next > 16 ) ds.gleis_pos_next = 1;
						mbc_94_lcd_wstr(2,4,pos[MBC_85_POS]);
					}
				}
				else
				{
					if ( ( ds.gleis_ang > ds.gleis_winkel[ds.gleis_pos_next] ) )
					{
						mbc_drehscheibe_fx_gui(MBC_85_POS,OFF);
						if ( --MBC_85_POS == 0 ) MBC_85_POS = 16;
						mbc_drehscheibe_fx_gui(MBC_85_POS,ON);
						mbc_eeprom_write_para(EE_85_POS);
						if ( --ds.gleis_pos_next == 0 ) ds.gleis_pos_next = 16;
						mbc_94_lcd_wstr(2,4,pos[MBC_85_POS]);
					}
				}
			}
			else
			{
				if (ds.buehne_dir == BUEHNE_VORWAERTS)
				{
					if ( ds.gleis_ang > ( 4095 - W_STOPP ) )
					{
						mbc_drehscheibe_fx_gui(MBC_85_POS,OFF);
						MBC_85_POS = 1;
						mbc_drehscheibe_fx_gui(MBC_85_POS,ON);
						mbc_eeprom_write_para(EE_85_POS);
						ds.gleis_pos_next = 2;
						mbc_94_lcd_wstr(2,4,pos[MBC_85_POS]);
					}
				}
				else
				{
					if ( ds.gleis_ang < W_STOPP )
					{
						mbc_drehscheibe_fx_gui(MBC_85_POS,OFF);
						MBC_85_POS = 1;
						mbc_drehscheibe_fx_gui(MBC_85_POS,ON);
						mbc_eeprom_write_para(EE_85_POS);
						ds.gleis_pos_next = 16;
						mbc_94_lcd_wstr(2,4,pos[MBC_85_POS]);
					}
				}
			}
			
			// Annaeherung an Zielposition +/- 35?
			// Wenn ja, dann bremse Buehne bis auf die Minimalgeschwindigkeit und fahre dann bis zur Endlage weiter
			// Nutze dazu die Bremsverzoegerung des Decoders
			// Da bei Position 1 ein Wechsel des Winkels 4096 <-> 0 erfolgt, muss diese Position gesondert bewertet werden
			
			if (ds.gleis_des != 1)
			{
				
				if ( (ds.gleis_ang > ( ds.gleis_des_ang - W_STOPP ) ) && (ds.gleis_ang < ( ds.gleis_des_ang + W_STOPP ) ) )
				{
					mbc_drehscheibe_speed(BUEHNE_S_MIN);
					
					// Automat weiterstellen
								
					ds.buehne_automat++;
				}
			}
			else
			{
				if ( ( ds.gleis_ang  > ( 4095 - W_STOPP ) ) || ( ds.gleis_ang < W_STOPP ) )
				{
					mbc_drehscheibe_speed(BUEHNE_S_MIN);
										
					// Automat weiterstellen
										
					ds.buehne_automat++;
				}
			}
			
		break;
		
		// Warte auf erreichen der Endlage
		// Drehscheibe dann stoppen und Automat weiterschalten
		
		case STEP_BUEHNE_STOPP: 
		
			// Warte bis Zielposition erreicht
			
			while (ds.gleis_ang != ds.gleis_des_ang) mbc_drehscheibe_winkel();
						
			// ABV Aus
			
			mbc_drehscheibe_fx_gui(BUEHNE_F_MANUELL,ON);

			// Stoppe Lok
			
			mbc_drehscheibe_speed(BUEHNE_S_STOPP);
			
			// Automat weiterstellen
							
			ds.buehne_automat++;
			
		break;
		
		// Buehne hat Ziel erreicht, aktualisiere alle Anzeigen
		// speichere die Position im EEPROM und beende
		// den Automaten
		
		case STEP_BUEHNE_ZIEL: 
		
			// Position der Drehscheibe nachziehen
			
			MBC_85_POS = ds.gleis_des;
			mbc_eeprom_write_para(EE_85_POS);
			
			// Aktuelle Position auf LCD ausgeben
			
			mbc_94_lcd_wstr(2,4,pos[MBC_85_POS]);
			
			// Drehwinkel auswerten und LCD aktualisieren
			
			mbc_drehscheibe_winkel();
			
			// ICON STOP in GUI zuruecksetzen
				
			mbc_drehscheibe_fx_gui(BUEHNE_F_STOP,OFF);
									
			// Signal- und Positionsanzeige auch abhaengig von Gleisvorwahl
						
			mbc_drehscheibe_position();
			
			// Richtungsfunktions-ICON in GUI zuruecksetzen 
			
			if ( ds.buehne_dir == BUEHNE_VORWAERTS ) 
			{
                mbc_drehscheibe_fx_gui(BUEHNE_F_VOR,OFF);
			}
			else
			{
				mbc_drehscheibe_fx_gui(BUEHNE_F_RUECK,OFF);
			}
			
			// ABV An
						
			mbc_drehscheibe_fx_gui(BUEHNE_F_MANUELL,OFF);
			
			// Drehscheibe hat Endlage erreicht als Signal an den S88-Bus
						
			ds.buehne_busy = FALSE;
						
			// Automat zuruecksetzen
			
			ds.buehne_automat = STEP_AUS;
		
		break;
		
		// Zaehle Automat weiter wenn er gestartet wurde und keine Zuordnung des CASE vorgenommen wurde
		// Dient der Zeitsteuerung
		
		default:
		
			if ( ( ds.buehne_automat > STEP_AUS ) && ( ds.buehne_automat <  250 ) ) ds.buehne_automat++;
		
	} // switch (mm_automat)
	
}

//-------------------------------------------------------------------------------





