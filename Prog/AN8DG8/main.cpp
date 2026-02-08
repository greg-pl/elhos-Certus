#include "_ansi.h"
#include <string.h>
#include <stdio.h>
#include "stdlib.h"

#include "board.h"
#include "ErrorsDef.h"
#include "pit.h"
#include "pio.h"
#include "pio_it_us.h"
#include "aic.h"
#include "modbustools.h"
#include "main.h"
#include "noinit.h"
#include "SysCallBoot.h"
#include "SysExec.h"
#include "dbgu.h"
#include "CanBootClass.h"
#include "uart.h"
#include "SysCfg.h"
#include "SysCall.h"
#include "AplCommon.h"
#include "AplStdMessages.h"
#include "StrUtils.h"
#include "AT91SAM7XC256.h"
#include "ADS8344.h"
#include "FuncBase.h"
#include "leds.h"
#include "hal_an8dg8.h"

#define MY_DEV_TYP           DEV_TYP_AN8DG8
#define DEV_NAME             "AD8DG8"
#define ID_AN8DG8_BASE       8

//-----------------------------------------------------------------------------
// Global Variables
//-----------------------------------------------------------------------------
TDevTab *DevTab;
TRollDev *RightRollDev, *LeftRollDev;
TDamperDev *RightDamperDev, *LeftDamperDev;
TConvergenceDev *ConvergenceDev;
TScaleDev *RightScaleDev, *LeftScaleDev;

TADS8344 *ADS8344;

byte Jumps;
byte MyID;
int FErrorNr = errOk;

//--------------------------------------------------------------------
//
//--------------------------------------------------------------------

_BEGIN_STD_C

void LowLevelInit(void);
void TimerIrq(void);
void SysIrq(void);
void NoDefIrq(void);

_END_STD_C void LowLevelInit(void) {

}

//--------------------------------------------------------------------
// przerwanie Timea 0.1[ms]
//--------------------------------------------------------------------
class TAdcTimer: public THdTimer {
protected:
	virtual void OnTimer();
public:
	TAdcTimer(int TrigTimerNr);
};

TAdcTimer *AdcTimer;
TAd8Adc *Adc;
int AdcCnt;

TAdcTimer::TAdcTimer(int TrigTimerNr) :
		THdTimer::THdTimer(TrigTimerNr) {

}

void TAdcTimer::OnTimer() {
	PIN1_UP;
	AdcCnt++;
	Adc->SoftTrigAC();
	PIN1_DN;
}

//--- TAd8Adc ----

TAd8Adc::TAd8Adc() :
		TAdc::TAdc() {
	int i;

	for (i = 0; i < 8; i++) {
		State[i] = false;
		UpLevel[i] = 600;
		DnLevel[i] = 400;
		IrqFunTab[i] = NULL;
		IrqArgTab[i] = NULL;
	}
}

void TAd8Adc::InitAd8(int TimerNr) {
	Init(TimerNr);
	int i;
	for (i = 0; i < 8; i++) {
		UpLevel[i] = DevCfg.R.B.BinAsAcCfg.RHigh[i];
		DnLevel[i] = DevCfg.R.B.BinAsAcCfg.RLow[i];
		//printf("CFG%u: %u-%u St=%u  Fun=%x\r\n",i,DnLevel[i],UpLevel[i],State[i],(dword)IrqFunTab[i]);
	}
}

word TAd8Adc::AsAc(byte nr) {
	return AnTab[nr];
}

bool TAd8Adc::AsBin(byte nr) {
	return State[nr];
}

void TAd8Adc::SetIrqProc(byte nr, ADC_IRQFUN IrqProc, void *arg) {
	if (nr < 8) {
		IrqFunTab[nr] = IrqProc;
		IrqArgTab[nr] = arg;
	}
}

void TAd8Adc::ClrIrqProc(byte nr) {
	if (nr < 8) {
		IrqFunTab[nr] = NULL;
	}
}

