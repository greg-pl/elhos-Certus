#ifndef NOTRACE
#define NOTRACE
#endif

#include "trace.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"

#include "USBDriver.h"
#include "USBSerialDriver.h"
#include "USBTxtPort.h"
#include "main.h"
#include "ErrorsDef.h"
#include "ModbusTools.h"
#include "MemInterface.h"
#include "SysCfg.h"

//--------------------------------------------------------------------------------------
// TStackMem
//--------------------------------------------------------------------------------------
TStackMem::TStackMem(int BufSize, int StackDeep, int aFrameSize, bool InBuf, bool OutBuf) {
	int n;

	SET_OWN_NAME("TStackMem");
	FBufSize = BufSize;
	FStackDeep = StackDeep;
	FMaxFrameSize = aFrameSize;

	n = StackDeep * sizeof(TStackItem);
	FStack = (TStackItem*) malloc_nm(n,"SM_Stack");
	memset(FStack, 0, n);

	FBuffer = (byte*) malloc_nm(FBufSize,"SM_Buffer");
	memset(FBuffer, 0, FBufSize);

	FInBuffer = NULL;
	FOutBuffer = NULL;
	if (InBuf) {
		FInBuffer = (byte*) malloc_nm(FMaxFrameSize,"SM_InBuf");
		memset(FInBuffer, 0, FMaxFrameSize);
	}
	if (OutBuf) {
		FOutBuffer = (byte*) malloc_nm(FMaxFrameSize,"SM_OutBuf");
		memset(FOutBuffer, 0, FMaxFrameSize);
	}
	FOutBufferLen = -1;
	FHead = 0;
	FTail = 0;
	FWrPtr = 0;
}

void TStackMem::WriteBuf(const FrameInfo *frInfo){
	int n1;

	const byte *Mem = frInfo->frame;
	int ItemLen = frInfo->len;
	FStack[FHead].Wsk = FWrPtr;
	FStack[FHead].Len = ItemLen;
	if (++FHead == FStackDeep)
		FHead = 0;

	if (FWrPtr + ItemLen <= FBufSize) {
		memcpy(&FBuffer[FWrPtr], Mem, ItemLen);
		FWrPtr += ItemLen;
		if (FWrPtr >= FBufSize)
			FWrPtr -= FBufSize;
	} else {
		n1 = FBufSize - FWrPtr;
		memcpy(&FBuffer[FWrPtr], Mem, n1);
		ItemLen -= n1;
		memcpy(FBuffer, &Mem[n1], ItemLen);
		FWrPtr = ItemLen;
	}
}

// Odczyt danych do zewnêtrznego bufora
// bufor musi mieæ co najmniej FMaxFrameSize bajtów
// nie zwiêksza wska¿nika FTail
// zwraca ilosc skopiowanych bajtów
int TStackMem::ReadBuffer(byte *buf) {
	int Wsk, n1;
	int L;

	Wsk = FStack[FTail].Wsk;
	L = FStack[FTail].Len;
	if (Wsk + L <= FBufSize) {
		memcpy(buf, &FBuffer[Wsk], L);
	} else {
		n1 = FBufSize - Wsk;
		memcpy(buf, &FBuffer[Wsk], n1);
		memcpy(&buf[n1], FBuffer, L - n1);
	}
	return (L);
}

void TStackMem::AddItem(int ItemLen) {
	FrameInfo frInfo;
	frInfo.frame = FInBuffer;
	frInfo.len = ItemLen;
	WriteBuf(&frInfo);
}


void TStackMem::ShiftTail() {
	if (++FTail == FStackDeep)
		FTail = 0;
	FOutBufferLen = -1;
}

// nie zwiêksza wska¿nika FTail
int TStackMem::GetItem() {
	if (FOutBufferLen < 0) {
		FOutBufferLen = ReadBuffer(FOutBuffer);
	}
	return (FOutBufferLen);
}

int TStackMem::GetMultiItemShiftTail(int *Cnt) {
	int L, N;

	L = 0;
	N = 0;
	while (FStack[FTail].Len < FMaxFrameSize - L && FTail != FHead) {
		L += ReadBuffer(&FOutBuffer[L]);
		N++;
		if (++FTail == FStackDeep)
			FTail = 0;
	}
	*Cnt = N;
	FOutBufferLen = -1;

	return (L);
}

