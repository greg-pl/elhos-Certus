#include "stdio.h"
#include "string.h"

#include "pit.h"
#include "FuncBase.h"
#include "board.h"
#include "gtypes.h"
#include "pio_it_us.h"
#include "CanBootClass.h"
#include "AplStdMessages.h"
#include "main.h"
#include "SysCfg.h"
#include "Config.h"

static const Pin pinsDDS[] = {
		PIN_DDS
};
static const Pin pinsPLS[] = {
		PIN_PLS
};
static const Pin pinsDLS[] = {
		PIN_DLS
};
static const Pin pinsDDAS[] = {
		PIN_DDAS
};

bool ReadDigit(byte bitnr) {
	if (DevCfg.R.B.BinAsAcCfg.Enab[bitnr] == false)
		return ((PIO_Get(&pinsDDS[bitnr]) != 0));
	else
		return (Adc->AsBin(bitnr));
}

//-------------------------------------------------------------------
// TDigiFiltr
//-------------------------------------------------------------------
TDigiFiltr::TDigiFiltr(int aFiltrTmUp, int aFiltrTmDn) {
	FFiltrTmUp = aFiltrTmUp;
	FFiltrTmDn = aFiltrTmDn;
	FChg = false;
	FVal = false;
	FTimer = 0;
	FLastTickCnt = gettickcount();
}

TDigiFiltr::TDigiFiltr(int aFiltrTm) {
	FFiltrTmUp = aFiltrTm;
	FFiltrTmDn = aFiltrTm;
	FChg = false;
	FVal = false;
	FTimer = 0;
	FLastTickCnt = gettickcount();
}

void TDigiFiltr::SetTimes(int aFiltrTmUp, int aFiltrTmDn) {
	FFiltrTmUp = aFiltrTmUp;
	FFiltrTmDn = aFiltrTmDn;
	FTimer = 0;
}

void TDigiFiltr::Input(bool x) {
	dword TT;
	bool q;

	TT = gettickcount();
	if (TT == FLastTickCnt)
		return;

	FLastTickCnt = TT;
	if (x != FVal) {
		if (FTimer == 0) {
			FTimer = TT;
		} else {
			if (!FVal)
				q = (TT - FTimer > FFiltrTmUp);
			else
				q = (TT - FTimer > FFiltrTmDn);

			if (q) {
				FChg = true;
				FVal = x;
				FTimer = 0;
			}
		}
	} else
		FTimer = 0;
}

//-------------------------------------------------------------------
// TBaseDev
//-------------------------------------------------------------------
bool _DigiIrq(int Phase, const Pin *, void *Arg) {
	TBaseDev *pFuncBase;

	pFuncBase = (TBaseDev*) Arg;
	pFuncBase->DigiIrq();
	return (true);
}

TBaseDev::TBaseDev(TDevTab *aFuncTab) {
	FOwnerTab = aFuncTab;
	aFuncTab->AddFunc(this);
	DigiIrqCnt = 0;
	FOkrPtr = 0;
	FImpMeasureTick = 0;
	FImpValidCnt = 0;
	FImpValid = false;
	FKalibrUnlock = false;

	strncpy(DevName, "BaseDev", sizeof(DevName));
	ServiceCode = srvNODEF;
	FRunMeasure = false;
	pADS8344 = FOwnerTab->ADS8344();

}

TBaseDev::~TBaseDev() {

}

void TBaseDev::StartMeasure(bool sendRepl, TCanUsrMsg *Msg) {
	TCanUsrMsg Rpl;

	switch (Msg->Dt.DB[0]) {
	case 0:
		FRunMeasure = false;
		break;
	case 1:
		FRunMeasure = true;
		FRunMode = rmNORM;
		break;
	case 2:
		break;  // odczyt statusu
	case 3:
		FRunMeasure = true;
		FRunMode = rmALT1;
		break;
	case 4:
		FRunMeasure = true;
		FRunMode = rmALT2;
		break;
	}
	if (sendRepl) {
		InitAnsw(&Rpl, Msg);
		Rpl.Dt.DB[0] = FRunMeasure;
		Rpl.Len = 1;
		FOwnerTab->StdCanMsg()->SendMsg(&Rpl);
	}
	printf("%s: StartMeasure=%u Msg=%u DB0=%u  Reply=%u\r\n", DevName, FRunMeasure, Msg->MsgID, Msg->Dt.DB[0], sendRepl);
}

void TBaseDev::SendDeviceState() {

}

void TBaseDev::ZeroState() {
	FRunMeasure = false;
}

void TBaseDev::StartPomiarFunc(bool aMotocyklMode) {

}

void TBaseDev::FillServiceParams(TCanUsrMsg *Msg) {
	Msg->Len = 1;
	Msg->Ack = true;
	Msg->Dt.DB[0] = ServiceCode;
}

#define AVR_LEN  2            // musi byæ mniejsze od  MAX_OKR_TAB
#define MAX_PERIOD_LEN  100   // 100[ms], co odpowiada 1.4 [km/h]
void IrqEntryProc(void *Arg, bool state) {
	PIN1_UP;
	((TBaseDev*) Arg)->DigiIrq();
	PIN1_DN;
}

void TBaseDev::DigiIrq() {
	dword piir;
	dword us;
	dword ms;
	dword okr;

	DigiIrqCnt++;
	FImpMeasureTick = 0;
	FImpValidCnt++;
	if (FImpValidCnt >= AVR_LEN + 1) {
		FImpValid = true;
	}

	piir = PIT_GetPIIR();
	us = (1000 * (piir & 0xfffff)) / (PIT_GetMode() & 0xfffff);
	ms = (gettickcount() % 100000) + (piir >> 20);
	us += 1000 * ms;
	okr = us - Flast_us;
	if (okr > 200) {
		FOkr = okr;
		Flast_us = us;
		FOkrTab[FOkrPtr] = okr;
		if (++FOkrPtr == MAX_OKR_TAB)
			FOkrPtr = 0;
	}
}

void TBaseDev::EnableIrq(int aPinNr) {
	IrqPinNr = aPinNr;
	if (DevCfg.R.B.BinAsAcCfg.Enab[aPinNr] == false) {
		PIO_ConfigureIt(&pinsDDS[IrqPinNr], _DigiIrq, phBEFORE, (void*) this);
		PIO_EnableIt(&pinsDDS[IrqPinNr]);
	} else {
		return (Adc->SetIrqProc(IrqPinNr, IrqEntryProc, this));
	}
}

void TBaseDev::DisableIrq() {
	if (DevCfg.R.B.BinAsAcCfg.Enab[IrqPinNr] == false) {
		PIO_DisableIt(&pinsDDS[IrqPinNr]);
	} else {
		Adc->ClrIrqProc(IrqPinNr);
	}
}

void TBaseDev::Tick() {

}

// jeœli w czasie MAX_PERIOD_LEN nie by³o impulsu tzn, ze wa³ek stoi
// MAX_PERIOD_LEN=100[ms] co odpowiada 1.41[km/h] dla d=50[mm], N=4

void TBaseDev::Tick1ms() {
	FImpMeasureTick++;
	if (FImpMeasureTick >= MAX_PERIOD_LEN) {
		FImpValid = false;
		FImpValidCnt = 0;
	}
}

void TBaseDev::Tick1sek() {

}

dword TBaseDev::GetAVROkr() {
	int ptr;
	int i;
	dword S;

	ptr = FOkrPtr;
	S = 0;
	for (i = 0; i < AVR_LEN; i++) {
		if (ptr <= 0)
			ptr = MAX_OKR_TAB;
		ptr--;
		S += FOkrTab[ptr];
	}
	return (S / AVR_LEN);
}

