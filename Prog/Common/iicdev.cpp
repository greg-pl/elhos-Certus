#include <string.h>
#include <iicdev.h>
#include <pio.h>
#include <aic.h>
#include <noinit.h>
#include <main.h>
#include <ErrorsDef.h>
#include <pio.h>

static const Pin IICpins[] = {
		PINS_IIC
};

TIIcBus::TIIcBus(AT91S_TWI *aTwi) {
	SET_OWN_NAME("TIIcBus");
	pTwi = aTwi;
}

void TIIcBus::NOP(void) {
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
	volatile int a, *p;

	p = (volatile int*) (0x100000);
	a = *p;
	a = *p;
	a = *p;
	a = *p;
	a = *p;
	a = *p;
	a = *p;
#pragma GCC diagnostic warning "-Wunused-but-set-variable"
}

void TIIcBus::SDA_UP() {
	PIO_Set(&IICpins[0]);
}

void TIIcBus::SDA_DN() {
	PIO_Clear(&IICpins[0]);
}
bool TIIcBus::LD_SDA() {
	return (PIO_GetInput(&IICpins[0]));
}

void TIIcBus::ST_SDA(bool Ack) {
	if (Ack)
		SDA_UP();
	else
		SDA_DN();
}

void TIIcBus::SCL_UP() {
	PIO_Set(&IICpins[1]);
}

void TIIcBus::SCL_DN() {
	PIO_Clear(&IICpins[1]);
}

void TIIcBus::Start() {
	SDA_UP();
	NOP();
	SCL_UP();
	NOP();
	NOP();
	SDA_DN();
	NOP();
	NOP();
	SCL_DN();
	NOP();
}
void TIIcBus::Stop() {
	SCL_DN();
	NOP();
	SDA_DN();
	NOP();
	NOP();
	SCL_UP();
	NOP();
	NOP();
	SDA_UP();
	NOP();
}

byte TIIcBus::Rd(bool Ack) {
	byte mask, d;

	SDA_UP();
	mask = 0x80;
	d = 0x00;
	do {
		NOP();
		SCL_UP();
		NOP();
		NOP();
		if (LD_SDA())
			d |= mask;
		mask >>= 1;
		SCL_DN();
	} while (mask);
	ST_SDA(Ack);
	NOP();
	SCL_UP();
	NOP();
	SCL_DN();
	NOP();
	SDA_UP();
	return (d);
}

bool TIIcBus::Wr(byte dt) {
	byte mask, ack;

	mask = 0x80;
	do {
		ST_SDA(dt & mask);
		NOP();
		SCL_UP();
		NOP();
		NOP();
		mask >>= 1;
		SCL_DN();
	} while (mask);
	NOP();
	SDA_UP();
	NOP();
	SCL_UP();
	NOP();
	ack = (!LD_SDA());
	SCL_DN();
	return (ack);
}

int TIIcBus::IicCheck(byte AKodI2C) {
	bool q;

	Start();
	q = Wr(AKodI2C);
	Stop();
	if (q)
		return (stOK);
	return (stIIC_NO_ACK);
}

#ifdef HOST

int TIIcBus::WriteAck(byte AKodI2C) {
	volatile word dl;
	byte n;
	int st;

	n = WR_ACK_LOOP_CNT;
	st = stIIC_NO_ACK;
	while (n) {
		st = IicCheck(AKodI2C);
		if (st == stOK)
			break;
		for (dl = 0; dl < 100; dl++)
			;
		n--;
	}
	//printf("WriteAck st=%d n=%u\r\n",st,n);//--
	if (st == stOK)
		return (n);
	return (stIIC_NO_ACK);
}

int TIIcBus::OpenDev(byte AKodI2C, bool ALongAdr, word Adr) {
	byte b;

	Start();
	if (!Wr(AKodI2C))
		return (stIIC_NO_ACK);
	if (ALongAdr) {
		b = Adr >> 8;
		if (!Wr(b))
			return (stIIC_NO_ACK);
	}
	b = Adr;
	if (!Wr(b))
		return (stIIC_NO_ACK);
	return (stOK);
}

int TIIcBus::IicWriteDirect(byte AKodI2C, byte data) {
	int r;

	r = stIIC_NO_ACK;
	Start();
	if (Wr(AKodI2C)) {
		if (Wr(data)) {
			r = stOK;
		}
	}
	Stop();
	return r;
}

int TIIcBus::IicReadDirect(byte AKodI2C, byte *data) {
	int r;

	r = stIIC_NO_ACK;
	Start();
	if (Wr(AKodI2C | 0x01)) {
		*data = Rd(true);
		r = stOK;
	}
	Stop();
	return r;
}

