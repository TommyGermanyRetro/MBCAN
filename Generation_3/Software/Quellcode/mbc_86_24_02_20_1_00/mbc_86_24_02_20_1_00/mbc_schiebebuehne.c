//*******************************************************************************
//* Drehscheiben-Funktionen													    *
//* ATMega644P-Controller fuer MBCAN	   										*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_schiebebuehne.c									    *
//* Erstelldatum:		27.12.2022												*
//* Aenderungen:		---								  						*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_schiebebuehne.h"
#include <string.h>

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ extern verfuegbare Strukturvariable											+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

sb_t sb;

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ interne Funktionen															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

void mbc_output_switch(uint8_t output_coil);
uint8_t mbc_output_state_get(uint8_t function);
uint8_t mbc_schiebebuehne_gleisvorwahl(uint8_t gleis);
void mbc_schiebebuehne_fx_gui(uint8_t dir,uint8_t on);

//*******************************************************************************
//* Gleisvorwahlautomat starten													*
//* gleis:	Zielgleisanschluss													*
//*******************************************************************************

uint8_t mbc_schiebebuehne_gleisvorwahl(uint8_t gleis)
{	
	// Gleis ausgewaehlt an dem sich die Buehne schon befindet? Dann
	// setze ICON in der GUI wieder zurueck
	
	if ( gleis == sb.gleis_pos )
	{
		mbc_schiebebuehne_fx_gui(sb.gleis_pos,ON);
		
		return(0);
	}
	
	// Setze Zielgleis
	
	sb.gleis_des = gleis;
	
	// Starte Automat
	
	sb.buehne_automat = STEP_BUEHNE_START;
	
	return(1);
}

//*******************************************************************************
//* Funktionssymbol in der GUI der CS2/3 und MS2 setzen/loeschen				*
//* fx:	Funktionsnummer															*
//* state: ON/OFF																*
//*******************************************************************************

void mbc_schiebebuehne_fx_gui(uint8_t fx,uint8_t state)
{
	can_msg_fx[D2] = 0xC0;
	can_msg_fx[D3] = MBC_86_DCCLOK;
	can_msg_fx[D4] = fx;
	can_msg_fx[D5] = state;

	while(!mbc_can_send_message(can_msg_fx,CAN_MBCAN));
}

//*******************************************************************************
//* Bereite die Ports fuer die Ausgaenge/Stellpult vor							*
//* Ausgaenge ohne PULL-UP														*
//* Eingaenge ohne PULL-UP														*
//* Die Definition der Ausgaenge erfolgt in der Datei mbc_defs.h				*
//*******************************************************************************

void mbc_output_state_init ( void )
{
	// Spulenausgaenge
	
	SET_OUTPUT(REL_1_L_OUT);
	RESET(REL_1_L_OUT);
	SET_OUTPUT(REL_1_R_OUT);
	RESET(REL_1_R_OUT);
	SET_OUTPUT(REL_2_L_OUT);
	RESET(REL_2_L_OUT);
	SET_OUTPUT(REL_2_R_OUT);
	RESET(REL_2_R_OUT);
	
	// Stellungseingaenge
	
	SET(REL_1_IN);
	SET_INPUT(REL_1_IN);
	SET(REL_2_IN);
	SET_INPUT(REL_2_IN);
}

//*******************************************************************************
//* Schalten des Ausgangs														*
//* Je nach Richtung (on = 0 oder 1) und dem Ausgangsindex 0..7 wird die		*
//* entsprechende Spule ein oder alle Spulen ausgeschaltet						*
//* Die Definition der Spulen erfolgt in der Datei mbc_defs.h					*
//* output_coil:	korrespondierende Spule zum Ausgang							*
//*******************************************************************************

void mbc_output_switch(uint8_t output_coil)
{
		if ( output_coil == 0 ) 
		{
			SET(REL_1_L_OUT);
			_delay_ms(10);
			RESET(REL_1_L_OUT);
		}
		if ( output_coil == 1 )
		{
			 SET(REL_1_R_OUT);
			 _delay_ms(10);
			 RESET(REL_1_R_OUT);
		}
		if ( output_coil == 2 ) 
		{
			SET(REL_2_L_OUT);
			_delay_ms(10);
			RESET(REL_2_L_OUT);
		}
		if ( output_coil == 3 ) 
		{
			SET(REL_2_R_OUT);
    		_delay_ms(10);
			RESET(REL_2_R_OUT);
		}
}