float TBaseDev::GetAVRFreq() {
	dword avr;

	if (FImpValid) {
		avr = GetAVROkr();
		return (1000000.0 / (2 * avr));
	} else {
		return (0.0);
	}
}

float TBaseDev::GetFreq() {
	if (FImpValid) {
		return (1000000.0 / (2 * FOkr));
	} else {
		return (0.0);
	}
}

void TBaseDev::ShowInfo() {

}

void TBaseDev::SetDevPLS(byte v) {

}

bool TBaseDev::GetDevPLS() {
	return (false);
}

word TBaseDev::KonvFiz2Hd(float a, float b, float fiz) {
	return ((word) ((fiz - b) / a));
}

void TBaseDev::SendKalibrData(TCanUsrMsg *Msg, TKalibrDt *K, int aSubMsg) {
	TCanUsrMsg Rpl;
	float aa, bb;

	FunLiczWspol(K, &aa, &bb);

	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = aSubMsg;
	Rpl.Dt.DF[0] = aa;
	Rpl.Dt.DF[1] = bb;
	Rpl.Len = 8;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);

	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = aSubMsg + 1;
	Rpl.Dt.DF[0] = K->P0.InpVal;
	Rpl.Dt.DF[1] = K->P0.Val;
	Rpl.Len = 8;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);

	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = aSubMsg + 2;
	Rpl.Dt.DF[0] = K->P1.InpVal;
	Rpl.Dt.DF[1] = K->P1.Val;
	Rpl.Len = 8;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);
}

void TBaseDev::SendKalibrDataNP(TCanUsrMsg *Msg, TKalibrPt *K, int cnt, int aSubMsg) {
	TCanUsrMsg Rpl;
	int i;

	for (i = 0; i < cnt; i++) {
		InitAnsw(&Rpl, Msg);
		Rpl.SubMsg = aSubMsg + i;
		Rpl.Dt.DF[0] = K->InpVal;
		Rpl.Dt.DF[1] = K->Val;
		Rpl.Len = 8;
		FOwnerTab->StdCanMsg()->SendMsg(&Rpl);
		K++;
	}
}

void TBaseDev::SendKalibrDataDblZero(TCanUsrMsg *Msg, TKalibrDtDblZero *K, int aSubMsg) {
	TCanUsrMsg Rpl;
	float aa, bb;

	FunLiczWspolDblZero(K, false, &aa, &bb);
	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = aSubMsg;
	Rpl.Dt.DF[0] = aa;
	Rpl.Dt.DF[1] = bb;
	Rpl.Len = 8;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);

	FunLiczWspolDblZero(K, true, &aa, &bb);
	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = aSubMsg + 1;
	Rpl.Dt.DF[0] = aa;
	Rpl.Dt.DF[1] = bb;
	Rpl.Len = 8;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);

	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = aSubMsg + 2;
	Rpl.Dt.DF[0] = K->Z0.InpVal_Open;
	Rpl.Dt.DF[1] = K->Z0.InpVal_Close;
	Rpl.Len = 8;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);

	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = aSubMsg + 3;
	Rpl.Dt.DF[0] = K->P1.InpVal;
	Rpl.Dt.DF[1] = K->P1.Val;
	Rpl.Len = 8;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);
}

int TBaseDev::MakeKalibr(TCanUsrMsg *Msg, TKalibrPt *Pt, const char *txt, int aAcNr, TGetKalibrValFun GetKalibrValFun) {
	TCanUsrMsg Rpl;
	short st;
	float val;
	float valFi;      // wartoœc fizyczna
	bool klbrMode;   // tryb kalibracji: dla nowszego sposobu kalibracji, przesy³ana jest wartoœæ zadana

	klbrMode = (Msg->Len == 8);

	if (klbrMode)
		valFi = Msg->Dt.DF[1];
	else
		valFi = Pt->Val;

	if (valFi > 0)
		SetDevPLS(false);
	else
		SetDevPLS(true);
	wait(500);

	st = stOK;
	if (Pt != NULL) {
		if (FKalibrUnlock) {
			FKalibrUnlock = false;
			if (GetKalibrValFun == NULL)
				val = pADS8344->GetAvrAnalogVal(aAcNr);
			else
				val = GetKalibrValFun(this);

			Pt->InpVal = val;
			if (klbrMode)
				Pt->Val = valFi;
			if (WriteDevCfgData()) {
				SaveKalibInfo(FKalibrTime, FKalibrPilotNr);
			} else
				st = stWriteCfgError;
		} else
			st = stKalibrLocked;
	} else {
		st = stUnknownKalibrPoint;
	}
	InitAnsw(&Rpl, Msg);
	Rpl.Dt.DW[0] = (word) st;
	if (st == stOK) {
		Rpl.Dt.DF[1] = val;
		Rpl.Len = 8;

		printf("Kalibracja %s, Val=%f (%.2f[%%])", txt, val, 100 * val / 65536);
		if (klbrMode)
			printf("  ValFi=%f", valFi);
		printf("\r\n");
	} else {
		Rpl.Len = 2;
		printf("Kalibracja Error, st=%u\r\n", st);
	}
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);
	return (st);
}

int TBaseDev::MakeKalibrZero(TCanUsrMsg *Msg, TKalibrZero *Pz, const char *txt, int aAcNr) {
	TCanUsrMsg Rpl;
	short st;
	float val;

	st = stOK;
	if (Pz != NULL) {
		if (FKalibrUnlock) {
			FKalibrUnlock = false;
			SetDevPLS(false);
			wait(500);
			val = pADS8344->GetAvrAnalogVal(aAcNr);
			Pz->InpVal_Open = val;

			SetDevPLS(true);
			wait(500);
			val = pADS8344->GetAvrAnalogVal(aAcNr);
			Pz->InpVal_Close = val;

			if (WriteDevCfgData()) {
				SaveKalibInfo(FKalibrTime, FKalibrPilotNr);
			} else
				st = stWriteCfgError;
		} else
			st = stKalibrLocked;
	} else
		st = stUnknownKalibrPoint;

	InitAnsw(&Rpl, Msg);
	Rpl.Dt.DW[0] = (word) st;
	if (st == stOK) {
		Rpl.Dt.DW[1] = (word) Pz->InpVal_Open;
		Rpl.Dt.DW[2] = (word) Pz->InpVal_Close;
		Rpl.Len = 6;

		printf("Kalibracja_Zera %s\r\n", txt);
		printf("  Open :Val=%f (%.2f[%%])\r\n", Pz->InpVal_Open, 100 * Pz->InpVal_Open / 65536);
		printf("  Close:Val=%f (%.2f[%%])\r\n", Pz->InpVal_Close, 100 * Pz->InpVal_Close / 65536);
	} else {
		Rpl.Len = 2;
		printf("Kalibracja Error, st=%u\r\n", st);
	}
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);
	return (st);
}

void TBaseDev::UnlockKalibr(TCanUsrMsg *Msg) {
	FKalibrUnlock = true;
	FKalibrPilotNr = Msg->Dt.DW[1];
	FKalibrTime = Msg->Dt.DC[1];
}

//-------------------------------------------------------------------
// TDevTab
//-------------------------------------------------------------------

