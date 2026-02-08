#ifndef NOTRACE
#define NOTRACE
#endif

#include "trace.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"

#include "main.h"
#include "SysCfg.h"
#include "DataStrmBootClass.h"
#include "DataStream.h"

//------------------------------------------------------------------------------------------
// CertusSocket
//------------------------------------------------------------------------------------------
CertusSocket *certusSocketVec;
extern TEthernet *Ethernet;

bool ethIsPlaceForSend(int len) {
	if (certusSocketVec != NULL)
		return certusSocketVec->isFreeFor(len);
	else
		return false;
}

void ethSetHdConnect(bool Connect) {

}

int ethWriteToOutBuf(const FrameInfo *frInfo) {
	if (certusSocketVec != NULL)
		return certusSocketVec->writeToOutBuf(frInfo);
	else
		return 0;
}

const TEthInterface ethInterface = {
	&ethSetHdConnect,
	&ethWriteToOutBuf,
	&ethIsPlaceForSend };

CertusSocket::CertusSocket() :
		UdpSocket::UdpSocket(0, 0) {
	SET_OWN_NAME("CertusSock");

	myBuf = (byte*) malloc_nm(OUT_BUF_SIZE, "CertusOutBf");
	wrWsk = sizeof(TCertusHeader);
	msgInFrameCnt = 0;
	mSendFrameNr = 0;
	mFirstPutInTick = 0;
	mPutInTick = 0;
	open(PORT_NR);
	dstIp = TEthernet::IPANYADDR;
	certusSocketVec = this;
	TSysDataStrmClass::RegEthInterface(&ethInterface);
}

void CertusSocket::onDataRecived(dword recIp, word recPort, const byte *Buf, word len) {
	dstIp = recIp;
	dstPort = recPort;

	FrameInfo frInfo;
	const byte *ptr = Buf;
	int n = 0;

	while (n < len) {
		frInfo.frame = ptr;
		frInfo.len = 0;
		while (*ptr != '\n' && n < len) {
			ptr++;
			n++;
			frInfo.len++;
		}
		if (*ptr == '\n') {
			frInfo.len++;
			ptr++;
			n++;
		}
		TSysDataStrmClass::PutFromEthMessage(&frInfo);
	}
}

int CertusSocket::sendCertusBuf() {
	TCertusHeader *pC = (TCertusHeader*) (void*) myBuf;
	pC->dataLen = wrWsk - sizeof(TCertusHeader);
	pC->frameNr = mSendFrameNr;
	pC->msgCnt = msgInFrameCnt;
	pC->free[0] = 0;
	pC->free[1] = 0;

	int st = sendMem(myBuf, wrWsk);
	if (st == stOK) {
		mSendFrameNr++;
		wrWsk = sizeof(TCertusHeader);
		msgInFrameCnt = 0;
	} else {
		switch (st) {
		case stEthTxBufferBusy:
		case stEthTxBufferBusy2:
			if (ethDebug >= 2) {
				showShortTxDescr();
			}
			break;
		}

		if (ethDebug >= 3) {
			std::printf("%s: st=%d  wrWsk=%u MsgCnt=%u frameNr=%u\r\n", __func__, st, wrWsk, msgInFrameCnt, mSendFrameNr);
		}
	}
	return st;
}

bool CertusSocket::isFreeFor(int len) {
	if (Ethernet->isConnected()) {
		bool isFree = (wrWsk + len < OUT_BUF_SIZE);
		if (!isFree) {
			sendCertusBuf();
		}
		return isFree;
	} else {
		return false;
	}
}

int CertusSocket::writeToOutBuf(const FrameInfo *frInfo) {
	int len = frInfo->len;
	bool doSend;
	int st;
	if (wrWsk + len < OUT_BUF_SIZE) {
		memcpy(&myBuf[wrWsk], frInfo->frame, len);
		wrWsk += len;
		int free = OUT_BUF_SIZE - wrWsk;
		doSend = (free < MIN_FREE_SPACE);
		mPutInTick = gettickcount();
		if (msgInFrameCnt == 0) {
			mFirstPutInTick = mPutInTick;
		}
		msgInFrameCnt++;
		st = stOK;
	} else {
		doSend = true;
		st = stCertusTxBufferBusy;
	}
	if (frInfo->frame[0] == '!') {
		//zapytanie o bezporedni odczyt pamiêci
		doSend = true;
	}
	if (doSend) {
		sendCertusBuf();
	}
	return st;
}

