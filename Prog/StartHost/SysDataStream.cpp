#ifndef NOTRACE
#define NOTRACE
#endif

#include "trace.h"
#include "stddef.h"
#include "string.h"
#include "stdlib.h"
#include "stdio.h"

#include "USBTxtPort.h"
#include "SysDataStream.h"
#include "main.h"

#define __NO_INITB  __attribute__ ((section (".noinitb")))


__NO_INITB int dts1;
__NO_INITB int dts2;
__NO_INITB int dts3;

extern TUSBDriver *USBDriver;

bool myIsPlaceForSend(int len) {
	return true;
}
void mySetHdConnect(bool Connect) {

}
int myWriteToOutBuf(const FrameInfo *frInfo) {
	return stOK;
}

TSysDataStream::TSysDataStream(TUSBTxtPort *aUSBTxtPort) {
	SET_OWN_NAME("TSysDataStr")
	USBTxtPort = aUSBTxtPort;
	FMemInterface = NULL;
	FOtherFrameVec = NULL;
	memset(&FMem, 0, sizeof(FMem));
	mEthInterface.isPlaceForSend = myIsPlaceForSend;
	mEthInterface.WriteToOutBuf = myWriteToOutBuf;
	mEthInterface.SetHdConnect = mySetHdConnect;
	cmmChannel = chOFF;
}

byte TSysDataStream::HexChar(byte a) {
	if (a >= '0' && a <= '9')
		return (a - '0');
	if (a >= 'A' && a <= 'F')
		return (a + 10 - 'A');
	if (a >= 'a' && a <= 'f')
		return (a + 10 - 'a');
	return (0);
}

byte TSysDataStream::RdHexByte(const byte *p) {
	byte a;

	a = HexChar(*p++);
	a = (a << 4) | HexChar(*p);
	return (a);
}

dword TSysDataStream::RdHexDWord(const byte *p) {
	dword w;

	w = (HexChar(*p++) << 28);
	w |= (HexChar(*p++) << 24);
	w |= (HexChar(*p++) << 20);
	w |= (HexChar(*p++) << 16);
	w |= (HexChar(*p++) << 12);
	w |= (HexChar(*p++) << 8);
	w |= (HexChar(*p++) << 4);
	w |= HexChar(*p++);
	return (w);
}

int TSysDataStream::WrHexChar(char *p, byte val) {
	const char HexCyf[] = "0123456789ABCDEF";

	*p = HexCyf[val & 0x0f];
	return 1;
}

int TSysDataStream::WrHexByte(char *p, byte val) {
	WrHexChar(p++, val >> 4);
	WrHexChar(p, val);
	return 2;
}

int TSysDataStream::WrHexWord(char *p, word val) {
	WrHexByte(p, val >> 8);
	p += 2;
	WrHexByte(p, val);
	return 4;
}

int TSysDataStream::WrHexDWord(char *p, dword val) {
	WrHexByte(p, val >> 24);
	p += 2;
	WrHexByte(p, val >> 16);
	p += 2;
	WrHexByte(p, val >> 8);
	p += 2;
	WrHexByte(p, val);
	return 8;
}

void TSysDataStream::SendErrorRepl(int Err) {
	char *p = SndBuffer;
	*p++ = '!';
	*p++ = 0x20 | FMem.Func;
	p += WrHexByte(p, FMem.DevID);
	p += WrHexWord(p, -Err);
	*p++ = '\r';
	*p++ = '\n';
	FrameInfo info;
	info.frame = (const byte *) SndBuffer;
	info.len = p - SndBuffer;
	sendFrame(&info);
	FMem.ErrCnt++;
}

