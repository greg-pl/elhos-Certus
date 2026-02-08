#include "stdlib.h"
#include "string.h"
#include "stdio.h"

#include "StrUtils.h"
#include "gtypes.h"

typedef union {
	struct {
		dword sc :5;
		dword mn :6;
		dword gd :5;
		dword dz :5;
		dword ms :4;
		dword rk :7;
	} BIT;
	struct {
		byte b0;
		byte b1;
		byte b2;
		byte b3;
	} BYTES;
	dword PACK;
} TPACKTIME;

typedef union {
	struct {
		word dz :5;
		word ms :4;
		word rk :7;
	} BIT;
	struct {
		byte b0;
		byte b1;
	} BYTES;
	word PACK;
} TPACKDATE;

dword PackTime(const TDATE *unp) {
	TPACKTIME Tm;

	Tm.BIT.sc = unp->sc / 2;
	Tm.BIT.mn = unp->mn;
	Tm.BIT.gd = unp->hr;
	Tm.BIT.dz = unp->dy;
	Tm.BIT.ms = unp->mt;
	Tm.BIT.rk = (2000 + unp->yr) - 1980;
	return (Tm.PACK);
}

void UnPackTime(dword pack, TDATE *unp) {
	TPACKTIME Tm;
	int y;

	Tm.PACK = pack;
	unp->sc = 2 * Tm.BIT.sc;
	unp->mn = Tm.BIT.mn;
	unp->hr = Tm.BIT.gd;
	unp->dy = Tm.BIT.dz;
	unp->mt = Tm.BIT.ms;
	y = (1980 + Tm.BIT.rk) - 2000;
	if (y < 0)
		y = 0;
	unp->yr = y;
}

word PackDate(const TDATE *unp) {
	TPACKDATE Tm;

	Tm.BIT.dz = unp->dy;
	Tm.BIT.ms = unp->mt;
	Tm.BIT.rk = (2000 + unp->yr) - 1980;
	return (Tm.PACK);
}

void UnPackDate(word pack, TDATE *unp) {
	TPACKDATE Tm;
	int y;

	Tm.PACK = pack;
	unp->sc = 0;
	unp->mn = 0;
	unp->hr = 0;
	unp->dy = Tm.BIT.dz;
	unp->mt = Tm.BIT.ms;
	y = (1980 + Tm.BIT.rk) - 2000;
	if (y < 0)
		y = 0;
	unp->yr = y;
}

void DateToStr(char *s, TDATE *Tm) {
	sprintf(s, "%04u.%02u.%02u", 2000 + Tm->yr, Tm->mt, Tm->dy);
}

void DtTmToStr(char *s, TDATE *Tm) {
	sprintf(s, "%04u.%02u.%02u  %02u:%02u:%02u", 2000 + Tm->yr, Tm->mt, Tm->dy,
			Tm->hr, Tm->mn, Tm->sc);
}

static byte IsSep(const char a, const char *sep) {
	while (*sep) {
		if (a == *sep)
			return (1);
		sep++;
	}
	return (0);
}

static byte IsSpace(const char a) {
	if (a == ' ')
		return (1);
	if (a == 0x09)
		return (1);
	return (0);
}

//src - pointer do ciêgu wejciowego
//sep - lista znaków separacji
//dst - bufor wyjciowy
//max - wielkoc bufora wyjciowego
//rsep - wskaŸnik, pod który wpisywany jest separator rozdzielaj¹cy
// zwraca: wskaŸnik do bufora wejciowego

const char *GetTock(const char *src, const char *sep, char *dst, int max,
		char *rsep) {
	// wyciêcie spacji z przodu
	while (IsSpace(*src) && *src) {
		src++;
	}

	// skopiowanie tockenu
	while (!IsSpace(*src) && !IsSep(*src, sep) && *src) {
		if (max > 1) {
			max--;
			*dst++ = *src;
		}
		src++;
	}

	// wyciecie spacji przed separatorem
	while (IsSpace(*src) && *src) {
		src++;
	}

	if (IsSep(*src, sep)) {
		*rsep = *src;
		src++;
	} else {
		*rsep = 0x00;
	}

	*dst = 0;
	return (src);
}

