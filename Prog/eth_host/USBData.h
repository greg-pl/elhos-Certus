#ifndef __USB_TXTPORT__
#define __USB_TXTPORT__

#include "gtypes.h"
#include "UsbBootClass.h"
#include "CanCallBoot.h"
#include "AplStdMessages.h"

class TMsgQuee {
private:
	int fsize;
	int head;
	int tail;
	TChCanUsrMsg *mem;
public:
	TMsgQuee(int size);
	bool push(char chName, TCanUsrMsg *msg);
	bool pop(char *chName, TCanUsrMsg *msg);
	bool empty();
};

class TUSBData: public TUsbClass {
private:
	enum {
		verPROTOCOL_0 = 0,  // 0- wersja protoko³u bez sumy kontrolnej
		verPROTOCOL_1 = 1,
	// 1- wersja protoko³u z sumy kontroln¹
	};

	TCanUsrMsg *myBuf;
	TMsgQuee *msgQuee;
	byte mProtocolVer;
	byte mForceErrCnt;

public:
	TUSBData();
	void tick();
	bool Connected();
private:

	byte HexChar(byte a);
	byte RdHexByte(const byte *);
	dword RdHexDWord(const byte *);

	void WrHexChar(byte *p, byte val);
	void WrHexByte(byte *p, byte val);
	void WrHexWord(byte *p, word val);
	void WrHexDWord(byte *p, dword val);
	void ShowBuf(const byte *buf, int cnt);

	bool ParseSimplCanFrame(char chName, const byte *Frame, int FrameLen);
	int SendMsg(char ch, TCanUsrMsg *UMsg);
	void NextFrame();

public:
	int StdFrameCnt;
	int IrqFrameCnt;
	int SndStdFrameCnt;
	int SndIrqFrameCnt;

	bool ParseFrame(const byte *Frame, int FrameLen);
	void Init();
	int SendStdMsg(TCanUsrMsg *UMsg);
	int SendIrqMsg(TCanUsrMsg *UMsg);
	bool setUsbProtocolVer(byte protocolVer);
	byte getProtocolVer() {
		return mProtocolVer;
	}
	void setForceErrCnt(byte cnt) {
		mForceErrCnt = cnt;
	}

};

#endif