TDevTab::TDevTab(TCanMsgClass *aIrqCanMsg, TCanMsgClass *aStdCanMsg, TADS8344 *aADS8344) {
	FuncCnt = 0;
	FIrqCanMsg = aIrqCanMsg;
	FStdCanMsg = aStdCanMsg;
	FADS8344 = aADS8344;
	FTestModeStartTime = 0;
	FTestMode_LastSendTime = 0;
	symulErr = 0;
	PIO_Configure(pinsDDS, PIO_LISTSIZE(pinsDDS));
	PIO_Configure(pinsPLS, PIO_LISTSIZE(pinsPLS));
	if (NIR.HdwVer == HDW6) {
		PIO_Configure(pinsDLS, PIO_LISTSIZE(pinsDLS));
		PIO_Configure(pinsDDAS, PIO_LISTSIZE(pinsDDAS));
	}
}

// serwisowy odczyt wejsc DIGI
byte TDevTab::GetDigits() {
	byte w;

	w = 0;
	if (PIO_Get(&pinsDDS[0]) != 0)
		w |= 0x01;
	if (PIO_Get(&pinsDDS[1]) != 0)
		w |= 0x02;
	if (PIO_Get(&pinsDDS[2]) != 0)
		w |= 0x04;
	if (PIO_Get(&pinsDDS[3]) != 0)
		w |= 0x08;
	if (PIO_Get(&pinsDDS[4]) != 0)
		w |= 0x10;
	if (PIO_Get(&pinsDDS[5]) != 0)
		w |= 0x20;
	if (PIO_Get(&pinsDDS[6]) != 0)
		w |= 0x40;
	if (PIO_Get(&pinsDDS[7]) != 0)
		w |= 0x80;
	return (w);
}

byte TDevTab::GetPLS() {
	byte w;

	w = 0;
	if (PIO_Get(&pinsPLS[0]) != 0)
		w |= 0x01;
	if (PIO_Get(&pinsPLS[1]) != 0)
		w |= 0x02;
	if (PIO_Get(&pinsPLS[2]) != 0)
		w |= 0x04;
	if (PIO_Get(&pinsPLS[3]) != 0)
		w |= 0x08;
	if (PIO_Get(&pinsPLS[4]) != 0)
		w |= 0x10;
	if (PIO_Get(&pinsPLS[5]) != 0)
		w |= 0x20;
	if (PIO_Get(&pinsPLS[6]) != 0)
		w |= 0x40;
	if (PIO_Get(&pinsPLS[7]) != 0)
		w |= 0x80;
	return (w);
}

void TDevTab::SterPLS(byte nr, byte v) {
	if (nr <= 7) {
		if (v)
			PIO_Set(&pinsPLS[nr]);
		else
			PIO_Clear(&pinsPLS[nr]);
	}
}

// serwisowy odczyt wejsc DIGI
void TDevTab::CheckDigits() {
	static byte LastKey;
	byte key;
	TCanUsrMsg Msg;

	key = GetDigits();
	if (key != LastKey) {
		InitMsg(&Msg, HOST_ID, msgKey);
		Msg.Len = 1;
		Msg.Dt.DB[0] = key;
		FStdCanMsg->SendMsg(&Msg);
		LastKey = key;
	}
}

void TDevTab::SetDigitsLed(byte b) {
	PIO_Out(&pinsDLS[0], b & 0x01);
	PIO_Out(&pinsDLS[1], b & 0x02);
	PIO_Out(&pinsDLS[2], b & 0x04);
	PIO_Out(&pinsDLS[3], b & 0x08);
	PIO_Out(&pinsDLS[4], b & 0x10);
	PIO_Out(&pinsDLS[5], b & 0x20);
	PIO_Out(&pinsDLS[6], b & 0x40);
	PIO_Out(&pinsDLS[7], b & 0x80);
}

void TDevTab::Tick() {
	int i;
	byte m, w;

	if (NIR.HdwVer == HDW6) {
		w = 0;
		m = 0x01;
		for (i = 0; i < 8; i++) {
			if (ReadDigit(i))
				w |= m;
			m <<= 1;
		}
		SetDigitsLed(w);
	}

	TestModeTick();
	for (i = 0; i < FuncCnt; i++)
		TabFunc[i]->Tick();
}

void TDevTab::Tick1ms() {
	int i;

	for (i = 0; i < FuncCnt; i++)
		TabFunc[i]->Tick1ms();
}

void TDevTab::Tick1sek() {
	int i;

	for (i = 0; i < FuncCnt; i++)
		TabFunc[i]->Tick1sek();
}

void TDevTab::ShowInfo() {
	int i;

	printf("Liczba funkcji=%u\r\n", FuncCnt);
	for (i = 0; i < FuncCnt; i++) {
		printf("--- Func.%u %s\r\n", i, TabFunc[i]->DevName);
		TabFunc[i]->ShowInfo();
	}
}

void TDevTab::StartPomiarFunc(bool aMotocyklMode) {
	int i;

	for (i = 0; i < FuncCnt; i++) {
		TabFunc[i]->StartPomiarFunc(aMotocyklMode);
	}
}

void TDevTab::ZeroState() {
	int i;

	for (i = 0; i < FuncCnt; i++) {
		TabFunc[i]->ZeroState();
	}
}

void TDevTab::SendDeviceState() {
	int i;

	for (i = 0; i < FuncCnt; i++) {
		TabFunc[i]->SendDeviceState();
	}
}

void TDevTab::SendServiceCode(byte ReqDevId) {
	int i;
	TCanUsrMsg Msg;

	for (i = 0; i < FuncCnt; i++) {
		InitMsg(&Msg, ReqDevId, msgGetServices);
		TabFunc[i]->FillServiceParams(&Msg);
		FStdCanMsg->SendMsg(&Msg);
	}
}

void TDevTab::AddFunc(TBaseDev *Func) {
	if (FuncCnt < FUNC_MAX) {
		TabFunc[FuncCnt] = Func;
		FuncCnt++;
	}
}

void TDevTab::StartTestMode(bool run) {
	if (run)
		FTestModeStartTime = gettickcount();
	else
		FTestModeStartTime = 0;
}

void TDevTab::TestModeTick() {
	if (!GetTestMode()) {
		return;
	}

	if (gettickcount() - FTestModeStartTime > TESTMODE_MAXTIME) {
		FTestModeStartTime = 0;
		return;
	}

	if (gettickcount() - FTestMode_LastSendTime < TESTMODE_INTERVAL) {
		return;
	}
	FTestMode_LastSendTime = gettickcount();
	SendTestData();
}