void TSysDataStream::ParseReadMemFrame(const FrameInfo *info) {
	byte DevID = 0;
	int Len = info->len;
	const byte *Frame = info->frame;
	int st = stCAN_Busy;
	if (!FMem.Working && (Len >= 4)) {
		FMem.DoneFlag = false;
		DevID = RdHexByte(&Frame[2]);
		trace_LOG(trace_INFO,"ID=%u Fun=%c ",DevID,Frame[1]);

		dword Adr;
		byte Cnt;
		byte Nr;

		switch (Frame[1]) {
		case FUN_RD_MEM:
			Adr = RdHexDWord(&Frame[4]);
			Cnt = RdHexByte(&Frame[12]);
			trace_LOG(trace_INFO,"Adr=%08x Cnt=%02X: ",Adr,Cnt);
			if (DevID != MY_ID)
				st = FMemInterface->RdMem(&FMem.DoneFlag, DevID, MemBuffer, Adr, Cnt);
			else {
				memcpy(MemBuffer, (void*) Adr, Cnt);
				st = stOK;
			}
			FMem.RdCnt = Cnt;
			break;
		case FUN_WR_MEM:
			Adr = RdHexDWord(&Frame[4]);
			Cnt = RdHexByte(&Frame[12]);
			trace_LOG(trace_INFO,"Adr=%08x Cnt=%02X: ",Adr,Cnt);
			for (byte i = 0; i < Cnt; i++) {
				MemBuffer[i] = RdHexByte(&Frame[14 + 2 * i]);
				trace_LOG(trace_INFO,"%02X ",MemBuffer[i]);
			}
			if (DevID != MY_ID)
				st = FMemInterface->WrMem(&FMem.DoneFlag, DevID, MemBuffer, Adr, Cnt);
			else {
				memcpy((void*) Adr, MemBuffer, Cnt);
				st = stOK;
			}
			break;
		case FUN_RD_CTRL:
			Nr = RdHexByte(&Frame[4]);
			if (Nr < MAX_CTRL) {
				if (DevID != MY_ID)
					st = FMemInterface->RdCtrl(&FMem.DoneFlag, DevID, Nr, MemBuffer);
				else {
					MemBuffer[0] = TabSysCtrl[Nr];
					st = stOK;
				}
			} else
				st = stUSB_MEMBadPar;
			break;
		case FUN_WR_CTRL:
			Nr = RdHexByte(&Frame[4]);
			trace_LOG(trace_INFO,"Nr=%u ",Nr);
			if (Nr < MAX_CTRL) {
				byte Val;
				Val = RdHexByte(&Frame[6]);
				trace_LOG(trace_INFO,"Val=%x",Val);
				if (DevID != MY_ID) {
					st = FMemInterface->WrCtrl(&FMem.DoneFlag, DevID, Nr, Val);
				} else {
					TabSysCtrl[Nr] = Val;
					st = stOK;
				}
			} else
				st = stUSB_MEMBadPar;
			break;
		case FUN_DEV_INFO:
			if (DevID != MY_ID) {
				st = FMemInterface->RdDevInfo(&FMem.DoneFlag, DevID, MemBuffer, &MemBuffer[8]);
			} else {
				LoadDevInfo(MemBuffer);
				st = stOK;
			}
			break;
		default:
			st = stUSB_MEMUnknown;
			break;
		}
	}
	if (st == stOK) {
		FMem.Working = true;
		FMem.Func = Frame[1];
		FMem.DevID = DevID;
		FMem.FrameCnt++;
		if (FMem.DevID == MY_ID) {
			FMem.DoneFlag = true;
		}
		FMem.StartTime = gettickcount();
		//printf("Wrk ");
	} else {
		SendErrorRepl(st);
	}trace_LOG(trace_INFO,"\r\n");
}

int TSysDataStream::getReplayMemLen() {
	int st;
	if (FMem.DevID == MY_ID)
		st = stOK;
	else
		st = FMemInterface->GetLastStatus();

	if (st == stOK) {
		switch (FMem.Func) {
		case FUN_RD_MEM:
			return 4 + 2 * FMem.RdCnt;
		default:
		case FUN_WR_CTRL:
		case FUN_WR_MEM:
			return 4;
		case FUN_RD_CTRL:
			return 6;
		case FUN_DEV_INFO:
			return 4 + 2 * 12;
		}
	} else
		return 8; //SendErrorRepl

}

void TSysDataStream::ReplyMemFrame() {
	int st;
	if (FMem.DevID == MY_ID)
		st = stOK;
	else
		st = FMemInterface->GetLastStatus();

	if (st != stOK) {
		SendErrorRepl(st);
	} else {
		//printf("SRep ");
		bool doSnd = true;
		char *p = SndBuffer;

		*p++ = '!';
		*p++ = FMem.Func;
		switch (FMem.Func) {
		case FUN_RD_MEM:
			for (int i = 0; i < FMem.RdCnt; i++) {
				p += WrHexByte(p, MemBuffer[i]);
			}
			break;
		case FUN_WR_MEM:
			break;
		case FUN_RD_CTRL:
			p += WrHexByte(p, MemBuffer[0]);
			break;
		case FUN_WR_CTRL:
			break;
		case FUN_DEV_INFO:
			for (int i = 0; i < 12; i++) {
				p += WrHexByte(p, MemBuffer[i]);
			}
			break;
		default:
			doSnd = false;
			break;

		}
		if (doSnd) {
			*p++ = '\r';
			*p++ = '\n';
			//ShowBuf(SndBuffer,SndCnt);
			FrameInfo info;
			info.frame = (const byte *) SndBuffer;
			info.len = p - SndBuffer;
			sendFrame(&info);
		}
	}
	FMem.Working = false;
}