//*******************************************************************************
//* Stellung des Ausgabngs einlesen												*
//* Die Definition der Relais erfolgt in der Datei mbc_defs.h					*
//* function:	Nummer des Ausgangs												*
//* return:		Stellung des Ausgangs											*
//*******************************************************************************

uint8_t mbc_output_state_get( uint8_t function )
{
	uint8_t state = 0;
	
	if ( function == 0 ) state = (GET(REL_1_IN)) & 0x01;
	if ( function == 1 ) state = (GET(REL_2_IN)) & 0x01;
				
	return ( state );
}

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ externe Funktionen															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Drehscheibenstatus initialisieren											*
//*******************************************************************************

void mbc_schiebebuehne_init()
{
	// Relaisausgaenge initialisieren
	
	mbc_output_state_init();
	
	// Fuelle die Struktur mit den Parametern
	
	sb.buehne_automat = STEP_AUS;
	sb.buehne_busy = FALSE;
	sb.gleis_pos_icon = 0;				// Zaehler fuer ICON-Blinken in GUI
	sb.gleis_des = 0;					// Zielposition
	sb.gleis_pos = 0;					// Letzte / aktuelle Position
	sb.gleis_next = 1;					// Uebergabe-/Transfergleis
	sb.gleis_dir = 1;					// Richtung
	
	// Bestimme aktuelle Position
	
	mbc_schiebebuehne_position();
}

//*******************************************************************************
//* Pruefung auf Lok-Befehle													*
//* *msg:	CAN-Nachricht vom Bus												*
//*******************************************************************************

void mbc_schiebebuehne_can( uint8_t *msg )
{	
	// CAN-Nachricht erhalten?
		
	if ( ( msg[D3] == MBC_86_DCCLOK ) && ( msg[D0] == 0 ) && ( msg[D1] == 0 ) && ( msg[D2] == 0xC0 ) )
	{
		// Kommandos fuer die Drehscheibe erhalten
	
		switch (msg[CAN_ID])
		{
			
			// Funktionstastennachricht erhalten
			// Uebernehme zur Synchronisation und stoppe Automat falls noch aktiv
			// respektive starte Automat je nach gewaehlter Taste
		
			case BUEHNE_FX:
				
				// Schiebebuehne angesprochen?
				// Dann werte Info zur aufrufenden ICON-Funktion aus
					
				switch( msg[D4] )
				{
					
					// Gleisvorwahl ausgefuehrt wenn Automatik aktiviert und Buehne in Ruhestellung
					// Die Funktionstasten F1 bis F16 entsprechen den jeweiligen Gleisanschluessen
					case 0:	
					case 1:
					case 2:
					case 3:
					case 4:
					case 5:
					case 6:
					case 7:
					case 8:
											
						if ( sb.buehne_automat == STEP_AUS ) 
						{
							mbc_schiebebuehne_gleisvorwahl(msg[D4]);
						}
						
						// Aktiviere das ICON der aktuellen Position
						
						if ( msg[D4] == sb.gleis_pos ) mbc_schiebebuehne_fx_gui(sb.gleis_pos,ON);
						
					break;
						
					// Automatik stoppen?
					// Wenn Buehne sich bewegt und Anforderung gesetzt
					// dann stoppe Buehne am naechsten Gleis
					// Ansonsten nehme Anforderung zurueck indem das ICON in der GUI gelöscht wird
												
					case 9:
									
						if ( msg[D5] && ( sb.buehne_automat > STEP_AUS ) )
						{
							mbc_schiebebuehne_fx_gui(sb.gleis_des,OFF);
							
							// Stoppe am naechsten erlaubten Gleisanschluss
							
							sb.gleis_des = sb.gleis_next;
							

						}
						else
						{
							// ICON STOP zuruecksetzen
							
							mbc_schiebebuehne_fx_gui(BUEHNE_F_STOP,OFF);
						}
						
					break;
					
		
				} // switch(msg[D4])
						
			break;
		
		} // switch (msg[CAN_ID])
		
	} // if (mode == 0)
	
}