const char *GetTock1(const char *src, const char *sep, char *dst, int max) {
	char rsep;
	return GetTock(src, sep, dst, max, &rsep);
}

const char SEPAR[] = "=,;-";
const char SEPAR_DOT[] = "\\:/";
const char SEPAR_INT[] = ".\\:/";

const char *GetTock2(const char *p, char *toc, int max) {
	char Rsep;

	return (GetTock(p, SEPAR, toc, max, &Rsep));
}

int GetTock3(const char **p, char *dst, int max) {
	const char *old = *p;
	const char *np = GetTock1(old, "", dst, max);
	*p = np;
	return np - old;
}

long GetInt(const char **p) {
	char Rsep;
	char buf[20];

	*p = GetTock(*p, SEPAR_INT, buf, sizeof(buf), &Rsep);
	return (atol(buf));
}

#ifdef MAIN

const char *OkErrStr(bool q) {
	static const char OkStr[] = "Ok";
	static const char ErrStr[] = "Error";

	if (q)
		return (OkStr);
	else
		return (ErrStr);
}

void DtTmToStrN(char *s, TDATE *Tm) {
	sprintf(s, "%02u.%02u.%02u %02u:%02u", Tm->yr, Tm->mt, Tm->dy, Tm->hr,
			Tm->mn);
}

int INC_OGR(int val, int dy, int max) {
	val += dy;
	if (val > max)
		val = max;
	return (val);
}

int DEC_OGR(int val, int dy, int min) {
	val -= dy;
	if (val < min)
		val = min;
	return (val);
}

const byte TabDay[] = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

bool CheckTime(TDATE *date) {
	TDATE dt;

	dt = *date;
	if (dt.yr > 99)
		return (false);
	if (dt.dy > TabDay[dt.mt - 1])
		return (false);
	if (dt.mt == 0)
		return (false);
	if (dt.mt > 12)
		return (false);
	if ((dt.mt == 2) && (dt.yr & 0x0003) && (dt.dy == 29))
		return (false);
	if (dt.hr > 23)
		return (false);
	if (dt.mn > 59)
		return (false);
	if (dt.sc > 59)
		return (false);
	return (true);
}

bool checkstr(const char *mem, int len) {
	int i;
	char a;

	i = 0;
	while (i < len) {
		a = *mem++;
		if (a == 0)
			return (true);
		if (a == 0xFF)
			return (false);
	}
	return (false);
}

// wa¿noœæ bitów: ..876543210
char *BinStr(char *buf, dword val, int len) {
	dword mask;
	int i;
	char *s;

	s = buf;
	mask = 1 << (len - 1);

	for (i = 0; i < len; i++) {
		if (val & mask)
			*s++ = '1';
		else
			*s++ = '0';
		mask >>= 1;
	}
	*s++ = 0;
	return (buf);
}

dword BinStrToVal(const char *s) {
	dword val;
	char a;

	val = 0;
	while (*s) {
		a = *s++;
		if (a == '1') {
			val <<= 1;
			val |= 0x01;
		} else if (a == '0') {
			val <<= 1;
		} else
			break;
	}
	return (val);
}

// wa¿noœæ bitów: 012345678..
void BinStrBk(char *s, dword val, int len) {
	dword mask;
	int i;

	mask = 0x01;
	for (i = 0; i < len; i++) {
		if (val & mask)
			*s++ = '1';
		else
			*s++ = '0';
		mask <<= 1;
	}
	*s++ = 0;
}

// wa¿noœæ bitów: 012345678..
dword BinStrToValBk(const char *s) {
	dword val;
	dword mask;
	char a;

	val = 0;
	mask = 0x01;
	while (*s) {
		a = *s++;
		if (a == '1') {
			val |= mask;
		} else if (a == '0') {

		} else
			break;
		mask <<= 1;
	}
	return (val);
}