// procedura wywolywana z przerwania ADC
void TAd8Adc::OnAdcIrq() {
	int i;

	for (i = 0; i < 8; i++) {
		if (State[i] == false) {
			if (AnTab[i] > UpLevel[i]) {
				State[i] = true;
				if (IrqFunTab[i] != NULL) {
					IrqFunTab[i](IrqArgTab[i], true);
				}
			}
		} else {
			if (AnTab[i] < DnLevel[i]) {
				State[i] = false;
				if (IrqFunTab[i] != NULL) {
					IrqFunTab[i](IrqArgTab[i], false);
				}
			}
		}
	}
}

byte TAd8Adc::GetAsBin() {
	int i;
	byte w, m;

	m = 0x01;
	w = 0;
	for (i = 0; i < 8; i++) {
		if (State[i])
			w |= m;
		m <<= 1;
	}
	return (w);
}

void TAd8Adc::Show() {
	int i;

	for (i = 0; i < 8; i++) {
		printf("%u: %u-%u St=%u  Fun=0x%x Arg=0x%x\r\n", i, DnLevel[i], UpLevel[i], State[i], (dword) IrqFunTab[i], (dword) IrqArgTab[i]);
	}
}

void InitHdw6ReadBin(void) {
	if (NIR.HdwVer >= HDW6) {
		AdcTimer = new TAdcTimer(0);  //Timer0
		Adc = new TAd8Adc();
		AdcTimer->Init(2000);  // czytanie ADC co 2kHz

		// wyzwalanie ADC softerowo przez IRQ Timer0
		// AdcTimer->EnabIRQ();
		// Adc->Init(-1);

		// wyzwalanie ADC sprzêtowo z Timer0
		Adc->InitAd8(0);

		Adc->EnabIRQ();
	}
}

//--------------------------------------------------------------------
// przerwanie Timea 1[ms]
//--------------------------------------------------------------------
bool flag1sek;
dword StackWrkPtr;
dword StackMin;

void TimerIrq(void) {
	static int div;
	volatile bool var1;

	StackWrkPtr = (dword) &var1;
	if (StackMin == 0 || StackWrkPtr < StackMin)
		StackMin = StackWrkPtr;

	ADS8344->ReadAnalogs();

	if (++div == 1000) {
		div = 0;
		flag1sek = 1;
	}
	DevTab->Tick1ms();
}

void SysIrq(void) {

}

void NoDefIrq(void) {

}

void Reset() {
	SysReset();
}

void ResetTm(int tm) {
	SysResetTm(tm);
}

//-----------------------------------------------------------------------------
// Messages
//-----------------------------------------------------------------------------
TCanMsgClass *StdCanMsg;
TCanMsgClass *IrqCanMsg;
TCanUsrMsg UMsg;
TCanUsrMsg RMsg[MAX_REPL_CNT];

int StdMsgCnt;
int IrqMsgCnt;

void SendStdMessage(TCanUsrMsg *Msg) {
	StdCanMsg->SendMsg(Msg);
}

void SendIrqMessage(TCanUsrMsg *Msg) {
	IrqCanMsg->SendMsg(Msg);
}