void TDevTab::SendTestData() {
	TCanUsrMsg Msg;

	InitMsg(&Msg, HOST_ID, msgTestAn8Dg8Data);
	Msg.SubMsg = 0;
	Msg.Dt.DW[0] = FADS8344->GetAvrAnalogInt(0);
	Msg.Dt.DW[1] = FADS8344->GetAvrAnalogInt(1);
	Msg.Dt.DW[2] = FADS8344->GetAvrAnalogInt(2);
	Msg.Dt.DW[3] = FADS8344->GetAvrAnalogInt(3);
	Msg.Len = 8;
	StdCanMsg()->SendMsg(&Msg);

	InitMsg(&Msg, HOST_ID, msgTestAn8Dg8Data);
	Msg.SubMsg = 1;
	Msg.Dt.DW[0] = FADS8344->GetAvrAnalogInt(4);
	Msg.Dt.DW[1] = FADS8344->GetAvrAnalogInt(5);
	Msg.Dt.DW[2] = FADS8344->GetAvrAnalogInt(6);
	Msg.Dt.DW[3] = FADS8344->GetAvrAnalogInt(7);
	Msg.Len = 8;
	StdCanMsg()->SendMsg(&Msg);

	InitMsg(&Msg, HOST_ID, msgTestAn8Dg8Data);
	Msg.SubMsg = 2;
	Msg.Dt.DB[0] = GetDigits();
	Msg.Dt.DB[1] = GetPLS();
	Msg.Dt.DB[2] = Adc->GetAsBin();
	Msg.Len = 3;
	StdCanMsg()->SendMsg(&Msg);

	InitMsg(&Msg, HOST_ID, msgTestAn8Dg8Data);
	Msg.SubMsg = 3;
	Msg.Dt.DW[0] = Adc->AsAc(0);
	Msg.Dt.DW[1] = Adc->AsAc(1);
	Msg.Dt.DW[2] = Adc->AsAc(2);
	Msg.Dt.DW[3] = Adc->AsAc(3);
	Msg.Len = 8;
	StdCanMsg()->SendMsg(&Msg);

	InitMsg(&Msg, HOST_ID, msgTestAn8Dg8Data);
	Msg.SubMsg = 4;
	Msg.Dt.DW[0] = Adc->AsAc(4);
	Msg.Dt.DW[1] = Adc->AsAc(5);
	Msg.Dt.DW[2] = Adc->AsAc(6);
	Msg.Dt.DW[3] = Adc->AsAc(7);
	Msg.Len = 8;
	StdCanMsg()->SendMsg(&Msg);
}

//-------------------------------------------------------------------
// TRollDev
//-------------------------------------------------------------------
TRollDev::TRollDev(TDevTab *aFuncTab) :
		TBaseDev::TBaseDev(aFuncTab) {
	FCfg = NULL;
	tmpCnt = 0;
	strncpy(DevName, "Hamulce", sizeof(DevName));
	wsp_open_a = 1;
	wsp_open_b = 0;
	wsp_close_a = 1;
	wsp_close_b = 0;
	PressFiltr = new TDigiFiltr(50);
}

void TRollDev::SetCfg(TSide aSide, TRollDevCfg *Cfg) {
	FSide = aSide;
	FCfg = Cfg;
	snprintf(DevName, sizeof(DevName), "Hamulce,%s", LeftRigthStr(FSide));
	EnableIrq(FCfg->RollBitNr);
	if (FSide == sideRIGHT)
		ServiceCode = srvROLL_RIGHT;
	else
		ServiceCode = srvROLL_LEFT;
	LiczWspol();

	FAcNr = FCfg->AnInutNr;
}

void TRollDev::LiczWspol() {
	FunLiczWspolDblZero(&FCfg->Kalibr, false, &wsp_open_a, &wsp_open_b);
	FunLiczWspolDblZero(&FCfg->Kalibr, true, &wsp_close_a, &wsp_close_b);
}

void TRollDev::Tick() {
	byte MsgID;
	TCanUsrMsg Msg;
	bool Press;
	int df;
	float freq;
	float speed;

	// nacisniecie belki najazdowej
	Press = ReadDigit(FCfg->PressBitNr);
	PressFiltr->Input(Press);
	if (PressFiltr->IsChg()) {
		if (FSide == sideRIGHT)
			MsgID = msgRollPressR;
		else
			MsgID = msgRollPressL;

		InitMsg(&Msg, HOST_ID, MsgID);
		Msg.Dt.DB[0] = PressFiltr->Val();
		Msg.Len = 1;
		FOwnerTab->StdCanMsg()->SendMsg(&Msg);
		PressFiltr->ClrChg();
	}

	if (gettickcount() - FSendStateTick >= 1000) {
		FSendStateTick = gettickcount();

		if (FSide == sideRIGHT)
			MsgID = msgRollPressR;
		else
			MsgID = msgRollPressL;
		InitMsg(&Msg, HOST_ID, MsgID);
		Msg.Dt.DB[0] = PressFiltr->Val();
		Msg.Len = 1;
		FOwnerTab->StdCanMsg()->SendMsg(&Msg);
	}

	if (FRunMeasure) {
		// si³a hamowania
		df = pADS8344->GetBufDataCnt(FAcNr);
		if (df >= 3) {
			if (FSide == sideRIGHT)
				MsgID = msgRollHamowR;
			else
				MsgID = msgRollHamowL;

			InitMsg(&Msg, HOST_ID, MsgID);
			Msg.Len = 8;
			Msg.Dt.DW[0] = (word) gettickcount();
			Msg.Dt.DW[1] = pADS8344->PopMeasure(FAcNr);
			Msg.Dt.DW[2] = pADS8344->PopMeasure(FAcNr);
			Msg.Dt.DW[3] = pADS8344->PopMeasure(FAcNr);
			if (GetDevPLS())
				Msg.SubMsg = 1;
			FOwnerTab->StdCanMsg()->SendMsg(&Msg);
		}

		//prêdkoœæ
		if (gettickcount() - FLastTime >= 10) {
			FLastTime = gettickcount();

			if (FSide == sideRIGHT)
				MsgID = msgRollSpeedR;
			else
				MsgID = msgRollSpeedL;
			InitMsg(&Msg, HOST_ID, MsgID);
			Msg.Len = 8;
			Msg.Dt.DW[0] = (word) gettickcount();

			freq = GetAVRFreq() / FCfg->RollImpCnt;
			speed = freq * (3.14159 * FCfg->RollDiameter * 0.001);  // - w [m/s]
			speed *= 3.6;                                       // - w [km/h];

			Msg.Dt.DF[1] = speed;
			FOwnerTab->StdCanMsg()->SendMsg(&Msg);
		}
	}
}

void TRollDev::Tick1sek() {

}

void TRollDev::ShowInfo() {
	dword avr;

	avr = GetAVROkr();
	printf("DigiIrqCnt = %u\r\n", DigiIrqCnt);
	printf("FOkr       = %u\r\n", FOkr);
	printf("Freq       = %.2f\r\n", 1000000.0 / (2 * FOkr));
	printf("FOkr(avr)  = %u\r\n", avr);
	printf("Freq(avr)  = %.2f\r\n", 1000000.0 / (2 * avr));
	printf("Najazd     = %u\r\n", ReadDigit(FCfg->PressBitNr));
	printf("tmpCnt     = %u\r\n", tmpCnt);
	printf("ImpValid   = %u\r\n", FImpValid);
	printf("ImpMeasureTick = %u\r\n", FImpMeasureTick);
}

void TRollDev::StartMeasure(bool sendRepl, TCanUsrMsg *Msg) {
	TBaseDev::StartMeasure(sendRepl, Msg);
	pADS8344->ResetUserPtr(FAcNr);
	FLastTime = gettickcount();
}

void TRollDev::SendDeviceState() {
	byte MsgID;
	TCanUsrMsg Msg;

	TBaseDev::SendDeviceState();

	// stan belki najazdowej
	if (FSide == sideRIGHT)
		MsgID = msgRollPressR;
	else
		MsgID = msgRollPressL;

	InitMsg(&Msg, HOST_ID, MsgID);
	Msg.Dt.DB[0] = PressFiltr->Val();
	Msg.Len = 1;
	FOwnerTab->StdCanMsg()->SendMsg(&Msg);
	printf("RoolSendDeviceState ID=%u\r\n", MsgID);
}

void TRollDev::SendParams(TCanUsrMsg *Msg) {
	SendKalibrDataDblZero(Msg, &FCfg->Kalibr, 0);
	printf("Hamow,SendParams Open(a=%f b=%f)", wsp_open_a, wsp_open_b);
	printf("  Close(a=%f b=%f)\r\n", wsp_close_a, wsp_close_b);
}