void CertusSocket::tick() {
	if (msgInFrameCnt > 0) {
		bool snd = false;
		dword TT = gettickcount();
		if (TT - mPutInTick > SEND_ETH_DLY_TIME)
			snd = true;
		if (TT - mFirstPutInTick > SEND_ETH_MAXDLY_TIME)
			snd = true;
		if (snd) {
			sendCertusBuf();
		}
	}
}

//------------------------------------------------------------------------------------------
// TMsgQuee
//------------------------------------------------------------------------------------------

TMsgQuee::TMsgQuee(int size) {
	SET_OWN_NAME("TMsgQuee");
	mem = (QueeItem*) malloc_nm(size * sizeof(QueeItem), "MsgBuf");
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
		mem[head].tick = gettickcount();
		head = n;
		return true;
	} else {
		return false;
	}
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

QueeItem *TMsgQuee::peekFirst() {
	if (!empty()) {
		return &mem[tail];
	} else
		return NULL;
}

int TMsgQuee::getCount() {
	int n = head - tail;
	if (n < 0)
		n += fsize;
	return n;
}

bool TMsgQuee::empty() {
	return head == tail;
}

//------------------------------------------------------------------------------------------
// TDataStream
//------------------------------------------------------------------------------------------
TDataStream *DataStreamVec;
int FrameCnt;

static bool DataStreamInFrame(const FrameInfo *frInfo) {
	FrameCnt++;
	DataStreamVec->ParseFrame(frInfo);
	return true;
}

TDataStream::TDataStream() {
	SET_OWN_NAME("TDataStream");
	DataStreamVec = this;
	StdFrameCnt = 0;
	IrqFrameCnt = 0;
	SndStdFrameCnt = 0;
	SndIrqFrameCnt = 0;
	msgQuee = new TMsgQuee(256);
	replayBuf = (TCanUsrMsg*) malloc_nm(MAX_REPL_CNT * sizeof(TCanUsrMsg), "replayBuf");
	mProtocolVer = verPROTOCOL_0;
	TSysDataStrmClass::RegFrameFunc(&DataStreamInFrame);
}

