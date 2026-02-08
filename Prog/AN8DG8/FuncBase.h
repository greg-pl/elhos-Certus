#ifndef __FUNC_BASE_MODULE__
#define __FUNC_BASE_MODULE__

#include "gtypes.h"
#include "pio.h"
#include "SysCallBoot.h"
#include "CanBootClass.h"
#include "Config.h"
#include "ADS8344.h"

class TDigiFiltr {
	dword FFiltrTmUp;
	dword FFiltrTmDn;
	dword FTimer;
	dword FLastTickCnt;
	bool FChg;
	bool FVal;
public:
	TDigiFiltr(int aFiltrTm);
	TDigiFiltr(int aFiltrTmUp, int aFiltrTmDn);
	void SetTimes(int aFiltrTmUp, int aFiltrTmDn);
	void Input(bool x);
	bool IsChg() {
		return (FChg);
	}
	void ClrChg() {
		FChg = false;
	}
	bool Val() {
		return (FVal);
	}
};

typedef float (*TGetKalibrValFun)(void *arg);

class TDevTab;

enum TFRunMode {
	rmNORM,
	rmALT1,
	rmALT2
};

class TBaseDev {
	friend class TDevTab;
private:
	enum {
		MAX_OKR_TAB = 8,
	};
	dword Flast_us;
	byte IrqPinNr;
	dword FOkrTab[MAX_OKR_TAB];
	int FOkrPtr;
	int FImpValidCnt;
protected:
	bool FKalibrUnlock;
	word FKalibrPilotNr;
	dword FKalibrTime;
protected:
	int DigiIrqCnt;
	dword FOkr;
	bool FImpValid;
	int FImpMeasureTick;

	virtual void Tick();
	virtual void Tick1ms();
	virtual void Tick1sek();
	void SendKalibrData(TCanUsrMsg *Msg, TKalibrDt *K, int aSubMsg);
	void SendKalibrDataNP(TCanUsrMsg *Msg, TKalibrPt *K, int cnt, int aSubMsg);
	void SendKalibrDataDblZero(TCanUsrMsg *Msg, TKalibrDtDblZero *K, int aSubMsg);
	word KonvFiz2Hd(float a, float b, float fiz);
	int MakeKalibr(TCanUsrMsg *Msg, TKalibrPt *Pt, const char *txt, int aAcNr, TGetKalibrValFun GetKalibrValFun);
	int MakeKalibrZero(TCanUsrMsg *Msg, TKalibrZero *Pz, const char *txt, int aAcNr);
	virtual void StartPomiarFunc(bool aMotocyklMode);
protected:
	char DevName[20];
	byte ServiceCode;
	TDevTab *FOwnerTab;
	bool FRunMeasure;
	TFRunMode FRunMode;
	void EnableIrq(int aPinNr);
	void DisableIrq();
	void UnlockKalibr(TCanUsrMsg *Msg);
	TADS8344 *pADS8344;
public:
	TBaseDev(TDevTab *aFuncTab);
	virtual ~TBaseDev();
	virtual void DigiIrq();
	virtual void ShowInfo();
	bool getRunMeasure() {
		return FRunMeasure;
	}

	dword GetAVROkr();
	float GetAVRFreq();
	float GetFreq();
	virtual void SetDevPLS(byte v);
	virtual bool GetDevPLS();

	virtual void StartMeasure(bool sendRepl, TCanUsrMsg *Msg);
	virtual void SendDeviceState();
	virtual void ZeroState();
	virtual void FillServiceParams(TCanUsrMsg *Msg);
};

class TDevTab {
private:
	enum {
		FUNC_MAX = 10,
		TESTMODE_MAXTIME = 10000, //10sekund
		TESTMODE_INTERVAL = 250,
	// 4 razy na sekunde
	};
	int FuncCnt;
	TBaseDev *TabFunc[FUNC_MAX];
	TCanMsgClass *FIrqCanMsg;
	TCanMsgClass *FStdCanMsg;
	TADS8344 *FADS8344;
	dword FTestModeStartTime;
	dword FTestMode_LastSendTime;
	void TestModeTick();
	void SetDigitsLed(byte b);
public:
	TCanMsgClass *IrqCanMsg() {
		return (FIrqCanMsg);
	}
	TCanMsgClass *StdCanMsg() {
		return (FStdCanMsg);
	}
	TADS8344 *ADS8344() {
		return (FADS8344);
	}
	int symulErr;

	TDevTab(TCanMsgClass *aIrqCanMsg, TCanMsgClass *aStdCanMsg, TADS8344 *aADS8344);
	void Tick();
	void Tick1ms();
	void Tick1sek();
	void AddFunc(TBaseDev *Func);
	void CheckDigits();
	void ShowInfo();
	void SendServiceCode(byte ReqDevId);
	byte GetDigits();
	byte GetPLS();
	void SterPLS(byte nr, byte v);
	void SendDeviceState();
	void ZeroState();
	void StartPomiarFunc(bool aMotocyklMode);
	void SendTestData();
	void StartTestMode(bool run);
	bool GetTestMode() {
		return (FTestModeStartTime != 0);
	}
};