void TRollDev::Kalibracja(TCanUsrMsg *Msg) {
	word pkt;
	TKalibrPt *Pt;
	TKalibrZero *Pz;
	const char *txt;
	bool q;

	if (Msg->SubMsg == 0) {
		q = GetDevPLS();
		pkt = Msg->Dt.DW[0];
		switch (pkt) {
		case 1:
			Pz = &FCfg->Kalibr.Z0;
			txt = "Roll,Z0";
			MakeKalibrZero(Msg, Pz, txt, FAcNr);
			break;
		case 2:
			Pt = &FCfg->Kalibr.P1;
			txt = "Roll,P1";
			MakeKalibr(Msg, Pt, txt, FAcNr, NULL);
			FCfg->KalibQuqlity = CALIBR_BY_MEASURE;
			break;
		default:
			Pt = NULL;
			txt = NULL;
		}
		LiczWspol();
		SetDevPLS(q);
	} else if (Msg->SubMsg == 1) {
		UnlockKalibr(Msg);
	}
}

//sterowanie "bia³ym przewodem"
void TRollDev::SetDevPLS(byte v) {
	TCanUsrMsg Msg;
	byte MsgID;

	switch (v) {
	case 0:
		PIO_Clear(&pinsPLS[FAcNr]);
		break;
	case 1:
		PIO_Set(&pinsPLS[FAcNr]);
		break;
	};

	if (FSide == sideRIGHT)
		MsgID = msgRollTurnOnWhiteR;
	else
		MsgID = msgRollTurnOnWhiteL;

	InitMsg(&Msg, HOST_ID, MsgID);
	Msg.Dt.DB[0] = GetDevPLS();
	Msg.Len = 1;
	FOwnerTab->StdCanMsg()->SendMsg(&Msg);
}

//odczyt stanu "bia³ego przewodu"
bool TRollDev::GetDevPLS() {
	return (PIO_Get(&pinsPLS[FAcNr]));
}

//-------------------------------------------------------------------
// TDamperDev
//-------------------------------------------------------------------
TDamperDev::TDamperDev(TDevTab *aFuncTab) :
		TBaseDev::TBaseDev(aFuncTab) {
	FCfg = NULL;
	FMyDtNr = 0;
	snprintf(DevName, sizeof(DevName), "Amorty");

	PressFiltr = new TDigiFiltr(50, 500);
	mNtfErrCnt = 0;
	mNtfErrTick = 0;
	szpCnt = 0;
	szpZerCnt = 0;
	szpZerCntMem = 0;
}

int TDamperDev::FindSection(float val) {
	int i;
	int R;

	R = AMOR_KALIBR_CNT;
	for (i = 0; i < AMOR_KALIBR_CNT; i++) {
		if (FCfg->KalibrTab[i].Val < 0) {
			R = i - 1;
			break;
		}
		if (val < FCfg->KalibrTab[i].Val) {
			R = i;
			break;
		}
	}
	return (R);
}

void PrintPoint(const char *name, TKalibrPt *Pt) {
	printf("%s: Val=%f  InpVal=%f[%%]\r\n", name, Pt->Val, Pt->InpVal / 655.36);
}

void PrintWsp(const char *name, TWspLin *wsp) {
	printf("%s: a=%f  b=%f\r\n", name, wsp->a, wsp->b);
}

void TDamperDev::LiczWspolOdwr(TKalibrPt *P1, TKalibrPt *P0, TWspLin *wsp) {
	if (P1->Val != P0->Val) {
		wsp->a = (P1->InpVal - P0->InpVal) / (P1->Val - P0->Val);
		wsp->b = (P0->InpVal * P1->Val - P1->InpVal * P0->Val) / (P1->Val - P0->Val);
		//Result.A   := (P1.val-P0.val)/(P1.InpVal-P0.InpVal);
		//Result.B   := (P0.val*P1.InpVal - P1.val*P0.InpVal)/(P1.InpVal-P0.InpVal);
	} else {
		wsp->a = 0;
		wsp->b = 0;
	}
}

bool PtValid(TKalibrPt *Pt) {
	if (Pt->Val < 0)
		return (false);
	if (Pt->InpVal < 0)
		return (false);
	return (true);
}

word TDamperDev::GetHd(float val) {
	TWspLin wsp;
	int sec;
	word Res;
	int i;
	int KalibrTabCnt;

	KalibrTabCnt = AMOR_KALIBR_CNT;
	for (i = 0; i < AMOR_KALIBR_CNT; i++) {
		KalibrTabCnt = i;
		if (PtValid(&FCfg->KalibrTab[i]) == false) {
			break;
		}
	}
//  printf("KalibrTabCnt=%u\r\n",KalibrTabCnt);
	sec = FindSection(val);
//  printf("Sec=%u\r\n",sec);
	if (sec >= KalibrTabCnt)
		sec--;
	if (sec == 0)
		sec++;
//  PrintPoint("P0",&FCfg->KalibrTab[sec-1]);
//  PrintPoint("P1",&FCfg->KalibrTab[sec]);
	LiczWspolOdwr(&FCfg->KalibrTab[sec - 1], &FCfg->KalibrTab[sec], &wsp);
//  PrintWsp("Wsp",&wsp);
	Res = (word) (val * wsp.a + wsp.b);
//  printf("Val=%f[kg] Res=%u (%f)\r\n",val,Res,Res/655.36);
	return (Res);
}

void TDamperDev::SetCfg(TSide aSide, TDamperDevCfg *Cfg) {
	FSide = aSide;
	FCfg = Cfg;
	snprintf(DevName, sizeof(DevName), "Amorty,%s", LeftRigthStr(FSide));

	if (FSide == sideRIGHT)
		ServiceCode = srvDAMPER_RIGHT;
	else
		ServiceCode = srvDAMPER_LEFT;
	LiczWspol();
	FAcNr = FCfg->AnInutNr;
	FDeadHdVal = GetHd(FCfg->DeadZone);
	PressFiltr->SetTimes(50, FCfg->DeactivTime);
}

void TDamperDev::SendPressState() {
	byte MsgID;
	TCanUsrMsg Msg;

	if (FSide == sideRIGHT)
		MsgID = msgDamperPressR;
	else
		MsgID = msgDamperPressL;
	InitMsg(&Msg, HOST_ID, MsgID);
	Msg.Dt.DB[0] = PressFiltr->Val();
	Msg.Len = 1;
	FOwnerTab->StdCanMsg()->SendMsg(&Msg);
	//printf("msgDamperPress v=%u\r\n",PressFiltr->Val());
}

void TDamperDev::SendPressState3() {
	SendPressState();
	SendPressState();
	SendPressState();
}

bool TDamperDev::DetektSzpilkaZero(word v) {
	/*
	 if (v == 0) {
	 if (szpZerCnt == 0) {
	 szpCnt = 50;
	 szpZerCnt = 1;
	 } else {
	 if (szpZerCnt < 10) {
	 szpZerCnt++;
	 }
	 }
	 } else {
	 if (szpZerCnt != 0) {
	 szpZerCntMem = szpZerCnt;
	 szpZerCnt = 0;
	 }
	 if (szpCnt != 0) {
	 szpCnt--;
	 if (szpCnt == 0) {
	 if (szpZerCntMem < 3)
	 return true;
	 }
	 }

	 }
	 return false;
	 */
	return (v < 300);
}