void TDataStream::ShowBuf(const byte *buf, int cnt) {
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

byte TDataStream::HexChar(byte a) {
	if (a >= '0' && a <= '9')
		return (a - '0');
	if (a >= 'A' && a <= 'F')
		return (a + 10 - 'A');
	if (a >= 'a' && a <= 'f')
		return (a + 10 - 'a');
	return (0);
}

byte TDataStream::RdHexByte(const byte *p) {
	byte a;

	a = HexChar(*p++);
	a = (a << 4) | HexChar(*p);
	return (a);
}

dword TDataStream::RdHexDWord(const byte *p) {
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

void TDataStream::WrHexChar(char *p, byte val) {
	const char HexCyf[] = "0123456789ABCDEF";

	*p = HexCyf[val & 0x0f];
}

void TDataStream::WrHexByte(char *p, byte val) {
	WrHexChar(p++, val >> 4);
	WrHexChar(p, val);
}

void TDataStream::WrHexWord(char *p, word val) {
	WrHexByte(p, val >> 8);
	p += 2;
	WrHexByte(p, val);
}

void TDataStream::WrHexDWord(char *p, dword val) {
	WrHexByte(p, val >> 24);
	p += 2;
	WrHexByte(p, val >> 16);
	p += 2;
	WrHexByte(p, val >> 8);
	p += 2;
	WrHexByte(p, val);
}

bool TDataStream::ExecFrameFun(const FrameInfo *frInfo) {

	const byte *Frame = frInfo->frame;
	int FrameLen = frInfo->len;

	if (FrameLen < 7)
		return (false);

	TCanUsrMsg Msg;
	char chName = Frame[0];
	memset(&Msg, 0, sizeof(Msg));
	byte Len = (FrameLen - 7) / 2;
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

	for (byte i = 0; i < Len; i++) {
		Msg.Dt.DB[i] = RdHexByte(&Frame[7 + 2 * i]);
	}

	//Jesli nie ID Host'a to wys³anie ramek na CAN
	if (Msg.DevID != SysCfg.R.CanID) {
		switch (chName) {
		case '>':
			CanStdMsg->SendMsg(&Msg);
			break;
		case '$':
			CanIrqMsg->SendMsg(&Msg);
			break;
		}
	}

	//Przetwarzanie ramek w HOScie
	if (Msg.DevID == 0 || Msg.DevID == SysCfg.R.CanID) { // Brodcast lub pytanie do Host'a
		Msg.DevID = SysCfg.R.CanID;
		int n = GlProceedMsg(replayBuf, &Msg);
		for (int i = 0; i < n; i++) {
			msgQuee->push(chName, &replayBuf[i]);
		}
	}
	return true;
}

// Ramki z czêci START
void TDataStream::ParseFrame(const FrameInfo *frInfo) {
	//ShowBuf(Frame,FrameLen);
	char ch = frInfo->frame[0];
	if (ch == '>') {
		if (ExecFrameFun(frInfo)) { // StdFrame
			StdFrameCnt++;
		}
	} else if (ch == '$') {
		if (ExecFrameFun(frInfo)) {  // IrqFrame
			IrqFrameCnt++;
		}
	}
}

// ver_0:   >DDMMBFDDDDDDDDDDDDDDDD
// ver_1:   >SSDDMMBFDDDDDDDDDDDDDDDD
// SS - suma kontrolna
// DD - DeviceID
// MM - Message ID
// B  - SubMessage ID
// F  - Flagi
// D - dane

//buf wska¿nik do bufora o d³ugoci 30znaków
int TDataStream::KonwertToTxt(char *dstBuf, char ch, TCanUsrMsg *UMsg) {

	const char TabFlag[] = {
		'.',
		'A',
		'R',
		'T' };

	switch (ch) {
	case '>':
		SndStdFrameCnt++;
		break;
	case '$':
		SndIrqFrameCnt++;
		break;
	}

	if (mProtocolVer == verPROTOCOL_1) {
		switch (ch) {
		case '>':
			ch = '^';
			break;
		case '$':
			ch = '#';
			break;
		}
	}

	dstBuf[0] = ch;
	char *p = &dstBuf[1];

	if (mProtocolVer == verPROTOCOL_1) {
		p += 2;  // miejsce na sumê kontroln¹
	}

	WrHexByte(p, UMsg->DevID);
	p += 2;
	WrHexByte(p, UMsg->MsgID);
	p += 2;
	WrHexChar(p, UMsg->SubMsg);
	p++;
	byte fnr = 0;
	if (UMsg->Ack)
		fnr |= 0x01;
	if (UMsg->AckReq)
		fnr |= 0x02;
	*p++ = TabFlag[fnr];

	int Len = UMsg->Len;
	for (int i = 0; i < Len; i++) {
		WrHexByte(p, UMsg->Dt.DB[i]);
		p += 2;
	}
	*p++ = 13;
	*p++ = 10;
	byte n = p - dstBuf;

	//Dodanie sumy kontrolnej
	if (mProtocolVer == verPROTOCOL_1) {
		byte suma = 0;
		for (byte i = 3; i < n - 2; i++) {
			suma += dstBuf[i];
		}
		WrHexByte(&dstBuf[1], suma);
	}
	return n;
}

int TDataStream::SendToStream(char ch, TCanUsrMsg *UMsg) {
	char buf[MSG_TXT_LEN];
	FrameInfo frInfo;

	frInfo.len = KonwertToTxt(buf, ch, UMsg);
	frInfo.frame = (const byte*) buf;
	return TSysDataStrmClass::WriteBuf(&frInfo);
}

// za³adowanie MSG do kolejki wysy³aj¹cej do PC'ta
int TDataStream::pushMessage(char chName, TCanUsrMsg *UMsg) {
	if (msgQuee->push(chName, UMsg)) {
		return stOK;
	} else
		return stOutFifoFull;
}

int TDataStream::SendStdMsg(TCanUsrMsg *UMsg) {
	return pushMessage('>', UMsg);
	//return (SendMsg('>', UMsg));
}

int TDataStream::SendIrqMsg(TCanUsrMsg *UMsg) {
	return pushMessage('$', UMsg);
	//return (SendMsg('$', UMsg));
}

void TDataStream::pushToStream() {
	for (byte i = 0; i < USB_MAX_IN_ONE_LOOP; i++) {
		if (!TSysDataStrmClass::isPlaceFor(MSG_TXT_LEN))
			break;
		if (msgQuee->empty())
			break;
		TCanUsrMsg msg;
		char chName;
		msgQuee->pop(&chName, &msg);
		SendToStream(chName, &msg);

		//printf("TUSBData::tick : msg=%u,%u\r\n",msg.MsgID,msg.SubMsg);
	}
}

void TDataStream::tick() {
	pushToStream();
}

bool TDataStream::setUsbProtocolVer(byte protocolVer) {
	if (protocolVer == verPROTOCOL_0 || protocolVer == verPROTOCOL_1) {
		mProtocolVer = protocolVer;
		return true;
	};
	return false;
}
