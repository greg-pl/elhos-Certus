#include "stdio.h"
#include "string.h"

#include "gtypes.h"
#include "pio.h"
#include "KeyLog.h"
#include "CrcFunc.h"
#include "StrUtils.h"
#include "main.h"
#include "AplStdMessages.h"
#include "..\..\KeyLog\KeyLogDef.h"

const Pin pins2Uart0IO[] = {
		PIN2_USART0_IO
};
const Pin pins5Uart0IO[] = {
		PIN5_USART0_IO
};

/*
 #define SCK_UP PIO_Set(&pinsUart0IO[2])
 #define SCK_DN PIO_Clear(&pinsUart0IO[2])

 #define DT_UP PIO_Set(&pinsUart0IO[0])
 #define DT_DN PIO_Clear(&pinsUart0IO[0])

 #define RD_DI PIO_GetInput(&pinsUart0IO[1])
 */

TKeyLog::TKeyLog() {
	SET_OWN_NAME("TKeyLog");
	if (NIR.HdwVer == HDW5 || NIR.HdwVer == HDW6 || NIR.HdwVer == HDW9) {
		Fpins = pins5Uart0IO;
		PIO_Configure(Fpins, PIO_LISTSIZE(pins5Uart0IO));
	} else {
		Fpins = pins2Uart0IO;
		PIO_Configure(Fpins, PIO_LISTSIZE(pins2Uart0IO));
	}
	SetClk(false);
}

void TKeyLog::SetClk(bool v) {
	if (v)
		PIO_Set(&Fpins[2]);
	else
		PIO_Clear(&Fpins[2]);
}

void TKeyLog::SetDt(bool v) {
	if (v)
		PIO_Set(&Fpins[0]);
	else
		PIO_Clear(&Fpins[0]);
}

bool TKeyLog::RdDt() {
	return PIO_GetInput(&Fpins[1]);
}

byte TKeyLog::SendByte(byte b) {
	int i;
	byte m;
	byte r;

	m = 0x80;
	r = 0;
	for (i = 0; i < 8; i++) {
		SetDt(b & m);
		SetClk(false);
		SetClk(true);
		SetClk(true);
		if (RdDt())
			r |= m;
		SetClk(false);
		SetClk(false);
		m >>= 1;
	}
	return (r);
}

void TKeyLog::Delay() {
	volatile int i;

	for (i = 0; i < 80; i++)
		;
}

void TKeyLog::TransferFrame() {
	int i, j;

	SendByte(SndBuf.buf[0]);
	Delay();

	for (i = 0; i < KEYLOG_PACKET_SIZE - 1; i++) {
		RecBuf.buf[i] = SendByte(SndBuf.buf[i + 1]);
		Delay();
		if (i == 2) {
			for (j = 0; j < 15; j++) {
				Delay();
			}
		}
	}
	RecBuf.buf[KEYLOG_PACKET_SIZE - 1] = SendByte(0xff);
}

bool TKeyLog::Transfer() {
	TCrc::Set(SndBuf.buf, sizeof(SndBuf) - 2);
	TransferFrame();
	RecBuf.buf[0] = 'K';
	RecBuf.buf[1] = 'G';
	RecBuf.buf[2] = '.';
	if (RecBuf.R.RepSign != SndBuf.R.Sign)
		return (false);
	return (TCrc::Check(RecBuf.buf, sizeof(RecBuf)));
}

bool TKeyLog::ReadRecord(byte RecNr, word Sign, TKeyLog3Key *buf) {
	bool q;

	memset(SndBuf.buf, 0, sizeof(SndBuf));
	SndBuf.R.Sign = Sign;
	SndBuf.R.Cmd = 'R';
	SndBuf.R.RecNr = RecNr;
	q = Transfer();
	memcpy(buf, RecBuf.R.Data, KEYLOG_DATA_SIZE);
	return (q);
}

