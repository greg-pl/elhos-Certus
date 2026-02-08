#ifndef __MODBUS_MASTER__
#define __MODBUS_MASTER__

#include "uart.h"

enum TFun {
	fnRdReg,
	fnWrReg
};
enum TMdbStat {
	msRDY,
	msTRANSM,
	msDELAY,
	msACKFUN
};

typedef struct {
	TFun Fun;
	void *Func;  //TAckFunc AckFunc;
	word userID;
	dword Delay;
	byte DevId;
	word Adr;
	word Val;
	word *RdVal;
	int Result;
	byte RepeatCnt;
} TWrRegItem;

typedef bool (*TAckFunc)(TWrRegItem *Item);

class TModbusMaster: public TUart {
private:
	enum {
		INP_BUF_SIZE = 0x100,
		MAX_WAIT_TIME = 500,
		TM_CHAR_DELAY = 5,
		WR_BUF_DEEP = 20,
		MAX_REP_CNT = 5,
	};
	TMdbStat MdbStat;
	dword FStateTick;
	dword FStartDelaying;
	dword FStartTime;
	dword FCharRecTick;
	bool FCharRecFlag;
	byte FQueDev;
	byte FQueFun;

	word *FUserDt;
	word FUserCnt;
	dword FCallDelay;
	TWrRegItem WrRegBuf[WR_BUF_DEEP];
	byte FWrBufHead;
	byte FWrBufTail;
	bool FEndTransmitFlag;
	bool FTransmiting;
	int FTooEarlyByteCnt;
	int FEndTransmitCnt;
	void WrWord(byte *ptr, word w);
	word RdWord(const byte *ptr);
	void writeframe(const byte *buf, int cnt);
	int ProcessReplay();
	void WrReg(byte DevId, word Adr, word Val);
	void ReadReg(byte DevId, word Adr, word *Val);
	void ReadRegs(byte DevId, word Adr, word *Val, word Cnt);
	void SetState(TMdbStat aNew);
	bool ChkStateTime(dword Tm);
	bool ExecFun(byte ptr);
	void incPtr(byte *ptr);

protected:
	virtual void EvReciveChar();
	virtual void EvEndTransmit();
public:
	TModbusMaster(byte PortNr);
	void PushBufWrReg(TAckFunc AckFunc, word Id, dword Delay, byte DevId, word Adr, word Val);
	void PushBufRdReg(TAckFunc AckFunc, word Id, dword Delay, byte DevId, word Adr, word *Val);
	void tick();
	void ShowStatus();
};

#endif

