#ifndef __STR_UTILS_BOARD__
#define __STR_UTILS_BOARD__

#include "gtypes.h"
#include "_ansi.h"


_BEGIN_STD_C

extern void UnPackTime(dword pack, TDATE *unp);
extern dword PackTime(const TDATE *unp);
extern void UnPackDate(word pack, TDATE *unp);
extern word PackDate(const TDATE *unp);
extern void DtTmToStr(char *s, TDATE *Tm);
extern void DtTmToStrN(char *s, TDATE *Tm);
extern void DateToStr(char *s, TDATE *Tm);

#ifdef MAIN

typedef struct {
	TDATE Tm;
	word Ver;
	word Rev;
} TVer;

typedef struct {
	float Val;      // wartoœc odniesienia podawana przez u¿ytkownika
	float InpVal;   // wartoœæ z przetwornika
} TKalibrPt;

typedef struct {
	float InpVal_Open;      // wartoœæ z przetwornika dla otwartego 'bia³ego'
	float InpVal_Close;     // wartoœæ z przetwornika dla zwartego 'bia³ego'
} TKalibrZero;

typedef struct {
	TKalibrPt P0;
	TKalibrPt P1;
} TKalibrDt;

typedef struct {
	TKalibrZero Z0;
	TKalibrPt P1;
} TKalibrDtDblZero;

typedef struct {
	float a;
	float b;
} TWspLin;

extern const byte TabDay[];
extern const char *OkErrStr(bool q);

extern int INC_OGR(int val, int dy, int max);
extern int DEC_OGR(int val, int dy, int min);
extern bool CheckTime(TDATE *date);
extern bool checkstr(const char *mem, int len);
extern char *BinStr(char *buf, dword val, int len);
extern void FunLiczWspol(TKalibrDt *Kalibr, float *A, float *B);
extern void FunLiczWspolR(TKalibrDt *Kalibr, TWspLin *wsp);

extern void FunLiczWspolDblZero(TKalibrDtDblZero *Kalibr, bool ClosedWire, float *A, float *B);

extern dword BinStrToVal(const char *s);
extern void BinStrBk(char *s, dword val, int len);
extern dword BinStrToValBk(const char *s);
extern bool GetSoftVer(const byte *mem, TVer *Ver);
extern bool GetMainSoftVer(TVer *Ver);
extern bool GetStartSoftVer(TVer *Ver);


#endif

extern const char *GetTock(const char *src, const char *sep, char *dst, int max, char *rsep);
extern const char *GetTock1(const char *src, const char *sep, char *dst, int max);
extern const char *GetTock2(const char *p, char *toc, int max);
extern int GetTock3(const char **p, char *dst, int max);
extern long GetInt(const char **p);
extern void dumpBytes(dword adr, const byte *ptr, int cnt);

_END_STD_C

#endif
