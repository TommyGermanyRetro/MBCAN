//*******************************************************************************
//* HEADER																		*
//* Include-Dateien															    *
//* Modelleisenbahnsteuerung mit Atmel-Controller					 		    *
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_lib.h			  									*
//* Erstelldatum:		03.02.2008				  								*
//*******************************************************************************

#ifndef _mbc_lib_h_

	#define _mbc_lib_h_   1

	//***************************************************************************
	//*  Definitionen															*
	//***************************************************************************

	#ifndef F_CPU
	 #define F_CPU  16000000UL
	#endif

	#include <avr/io.h>
	#include <avr/interrupt.h>
	#include <avr/eeprom.h>
	#include <avr/wdt.h>
	#include <util/delay.h>
	#include <stdio.h>
	#include <string.h>
	#include <stdlib.h>

	#include "mbc_defs.h"
	#include "mbc_utils.h"
	#include "mbc_can.h"
	#include "mbc_com.h"
	
#endif  /* _mbc_lib_h_ */
