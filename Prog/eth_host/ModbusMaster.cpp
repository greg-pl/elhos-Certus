#include "stdlib.h"
#include <string.h>
#include <stdio.h>

#include "ModbusMaster.h"
#include "CrcFunc.h"
#include "noinit.h"
#include "ErrorsDef.h"
#include "AplStdMessages.h"
#include "main.h"

#define  MDB_FUN_3     3
#define  MDB_FUN_4     4
#define  MDB_FUN_6     6

TModbusMaster::TModbusMaster(byte PortNr) :
		TUart::TUart(PortNr, INP_BUF_SIZE, INP_BUF_SIZE) {
	SET_OWN_NAME("TMdbMaster");
	MdbStat = msRDY;
	FWrBufHead = 0;
	FWrBufTail = 0;
	FEndTransmitFlag = false;
	FTransmiting = false;
	FTooEarlyByteCnt = 0;
	FEndTransmitCnt = 0;
}

void TModbusMaster::WrWord(byte *ptr, word w) {
	*ptr++ = w >> 8;
	*ptr++ = w & 0xff;
}

word TModbusMaster::RdWord(const byte *ptr) {
	word w;

	w = (*ptr++) << 8;
	w |= *ptr;
	return (w);
}

void TModbusMaster::EvReciveChar() {
	FCharRecTick = gettickcount();
	FCharRecFlag = true;
	/*
	 if (!FTransmiting) {
	 FCharRecTick = gettickcount();
	 FCharRecFlag = true;
	 } else {
	 FTooEarlyByteCnt++;
	 }
	 */
}

void TModbusMaster::EvEndTransmit() {
	FEndTransmitCnt++;
	FTransmiting = false;
}

int TModbusMaster::ProcessReplay() {
	int i;
	word *w;
	const byte *p;

	if (RxQuee.Buf()[0] != FQueDev)
		return (stMdbHReplBadID);
	if (TCrc::Check((const byte*) RxQuee.Buf(), RxQuee.getdatacnt()) == false)
		return (stMdbHCrcErr);
	if ((RxQuee.Buf()[1] & 0x7f) != FQueFun)
		return (stMdbHReplBadFun);
	if (RxQuee.Buf()[1] != FQueFun)
		return (stMdbHErr + RxQuee.Buf()[2]);
	if (FQueFun == MDB_FUN_3 || FQueFun == MDB_FUN_4) {
		i = 0;
		w = FUserDt;
		p = (const byte*) &RxQuee.Buf()[3];
		while (i < FUserCnt) {
			*w++ = RdWord(p);
			p += 2;
			i++;
		}
	}
	return (stOK);
}

#define DELAY_TIME 200

void TModbusMaster::SetState(TMdbStat aNew) {
	MdbStat = aNew;
	FStateTick = gettickcount();
}

bool TModbusMaster::ChkStateTime(dword Tm) {
	return (gettickcount() - FStateTick >= Tm);
}

bool TModbusMaster::ExecFun(byte ptr) {
	bool q = true;
	TWrRegItem *FWrkPtr = &WrRegBuf[ptr];

	switch (FWrkPtr->Fun) {
	case fnWrReg:
		WrReg(FWrkPtr->DevId, FWrkPtr->Adr, FWrkPtr->Val);
		break;
	case fnRdReg:
		ReadReg(FWrkPtr->DevId, FWrkPtr->Adr, FWrkPtr->RdVal);
		break;
	default:
		q = false;
		break;
	}
	return q;
}

void TModbusMaster::incPtr(byte *ptr) {
	(*ptr)++;
	if (*ptr == WR_BUF_DEEP) {
		*ptr = 0;
	}
}

