#ifndef __CONFIG_MODULE__
#define __CONFIG_MODULE__

#include "_ansi.h"

#include "gtypes.h"
#include "strutils.h"

_BEGIN_STD_C

#define PRODUC2_SEC  __attribute__ ((section (".producer2")))

enum TSide {
	sideLEFT = 0,
	sideRIGHT = 1,
};

//definicja sta�ych dla zmiennej KalibQuqlity
#define CALIBR_BY_MEASURE  1  //kalibracja powsta�a w wyniku pomiaru
#define CALIBR_BY_TEXT     2  //kalibracja zosta�a poprzez wpisanie wsp�czynnik�w
#define CALIBR_BY_FUN      3  //kalibracja poprzez funkcj� wyliczaj�c�
#define DIG_CHANNEL_CNT       8

typedef struct {
	byte Enabled;
	byte PressBitNr;
	byte RollBitNr;
	byte AnInutNr;
	float RollDiameter;
	int RollImpCnt;
	TKalibrDtDblZero Kalibr;
	byte KalibQuqlity;
} TRollDevCfg;

#define AMOR_KALIBR_CNT 6

typedef struct {
	byte Enabled;
	byte AnInutNr;
	word DeactivTime;  //czas w milisekundach odmierzany prz przej�ciu ze stanu aktywnego do nieaktywnego
	float DeadZone;     // rozmiar strefy martwej, wykorzystywany do wykrycia najazdu
	TKalibrDt KalibrLn;
	TKalibrPt KalibrTab[6];
	byte KalibQuqlity;
} TDamperDevCfg;

typedef struct {
	byte Enabled;
	byte PressMode;     // 0 bez czujniok�w, 1- jeden czujnik, 2-dwa czujniki
	byte PressNajazdNr;
	byte PressZjazdNr;
	byte AnInutNr;
	byte InvertNajazd;
	byte InvertZjazd;
	byte Free;
	TKalibrDt Kalibr;
	float DeadZone;       // rozmiar strefy martwej, wykorzystywany gdy nie ma czujnika najazdowego
	float ActiveTimeOut;  // TimeOut dla stanu Active
	float DelayTime;      // dla p�yty bez czujnk�w najazdu i zjazdu, czas przez kt�ry, po zje�dzie p�yta zostaje deaktywowana
} TConvergenceDevCfg;

typedef struct {
	byte Enabled;
	byte Free[3];
	byte AnInputNr[4];
	float WspSkali[4];
	TKalibrPt P1;
	word AnZero[4];
} TScaleDevCfg;

typedef struct {
	bool Enab[8];
	word RLow[8];
	word RHigh[8];
} TBinAsAc;

typedef union {
	TRollDevCfg RollDevCfg;
	byte Buf[0x60];
} TRollDevCfg_Sz;

typedef union {
	TDamperDevCfg DamperDevCfg;
	byte Buf[0x80];
} TDamperDevCfg_Sz;

typedef union {
	TConvergenceDevCfg ConvergenceDevCfg;
	byte Buf[0x40];
} TConvergenceDevCfg_Sz;

typedef union {
	TScaleDevCfg ScaleDevCfg;
	byte Buf[0x40];
} TScaleDevCfg_Sz;

typedef union {
	TBinAsAc BinAsAcCfg;
	byte Buf[0x40];
} TTBinAsAc_Sz;

typedef union {
	struct {
		TRollDevCfg_Sz L[2];
		TDamperDevCfg_Sz M[2];
		TConvergenceDevCfg_Sz C;
		TScaleDevCfg_Sz S[2];
		TTBinAsAc_Sz B;
	} R;
	struct {
		byte buf[0x300 - 4];
		word Ver;
		word CRC;
	} R2;
} TDevCfg; // 0x300=768 bytes;

extern TDevCfg DevCfg;

extern bool InitDevCfgData(void);
extern bool WriteDevCfgData(void);
extern bool WritePcDevCfgData(void);
extern bool ClearDevCfgData(void);
extern void ShowCfg(void);

const char *LeftRigthStr(byte s);

_END_STD_C

//

#endif