//*******************************************************************************
//* Pruefe den Schaltzustand des Automaten										*
//*******************************************************************************

void mbc_schiebebuehne_automat()
{	
	// ICON des Ziels blinken lassen wenn Automat aktiv
	
	if ( sb.buehne_automat > STEP_AUS )
	{
		if ( sb.gleis_pos_icon == 5 ) mbc_schiebebuehne_fx_gui(sb.gleis_des,ON);
		if ( sb.gleis_pos_icon == 10 ) mbc_schiebebuehne_fx_gui(sb.gleis_des,OFF);
		if ( ++sb.gleis_pos_icon == 11 ) sb.gleis_pos_icon = 0;
	}
	
	// Werte den Automaten fuer den automatischen Ablauf der Drehung aus
	
	switch (sb.buehne_automat)
	{
		// Starte Buehne
		
		case STEP_BUEHNE_START:
		
			// Richtung der Buehne bestimmen
			// und Relais setzen
			
			if (sb.gleis_des > sb.gleis_pos)
			{
				mbc_output_switch(BUEHNE_S_VOR);
				sb.gleis_dir = 1;
			}
			else
			{
				mbc_output_switch(BUEHNE_S_ZURUECK);
				sb.gleis_dir = 0;
			}
			
			// Buehne starten
			
			mbc_output_switch(BUEHNE_S_AN);
			
			// Automat weiterstellen
					
			sb.buehne_automat++;
		
		break; 
		
		// Pruefe aktuelle Position
		// Wenn das naechste Gleis das Zielgleis ist, dann schalte Motorstrom aus
		// Buehne faehrt bis zum naechsten Gleis weiter
		
		case STEP_BUEHNE_FAHRT:
		
			if ( sb.gleis_des == sb.gleis_next ) 
			{
				// Buehnenmotor aus
							
				mbc_output_switch(BUEHNE_S_AUS);
				
				// Automat weiterstellen
				
				sb.buehne_automat++;
			}
		
		break;
		
		// Warte auf erreichen der Endlage
		// Drehscheibe dann stoppen und Automat weiterschalten
		
		case STEP_BUEHNE_STOPP: 
		
			// Warte bis Zielposition erreicht

			if (sb.buehne_busy == FALSE)
			{
				// Automat weiterstellen
							
				sb.buehne_automat++;
			}
		
		break;
		
		// Buehne hat Ziel erreicht, aktualisiere alle Anzeigen
		// speichere die Position im EEPROM und beende
		// den Automaten
		
		case STEP_BUEHNE_ZIEL: 
		
			// ICON STOP in GUI zuruecksetzen
				
			mbc_schiebebuehne_fx_gui(BUEHNE_F_STOP,OFF);
				
			// Automat zuruecksetzen
			
			sb.buehne_automat = STEP_AUS;
			
			// Erreichtes Gleis nachfuehren
			
			mbc_schiebebuehne_fx_gui(sb.gleis_des,ON);
			
			sb.gleis_pos = sb.gleis_des;
		
		break;
		
		// Zaehle Automat weiter wenn er gestartet wurde und keine Zuordnung des CASE vorgenommen wurde
		// Dient der Zeitsteuerung
		
		default:
		
			if ( ( sb.buehne_automat > STEP_AUS ) && ( sb.buehne_automat <  250 ) ) sb.buehne_automat++;
		
	} // switch (mm_automat)
	
}

//*******************************************************************************
//* Position an GUI senden											            *
//*******************************************************************************

void mbc_schiebebuehne_position()
{
	uint8_t index;
	
	// Alle Positions-ICONS loeschen
	
	for ( index = 0; index < 10; index++ )
	{
		mbc_schiebebuehne_fx_gui(index,OFF);
		_delay_ms(2);
	}
	
	// Letzte erreichte Position in GUI anzeigen
	
	mbc_schiebebuehne_fx_gui(sb.gleis_pos,ON);
	
}

//-------------------------------------------------------------------------------