bool TSysDataStream::ParseFrame(const FrameInfo *info) {
	if (info->frame[0] == '!') {
		ParseReadMemFrame(info);
		return true;
	} else {
		if (FOtherFrameVec != NULL) {
			return (FOtherFrameVec)(info);
		} else
			return true;
	}
}


int GFrameCnt, GErrCnt;

void TSysDataStream::tick() {

	FrameInfo info;
	dts1 = 0x0101;
	if (USBTxtPort->isRecFrame(&info)) {
		dts1 = 0x0102;
		FMem.src = chUSB;
		cmmChannel = chUSB;
		if (ParseFrame(&info)) {
			dts1 = 0x0103;
			//printf("Tail=%u, Wsk=%u Len=%u\r\n",FStackTail,RecStack[FStackTail].Wsk,len);
			USBTxtPort->AckRecFrame();
			dts1 = 0x0104;
		}
	}

	// TimeOut dla komunikacji przez CAN
	dts1 = 0x0110;
	if (FMem.Working) {
		if (gettickcount() - FMem.StartTime > MAX_RPL_TIME) {
			printf("CanTimeOut\r\n");
			dts1 = 0x0111;
			FMemInterface->CancelWorking();
			dts1 = 0x0112;
			SendErrorRepl(stCAN_TimeOut);
			dts1 = 0x0113;
			FMem.Working = false;
		}
	}

	// jest odpowiedŸ z can'a
	dts1 = 0x0120;
	if (FMem.DoneFlag) {
		dts1 = 0x0121;
		int rplSize = getReplayMemLen();
		if (isPlaceForSend(rplSize)) {
			dts1 = 0x0122;
			trace_LOG(trace_INFO,"SRpl_%u,%u ",FMem.FrameCnt,FMem.ErrCnt);
			FMem.DoneFlag = false;
			dts1 = 0x0123;
			ReplyMemFrame();
			dts1 = 0x0124;
		}
	}
	GFrameCnt = FMem.FrameCnt;
	GErrCnt = FMem.ErrCnt;
}

void TSysDataStream::sendFrame(const FrameInfo *info) {
	switch (cmmChannel) {
	case chOFF:
		break;
	case chUSB:
		USBTxtPort->WriteSndFifo(info);
		break;
	case chETH:
		mEthInterface.WriteToOutBuf(info);
		break;
	}
}

bool TSysDataStream::isPlaceForSend(int len) {
	switch (cmmChannel) {
	case chOFF:
		return false;
	case chUSB:
		return USBTxtPort->isPlaceForSend(len);
	case chETH:
		return mEthInterface.isPlaceForSend(len);
	}
	return false;
}


void TSysDataStream::SetHdConnect(bool Connect) {
	switch (cmmChannel) {
	default:
	case chUSB:
		USBDriver->SetHdConnectState(Connect);
		break;
	case chETH:
		mEthInterface.SetHdConnect(Connect);
		break;
	}
}

bool TSysDataStream::execEthFrame(const FrameInfo *info) {
	cmmChannel = chETH;
	FMem.src = chETH;
	return ParseFrame(info);
}

void TSysDataStream::SetEthInterface(const TEthInterface *aEthInterface) {
	mEthInterface = *aEthInterface;
}

void TSysDataStream::SetOtherFrameVec(TOtherFrameVec aOtherFrameVec) {
	FOtherFrameVec = aOtherFrameVec;
}

void TSysDataStream::SetMemInterface(TMemInterface *aMemInterface) {
	FMemInterface = aMemInterface;
}

int TSysDataStream::WriteToOutBuf(const FrameInfo *frInfo) {
	switch (cmmChannel) {
	default:
	case chUSB:
		return USBTxtPort->WriteSndFifo(frInfo);
	case chETH:
		return mEthInterface.WriteToOutBuf(frInfo);
	}
}