int ReplyMyMsg(TCanUsrMsg *Rpl, TCanUsrMsg *Msg) {
	byte nr;
	byte val;

	//if (Msg->Ack)       return(0);
	//if (!(Msg->AckReq)) return(0);

	switch (Msg->MsgID) {
	case msgGetServices:
		DevTab->SendServiceCode(Msg->DevID);
		return (0);
	case msgTestMode:  // w³¹czenie trybu testowego
		DevTab->StartTestMode(Msg->Dt.DB[0]);
		InitAnsw(Rpl, Msg);
		Rpl->Dt.DB[0] = DevTab->GetTestMode();
		Rpl->Dt.DB[1] = DevTab->GetPLS();
		Rpl->Len = 2;
		return (1);
	case msgPing:        //   konfiguracja wersji protoko³u
		InitAnsw(Rpl, Msg);
		Rpl->Len = Msg->Len;
		memcpy(Rpl->Dt.DB, Msg->Dt.DB, sizeof(Rpl->Dt.DB));
		return (1);
	case msgSetPLS:                     // 98 sterowania liniami 'bia³y drut' w rybie testowym
		val = Msg->Dt.DB[0];
		nr = Msg->Dt.DB[1];
		DevTab->SterPLS(nr, val);
		printf("msgSetPLS: Nr=%u, Val=%u\r\n", nr, val);
		InitAnsw(Rpl, Msg);
		Rpl->Dt.DB[0] = ((DevTab->GetPLS() & (1 << nr)) != 0);
		Rpl->Dt.DB[1] = nr;
		return (1);

		//Right_Roll
	case msgRollGetHamowParamsR:
		if (RightRollDev != NULL)
			RightRollDev->SendParams(Msg);
		break;
	case msgRollStartR:
		if (RightRollDev != NULL)
			RightRollDev->StartMeasure(true, Msg);
		break;
	case msgRollKalibrR:
		if (RightRollDev != NULL)
			RightRollDev->Kalibracja(Msg);
		break;
	case msgRollTurnOnWhiteR:
		if (RightRollDev != NULL)
			RightRollDev->SetDevPLS(Msg->Dt.DB[0]);
		break;

		//Left_Roll
	case msgRollGetHamowParamsL:
		if (LeftRollDev != NULL)
			LeftRollDev->SendParams(Msg);
		break;
	case msgRollStartL:
		if (LeftRollDev != NULL)
			LeftRollDev->StartMeasure(true, Msg);
		break;
	case msgRollKalibrL:
		if (LeftRollDev != NULL)
			LeftRollDev->Kalibracja(Msg);
		break;
	case msgRollTurnOnWhiteL:
		if (LeftRollDev != NULL)
			LeftRollDev->SetDevPLS(Msg->Dt.DB[0]);
		break;

		//Right_Damper
	case msgDamperStartR:
		if (RightDamperDev != NULL)
			RightDamperDev->StartMeasure(true, Msg);
		break;
	case msgDamperGetParamsR:
		if (RightDamperDev != NULL)
			RightDamperDev->SendParams(Msg);
		break;
	case msgDamperKalibrR:
		if (RightDamperDev != NULL)
			RightDamperDev->Kalibracja(Msg);
		break;

		//Left_Damper
	case msgDamperStartL:
		if (LeftDamperDev != NULL)
			LeftDamperDev->StartMeasure(true, Msg);
		break;
	case msgDamperGetParamsL:
		if (LeftDamperDev != NULL)
			LeftDamperDev->SendParams(Msg);
		break;
	case msgDamperKalibrL:
		if (LeftDamperDev != NULL)
			LeftDamperDev->Kalibracja(Msg);
		break;

		//Convergence
	case msgConvergenceStart:
		if (ConvergenceDev != NULL)
			ConvergenceDev->StartMeasure(true, Msg);
		break;
	case msgConvergenceGetParams:
		if (ConvergenceDev != NULL)
			ConvergenceDev->SendParams(Msg);
		break;
	case msgConvergenceKalibr:
		if (ConvergenceDev != NULL)
			ConvergenceDev->Kalibracja(Msg);
		break;

		//Left_Scale
	case msgScaleStartL:
		if (LeftScaleDev != NULL)
			LeftScaleDev->StartMeasure(true, Msg);
		break;
	case msgScaleGetParamsL:
		if (LeftScaleDev != NULL)
			LeftScaleDev->SendParams(Msg);
		break;
	case msgScaleKalibrL:
		if (LeftScaleDev != NULL)
			LeftScaleDev->Kalibracja(Msg);
		break;

		//Right_Scale
	case msgScaleStartR:
		if (RightScaleDev != NULL)
			RightScaleDev->StartMeasure(true, Msg);
		break;
	case msgScaleGetParamsR:
		if (RightScaleDev != NULL)
			RightScaleDev->SendParams(Msg);
		break;
	case msgScaleKalibrR:
		if (RightScaleDev != NULL)
			RightScaleDev->Kalibracja(Msg);
		break;

	}
	return (0);
}

static void SendRepl(TCanMsgClass *MsgClass, int n) {

	for (int i = 0; i < n; i++) {
		MsgClass->SendMsg(&RMsg[i]);
	}
}

