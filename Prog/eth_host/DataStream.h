#ifndef __USB_TXTPORT__
#define __USB_TXTPORT__

#include "gtypes.h"
#include "UsbBootClass.h"
#include "DataStrmCallBoot.h"
#include "CanCallBoot.h"
#include "AplStdMessages.h"
#include "EthLayer.h"

typedef struct {
  char chName;
  dword tick;
  TCanUsrMsg msg;
}QueeItem;


typedef struct {
	word dataLen;  // iloc danych w ramce
	word msgCnt;   // ilosc MSG w ramce
	int  frameNr;  //numer kolejny ramki
	int free[2];
}TCertusHeader;  //16 bytes

class CertusSocket: private UdpSocket {
private:
	enum {
		OUT_BUF_SIZE =1440,
		MIN_FREE_SPACE = 80,
		SEND_ETH_DLY_TIME  = 50, //czas na kompletacjê bufora Ethernetowego
		SEND_ETH_MAXDLY_TIME =100, // maksymalny czas kompletacji ramki
	};
	int mSendFrameNr;
	int msgInFrameCnt;
	dword mPutInTick;
	dword mFirstPutInTick;
	byte *myBuf;
	int wrWsk;
	int sendCertusBuf();
protected:
	virtual void tick();
	virtual void onDataRecived(dword recIp, word recPort, const byte *Buf, word len);
public:
	enum {
		PORT_NR = 8011,
	};
	CertusSocket();
	bool isFreeFor(int len);
	int writeToOutBuf(const FrameInfo *frInfo);
};



class TMsgQuee {
private:
	int fsize;
	int head;
	int tail;
	QueeItem *mem;
public:
	TMsgQuee(int size);
	bool push(char chName, TCanUsrMsg *msg);
	bool pop(char *chName, TCanUsrMsg *msg);
	bool empty();
	int getCount();
	int getTail(){
		return tail;
	}
	void setTail(int t){
		tail = t;
	}
	QueeItem *peekFirst();
};

class TDataStream {
private:
	enum {
		verPROTOCOL_0 = 0,  // 0- wersja protoko³u bez sumy kontrolnej
		verPROTOCOL_1 = 1,	// 1- wersja protoko³u z sumy kontroln¹

		MSG_TXT_LEN = 36,   // maksymalna d³ugoæ jednego komunikatu w postaci tekstowej

		USB_MAX_IN_ONE_LOOP = 10, // maksymalna iloæ komunikatów wys³ana w jednym cyklu przez ³¹cze USB

	};

	TCanUsrMsg *replayBuf;
	TMsgQuee *msgQuee;
	byte mProtocolVer;

	byte HexChar(byte a);
	byte RdHexByte(const byte *);
	dword RdHexDWord(const byte *);

	void WrHexChar(char *p, byte val);
	void WrHexByte(char *p, byte val);
	void WrHexWord(char *p, word val);
	void WrHexDWord(char *p, dword val);
	void ShowBuf(const byte *buf, int cnt);

	bool ExecFrameFun(const FrameInfo *frInfo);
	int  KonwertToTxt(char *dstBuf,char ch, TCanUsrMsg *UMsg);

	int SendToStream(char ch, TCanUsrMsg *UMsg);
	void NextFrame();
	void pushToStream();

public:
	TDataStream();
	void tick();
	int StdFrameCnt;
	int IrqFrameCnt;
	int SndStdFrameCnt;
	int SndIrqFrameCnt;

	void ParseFrame(const FrameInfo *frInfo);

	int SendStdMsg(TCanUsrMsg *UMsg);
	int SendIrqMsg(TCanUsrMsg *UMsg);
	bool setUsbProtocolVer(byte protocolVer);
	byte getProtocolVer() {
		return mProtocolVer;
	}
	int pushMessage(char chName,TCanUsrMsg *UMsg);
};

#endif