int TIIcBus::_IicRead(byte AKodI2C, bool ALongAdr, word Adr, void *buf, word cnt) {
	byte *p;

	if (OpenDev(AKodI2C, ALongAdr, Adr) != stOK)
		goto Bad;
	Start();
	if (!Wr(AKodI2C | 0x01))
		goto Bad;
	p = (byte*) buf;
	do {
		*p++ = Rd(cnt == 1);
	} while (--cnt);
	Stop();
	return (stOK);
	Bad: Stop();
	return (stIIC_NO_ACK);
}

int TIIcBus::IicRead(byte AKodI2C, bool ALongAdr, word Adr, void *buf, word cnt) {

	int st=stOK;
	for (byte i = 0; i < 3; i++) {
		st = _IicRead(AKodI2C, ALongAdr, Adr, buf, cnt);
		if (st == stOK)
			break;
	}
	return st;
}

#define ADR_PAGE_MASK 0xFFE0

int TIIcBus::BilWriteAckErr(int n, TWP_Possible WP_Possible) {
	if (n < 0)
		return (n);
	else {
		if (n == WR_ACK_LOOP_CNT && (WP_Possible == wpPOSS))
			return stIIC_WP_ERR;
		else
			return stOK;
	}
}

int TIIcBus::IicWrite(byte AKodI2C, bool ALongAdr, word Adr, const void *buf, word cnt, TWP_Possible WP_Possible) {
	const byte *p;
	int st, n;
	word AdrStrMask;

	p = (const byte*) buf;
	if (!ALongAdr) {
		do {
			st = OpenDev(AKodI2C, ALongAdr, Adr);
			Adr++;
			if (st == stOK) {
				if (!Wr(*p++)) {
					st = stIIC_NO_ACK;
				}
			};
			if (st == stOK) {
				Stop();
				n = WriteAck(AKodI2C);
				st = BilWriteAckErr(n, WP_Possible);
			}
		} while (--cnt && st == stOK);
		if (st != stOK) {
			Stop();
		}
	} else {
		do {
			st = OpenDev(AKodI2C, ALongAdr, Adr);
			if (st == stOK) {
				AdrStrMask = Adr & ADR_PAGE_MASK;
				do {
					if (!Wr(*p++)) {
						st = stIIC_NO_ACK;
					}
					Adr++;
					cnt--;
				} while (cnt != 0 && st == stOK && ((Adr & ADR_PAGE_MASK) == AdrStrMask));
			};
			if (st == stOK) {
				Stop();
				n = WriteAck(AKodI2C);
				st = BilWriteAckErr(n, WP_Possible);
			}
		} while (cnt != 0 && st == stOK);
		if (st != stOK) {
			Stop();
		}
	}
	return (st);
}
#endif

void TIIcBus::Init() {
	// AT91C_BASE_PMC->PMC_PCER = 1 << AT91C_ID_TWI;
	PIO_Configure(IICpins, PIO_LISTSIZE(IICpins));
}

//--------------------------------------------------------------------
// TIIcDev
//--------------------------------------------------------------------
#ifdef HOST

int TIIcDev::CheckDev() {
	return (FIIcBus->IicCheck(FDevAdr));
}

int TIIcDev::Read(dword iaddress, byte *pData, dword num) {
	return (FIIcBus->IicRead(FDevAdr, FLongAdr, iaddress, pData, num));
}

int TIIcDev::Read(dword iaddress, byte *pData) {
	return (FIIcBus->IicRead(FDevAdr, FLongAdr, iaddress, pData, 1));
}
int TIIcDev::Write(dword iaddress, byte *pData, dword num) {
	return (FIIcBus->IicWrite(FDevAdr, FLongAdr, iaddress, pData, num, FWP_Possible));
}
int TIIcDev::Write(dword iaddress, byte Data) {
	return (FIIcBus->IicWrite(FDevAdr, FLongAdr, iaddress, &Data, 1, FWP_Possible));
}

//--------------------------------------------------------------------
// TIIcEeprom
//--------------------------------------------------------------------

TIIcEeprom::TIIcEeprom(TIIcBus *aIIcBus, bool ALongAdr, TWP_Possible WP_Possible, byte DevAdr) {
	SET_OWN_NAME("TIIcEeprom");
	FIIcBus = aIIcBus;
	FLongAdr = ALongAdr;
	FDevAdr = DevAdr;
	FWP_Possible = WP_Possible;
}

//--------------------------------------------------------------------
// LM75
//--------------------------------------------------------------------
#define  LM75_TEMP  0x00
#define  LM75_CTRL  0x01
#define  LM75_HYST  0x02   // histereza
#define  LM75_OS    0x03   // temperatur zadana dla komparatora
TLM75Dev::TLM75Dev(TIIcBus *aIIcBus, byte DevAdr) {
	SET_OWN_NAME("TLM75Dev");
	FIIcBus = aIIcBus;
	FDevAdr = DevAdr;
	FLongAdr = false;
	FWP_Possible = wpOFF;
}

int TLM75Dev::Init() {
	int st;

	if ((st = CheckDev()) != stOK)
		return (st);
	Write(LM75_CTRL, 0);
	return (stOK);
}