bool TKeyLog::WriteRecord(byte RecNr, word Sign, TKeyLog3Key *buf) {
	memset(SndBuf.buf, 0, sizeof(SndBuf));
	SndBuf.R.Sign = Sign;
	SndBuf.R.Cmd = 'W';
	SndBuf.R.RecNr = RecNr;
	memcpy(SndBuf.R.Data, buf, KEYLOG_DATA_SIZE);
	return (Transfer());
}

bool TKeyLog::ReadInfoRecord(TKeyLogInfoRec *iInfoRec) {
	bool q;

	memset(SndBuf.buf, 0, sizeof(SndBuf));
	SndBuf.R.Cmd = 'F';
	q = Transfer();
	memcpy(iInfoRec, RecBuf.R.Data, sizeof(TKeyLogInfoRec));
	return (q);
}

bool TKeyLog::WriteInfoRecord(TKeyLogInfo *iRec) {
	memset(SndBuf.buf, 0, sizeof(SndBuf));
	SndBuf.R.Cmd = 'T';
	memcpy(SndBuf.R.Data, iRec, sizeof(TKeyLogInfo));
	return (Transfer());
}

// RecNr numer pola w KeyLog'u
bool TKeyLog::WriteIncRecord(byte RecNr, byte Offset, byte IncDec, byte CntLen, byte Saturation) {
	TKeyLogIncRec incR;

	incR.RecNr = RecNr / 3;
	incR.Offset = (RecNr % 3) * 8 + Offset;
	incR.IncDec = IncDec;
	incR.CntLen = CntLen;
	incR.Saturation = Saturation;

	memset(SndBuf.buf, 0, sizeof(SndBuf));
	SndBuf.R.Cmd = 'I';
	memcpy(SndBuf.R.Data, &incR, sizeof(TKeyLogIncRec));
	return (Transfer());
}

void TKeyLog::Clk() {
	volatile int i;

	SetClk(true);
	for (i = 0; i < 200; i++)
		;
	SetClk(false);
}

void TKeyLog::Dt_Clk() {
	volatile int i;

	SetDt(true);
	for (i = 0; i < 50; i++)
		;
	SetDt(false);
}

void TKeyLog::StartPulse() {
	SetClk(true);
	SetDt(true);
	SetClk(false);
	SetDt(false);
}

void TKeyLog::ProceedMsg(TCanUsrMsg *Msg) {
	switch (Msg->SubMsg) {
	case KEYLOG_RDDATA:
		SendDataMsg(Msg);
		break;
	case KEYLOG_INCCNT:
		IncDataMsg(Msg);
		break;
	case KEYLOG_SETSERNR:
		SetSerNumber(Msg);
		break;
	case KEYLOG_SETITEM:
		SetItem(Msg);
		break;
	}
}

void TKeyLog::SendResult(TCanUsrMsg *Msg, byte Fun, bool aResult) {
	TCanUsrMsg Rpl;

	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = Fun;
	if (aResult)
		Rpl.Dt.DB[0] = kmdOK;
	else
		Rpl.Dt.DB[0] = kmdERROR;
	Rpl.Len = 1;
	SendStreamMsg(&Rpl);
}

void TKeyLog::SetSerNumber(TCanUsrMsg *Msg) {
	TKeyLogInfo iRec;
	bool q;

	iRec.ProductionDate = Msg->Dt.DW[0];
	iRec.Version = Msg->Dt.DW[1];
	iRec.SerNumber = Msg->Dt.DW[2];
	q = WriteInfoRecord(&iRec);
	SendResult(Msg, KEYLOG_SETSERNR, q);
}

