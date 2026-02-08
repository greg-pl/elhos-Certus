#ifndef __SYS_DATASTREAM__
#define __SYS_DATASTREAM__

#include "USBTxtPort.h"
#include "DataStrmCallBoot.h"


class TSysDataStream {
private:
	enum {
		MEM_BUF_SIZE = 0x80,
		TX_BUF_SIZE = 0x120,
		MAX_RPL_TIME = 500,       // TimeOut dla komunikacji przez CAN
	};

	char SndBuffer[TX_BUF_SIZE];
	byte MemBuffer[MEM_BUF_SIZE];
	char FOwnChName;

	enum {
		FUN_RD_MEM = 'R',
		FUN_WR_MEM = 'W',
		FUN_RD_CTRL = 'T',
		FUN_WR_CTRL = 'L',
		FUN_DEV_INFO = 'V',
		MY_ID = 1,
	};
	TMemInterface *FMemInterface;
	TOtherFrameVec FOtherFrameVec;
	TUSBTxtPort *USBTxtPort;

	struct {
		CmmChannel src;
		bool DoneFlag;
		bool Working;
		byte Func;
		byte DevID;
		byte RdCnt;
		int  FrameCnt;
		int  ErrCnt;
		dword StartTime;
	} FMem;


	byte HexChar(byte a);
	byte RdHexByte(const byte *);
	dword RdHexDWord(const byte *);

	int WrHexChar(char *p, byte val);
	int WrHexByte(char *p, byte val);
	int WrHexWord(char *p, word val);
	int WrHexDWord(char *p, dword val);

	void SendErrorRepl(int Err);
	int  getReplayMemLen();
	void ReplyMemFrame();
	bool ParseFrame(const FrameInfo *info);
	void sendFrame(const FrameInfo *info);
	void ParseReadMemFrame(const FrameInfo *info);

	CmmChannel cmmChannel;
	TEthInterface mEthInterface;

public:
	TSysDataStream(TUSBTxtPort *aUSBTxtPort);
	CmmChannel getChannel(){
		return cmmChannel;
	}

	void tick();
	void SetOtherFrameVec(TOtherFrameVec aOtherFrameVec);
	void SetMemInterface(TMemInterface *aMemInterface);
	bool execEthFrame(const FrameInfo *info);
	void SetEthInterface(const TEthInterface *aEthInterface);
	void SetHdConnect(bool Connect);

	bool isPlaceForSend(int len);
	int WriteToOutBuf(const FrameInfo *frInfo);

};





#endif