int TLM75Dev::Get2ByteReg(byte Adr, float *Temp) {
	byte buf[2];
	int w;
	int st;

	st = Read(Adr, buf, sizeof(buf));
	w = buf[0];
	w <<= 8;
	w |= buf[1];
	w /= 128;
	*Temp = 0.5 * w;
	return (st);
}

int TLM75Dev::Set2ByteReg(byte Adr, float Temp) {
	byte buf[2];
	int w;
	int st;

	if (Temp > 125)
		Temp = 125;
	if (Temp < -55)
		Temp = -55;

	w = (int) (Temp * 256);
	buf[1] = (byte) w;
	w >>= 8;
	buf[1] = (byte) w;
	st = Write(Adr, buf, sizeof(buf));
	return (st);
}

int TLM75Dev::GetTemp(float *Temp) {
	return (Get2ByteReg(LM75_TEMP, Temp));
}

void TLM75Dev::ReadTemp() {
	TemperSt = GetTemp(&Temper);
}

int TLM75Dev::GetTos(float *Temp) {
	return (Get2ByteReg(LM75_OS, Temp));
}
int TLM75Dev::GetHyst(float *Temp) {
	return (Get2ByteReg(LM75_HYST, Temp));
}
int TLM75Dev::SetTos(float Temp) {
	return (Set2ByteReg(LM75_OS, Temp));
}
int TLM75Dev::SetHyst(float Temp) {
	return (Set2ByteReg(LM75_HYST, Temp));
}

/*-----------------------------------------------------------------------*/
/* RTC - 8563                                                            */
/*-----------------------------------------------------------------------*/
TRtcDev::TRtcDev(TIIcBus *aIIcBus, byte DevAdr) {
	SET_OWN_NAME("TRtcDev");
	FIIcBus = aIIcBus;
	FDevAdr = DevAdr;
	FLongAdr = false;
	FWP_Possible = wpOFF;
}

int TRtcDev::Init() {
	int st;

	st = CheckDev();
	if (st != stOK)
		return (st);
	Write(RTCCTRL1, 0);  //  Control 1
	Write(RTCCTRL2, 0);  //  Control 2
	Write(RTCCLKOUTCTRL, 0x83);  //  Timer Control - 1[sek]
	return (stOK);
}

byte TRtcDev::Bin2Bcd(byte b) {
	return (((b / 10) << 4) | (b % 10));
}
byte TRtcDev::Bcd2Bin(byte b) {
	return ((10 * (b >> 4)) + (b & 0x0f));
}

int TRtcDev::SetTmDt(TDATE *tm) {
	byte buf[7];
	int st;

	Write(RTCCTRL1, 0x20);  //  Zatrzymanie zegara
	buf[0] = Bin2Bcd(tm->sc) & 0x7f;
	buf[1] = Bin2Bcd(tm->mn) & 0x7f;
	buf[2] = Bin2Bcd(tm->hr) & 0x3f;
	buf[3] = Bin2Bcd(tm->dy) & 0x3f;
	buf[4] = 0;
	buf[5] = 0x80 | (Bin2Bcd(tm->mt) & 0x7f);
	buf[6] = Bin2Bcd(tm->yr % 100);
	st = Write(RTCSEC, buf, sizeof(buf));
	Write(RTCCTRL1, 0);  //  Uruchomienie zegara
	return (st);
}

int TRtcDev::GetTmDt(TDATE *tm) {
	int st;
	byte buf[7];

	st = Read(RTCSEC, buf, sizeof(buf));
	if (st == stOK) {
		tm->sc = Bcd2Bin(buf[0] & 0x7F);
		tm->mn = Bcd2Bin(buf[1] & 0x7F);
		tm->hr = Bcd2Bin(buf[2] & 0x3F);
		tm->dy = Bcd2Bin(buf[3] & 0x3F);
		tm->mt = Bcd2Bin(buf[5] & 0x1F);
		tm->yr = Bcd2Bin(buf[6]);
		if (buf[0] & 0x80) {
			st = stIicRtcInvalid;
		}
	}
	return (st);
}
#endif

/*-----------------------------------------------------------------------*/
/* PCF8574                                                            */
/*-----------------------------------------------------------------------*/
TPcf8574::TPcf8574(TIIcBus *aIIcBus, byte DevAdr) {
	SET_OWN_NAME("TPcf8574");
	FIIcBus = aIIcBus;
	FDevAdr = DevAdr;
	FLongAdr = false;
	FWP_Possible = wpOFF;
}

int TPcf8574::Init(word IoDir) {
	return (SetOutputs(0xff));
}

int TPcf8574::SetOutputs(byte State) {
	return FIIcBus->IicWriteDirect(FDevAdr, State);
}

int TPcf8574::ReadInputs(byte *State) {
	return FIIcBus->IicReadDirect(FDevAdr, State);
}