void TKeyLog::SetItem(TCanUsrMsg *Msg) {
	TKeyLog3Key Keys;
	bool q;
	byte KeyNr;
	byte n;

	KeyNr = Msg->Dt.DB[1];
	q = ReadRecord(KeyNr / 3, 100, &Keys);
	if (q) {
		n = KeyNr % 3;
		Keys[n].R.Mode = Msg->Dt.DB[0];
		Keys[n].R.ValidDate = Msg->Dt.DW[1];
		Keys[n].R.ValidCnt = Msg->Dt.DW[2];
		q = WriteRecord(KeyNr / 3, 200, &Keys);
	}
	SendResult(Msg, KEYLOG_SETITEM, q);
}

void TKeyLog::IncDataMsg(TCanUsrMsg *Msg) {
	bool q;

	q = WriteIncRecord(Msg->Dt.DB[0], //numer rekordu
			4, Msg->Dt.DB[1], //IncDec
			1,             //1-Word
			1);            //Saturation=1

	SendResult(Msg, KEYLOG_INCCNT, q);
}

void TKeyLog::SendDataMsg(TCanUsrMsg *Msg) {
	TCanUsrMsg Rpl;
	TKeyLogInfoRec InfoRec;
	TKeyLog3Key Keys;
	int n, i, j;
	word AskKey;

	AskKey = Msg->Dt.DW[0];

	if (ReadInfoRecord(&InfoRec)) {
		InitAnsw(&Rpl, Msg);
		Rpl.SubMsg = KEYLOG_INFO1;
		Rpl.Dt.DB[1] = 3 * InfoRec.PacketCnt;
		Rpl.Dt.DW[1] = InfoRec.Info.SerNumber;
		Rpl.Dt.DW[2] = InfoRec.Info.ProductionDate;
		Rpl.Dt.DW[3] = InfoRec.Info.Version;
		Rpl.Len = 8;
		SendStreamMsg(&Rpl);

		InitAnsw(&Rpl, Msg);
		Rpl.SubMsg = KEYLOG_INFO2;
		Rpl.Dt.DW[1] = InfoRec.Ver;
		Rpl.Dt.DW[2] = InfoRec.Rev;
		Rpl.Len = 6;
		SendStreamMsg(&Rpl);

		n = InfoRec.PacketCnt;
		if (n > MAX_PACKET)
			n = MAX_PACKET;
		for (j = 0; j < n; j++) {
			if (ReadRecord(j, AskKey, &Keys)) {
				for (i = 0; i < 3; i++) {
					InitAnsw(&Rpl, Msg);
					Rpl.SubMsg = KEYLOG_RDDATA;
					Rpl.Dt.DB[1] = 3 * j + i;
					switch (Keys[i].R.Mode) {
					case kmdOPEN:
						Rpl.Dt.DB[0] = kmdOPEN;
						Rpl.Len = 2;
						break;
					case kmdDEMO:
						Rpl.Dt.DB[0] = kmdDEMO;
						Rpl.Dt.DW[1] = Keys[i].R.ValidDate;
						Rpl.Dt.DW[2] = Keys[i].R.ValidCnt;
						Rpl.Dt.DW[3] = Keys[i].R.Free2;
						Rpl.Len = 8;
						break;
					default:
						Rpl.Dt.DB[0] = kmdCLOSE;
						Rpl.Len = 2;
						break;
					}
					SendStreamMsg(&Rpl);
				}
			}
		}
	} else {
		InitAnsw(&Rpl, Msg);
		Rpl.SubMsg = 1;
		Rpl.Dt.DB[0] = kmdERROR;
		Rpl.Len = 1;
		SendStreamMsg(&Rpl);
	}
}

TKeyLog3Key GlKeys;
byte GlKeyNr = 0;
byte GlKeyRecNr = 0;        // numer rekordu
word GlKeyValidCnt = 200;
word GlKeyYear = 12;
word GlKeyMonth = 5;
word GlKeyDay = 4;
word GlKeySN = 10;
bool GlKeyMode = 1;
byte GlKeyProducentMode = 0;