bool TStackMem::IsFreePlace(int size) {
	int h, h1;
	int df;

	h = FHead;

	// Sprawdzenie czy Sterta pusta
	if (h == FTail)
		return (true);

	// sprawdzenie czy jest wolne miejsce w tablicy wskaŸników
	h1 = h + 1;
	if (h1 == FStackDeep)
		h1 = 0;
	if (h1 == FTail) {
		return (false);
	};

	//sprawdzenie czy jest wolne miejsce w buforze
	df = FStack[FTail].Wsk - FWrPtr;
	if (df < 0)
		df += FBufSize;
	if (df < size) {
		return (false);
	};
	return (true);
}

bool TStackMem::IsFreePlace() {
	return (IsFreePlace(FMaxFrameSize));
}

//--------------------------------------------------------------------------------------
// TUSBTxtPort
//--------------------------------------------------------------------------------------

TUSBTxtPort::TUSBTxtPort(TUSBDriver *aUSBDriver) :
		TUSBSerialDriver::TUSBSerialDriver(aUSBDriver) {
	SET_OWN_NAME("TUSBTxtPort")
	//TStackMem(int BufSize, int StackDeep, int MinFrameSize,bool InBuf, bool OutBuf)
	mRecStackMem = new TStackMem(0x1000, 100, RX_FRAME_SIZE, true, true);
	mSndStackMem = new TStackMem(0x1000, 100, TX_BUF_SIZE, false, true);
}

void TUSBTxtPort::OnRecived(Transfer *trn) {
	if (trn->transferred > 0) {
		mRecStackMem->AddItem(trn->transferred);
	}
	Read(mRecStackMem->InBuffer(), RX_FRAME_SIZE); // odczyt nastêpnej ramki
	//printf("OnRecived Len=%u\r\n",trn->transferred);
}

void TUSBTxtPort::OnSended(Transfer *trn) {
	//printf("OnSended Len=%u\r\n",trn->transferred);
}

void TUSBTxtPort::OnCtrlLineChg() {
	//printf("RTS=%u DTR=%u\r\n",RTS(),DTR());
}

bool TUSBTxtPort::Connected() {
	return (FUSBDriver->IsConnected());
}

void TUSBTxtPort::ShowBuf(const byte *buf, int cnt) {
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



int CntWriteOk, CntWriteErr;
int CntUsbWrt;

bool TUSBTxtPort::RdyToWrite() {
	return (mSndStackMem->IsFreePlace());
}

int TUSBTxtPort::WriteSndFifo(const FrameInfo *frInfo) {
	if (mSndStackMem->IsFreePlace(frInfo->len)) {
		CntWriteOk++;
		mSndStackMem->WriteBuf(frInfo);
		return (stOK);
	} else {
		CntWriteErr++;
		return (stUSB_BufferFull);
	}
}

bool TUSBTxtPort::isRecFrame(FrameInfo *info){
	if (mRecStackMem->IsAny()){
		info->frame = mRecStackMem->OutBuffer();
		info->len = mRecStackMem->GetItem();
		return true;
	} else {
		return false;
	}
}

void TUSBTxtPort::AckRecFrame(){
	mRecStackMem->ShiftTail();
}

bool TUSBTxtPort::isPlaceForSend(int len){
	if (Connected())
	  return mSndStackMem->IsFreePlace(len);
	else
	  return false;
}


int CntWrtUSB1;
#define MAX_HIST 16
int CntWrtHist[MAX_HIST + 1];

void TUSBTxtPort::WriteToUSB() {
	int Len, Cnt;

	Len = mSndStackMem->GetMultiItemShiftTail(&Cnt);
	CntUsbWrt += Cnt;
	CntWrtUSB1++;
	if (Cnt >= MAX_HIST)
		Cnt = MAX_HIST;
	CntWrtHist[Cnt]++;
	Write(mSndStackMem->OutBuffer(), Len);
}

void TUSBTxtPort::tick() {

	if (!IsWriting() && mSndStackMem->IsAny()) {
		WriteToUSB();
	}

	// zainicjowanie odczytu nastêpnej ramki
	if (Connected()) {
		if (!IsReading()) {
			Read(mRecStackMem->InBuffer(), RX_FRAME_SIZE);
		}
	}
}
