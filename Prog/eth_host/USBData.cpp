#ifndef NOTRACE
#define NOTRACE
#endif

#include "trace.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"

#include "USBData.h"
#include "main.h"
#include "ErrorsDef.h"
#include "ModbusTools.h"
#include "SysCall.h"
#include "AplStdMessages.h"
#include "SysCfg.h"

TMsgQuee::TMsgQuee(int size) {
	mem = (TChCanUsrMsg*) malloc(size * sizeof(TChCanUsrMsg));
	fsize = size;
	head = 0;
	tail = 0;
}

bool TMsgQuee::push(char chName, TCanUsrMsg *msg) {
	int n = head + 1;
	if (n == fsize)
		n = 0;
	if (n != tail) {
		mem[head].msg = *msg;
		mem[head].chName = chName;
		head = n;
		return true;
	} else
		return false;
}

bool TMsgQuee::pop(char *chName, TCanUsrMsg *msg) {
	if (!empty()) {
		*msg = mem[tail].msg;
		*chName = mem[tail].chName;
		if (++tail == fsize)
			tail = 0;
		return true;
	} else
		return false;
}

bool TMsgQuee::empty() {
	return head == tail;
}

TUSBData *USBDataVec;
int UsbCnt;

static bool UsbDataParseFrame(const byte *Frame, int FrameLen) {
	UsbCnt++;
	return (USBDataVec->ParseFrame(Frame, FrameLen));
}

TUSBData::TUSBData() {
	USBDataVec = this;
	StdFrameCnt = 0;
	IrqFrameCnt = 0;
	SndStdFrameCnt = 0;
	SndIrqFrameCnt = 0;
	msgQuee = new TMsgQuee(64);
	myBuf = (TCanUsrMsg*) malloc(MAX_REPL_CNT * sizeof(TCanUsrMsg));
	mProtocolVer = verPROTOCOL_0;
	mForceErrCnt = 0;
}

void TUSBData::ShowBuf(const byte *buf, int cnt) {
	int i;
	char a;

	printf("[");
	for (i = 0; i < cnt; i++) {
		a = buf[i];
		switch (a) {
		case '\r':
			printf("\\r");
			break;
		case '\n':
			printf("\\n");
			break;
		default:
			printf("%c", a);
			break;
		}
	}
	printf("]\r\n");
}

bool TUSBData::Connected() {
	return (IsConnected());
}

byte TUSBData::HexChar(byte a) {
	if (a >= '0' && a <= '9')
		return (a - '0');
	if (a >= 'A' && a <= 'F')
		return (a + 10 - 'A');
	if (a >= 'a' && a <= 'f')
		return (a + 10 - 'a');
	return (0);
}

byte TUSBData::RdHexByte(const byte *p) {
	byte a;

	a = HexChar(*p++);
	a = (a << 4) | HexChar(*p);
	return (a);
}