bool TKeyLog::Shell(char key) {
	char buf[20];
	int i, j;
	TDATE Tm;
	bool q;
	TKeyLogInfoRec InfoRec;
	TKeyLogInfo iRec;
	byte nr;

	switch (key) {
	case 'r':
		if (ReadInfoRecord(&InfoRec)) {
			for (j = 0; j < InfoRec.PacketCnt; j++) {
				if (ReadRecord(j, 100, &GlKeys)) {
					for (i = 0; i < 3; i++) {
						printf("Key_%u: ", 3 * j + i);
						switch (GlKeys[i].R.Mode) {
						case kmdOPEN:
							printf("Odblokowany\r\n");
							break;
						case kmdDEMO:
							UnPackDate(GlKeys[i].R.ValidDate, &Tm);
							DateToStr(buf, &Tm);
							printf("DEMO Date=%s Cnt=%u\r\n", buf, GlKeys[i].R.ValidCnt);
							break;
						default:
							printf("Close\r\n");
						}
					}
				} else
					printf("KeyReadError\r\n");
			}
		} else
			printf("KeyInfoError\r\n");
		break;

	case 'W':
		if (GlKeyProducentMode == 'G') {
			Tm.yr = GlKeyYear;
			Tm.mt = GlKeyMonth;
			Tm.dy = GlKeyDay;
			GlKeyNr = GlKeyRecNr / 3;

			q = ReadRecord(GlKeyNr, 100, &GlKeys);
			if (q) {
				nr = GlKeyRecNr % 3;
				GlKeys[nr].R.Mode = GlKeyMode;
				GlKeys[nr].R.ValidDate = PackDate(&Tm);
				GlKeys[nr].R.ValidCnt = GlKeyValidCnt;
				q = WriteRecord(GlKeyNr, PackDate(&Tm), &GlKeys);
			}
			printf("WriteRecord=%u\r\n", q);
		}
		break;
	case 'f':
		if (ReadInfoRecord(&InfoRec)) {
			printf("KeyInforec\r\n");
			printf("  Wersja oprogramowania:%u.%03u\r\n", InfoRec.Ver, InfoRec.Rev);
			printf("  Ilosc pakietow:%u\r\n", InfoRec.PacketCnt);
			printf("  Ilosc rekordow:%u\r\n", 3 * InfoRec.PacketCnt);
			printf("  Numer seryjny:%u\r\n", InfoRec.Info.SerNumber);
			UnPackDate(InfoRec.Info.ProductionDate, &Tm);
			DateToStr(buf, &Tm);
			printf("  Data produkcji:%s\r\n", buf);
			printf("  Wersja danych:%u\r\n", InfoRec.Info.Version);
		} else
			printf("ReadInfoRecord-Error\r\n");
		break;
	case 'T':
		if (GlKeyProducentMode == 'G') {
			iRec.SerNumber = GlKeySN;
			Tm.yr = GlKeyYear;
			Tm.mt = GlKeyMonth;
			Tm.dy = GlKeyDay;
			iRec.ProductionDate = PackDate(&Tm);
			iRec.Version = 1;
			if (WriteInfoRecord(&iRec))
				printf("WriteInfoRecord-OK\r\n");
			else
				printf("WriteInfoRecord-Error\r\n");
		}
		break;
	case 'i':
		printf("WriteIncRecord=%u\r\n", WriteIncRecord(GlKeyRecNr, 4, 0, 1, 1));
		break;
	case 'c':
		Clk();
		printf("Clk\r\n");
		break;
	case 27:
		return (true);
	default:
	case 13:
		printf("** KeyLog Menu **\r\n");
		printf("r - ReadRecord\r\n");
		printf("f - ReadInfoRecord\r\n");
		printf("i - SendIncRecord\r\n");
		if (GlKeyProducentMode == 'G') {
			printf("W - WriteRecord\r\n");
			printf("T - WriteInfoRecord\r\n");
		}
		printf("c - Clk pulse\r\n");
		break;
	}
	return (false);

}