void TDamperDev::Tick() {
	byte MsgID;
	TCanUsrMsg Msg;
	word Meas;
	bool q;

	if (pADS8344->PopMeasure(FAcNr, &Meas)) {
		q = (Meas > FDeadHdVal);
		PressFiltr->Input(q);

		int errCode = 0;

		if (PressFiltr->IsChg()) {
			SendPressState3();
			PressFiltr->ClrChg();
		}

		if (FRunMeasure) {
			FMyBuf[FMyDtNr++] = Meas;

			if (DetektSzpilkaZero(Meas)) {
				errCode = 2;
			}

			if (FMyDtNr >= 3) {
				FMyDtNr = 0;
				if (FSide == sideRIGHT)
					MsgID = msgDamperDataR;
				else
					MsgID = msgDamperDataL;
				InitMsg(&Msg, HOST_ID, MsgID);
				Msg.Len = 8;
				Msg.Dt.DW[0] = (word) gettickcount();
				Msg.Dt.DW[1] = FMyBuf[0];
				Msg.Dt.DW[2] = FMyBuf[1];
				Msg.Dt.DW[3] = FMyBuf[2];
				FOwnerTab->StdCanMsg()->SendMsg(&Msg);

				// wysy³anie komuniaktu b³êdu
				if (FMyBuf[0] == 0xffff || FMyBuf[1] == 0xffff || FMyBuf[2] == 0xffff) {
					errCode = 1;
				}

			}
		}
		if (FOwnerTab->symulErr > 0) {
			(FOwnerTab->symulErr)--;
			errCode = 9;
		}

		if (errCode != 0) {
			if (mNtfErrCnt < 5) {  // licznik wys³anych komunikatów
				SendErrNotifyMsg(ntfAmorMax, errCode + 10 * FSide, gettickcount());
				//SendErrNotifyMsg(ntfAmorMax, errCode + FSide, FOwnerTab->symulErr);
				mNtfErrCnt++;
				mNtfErrTick = gettickcount();
			}
		}
		if (mNtfErrTick != 0) {
			if (gettickcount() - mNtfErrTick > 20000) { // blokada wysy³ania komunikatów na 20 sekund
				mNtfErrTick = 0;
				mNtfErrCnt = 0;
			}
		}

	}

	if (gettickcount() - FSendStateTick >= 1000) {
		FSendStateTick = gettickcount();
		SendPressState();
	}
}

void TDamperDev::SendDeviceState() {
	TBaseDev::SendDeviceState();
	SendPressState3();
}

void TDamperDev::ShowInfo() {
	printf("AN_nr      = %u \r\n", FAcNr);
	printf("DeadZone   = %.1f[N] (%u)\r\n", FCfg->DeadZone, FDeadHdVal);
}

void TDamperDev::StartMeasure(bool sendRepl, TCanUsrMsg *Msg) {
	TBaseDev::StartMeasure(sendRepl, Msg);
	pADS8344->ResetUserPtr(FAcNr);
	FMyDtNr = 0;
}

void TDamperDev::LiczWspol() {
	FunLiczWspol(&FCfg->KalibrLn, &wsp_aL, &wsp_bL);
}

void TDamperDev::SendParams(TCanUsrMsg *Msg) {
	SendKalibrDataNP(Msg, FCfg->KalibrTab, AMOR_KALIBR_CNT, 0);
	SendKalibrData(Msg, &FCfg->KalibrLn, 10);

	printf("Damper,SendParams\r\n");
	printf(" aL=%f bL=%f\r\n", wsp_aL, wsp_bL);
}

void TDamperDev::Kalibracja(TCanUsrMsg *Msg) {
	word pkt;
	TKalibrPt *Pt;
	const char *txt;
	char buf[10];

	if (Msg->SubMsg == 0) {
		pkt = Msg->Dt.DW[0];
		if (pkt < AMOR_KALIBR_CNT) {
			Pt = &FCfg->KalibrTab[pkt];
			sprintf(buf, "Dmp,P%u", pkt);
			FCfg->KalibQuqlity = CALIBR_BY_MEASURE;
			txt = buf;
		} else if (pkt == 10) {
			Pt = &FCfg->KalibrLn.P0;
			txt = "Dmp,L0";
		} else if (pkt == 11) {
			Pt = &FCfg->KalibrLn.P1;
			txt = "Dmp,L1";
		} else {
			Pt = NULL;
			txt = NULL;
		}
		MakeKalibr(Msg, Pt, txt, FAcNr, NULL);
		LiczWspol();

		TCanUsrMsg KMsg;
		if (FSide==sideLEFT)
			InitMsg(&KMsg,HOST_ID,msgDamperGetParamsL);
		else
			InitMsg(&KMsg,HOST_ID,msgDamperGetParamsR);
		SendParams(&KMsg);

	} else if (Msg->SubMsg == 1) {
		UnlockKalibr(Msg);
	}
}

//-------------------------------------------------------------------
// TConvergenceDev
//-------------------------------------------------------------------
TConvergenceDev::TConvergenceDev(TDevTab *aFuncTab) :
		TBaseDev::TBaseDev(aFuncTab) {
	FCfg = NULL;
	strncpy(DevName, "Zbieznosc", sizeof(DevName));
	ServiceCode = srvCONVERGRNCE;
	NajazdFiltr = new TDigiFiltr(10);
	ZjazdFiltr = new TDigiFiltr(10);
	DtLevelFiltr = new TDigiFiltr(10);

	FMyDtNr = 0;
	FPlytaPressed = false;
	FPlytaTimeOut = false;
	FZeroShift = 0;
}

void TConvergenceDev::SetCfg(TConvergenceDevCfg *Cfg) {
	FCfg = Cfg;
	FAcNr = FCfg->AnInutNr;

	FunLiczWspol(&FCfg->Kalibr, &wsp_a, &wsp_b);
	LiczDeadZoneHd();
	FMaxPlytaActive = (dword) (1000 * FCfg->ActiveTimeOut);
	FReleaseTime = (dword) (1000 * FCfg->DelayTime);
}

void TConvergenceDev::LiczDeadZoneHd() {
	float v;
	word t1;

	v = FCfg->DeadZone;
	FDeadUpHdVal = KonvFiz2Hd(wsp_a, wsp_b, FZeroShift + v);
	FDeadDnHdVal = KonvFiz2Hd(wsp_a, wsp_b, FZeroShift - v);
	if (wsp_a < 0) {
		t1 = FDeadUpHdVal;
		FDeadUpHdVal = FDeadDnHdVal;
		FDeadDnHdVal = t1;
	}

}

void TConvergenceDev::LiczWspol() {
	FunLiczWspol(&FCfg->Kalibr, &wsp_a, &wsp_b);
}

void TConvergenceDev::SendPressState() {
	TCanUsrMsg Msg;

	InitMsg(&Msg, HOST_ID, msgConvergencePress);
	bool v= FPlytaPressed;
	if (FPlytaTimeOut)
		v=0;
	Msg.Dt.DB[0] = v;
	Msg.Dt.DB[1] = FPlytaTimeOut;
	Msg.Len = 2;
	FOwnerTab->StdCanMsg()->SendMsg(&Msg);
//printf("msgConvergencePress v=%u\r\n",NajazdFiltr->Val());
}

void TConvergenceDev::SendPressState3() {
	SendPressState();
	SendPressState();
	SendPressState();
}