dword TUSBData::RdHexDWord(const byte *p) {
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

void TUSBData::WrHexChar(byte *p, byte val) {
	const char HexCyf[] = "0123456789ABCDEF";

	*p = HexCyf[val & 0x0f];
}

void TUSBData::WrHexByte(byte *p, byte val) {
	WrHexChar(p++, val >> 4);
	WrHexChar(p, val);
}

void TUSBData::WrHexWord(byte *p, word val) {
	WrHexByte(p, val >> 8);
	p += 2;
	WrHexByte(p, val);
}

void TUSBData::WrHexDWord(byte *p, dword val) {
	WrHexByte(p, val >> 24);
	p += 2;
	WrHexByte(p, val >> 16);
	p += 2;
	WrHexByte(p, val >> 8);
	p += 2;
	WrHexByte(p, val);
}

bool TUSBData::ParseSimplCanFrame(char chName, const byte *Frame, int FrameLen) {
	TCanUsrMsg Msg;
	byte Len;
	int i;

	if (FrameLen < 7)
		return (false);

	memset(&Msg, 0, sizeof(Msg));
	Len = (FrameLen - 7) / 2;
	if (Len > 8)
		Len = 8;
	Msg.Len = Len;
	Msg.DevID = RdHexByte(&Frame[1]);
	Msg.MsgID = RdHexByte(&Frame[3]);
	Msg.SubMsg = HexChar(Frame[5]);
	Msg.Ack = false;
	Msg.AckReq = false;
	Msg.Brodcast = false;
	switch (Frame[6]) {
	case 'R':
		Msg.AckReq = true;
		break;
	case 'A':
		Msg.Ack = true;
		break;
	case 'T':
		Msg.AckReq = true;
		Msg.Ack = true;
		break;
	}

	for (i = 0; i < Len; i++) {
		Msg.Dt.DB[i] = RdHexByte(&Frame[7 + 2 * i]);
	}

	if (Msg.DevID != SysCfg.R.CanID) {
		switch (chName) {
		case '>':
			StdCanMsg->SendMsg(&Msg);
			break;
		case '$':
			IrqCanMsg->SendMsg(&Msg);
			break;
		}
	}

	if (Msg.DevID == 0 || Msg.DevID == SysCfg.R.CanID) // BrodCast lub pytanie do Host'a
			{
		Msg.DevID = SysCfg.R.CanID;
		int n = GlProceedMsg(myBuf, &Msg);
		for (i = 0; i < n; i++) {
			msgQuee->push(chName, &myBuf[i]);
		}
	}
	return (true);
}

// odbior ramek z USB

bool TUSBData::ParseFrame(const byte *Frame, int FrameLen) {
	if (!RdyToWrite())
		return (false);
	//ShowBuf(Frame,FrameLen);
	if (Frame[0] == '>') {
		if (ParseSimplCanFrame('>', Frame, FrameLen)) // StdFrame
				{
			StdFrameCnt++;
		}
	} else if (Frame[0] == '$') {
		if (ParseSimplCanFrame('$', Frame, FrameLen))  // IrqFrame
				{
			IrqFrameCnt++;
		}
	}
	return (true);
}

// ver_0:   >DDMMBFDDDDDDDDDDDDDDDD
// ver_1:   >SSDDMMBFDDDDDDDDDDDDDDDD
// SS - suma kontrolna
// DD - DeviceID
// MM - Message ID
// B  - SubMessage ID
// F  - Flagi
// D - dane

int TUSBData::SendMsg(char ch, TCanUsrMsg *UMsg) {
	const char TabFlag[] = {
		'.',
		'A',
		'R',
		'T' };
	byte buf[30];
	int Len;
	int i, n;
	byte *p;
	byte fnr;

	switch (ch) {
	case '>':
		if (mProtocolVer == verPROTOCOL_1) {
			ch = '^';
		}
		SndStdFrameCnt++;
		break;
	case '$':
		if (mProtocolVer == verPROTOCOL_1) {
			ch = '#';
		}
		SndIrqFrameCnt++;
		break;
	}

	buf[0] = ch;
	p = &buf[1];

	if (mProtocolVer == verPROTOCOL_1) {
		p += 2;  // miejsce na sumê kontroln¹
	}

	WrHexByte(p, UMsg->DevID);
	p += 2;
	WrHexByte(p, UMsg->MsgID);
	p += 2;
	WrHexChar(p, UMsg->SubMsg);
	p++;
	fnr = 0;
	if (UMsg->Ack)
		fnr |= 0x01;
	if (UMsg->AckReq)
		fnr |= 0x02;
	*p++ = TabFlag[fnr];

	Len = UMsg->Len;
	for (i = 0; i < Len; i++) {
		WrHexByte(p, UMsg->Dt.DB[i]);
		p += 2;
	}
	*p++ = 13;
	*p++ = 10;
	n = p - buf;

	if (mProtocolVer == verPROTOCOL_1) {
		byte suma = 0;
		for (i = 3; i < n - 2; i++) {
			suma += buf[i];
		}
		if (mForceErrCnt) {
			suma++;
			mForceErrCnt--;
		}
		WrHexByte(&buf[1], suma);
	}
	return (WriteBuf(buf, n));
}

int TUSBData::SendStdMsg(TCanUsrMsg *UMsg) {
	return (SendMsg('>', UMsg));
}

int TUSBData::SendIrqMsg(TCanUsrMsg *UMsg) {
	return (SendMsg('$', UMsg));
}

void TUSBData::Init() {
	RegFrameFunc(&UsbDataParseFrame);
}

void TUSBData::tick() {
	TCanUsrMsg msg;
	char chName;

	if (!msgQuee->empty()) {
		if (RdyToWrite()) {
			msgQuee->pop(&chName, &msg);
			SendMsg(chName, &msg);
			//printf("TUSBData::tick : msg=%u,%u\r\n",msg.MsgID,msg.SubMsg);
		}
	}
}

bool TUSBData::setUsbProtocolVer(byte protocolVer) {
	if (protocolVer == verPROTOCOL_0 || protocolVer == verPROTOCOL_1) {
		mProtocolVer = protocolVer;
		return true;
	};
	return false;
}
