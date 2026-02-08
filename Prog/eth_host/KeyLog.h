#ifndef __KEYLOG_BOARD__
#define __KEYLOG_BOARD__

#include "gtypes.h"
#include "CanCallBoot.h"
#include "..\..\KeyLog\KeyLogDef.h"
#include "pio.h"

enum {
	kmdCLOSE = 0,
	kmdOPEN = 1,
	kmdDEMO = 2,
	kmdOK = 240,
	kmdERROR = 241,
	kmdINFO1 = 242,
	kmdINFO2 = 243,
};

typedef union {
	struct {
		byte Mode;  // 0, 0xff-Close, 1-Open, 2-TimeOpen
		byte Free;
		word ValidDate;
		word ValidCnt;
		word Free2;
	}__attribute__ ((packed)) R;
	byte buf[8];
} TKeyLogKey;

typedef TKeyLogKey TKeyLog3Key[3];

class TKeyLog {
private:
	enum {
		MAX_PACKET = 21,
		KEYLOG_RDDATA = 0,
		KEYLOG_INFO1 = 1,
		KEYLOG_INFO2 = 2,
		KEYLOG_INCCNT = 8,
		KEYLOG_SETSERNR = 9,
		KEYLOG_SETITEM = 10,
	};
	TKeyLogPacket SndBuf;
	TKeyLogPacket RecBuf;
	const Pin *Fpins;

	void SetClk(bool v);
	void SetDt(bool v);
	bool RdDt();

	byte SendByte(byte b);
	void TransferFrame();
	bool Transfer();
	void Clk();
	void Dt_Clk();
	void StartPulse();
	void Delay();

private:
	bool ReadRecord(byte RecNr, word Sign, TKeyLog3Key *buf);
	bool WriteRecord(byte RecNr, word Sign, TKeyLog3Key *buf);
	bool ReadInfoRecord(TKeyLogInfoRec *iInfoRec);
	bool WriteInfoRecord(TKeyLogInfo *iRec);
	bool WriteIncRecord(byte RecNr, byte Offset, byte IncDec, byte CntLen, byte Saturation);

private:
	void SendDataMsg(TCanUsrMsg *Msg);
	void IncDataMsg(TCanUsrMsg *Msg);
	void SetSerNumber(TCanUsrMsg *Msg);
	void SetItem(TCanUsrMsg *Msg);
	void SendResult(TCanUsrMsg *Msg, byte Fun, bool aResult);

public:
	TKeyLog();
	bool Shell(char key);
	void ProceedMsg(TCanUsrMsg *Msg);
};

#endif
