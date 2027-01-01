//*******************************************************************************
//* Definitionen zu den mbc-Modulen										   		*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_defs.h												*
//* Erstelldatum:		07.10.2009												*
//* Aenderungen:		---								  						*
//*******************************************************************************

#ifndef _mbc_80_
	#define _mbc_80_

	//***************************************************************************
	//*  Definition Artikelnummer												*
	//***************************************************************************
	
	#define ArtNum4    8
	#define ArtNum3    0
	#define ArtNum2    0
	#define ArtNum1    1

	#define CArtNum2   (0x30 + ArtNum2)
	#define CArtNum1   (0x30 + ArtNum1)

	//***************************************************************************
	//*  Definition Parameter    												*
	//***************************************************************************
	
	#define MBCMMADDR	MMADDR_AUS
	#define MBCS88MOD	S88MOD_EIN
	#define MBCS88DIV	S88DIV_AUS

#endif