static void MsgsTick(void) {
	if (StdCanMsg->RdMsg(&UMsg)) {
		//ShowUMsg("RecStd",&UMsg);
		StdMsgCnt++;
		int n = ReplyStdMsg(RMsg, &UMsg);
		if (n == 0)
			n = ReplyMyMsg(RMsg, &UMsg);
		if (n != 0)
			SendRepl(StdCanMsg, n);

	}
	if (IrqCanMsg->RdMsg(&UMsg)) {
		IrqMsgCnt++;
		int n = ReplyStdMsg(RMsg, &UMsg);
		if (n == 0)
			n = ReplyMyMsg(RMsg, &UMsg);
		if (n != 0)
			SendRepl(StdCanMsg, n);
	}
}

void SendDeviceState() {
	DevTab->SendDeviceState();
}

void ZeroDeviceState() {
	DevTab->ZeroState();
}

void StartPomiarFunc(bool aMotocyklMode) {
	DevTab->StartPomiarFunc(aMotocyklMode);
}

// Dodatkowa informacja o konfiguracji urz¹dzenia
// nr= [0..3]
byte GetDevInfoSpecData(byte nr) {
	return (0);
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
static void InitHardware(void) {

}

void wait(dword dt) {

	dword TT = gettickcount();
	while (gettickcount() - TT < dt)
		;
}

static void InitCPPclass() {
	static int initialized;
	if (!initialized) {
		typedef void (*pfunc)();
		extern pfunc __ctors[];
		extern pfunc __ctors_end[];
		pfunc *p;

		initialized = 1;
		for (p = __ctors_end; p > __ctors;) {
			(*--p)();
		}
	}
}

//-----------------------------------------------------------------------------
// Shell
//-----------------------------------------------------------------------------
static void Menu(void) {
	printf("\n\n----MENU-----\r\n\n");
	printf("R - reboot\r\n");
	printf("W - info\r\n");
	printf("s - status\r\n");
	printf("i - funct info\r\n");
	printf("Z - zeruj konfiguracje urz¹dzenia\r\n");
	printf("g - Stan wejsc cyfrowych\r\n");
	printf("1,2,3,4,5,6,7,8 - Sterowanie PLS\r\n");
	printf("l - czytaj PLS\r\n");
	printf("c - show CFG\r\n");
	printf("y - show SYSCFG\r\n");
	printf("d - show digit as analog\r\n");
	printf("G - SoftTrig AC\r\n");
	printf("e - send error Msg\r\n");
	printf("A - za³acz symulacjê b³¹du n=10\r\n");
	printf("a - za³¹cz symulacjê b³êdu n=1\r\n");

	printf("h - on/off dane RolkaL\r\n");
	printf("j - on/off dane RolkaR\r\n");
	printf("r - on/off dane AmortyzatoryL\r\n");
	printf("t - on/off dane AmortyzatoryR\r\n");
	printf("q - on/off dane WagaL\r\n");
	printf("w - on/off dane WagaR\r\n");
	printf("z - on/off dane Zbieznosc\r\n");
}

#define TermHead *((int*)0x200258)
#define TermTail *((int*)0x20025c)

int TermHead1, TermHead2;
int TermTail1, TermTail2;
word errPar;

void StartStopMeasure(TBaseDev *dev) {
	if (dev != NULL) {
		TCanUsrMsg Msg;
		bool q = dev->getRunMeasure();
		if (!q) {
			Msg.Dt.DB[0] = 0x01;
		} else {
			Msg.Dt.DB[0] = 0x00;
		}
		dev->StartMeasure(true, &Msg);
	}

}

void Shell(char Key) {
	byte w;
	char buf[40];
	byte nr;
	bool q;
	int i;

	printf("%c\r\n", Key);
	switch (Key) {
	case 'R':
		SysReset();
		break;
	case 'W':
		Welcome(DEV_NAME);
		break;
	case 's':
		printf("Jumps=%02X\r\n", Jumps);
		printf("CanID=%u\r\n", MyID);
		printf("ErrorNr=%u\r\n", FErrorNr);
		printf("StdMsgCnt=%u\r\n", StdMsgCnt);
		printf("IrqMsgCnt=%u\r\n", IrqMsgCnt);
		if (Adc != NULL)
			Adc->Show();
		break;
	case 'i':
		DevTab->ShowInfo();
		break;
	case 'g':
		w = DevTab->GetDigits();
		printf("DigInputs = %s\r\n", BinStr(buf, w, 8));
		break;
	case 'Z':
		printf("Clear CfgData...  ");
		wait(500);
		printf("%s\r\n", OkErrStr(ClearDevCfgData()));
		break;
	case 'c':
		ShowCfg();
		break;
	case 'y':
		TermHead1 = TermHead;
		TermTail1 = TermTail;
		ShowSysCfg();
		TermHead2 = TermHead;
		TermTail2 = TermTail;
		break;
	case '1':
	case '2':
	case '3':
	case '4':
	case '5':
	case '6':
	case '7':
	case '8':
		nr = Key - '1';
		q = ((DevTab->GetPLS() & (1 << nr)) != 0);
		DevTab->SterPLS(nr, !q);
		w = DevTab->GetPLS();
		printf("PLS = %s\r\n", BinStr(buf, w, 8));
		break;
	case 'l':
		w = DevTab->GetPLS();
		printf("PLS = %s\r\n", BinStr(buf, w, 8));
		break;
	case 'd':
		if (Adc != NULL) {
			for (i = 0; i < 8; i++) {
				printf("%u. V= %u\r\n", i, Adc->AsAc(i));
			}
		}
		break;
	case 'G':
		if (Adc != NULL) {
			Adc->SoftTrigAC();
			printf("SoftTrig\r\n");
		}
		break;
	case 'e':
		SendErrNotifyMsg1(ntfTest, errPar++);
		break;
	case 'A':
		DevTab->symulErr = 10;
		printf("SymulErr=10\r\n");
		break;
	case 'a':
		DevTab->symulErr = 1;
		printf("SymulErr=1\r\n");
		break;
	case 'h': //rolki-L
		StartStopMeasure(LeftRollDev);
		break;
	case 'j': //rolki-R
		StartStopMeasure(RightRollDev);
		break;
	case 'r': //amortyzatory-L
		StartStopMeasure(LeftDamperDev);
		break;
	case 't': //amortyzatory-R
		StartStopMeasure(RightDamperDev);
		break;
	case 'q': //waga-L
		StartStopMeasure(LeftScaleDev);
		break;
	case 'w': //waga-R
		StartStopMeasure(RightScaleDev);
		break;
	case 'z':  //zbieznosc
		StartStopMeasure(ConvergenceDev);
		break;

	default:
	case 13:
		Menu();
		break;
	}
	printf(">");
}

static void ShellTick() {
	char Key;

	if (SysTermGetKey(&Key)) {
		Shell(Key);
	}
}

//-----------------------------------------------------------------------------
// Main
//-----------------------------------------------------------------------------

static void LedFunc(void) {
	static int LedPhase = 0;

	if (LedPhase & 0x01) {
		LED1_ON;
		if (LedPhase < 2 * FErrorNr) {
			LED3_ON;
		}
	} else {
		LED1_OFF;
		LED3_OFF;
	}
	if (++LedPhase >= (2 * FErrorNr) + 4) {
		LedPhase = 0;
	}
}

void CheckSysCfg(void) {
	static TSysCfg ASysCfg;

	if (SysCfg.R.DevTyp != MY_DEV_TYP || SysCfg.R.DevTypVer != NIR.HdwVer || SysCfg.R.CanID != MyID) {
		printf("WriteSysCfgData.\r\n");
		ASysCfg = SysCfg;
		ASysCfg.R.DevTyp = MY_DEV_TYP;
		ASysCfg.R.DevTypVer = NIR.HdwVer;
		strcpy(ASysCfg.R.Name, "AN8DG8");
		ASysCfg.R.DebugCons = 1;
		ASysCfg.R.CanID = MyID;
		WriteSysCfgData(&ASysCfg);
		wait(100);
		SysReset();
	}
}

static void CreateFuncDev(void) {
	DevTab = new TDevTab(IrqCanMsg, StdCanMsg, ADS8344);
	if (DevCfg.R.L[0].RollDevCfg.Enabled) {
		LeftRollDev = new TRollDev(DevTab);
		LeftRollDev->SetCfg(sideLEFT, &DevCfg.R.L[0].RollDevCfg);
	}
	if (DevCfg.R.L[1].RollDevCfg.Enabled) {
		RightRollDev = new TRollDev(DevTab);
		RightRollDev->SetCfg(sideRIGHT, &DevCfg.R.L[1].RollDevCfg);
	}

	if (DevCfg.R.M[0].DamperDevCfg.Enabled) {
		LeftDamperDev = new TDamperDev(DevTab);
		LeftDamperDev->SetCfg(sideLEFT, &DevCfg.R.M[0].DamperDevCfg);
	}
	if (DevCfg.R.M[1].DamperDevCfg.Enabled) {
		RightDamperDev = new TDamperDev(DevTab);
		RightDamperDev->SetCfg(sideRIGHT, &DevCfg.R.M[1].DamperDevCfg);
	}

	if (DevCfg.R.C.ConvergenceDevCfg.Enabled) {
		ConvergenceDev = new TConvergenceDev(DevTab);
		ConvergenceDev->SetCfg(&DevCfg.R.C.ConvergenceDevCfg);
	}
	if (DevCfg.R.S[0].ScaleDevCfg.Enabled) {
		LeftScaleDev = new TScaleDev(DevTab);
		LeftScaleDev->SetCfg(sideLEFT, &DevCfg.R.S[0].ScaleDevCfg);
	}
	if (DevCfg.R.S[1].ScaleDevCfg.Enabled) {
		RightScaleDev = new TScaleDev(DevTab);
		RightScaleDev->SetCfg(sideRIGHT, &DevCfg.R.S[1].ScaleDevCfg);
	}
}

extern byte _data_end;
int MainLoopCnt;
char *FTermBuf;
int FStart;

#define TERM_BUF_SIZE  4096

int main(void) {
	dword TT;

	InitHAL();

	FStart = 0x00FF;
	InitCPPclass();
	FStart = 0x0102;
	PIO_InitializeInterrupts();
	InitHardware();
	InitSFLAGS();
	LED1_OFF;
	LED2_OFF;
	LED3_OFF;
	LED4_OFF;

	FStart = 0x0103;
	SysSetHeapEnd((dword) &_data_end);
	FStart = 0x1103;
	SysRegTimerHandler(TimerIrq);
	FStart = 0x1104;

	FTermBuf = (char*) malloc(TERM_BUF_SIZE);
	FStart = 0x1105;
	SysTermRegisterBuf(FTermBuf, TERM_BUF_SIZE);

	FStart = 0x0104;

	Jumps = ReadJumpers();
	MyID = ID_AN8DG8_BASE + Jumps;

	CheckSysCfg();
	FStart = 0x0105;

	Welcome(DEV_NAME);

	IrqCanMsg = new TCanMsgClass(true);
	IrqCanMsg->Init();

	StdCanMsg = new TCanMsgClass(false);
	StdCanMsg->Init();

	ADS8344 = new TADS8344();
	ADS8344->Init();

	if (!InitDevCfgData()) {
		FErrorNr = errNoDevCfg;
	}
	FStart = 0x0106;

	InitHdw6ReadBin();
	CreateFuncDev();

	TT = gettickcount();

	SendErrNotifyMsg1(ntfDevStart, 0);

	while (1) {
		SysTick();
		MsgsTick();
		ShellTick();
		ADS8344->tick();

		DevTab->Tick();

		if (gettickcount() - TT > 250) {
			TT = gettickcount();
			MainLoopCnt++;
			LedFunc();
		}
		if (flag1sek) {
			flag1sek = 0;
			DevTab->Tick1sek();
		}
		ExecSysFlags();
	}
}