static byte KnvChar(byte a, bool *err) {
	if (a >= '0' && a <= '9')
		return (a - '0');
	*err = true;
	return (0);
}

static byte GetChar2Bt(const byte *p, bool *err) {
	char N;

	N = 10 * KnvChar(p[0], err) + KnvChar(p[1], err);
	return (N);
}

static word GetInt3Bt(const byte *p, bool *err) {
	word N;

	N = 100 * KnvChar(p[0], err) + 10 * KnvChar(p[1], err) + KnvChar(p[2], err);
	return (N);
}

bool GetSoftVer(const byte *mem, TVer *Ver) {
	bool err;

	err = false;
	if ((memcmp(&mem[0x00], "Date :", 6) == 0)
			&& (memcmp(&mem[0x10], "Time :", 6) == 0)
			&& (memcmp(&mem[0x20], "Ver.", 4) == 0)
			&& (memcmp(&mem[0x28], "Rev.", 4) == 0)) {
		Ver->Ver = GetInt3Bt(&mem[0x24], &err);
		Ver->Rev = GetInt3Bt(&mem[0x2C], &err);
		Ver->Tm.yr = GetChar2Bt(&mem[0x07], &err);
		Ver->Tm.mt = GetChar2Bt(&mem[0x0A], &err);
		Ver->Tm.dy = GetChar2Bt(&mem[0x0D], &err);
		Ver->Tm.hr = GetChar2Bt(&mem[0x17], &err);
		Ver->Tm.mn = GetChar2Bt(&mem[0x1A], &err);
		Ver->Tm.sc = GetChar2Bt(&mem[0x1D], &err);
		Ver->Tm.ml = 0;
	}
	return (!err);
}

extern byte _sfixed;

bool GetMainSoftVer(TVer *Ver) {
	const byte *p;

	p = (const byte*) (&_sfixed);
	p += 0x40;
	return (GetSoftVer(p, Ver));
}

bool GetStartSoftVer(TVer *Ver) {
	const byte *p;

	p = (const byte*) (0);
	p += 0x40;
	return (GetSoftVer(p, Ver));
}

void FunLiczWspol(TKalibrDt *Kalibr, float *A, float *B) {
	float x0 = Kalibr->P0.InpVal;
	float y0 = Kalibr->P0.Val;
	float x1 = Kalibr->P1.InpVal;
	float y1 = Kalibr->P1.Val;

	*A = (y1 - y0) / (x1 - x0);
	*B = (y0 * x1 - y1 * x0) / (x1 - x0);
}

void FunLiczWspolR(TKalibrDt *Kalibr, TWspLin *wsp) {
	FunLiczWspol(Kalibr, &(wsp->a), &(wsp->b));
}

void FunLiczWspolDblZero(TKalibrDtDblZero *Kalibr, bool ClosedWire, float *A,
		float *B) {
	float x0, x1, y0, y1;
	float a, b_c, b_o;

	x1 = Kalibr->P1.InpVal;
	y1 = Kalibr->P1.Val;
	y0 = 0;
	if (y1 > 0) {
		x0 = Kalibr->Z0.InpVal_Open;
		a = (y1 - y0) / (x1 - x0);
	} else {
		x0 = Kalibr->Z0.InpVal_Close;
		a = (y1 - y0) / (x1 - x0);
	}
	b_c = -a * Kalibr->Z0.InpVal_Close;
	b_o = -a * Kalibr->Z0.InpVal_Open;

	*A = a;
	if (ClosedWire)
		*B = b_c;
	else
		*B = b_o;
}

extern void wait(dword dt);

void dumpBytes(dword adr, const byte *ptr, int cnt) {

	for (int i = 0; i < cnt; i++) {
		if (i % 16 == 0)
			printf("%06x.", (unsigned int) (adr + i));
		printf(" %02X", *ptr++);
		if (i % 16 == 15) {
			printf("\r\n");
			wait(40);
		}
	}
	if (cnt % 15 != 15) {
		printf("\r\n");
	}
}

#endif
