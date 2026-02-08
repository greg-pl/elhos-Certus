#ifndef __ADS8344_MODULE__
#define __ADS8344_MODULE__

#include "gtypes.h"

#define AC_CHANNEL_CNT  8
typedef word TRecord[AC_CHANNEL_CNT];

class TADS8344 {
private:
	enum {
		AC_BUF_CNT = 512,
		ERR_REC_CNT = 4,
	};
	byte DtBuffer[32 * 2 + 4];
	bool FWorking;
	bool FDone;
	int FRecordNr;
	int FHeadPtr;
	int FUserDtPtr[AC_CHANNEL_CNT];
	TRecord *FAcBuf;
	void ReadWriteBuf(byte spiCs, const void *w_data, void *r_data, int len);
	int GetAvrAnalogSum(byte ChNr);
	struct {
		bool Fl;
		dword tick;
		dword cnt;
		dword tickOverCnt;
	} errData[ERR_REC_CNT];

public:
	TADS8344();
	void Init(void);
	bool ReadAnalogs();
	bool IsBusy();
	void ShDown(bool Down);
	void SetCS(bool Activ);
	word ReadCh(byte ChNr);
	void ReadAll(word *buf);
	void Irq();
	float GetAvrAnalogVal(byte ChNr);
	short GetAvrAnalogInt(byte ChNr);
	int GetPtr() {
		return (FRecordNr);
	}
	int GetBufCnt() {
		return (AC_BUF_CNT);
	}
	word GetMesure(byte ChNr, int BufPos) {
		return (FAcBuf[BufPos][ChNr]);
	}
	void ResetUserPtr(byte ChNr);
	int GetBufDataCnt(byte ChNr);
	bool PopMeasure(byte ChNr, word *dt);
	word PopMeasure(byte ChNr);
	void tick();
};

class THdTimer {
private:
	AT91S_TC *FTC;
	int TmID;
	int FTrigTimerNr;
protected:
	virtual void OnTimer();
public:
	THdTimer(int TrigTimerNr);
	virtual ~THdTimer();
	void TimerIrq();
	void Init(int Freq);
	void Start();
	void Stop();
	void SoftTrig();
	void EnabIRQ();
	void DisabIRQ();
};

class TAdc {
private:

protected:
	word AnTab[8];
	virtual void OnAdcIrq();
public:
	TAdc();
	virtual ~TAdc();
	void ISR();
	void Init(int TimerNr);
	void EnabIRQ();
	void DisabIRQ();
	void SoftTrigAC();
};

#endif