class TRollDev: public TBaseDev {
private:
	TSide FSide;
	TRollDevCfg *FCfg;
	int tmpCnt;
	float wsp_open_a;
	float wsp_open_b;
	float wsp_close_a;
	float wsp_close_b;
	TDigiFiltr *PressFiltr;
	dword FLastTime;
	dword FSendStateTick;

	byte FAcNr;
	void LiczWspol();

protected:
	virtual void Tick();
	virtual void Tick1sek();
public:
	TRollDev(TDevTab *aFuncTab);
	void SetCfg(TSide aSize, TRollDevCfg *Cfg);
	virtual void ShowInfo();
	virtual void StartMeasure(bool sendRepl, TCanUsrMsg *Msg);
	virtual void SendDeviceState();
	void SendParams(TCanUsrMsg *Msg);
	void Kalibracja(TCanUsrMsg *Msg);
	virtual void SetDevPLS(byte v);
	virtual bool GetDevPLS();
};

class TDamperDev: public TBaseDev {
private:
	TDamperDevCfg *FCfg;
	TDigiFiltr *PressFiltr;
	TSide FSide;
	float wsp_aL;
	float wsp_bL;
	byte FMyDtNr;
	word FMyBuf[5];
	byte FAcNr;
	word FDeadHdVal;
	dword FSendStateTick;
	void LiczWspol();
	void SendPressState();
	void SendPressState3();
	int FindSection(float val);
	void LiczWspolOdwr(TKalibrPt *P1, TKalibrPt *P0, TWspLin *wsp);
	word GetHd(float val);
private:
	int mNtfErrCnt;
	dword mNtfErrTick;
	int szpCnt;
	int szpZerCnt;
	int szpZerCntMem;
	bool DetektSzpilkaZero(word v);
protected:
	virtual void Tick();
public:
	TDamperDev(TDevTab *aFuncTab);
	void SetCfg(TSide aSide, TDamperDevCfg *Cfg);
	virtual void ShowInfo();
	virtual void StartMeasure(bool sendRepl, TCanUsrMsg *Msg);
	void SendParams(TCanUsrMsg *Msg);
	void Kalibracja(TCanUsrMsg *Msg);
	virtual void SendDeviceState();
};

class TConvergenceDev: public TBaseDev {
private:
	bool FPlytaPressed;
	dword FPlytaPressedTick;
	dword FPlytaReleaseTick;
	bool FPlytaTimeOut;
	dword FMaxPlytaActive;
	dword FReleaseTime;
	TConvergenceDevCfg *FCfg;
	TDigiFiltr *NajazdFiltr;
	TDigiFiltr *ZjazdFiltr;
	TDigiFiltr *DtLevelFiltr;

	byte FAcNr;
	word FDeadUpHdVal;
	word FDeadDnHdVal;
	float FZeroShift;
	float wsp_a;
	float wsp_b;
	byte FMyDtNr;
	word FMyBuf[3];
	bool FMemPlytaDir;
	bool qUp;
	bool qDn;
	dword FSendStateTick;

	void LiczWspol();
	void SendPressState();
	void SendPressState3();
	void LiczDeadZoneHd();
protected:
	virtual void Tick();
	virtual void StartPomiarFunc(bool aMotocyklMode);
public:
	TConvergenceDev(TDevTab *aFuncTab);
	void SetCfg(TConvergenceDevCfg *Cfg);
	virtual void ShowInfo();
	virtual void StartMeasure(bool sendRepl, TCanUsrMsg *Msg);
	void SendParams(TCanUsrMsg *Msg);
	void Kalibracja(TCanUsrMsg *Msg);
	virtual void SendDeviceState();
	virtual void FillServiceParams(TCanUsrMsg *Msg);
};

class TScaleDev: public TBaseDev {
private:
	byte FAcNr[4];
	float WspSkali[4];
	word AnZero[4];
	float wsp_a;
	TScaleDevCfg *FCfg;
	TSide FSide;
	void LiczWspol();
	void KalibrScaleZero(TCanUsrMsg *Msg);
	void KalibrScaleP1(TCanUsrMsg *Msg);
	float LiczWage(word *tab4);
protected:
	virtual void Tick();
public:
	TScaleDev(TDevTab *aFuncTab);
	virtual void ShowInfo();
	virtual void StartMeasure(bool sendRepl, TCanUsrMsg *Msg);
	float Get4Val();
	void SetCfg(TSide aSide, TScaleDevCfg *Cfg);
	void SendParams(TCanUsrMsg *Msg);
	void Kalibracja(TCanUsrMsg *Msg);
};

#endif