void TConvergenceDev::Tick() {

// obs³uga czujek najazdowych
	if (FCfg->PressMode == 1 || FCfg->PressMode == 2) {
		bool Press = ReadDigit(FCfg->PressNajazdNr);
		if (FCfg->InvertNajazd) {
			Press = !Press;
		}
		NajazdFiltr->Input(Press);
	}
	if (FCfg->PressMode == 2) {
		bool Press = ReadDigit(FCfg->PressZjazdNr);
		if (FCfg->InvertZjazd) {
			Press = !Press;
		}
		ZjazdFiltr->Input(Press);
	}

	word Meas;
	if (pADS8344->PopMeasure(FAcNr, &Meas)) {
		if (FCfg->PressMode == 0) {
			qUp = (Meas > FDeadUpHdVal);
			qDn = (Meas < FDeadDnHdVal);
			bool q = qUp || qDn;
			if (FPlytaPressed){   //elminacja szybkiego przeskoku na drug¹ strone
				if (FMemPlytaDir != qUp) {
					q = false;
				}
			}
			DtLevelFiltr->Input(q);
		}

		if (FRunMeasure) {
			FMyBuf[FMyDtNr] = Meas;
			FMyDtNr++;
			if (FMyDtNr >= 3) {
				FMyDtNr = 0;
				TCanUsrMsg Msg;
				InitMsg(&Msg, HOST_ID, msgCovergenceData);
				Msg.Len = 8;
				Msg.Dt.DW[0] = (word) gettickcount();
				Msg.Dt.DW[1] = FMyBuf[0];
				Msg.Dt.DW[2] = FMyBuf[1];
				Msg.Dt.DW[3] = FMyBuf[2];
				FOwnerTab->StdCanMsg()->SendMsg(&Msg);
			}
		}
	}

	if (FPlytaReleaseTick != 0) {
		if (gettickcount() - FPlytaReleaseTick > FReleaseTime) {
			FPlytaReleaseTick = 0;
		}
	}

	switch (FCfg->PressMode) {
	default:
	case 0:  //bez czujników najazdu
		if (FPlytaReleaseTick == 0) {
			if (FPlytaPressed != DtLevelFiltr->Val()){
				FPlytaPressed = DtLevelFiltr->Val();
				FPlytaTimeOut = false;
				if (DtLevelFiltr->Val()) {
					FPlytaPressedTick = gettickcount();
					FMemPlytaDir = qUp;
				} else {
					FPlytaReleaseTick = gettickcount();
				}
				SendPressState3();
			}
		}
		break;
	case 1://jeden czujnik najazdu
		if (FPlytaPressed != NajazdFiltr->Val()) {
			FPlytaPressed = NajazdFiltr->Val();
			FPlytaTimeOut = false;
			if (NajazdFiltr->Val()) {
				FPlytaPressedTick = gettickcount();
			} else {
				FPlytaReleaseTick = gettickcount();
			}
			SendPressState3();
		}
		break;
	case 2: //dwa czujniki najazdu
		if (NajazdFiltr->Val()) {
			if (!FPlytaPressed) {
				FPlytaTimeOut = false;
				FPlytaPressed = true;
				FPlytaPressedTick = gettickcount();
				SendPressState3();
			}
		}
		if (ZjazdFiltr->Val()) {
			if (FPlytaPressed) {
				FPlytaPressed = false;
				FPlytaTimeOut = false;
				FPlytaReleaseTick = gettickcount();
				SendPressState3();
			}
		}
		break;
	}


	// zbyt d³ugo aktywna p³yta
	if (FPlytaPressed && (FMaxPlytaActive > 0)) {
		if (gettickcount() - FPlytaPressedTick > FMaxPlytaActive) {
			if (!FPlytaTimeOut) {
				FPlytaTimeOut = true;
				SendPressState3();
			}
		}
	}

	//wysya³nie stanu co 1 sekundê
	if (gettickcount() - FSendStateTick >= 1000) {
		FSendStateTick = gettickcount();
		SendPressState();
	}
}

void TConvergenceDev::ShowInfo() {
	printf("DeadUp,Dn  = %u,%u\r\n", FDeadUpHdVal, FDeadDnHdVal);
	printf("ZeroShift  = %f\r\n", FZeroShift);
}

void TConvergenceDev::StartMeasure(bool sendRepl, TCanUsrMsg *Msg) {
	TBaseDev::StartMeasure(sendRepl, Msg);
	FMyDtNr = 0;
	if (Msg->Len == 8) {
		DevCfg.R.C.ConvergenceDevCfg.ActiveTimeOut = Msg->Dt.DF[1];
		FMaxPlytaActive = (dword) (1000 * FCfg->ActiveTimeOut);
		WriteDevCfgData();
	}
}

void TConvergenceDev::SendDeviceState() {
	TBaseDev::SendDeviceState();
	SendPressState3();
}

void TConvergenceDev::StartPomiarFunc(bool aMotocyklMode) {
	TCanUsrMsg Msg;

	FZeroShift = wsp_a * pADS8344->GetAvrAnalogVal(FAcNr) + wsp_b;
	InitMsg(&Msg, HOST_ID, msgConvergenceGetParams);
	Msg.SubMsg = 3;
	Msg.Dt.DF[0] = FZeroShift;
	Msg.Len = 4;
	FOwnerTab->StdCanMsg()->SendMsg(&Msg);
	LiczDeadZoneHd();
}

void TConvergenceDev::SendParams(TCanUsrMsg *Msg) {
	TCanUsrMsg Rpl;

	SendKalibrData(Msg, &FCfg->Kalibr, 0);
	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = 3;
	Rpl.Dt.DF[0] = FZeroShift;
	Rpl.Len = 4;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);
	printf("SendCovergenceParams a=%f b=%f\r\n", wsp_a, wsp_b);
}

void TConvergenceDev::Kalibracja(TCanUsrMsg *Msg) {
	word pkt;
	TKalibrPt *Pt;
	const char *txt;

	if (Msg->SubMsg == 0) {
		pkt = Msg->Dt.DW[0];
		switch (pkt) {
		case 1:
			Pt = &FCfg->Kalibr.P0;
			txt = "Cnv,P0";
			break;
		case 2:
			Pt = &FCfg->Kalibr.P1;
			txt = "Cnv,P1";
			break;
		default:
			Pt = NULL;
			txt = NULL;
			break;
		}
		MakeKalibr(Msg, Pt, txt, FAcNr, NULL);
		LiczWspol();


		TCanUsrMsg KMsg;
		InitMsg(&KMsg,HOST_ID,msgConvergenceGetParams);
		SendParams(&KMsg);


	} else if (Msg->SubMsg == 1) {
		UnlockKalibr(Msg);
	}
}

void TConvergenceDev::FillServiceParams(TCanUsrMsg *Msg) {
	TBaseDev::FillServiceParams(Msg);
	Msg->Len = 2;
	Msg->Dt.DB[1] = FCfg->PressMode;  // 0 bez czujnioków, 1- jeden czujnik, 2-dwa czujniki
}

//-------------------------------------------------------------------
// TScaleDev
//-------------------------------------------------------------------
TScaleDev::TScaleDev(TDevTab *aFuncTab) :
		TBaseDev::TBaseDev(aFuncTab) {
	FCfg = NULL;
	strncpy(DevName, "Waga", sizeof(DevName));
	ServiceCode = srvSCALE_LEFT;
}

void TScaleDev::SetCfg(TSide aSide, TScaleDevCfg *Cfg) {

	snprintf(DevName, sizeof(DevName), "Waga,%s", LeftRigthStr(FSide));

	FCfg = Cfg;
	FSide = aSide;
	for (int i = 0; i < 4; i++) {
		FAcNr[i] = FCfg->AnInputNr[i];
		WspSkali[i] = FCfg->WspSkali[i];
		AnZero[i] = FCfg->AnZero[i];
	}
	if (FSide == sideRIGHT)
		ServiceCode = srvSCALE_RIGHT;
	else
		ServiceCode = srvSCALE_LEFT;
	LiczWspol();
}

