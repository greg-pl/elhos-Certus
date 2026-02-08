#ifndef __USB_TXTPORT__
#define __USB_TXTPORT__

#include "gtypes.h"
#include "UsbDriver.h"
#include "UsbHdDriver.h"
#include "UsbSerialDriver.h"
#include "MemInterface.h"

#include "CanCallBoot.h"
#include "UsbCallBoot.h"
#include "DataStrmCallBoot.h"

typedef struct {
	int Wsk;
	int Len;
} TStackItem;

class TStackMem {
private:
	int FMaxFrameSize;
	int FStackDeep;
	int FBufSize;
	byte *FBuffer;
	byte *FInBuffer;
	byte *FOutBuffer;
	int FOutBufferLen;
	TStackItem *FStack;
	int FHead;
	int FTail;
	int FWrPtr;
public:
	TStackMem(int BufSize, int StackDeep, int aFrameSize, bool InBuf, bool OutBuf);
	bool IsAny() {
		return (FHead != FTail);
	}
	byte *InBuffer() {
		return (FInBuffer);
	}
	byte *OutBuffer() {
		return (FOutBuffer);
	}
	byte *Buffer() {
		return (FBuffer);
	}
	TStackItem *Stack() {
		return (FStack);
	}

	void AddItem(int ItemLen);
	void ShiftTail();
	int GetItem();
	int GetMultiItemShiftTail(int *Cnt);
	bool IsFreePlace();
	bool IsFreePlace(int size);
	void WriteBuf(const FrameInfo *frInfo);
	int ReadBuffer(byte *buf);
};



class TUSBTxtPort: public TUSBSerialDriver {
private:
	enum {
		RX_FRAME_SIZE = 0x120,
		TX_BUF_SIZE = 0x120,
	};
	TStackMem *mRecStackMem;
	TStackMem *mSndStackMem;
	void SendReply();

protected:
	virtual void OnRecived(Transfer *trn);
	virtual void OnSended(Transfer *trn);
	virtual void OnCtrlLineChg();
public:
	TUSBTxtPort(TUSBDriver *aUSBDriver);
	void tick();
	bool Connected();
private:

	void ShowBuf(const byte *buf, int cnt);

	bool ParseFrame(const byte *Frame, int FrameLen);
	void WriteToUSB();
public:
	void SetOtherFrameVec(TOtherFrameVec aOtherFrameVec);
	bool RdyToWrite();
	int WriteSndFifo(const FrameInfo *frInfo);

	bool isRecFrame(FrameInfo *info);
	void AckRecFrame();
	bool isPlaceForSend(int len);
};

#endif