void TModbusMaster::tick() {
	bool q;
	TAckFunc AckFunc;
	dword par2;

	switch (MdbStat) {
	case msRDY:
		if (FWrBufHead != FWrBufTail) {
			WrRegBuf[FWrBufTail].RepeatCnt = 0;
			if (ExecFun(FWrBufTail)) {
				SetState(msTRANSM);
			} else {
				incPtr(&FWrBufTail);
			}
		}
		break;
	case msTRANSM:
		q = false;
		if (FCharRecFlag) {
			if (gettickcount() - FCharRecTick > TM_CHAR_DELAY) {
				FCharRecFlag = false;
				q = true;
				WrRegBuf[FWrBufTail].Result = ProcessReplay();
			}
		}

		if (ChkStateTime(MAX_WAIT_TIME)) {
			q = true;
			WrRegBuf[FWrBufTail].Result = stMdbHTimeOut;
		}

		if (q) {
			if (WrRegBuf[FWrBufTail].Result == stOK) {
				SetState(msDELAY);
			} else {
				WrRegBuf[FWrBufTail].RepeatCnt++;
				if (WrRegBuf[FWrBufTail].RepeatCnt < MAX_REP_CNT) {
					ExecFun(FWrBufTail);
					SetState(msTRANSM);
					par2 = WrRegBuf[FWrBufTail].DevId & 0x0F;
					par2 |= (WrRegBuf[FWrBufTail].Fun & 0x0F) << 4;
					par2 |= ((dword) (WrRegBuf[FWrBufTail].RepeatCnt & 0x0f))
							<< 8;
					par2 |= ((dword) (WrRegBuf[FWrBufTail].userID & 0x0f))
							<< 12;
					par2 |= ((dword) (WrRegBuf[FWrBufTail].Adr)) << 16;
					SendErrNotifyMsg(ntfModbusRepeat,
							ABS(WrRegBuf[FWrBufTail].Result), par2);
				} else {
					SetState(msACKFUN);
					AwariaOff(awMODBUS_NOWORK); // wy³¹czenie wszystkich przeka¿ników i wys³anie inforamcji do PC
				}
			}
		}
		break;
	case msDELAY:
		if (ChkStateTime(WrRegBuf[FWrBufTail].Delay)) {
			SetState(msACKFUN);
		}
		break;
	case msACKFUN:
		q = false;
		if (WrRegBuf[FWrBufTail].Func != NULL) {
			AckFunc = (TAckFunc) (WrRegBuf[FWrBufTail].Func);
			q = (*AckFunc)(&WrRegBuf[FWrBufTail]);
		} else {
			q = true;
		}

		if (q) {
			incPtr(&FWrBufTail);
			SetState(msRDY);
		}
		break;
	}
}

void TModbusMaster::writeframe(const byte *buf, int cnt) {
	RxQuee.Clear();
	FQueDev = buf[0];
	FQueFun = buf[1];
	writebuf((const char *) buf, cnt);
	FCharRecFlag = false;
	FTransmiting = true;
}

void TModbusMaster::WrReg(byte DevId, word Adr, word Val) {
	byte buf[20];

	buf[0] = DevId;
	buf[1] = MDB_FUN_6;
	WrWord(&buf[2], Adr - 1);
	WrWord(&buf[4], Val);
	TCrc::Set(buf, 6);
	writeframe(buf, 8);
}

void TModbusMaster::ReadReg(byte DevId, word Adr, word *Val) {
	ReadRegs(DevId, Adr, Val, 1);
}

void TModbusMaster::ReadRegs(byte DevId, word Adr, word *Val, word Cnt) {
	byte buf[20];

	buf[0] = DevId;
	buf[1] = MDB_FUN_3;
	WrWord(&buf[2], Adr - 1);
	WrWord(&buf[4], Cnt);
	TCrc::Set(buf, 6);
	FUserDt = Val;
	FUserCnt = Cnt;
	writeframe(buf, 8);
}

void TModbusMaster::PushBufWrReg(TAckFunc AckFunc, word userId, dword Delay,
		byte DevId, word Adr, word Val) {
	WrRegBuf[FWrBufHead].Fun = fnWrReg;
	WrRegBuf[FWrBufHead].Func = (void*) AckFunc;
	WrRegBuf[FWrBufHead].userID = userId;
	WrRegBuf[FWrBufHead].Delay = Delay;
	WrRegBuf[FWrBufHead].DevId = DevId;
	WrRegBuf[FWrBufHead].Adr = Adr;
	WrRegBuf[FWrBufHead].Val = Val;
	incPtr(&FWrBufHead);
	/*
	 int deep = FWrBufHead-FWrBufTail;
	 if (deep<0) deep+=WR_BUF_DEEP;
	 printf("PushBufWrReg, Head=%u Deep=%u\r\n",FWrBufHead,deep);
	 */
}

void TModbusMaster::PushBufRdReg(TAckFunc AckFunc, word userId, dword Delay,
		byte DevId, word Adr, word *Val) {
	WrRegBuf[FWrBufHead].Fun = fnRdReg;
	WrRegBuf[FWrBufHead].Func = (void*) AckFunc;
	WrRegBuf[FWrBufHead].userID = userId;
	WrRegBuf[FWrBufHead].Delay = Delay;
	WrRegBuf[FWrBufHead].DevId = DevId;
	WrRegBuf[FWrBufHead].Adr = Adr;
	WrRegBuf[FWrBufHead].RdVal = Val;
	incPtr(&FWrBufHead);
}

void TModbusMaster::ShowStatus() {
	printf("ModbusMaster\r\n");
	printf(" TooEarlyByteCnt=%u\r\n", FTooEarlyByteCnt);
	printf(" EndTransmitCnt=%u\r\n", FEndTransmitCnt);
}