void TScaleDev::LiczWspol() {
	wsp_a = FCfg->P1.Val / FCfg->P1.InpVal;
}

void TScaleDev::StartMeasure(bool sendRepl, TCanUsrMsg *Msg) {
	TBaseDev::StartMeasure(sendRepl, Msg);
}

#define SCALE_MEAS_TIME 20

float TScaleDev::Get4Val() {
	int i;
	float s;

	printf("Get4Val: %u,%u,%u,%u\r\n", FAcNr[0], FAcNr[1], FAcNr[2], FAcNr[3]);

	s = 0;
	for (i = 0; i < 4; i++) {
		s += WspSkali[i] / 4 * (pADS8344->GetAvrAnalogVal(FAcNr[i]) - AnZero[i]);
	}
	return (s);
}

void TScaleDev::Tick() {
	int df;
	int i, j;
	int s;
	word dt;
	int k;
	byte MsgID;
	TCanUsrMsg Msg;
	word tab4[4];

	if (FRunMeasure) {
		df = pADS8344->GetBufDataCnt(FAcNr[0]);
		if (df >= SCALE_MEAS_TIME + 1) {
			if (FSide == sideRIGHT)
				MsgID = msgScaleDataR;
			else
				MsgID = msgScaleDataL;

			for (i = 0; i < 4; i++) {
				s = 0;
				k = 0;
				for (j = 0; j < SCALE_MEAS_TIME; j++) {
					if (pADS8344->PopMeasure(FAcNr[i], &dt)) {
						k++;
						s += dt;
					}
				}
				tab4[i] = s / k;
			}

			InitMsg(&Msg, HOST_ID, MsgID);
			switch (FRunMode) {
			case rmNORM:
				for (i = 0; i < 4; i++)
					Msg.Dt.DW[i] = tab4[i];
				Msg.SubMsg = 0;
				Msg.Len = 8;
				break;
			case rmALT1:
				Msg.Dt.DC[0] = gettickcount();
				Msg.Dt.DF[1] = LiczWage(tab4);
				Msg.SubMsg = 1;
				Msg.Len = 8;
				break;
			case rmALT2:
				break;
			}
			FOwnerTab->StdCanMsg()->SendMsg(&Msg);
		}
	}
}

float TScaleDev::LiczWage(word *tab4) {
	float wag, a;
	int i;

	wag = 0;
	for (i = 0; i < 4; i++) {
		a = WspSkali[i] / 4 * (tab4[i] - AnZero[i]);
		wag += wsp_a * a;
	}
	return (wag);
}

void TScaleDev::SendParams(TCanUsrMsg *Msg) {
	TCanUsrMsg Rpl;

	printf("ScaleDev,SendParams\r\n");

	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = 0;
	Rpl.Dt.DF[0] = wsp_a;
	Rpl.Len = 4;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);

	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = 1;
	Rpl.Dt.DF[0] = FCfg->P1.InpVal;
	Rpl.Dt.DF[1] = FCfg->P1.Val;
	Rpl.Len = 8;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);

	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = 2;
	Rpl.Dt.DW[0] = FCfg->AnZero[0];
	Rpl.Dt.DW[1] = FCfg->AnZero[1];
	Rpl.Dt.DW[2] = FCfg->AnZero[2];
	Rpl.Dt.DW[3] = FCfg->AnZero[3];
	Rpl.Len = 8;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);

	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = 3;
	Rpl.Dt.DF[0] = WspSkali[0];
	Rpl.Dt.DF[1] = WspSkali[1];
	Rpl.Len = 8;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);

	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = 4;
	Rpl.Dt.DF[0] = WspSkali[2];
	Rpl.Dt.DF[1] = WspSkali[3];
	Rpl.Len = 8;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);
}

void TScaleDev::KalibrScaleZero(TCanUsrMsg *Msg) {
	TCanUsrMsg Rpl;
	short st;
	int i;

	SetDevPLS(false);
	wait(500);

	st = stOK;
	if (FKalibrUnlock) {
		FKalibrUnlock = false;
		for (i = 0; i < 4; i++) {
			AnZero[i] = FCfg->AnZero[i] = pADS8344->GetAvrAnalogInt(FAcNr[i]);
		}
		if (WriteDevCfgData()) {
			SaveKalibInfo(FKalibrTime, FKalibrPilotNr);
		} else
			st = stWriteCfgError;
	} else
		st = stKalibrLocked;

	InitAnsw(&Rpl, Msg);
	Rpl.Dt.DW[0] = (word) st;
	Rpl.Len = 2;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);

	InitAnsw(&Rpl, Msg);
	Rpl.SubMsg = 1;
	for (i = 0; i < 4; i++)
		Rpl.Dt.DW[i] = AnZero[i];
	Rpl.Len = 8;
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);

	if (st == stOK) {
		printf("Scale, Klbr.Zero:\r\n");
		for (i = 0; i < 4; i++)
			printf("- Inp[%u] - %d(%.1f[%%])\r\n", i + 1, AnZero[i], 100.0 * AnZero[i] / 65535);
	} else {
		printf("Scale, Klbr.Zero:  Error, st=%u\r\n", st);
	}
}

void TScaleDev::KalibrScaleP1(TCanUsrMsg *Msg) {
	TCanUsrMsg Rpl;
	short st;
	float val;
	float valFi;      // wartoœc fizyczna

	valFi = Msg->Dt.DF[1];

	if (valFi > 0)
		SetDevPLS(false);
	else
		SetDevPLS(true);
	wait(500);

	st = stOK;
	if (FKalibrUnlock) {
		FKalibrUnlock = false;

		val = Get4Val();

		FCfg->P1.InpVal = val;
		FCfg->P1.Val = valFi;
		if (WriteDevCfgData()) {
			SaveKalibInfo(FKalibrTime, FKalibrPilotNr);
		} else
			st = stWriteCfgError;
	} else
		st = stKalibrLocked;

	InitAnsw(&Rpl, Msg);
	Rpl.Dt.DW[0] = (word) st;
	if (st == stOK) {
		Rpl.Dt.DF[1] = val;
		Rpl.Len = 8;

		printf("Scale Kalibracja P1, Val=%f (%.2f[%%]) ValFi=%f\r\n", val, 100 * val / 65536, valFi);
	} else {
		Rpl.Len = 2;
		printf("Scale Kalibracja Error, st=%u\r\n", st);
	}
	FOwnerTab->StdCanMsg()->SendMsg(&Rpl);
}

void TScaleDev::Kalibracja(TCanUsrMsg *Msg) {
	word pkt;

	if (Msg->SubMsg == 0) {
		pkt = Msg->Dt.DW[0];  //numer punktu do kalibracji
		switch (pkt) {
		case 1:
			KalibrScaleZero(Msg);
			break;
		case 2:
			KalibrScaleP1(Msg);
			break;
		}
		LiczWspol();
	} else if (Msg->SubMsg == 1) {
		UnlockKalibr(Msg);
	}
}

void TScaleDev::ShowInfo() {
	printf("AN_nr      = %u,%u,%u,%u\r\n", FAcNr[0], FAcNr[1], FAcNr[2], FAcNr[3]);
	printf("WspSkali[0]= %.4f\r\n", WspSkali[0]);
	printf("WspSkali[1]= %.4f\r\n", WspSkali[1]);
	printf("WspSkali[2]= %.4f\r\n", WspSkali[2]);
	printf("WspSkali[3]= %.4f\r\n", WspSkali[3]);
}

