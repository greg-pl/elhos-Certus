#include "_ansi.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "board.h"
#include "leds.h"
#include "ErrorsDef.h"
#include "pit.h"
#include "pio.h"
#include "pio_it_us.h"
#include "aic.h"
#include "modbustools.h"
#include "main.h"
#include "noinit.h"
#include "SysExec.h"
#include "dbgu.h"

#include "SysCallBoot.h"
#include "CanBootClass.h"
#include "DataStrmBootClass.h"

#include "uart.h"
#include "SysCfg.h"
#include "SysCall.h"
#include "AplCommon.h"
#include "StrUtils.h"
#include "DataStream.h"
#include "rfm12b.h"
#include "config.h"
#include "ZigBeeDevice.h"
#include "KeyLog.h"
#include "iicdev.h"
#include "hal_host.h"
#include "ModbusMaster.h"
#include "EthLayer.h"

#define MY_DEV_TYP           1

#define MAX_BELKA_INFO_DELAY  3000 //3 sek, czas jaki jest dopuszczalny brak inforacji o stanie belek
//dane falownika
#define LG_REG_FREQ           5
#define LG_REG_CMD            6          // To jest numer_rejestru (numeracja rozpoczyna siê od 1)
#define LG_ACCELERATION_TIME  7          // czas przyspieszania
#define LG_DECELERATION_TIME  8          // czas wyhamowywania
// bity w rejestrze  LG_REG_CMD
#define LG_CMD_TURNOFF      0x0001
#define LG_CMD_TURN_FORW    0x0002
#define LG_CMD_TURN_BACK    0x0004
#define LG_CMD_TURNOFFFREE  0x0010

const Pin pinsProgBlk[] = {
		PIN_PRG_BLK };

//-----------------------------------------------------------------------------
//  Zmienne globalne
//-----------------------------------------------------------------------------

TUart *Uart1;
TModbusMaster *ModbusMaster;
TCanMsgClass *CanStdMsg;
TCanMsgClass *CanIrqMsg;
TZigBeeDevice *ZigBeeDev;
TKeyLog *KeyLog;
TIIcBus *IIcBus;
TLM75Dev *LM75Dev;
TPcf8574 *Pcf8574;
TEthernet *Ethernet;
TDataStream *DataStream;
CertusSocket *certusSocket;

byte MyID;
int FErrorNr = errOk;
bool FMotocyklMode;

int StdMsgCnt;
int IrqMsgCnt;
int StdMsgCntPerSek;
int IrqMsgCntPerSek;
bool IsConnectingToPC = 0;
byte UsbReConnectCnt;  //iloœæ powtórzeñ resetu po³¹czenia USB

//--------------------------------------------------------------------
int SendStreamMsg(TCanUsrMsg *aMsg) {
	return (DataStream->SendStdMsg(aMsg));
}

//--------------------------------------------------------------------

_BEGIN_STD_C

void LowLevelInit(void);
void TimerIrq(void);
void SysIrq(void);
void NoDefIrq(void);

_END_STD_C//

__NO_INIT2 word Start1Sign;
__NO_INIT2 word Start2Sign;
__NO_INIT2 word LoopSign;
__NO_INIT2 word Loop2Sign;
__NO_INIT2 word Irq1Sign;
__NO_INIT2 word Irq2Sign;
__NO_INIT2 word Irq3Sign;

void LowLevelInit(void) {

}

//-----------------------------------------------------------------------------
// przerwanie czasowe
//-----------------------------------------------------------------------------
bool flag1sek;
bool flag100ms;

void BusPowerKeyProc() {
	static int timer;
	static bool BusKeyDone;

	if (GetBusPowerKey()) {
		timer++;
		if (!BusKeyDone) {
			if (!GetBusPower()) {
				if (timer > 10) {
					TurnBusPower(true);
					BusKeyDone = true;
				}
			} else {
				if (timer > 2) {
					TurnBusPower(false);
					BusKeyDone = true;
				}
			}
		}
	} else {
		timer = 0;
		BusKeyDone = false;
	}
}

static int BuzzerCnt;
void TimerIrq(void) {
	static int div2;
	static bool div3;
	static int div1sek;

	Irq1Sign = 0x0201;

	if (++div2 == 50) {
		div2 = 0;
		BusPowerKeyProc();
		div3 = !div3;
		if (div3) {
			flag100ms = true;
		}
	}

	if (++div1sek == 1000) {
		div1sek = 0;
		flag1sek = true;
	}
	if (BuzzerCnt) {
		setBuzzer(2);
		if (--BuzzerCnt == 0)
			setBuzzer(0);
	}
	Irq1Sign = 0x0202;
}

void Buzzer(int cnt) {
	BuzzerCnt = cnt;
	setBuzzer(1);
}

void SysIrq(void) {

}

void NoDefIrq(void) {

}

void Reset() {
	SysReset();
}

extern "C" void ResetTm(int tm) {
	SysResetTm(tm);
}

byte GetRandomizeByte(void) {
	return (gettickcount());

}

//-----------------------------------------------------------------------------
// inicjalizacja przerwnia czasowego
//-----------------------------------------------------------------------------
/*
 extern dword _snoinit;
 extern dword _enoinit;
 */

static void InitHardware(void) {
	PIO_Configure(pinsProgBlk, PIO_LISTSIZE(pinsProgBlk));
	LED1_OFF;   //SetLed(1,false);
	LED2_OFF;   //SetLed(2,false);
}

extern "C" void tickMainSys();

extern "C" void wait(dword dt) {
	dword TT = gettickcount();
	while (gettickcount() - TT < dt) {

	}
}

extern "C" void waitAndTickSys(dword dt) {
	dword TT = gettickcount();
	while (gettickcount() - TT < dt) {
		SysTick();
	}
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
// Obs³uga Pilota
//-----------------------------------------------------------------------------
byte RfBuf[rfDATA_LEN];
#define KEY_CODE        0x11
#define REQ_CODE        0x12
#define CFG_CODE        0x13
//Pilot serwisowy
#define GET_LOCK              0x14
#define GET_INFO              0x15
#define REFRESH_LOCK          0x16

#define PILOT_SEND_HOST_BEG   0x20
#define PILOT_SEND_HOST_END   0x2f

TRfm12b *Rfm12b;
bool FPilotCfgMode;
dword FPilotSendCfgTimer;
bool FPilotSendMsg = false;

typedef struct {
	byte Code;
	word Key;
	byte RepCnt;
	word WakeUpCnt;
}__attribute__ ((packed)) TPilotKeyRecord;

enum {
	pkENG_L = 0x001,
	pkENG_R = 0x002,
	pkENG_LR = 0x004,
	pkUP = 0x008,
	pkDN = 0x100,
	pkLEFT = 0x020,
	pkRIGHT = 0x080,
	pkOK = 0x040,
	pkMENU = 0x010,
};

void PilotKeyByHost(TPilotKeyRecord *pKeyRec) {
	if (pKeyRec->Key == pkENG_LR && pKeyRec->RepCnt == 12) // oko³o 4[sek]
			{
		AwariaOff(awPILOT);
	}
}

bool RecivePilotData() {
	TPilotKeyRecord *pKeyRec;
	TCanUsrMsg Msg;
	bool Result;
	byte Code;

	Result = true;
	Code = RfBuf[0];

	if (Code >= PILOT_SEND_HOST_BEG && Code <= PILOT_SEND_HOST_END) {
		//Pilot serwisowy
		printf("PltSrv->PC: %02X %02X %02X %02X %02X %02X\r\n", RfBuf[0], RfBuf[1], RfBuf[2], RfBuf[3], RfBuf[4], RfBuf[5]);
		// wys³anie informacji do PC
		InitMsg(&Msg, HOST_ID, msgPilotSpecMsg);
		Msg.SubMsg = 1;
		memcpy(Msg.Dt.DB, RfBuf, 6);
		Msg.Len = 6;
		DataStream->SendStdMsg(&Msg);
	} else {
		switch (Code) {
		// Klawisz standardowego pilota
		case KEY_CODE:
			pKeyRec = (TPilotKeyRecord*) &RfBuf;
			// printf("Key=%04X Rep=%u WakeUpCnt=%u\r\n",pKeyRec->Key,pKeyRec->RepCnt,pKeyRec->WakeUpCnt);
			// wys³anie informacji do Host'a
			InitMsg(&Msg, HOST_ID, msgPilotKey);
			Msg.Dt.DW[0] = pKeyRec->Key;
			Msg.Dt.DW[1] = pKeyRec->RepCnt;
			Msg.Dt.DW[2] = pKeyRec->WakeUpCnt;
			Msg.Len = 6;
			DataStream->SendStdMsg(&Msg);
			if (DevCfg.R.AwariaKey) {
				PilotKeyByHost(pKeyRec);
			}
			if (pKeyRec->Key == 0)
				Result = false;
			break;
			// Konfiguracja standardowego pilota
		case REQ_CODE:
			printf("ReqChannel \r\n");
			FPilotSendCfgTimer = gettickcount();
			break;
		};
	};
	return (Result);
}

bool GetPilotCfgMode() {
	return (FPilotCfgMode);
}

void PilotSetMode(bool CfgMode) {
	printf("PilotSetMode: %u\r\n", CfgMode);
	FPilotCfgMode = CfgMode;
	if (!FPilotCfgMode) {
		Rfm12b->SetFrequency(DevCfg.R.ChannelNr);
	} else {
		Rfm12b->SetFrequency(0);
	}
}

void StartPilotSend(byte *buf) {
	Rfm12b->SetAsSender();
	Rfm12b->SendMsg(buf);
	FPilotSendMsg = true;
}

void PilotTick(void) {
	TCanUsrMsg Msg;

	Rfm12b->tick();
	if (Rfm12b->RecFlag()) {
		memcpy(RfBuf, Rfm12b->RecData, rfDATA_LEN);
		Rfm12b->ClrRecFlag();
		if (RecivePilotData()) {
			Buzzer(50);
		}
	}
	if (FPilotSendCfgTimer) {
		if (gettickcount() - FPilotSendCfgTimer > 100) {
			FPilotSendCfgTimer = 0;
			// Wys³anie ramki konfiguracyjnej do standardowego pilota
			RfBuf[0] = CFG_CODE;
			RfBuf[1] = DevCfg.R.ChannelNr;
			RfBuf[2] = 0;
			RfBuf[3] = 0;
			RfBuf[4] = 0;
			RfBuf[5] = 0;
			StartPilotSend(RfBuf);
			printf("Send Pilot Cfg Data\r\n");
			// wys³anie informacji do HOST'a
			InitMsg(&Msg, HOST_ID, msgPilotSpecMsg);
			DataStream->SendStdMsg(&Msg);
		}
	}
	if (FPilotSendMsg) {
		if (!Rfm12b->Sending()) {
			FPilotSendMsg = false;
			Rfm12b->SetAsReciver();
			//printf("Rf12_SetAsReciver\r\n");
		}
	}
}

//-----------------------------------------------------------------------------
// Obs³uga Awarii
//-----------------------------------------------------------------------------
byte ReadOuts(void);
void SetOutputs(byte w);
bool OnOffOutputs(byte nr, byte state);
byte ReadLamps();
void SetLamps(byte v);
bool FalownikRun[3];  // pozycja 0 jest nieu¿ywana, wa¿ne tylko wtedy, gdy s¹ falowniki

bool RolkaExist[2];
bool Belki[2];
dword BelkiTick[2];   // stan licznika ms w momencie otrzmania informacji o stanie po³o¿enia belek

dword CfgAwarCzNajazduTime;  // czas opó¿nienia wy³¹czenia awaryjnego po zjechaniu z rolek
dword AwRolkiTick;

dword CfgAwarPcOutTime;       // czas opó¿nienia wy³¹czenia awaryjnego po zaniku komnukacji z PC
dword AwPcOutTick;
dword AwPcOutTickUSB;

void AwariaInit() {
	CfgAwarCzNajazduTime = (dword) (1000 * DevCfg.R.AwarCzNajazduTime);
	CfgAwarPcOutTime = (dword) (1000 * DevCfg.R.AwarPcOutTime);
	AwPcOutTick = gettickcount();
	AwPcOutTickUSB = gettickcount();
}

bool IsRolkiOn() {
	byte m;

	if (DevCfg.R.HDLiniaType == ltCIEZAROWA) {
		return (FalownikRun[fal_LEFT] || FalownikRun[fal_RIGHT]);
	} else {
		m = (1 << strHAMLEWY_PRZOD) | (1 << strHAMLEWY_TYL) | (1 << strHAMPRAWY_PRZOD) | (1 << strHAMPRAWY_TYL);

		return ((ReadOuts() & m) != 0);
	}
}

void AwariaRolkiOff(byte Reason) {
	TCanUsrMsg Msg;
	byte outs;
	byte m;

	if (DevCfg.R.HDLiniaType == ltCIEZAROWA) {
		ModbusMaster->PushBufWrReg(NULL, 0, 0, fal_LEFT, LG_REG_CMD, LG_CMD_TURNOFF);
		ModbusMaster->PushBufWrReg(NULL, 0, 0, fal_RIGHT, LG_REG_CMD, LG_CMD_TURNOFF);
		FalownikRun[fal_LEFT] = false;
		FalownikRun[fal_RIGHT] = false;
	} else {
		m = (1 << strHAMLEWY_PRZOD) | (1 << strHAMLEWY_TYL) | (1 << strHAMPRAWY_PRZOD) | (1 << strHAMPRAWY_TYL);

		outs = ReadOuts();
		outs &= ~m;
		SetOutputs(outs);
	}
	printf("AwariaRolkiOff, Reason:%u\r\n", Reason);

	InitMsg(&Msg, HOST_ID, msgAwariaOff);
	Msg.Dt.DB[0] = Reason;
	Msg.Len = 1;
	DataStream->SendStdMsg(&Msg);
}

// zwraca TRUE jeœli rolki nie s¹ poprawnie najechane
//

bool IsBelkaDn(byte nr) {
	if (gettickcount() - BelkiTick[nr] < MAX_BELKA_INFO_DELAY)
		return Belki[nr];
	else
		return false;
}

bool IsBelkiUp() {
	if (FMotocyklMode) {
		return (!IsBelkaDn(0));
	} else
		return (!(IsBelkaDn(0) && IsBelkaDn(1)));
}

bool IsRolkaLostInfo(byte nr) {
	if (RolkaExist[nr]) {
		if (gettickcount() - BelkiTick[nr] > MAX_BELKA_INFO_DELAY)
			return true;
	}
	return false;
}

bool IsRolkiLostInfo() {
	return (IsRolkaLostInfo(0) || IsRolkaLostInfo(1));
}

int msgRollPressLCnt;
int msgRollPressRCnt;

void ReadMessagesInHost(TCanUsrMsg *UMsg) {
	if (UMsg->MsgID == msgRollPressL) {
		msgRollPressLCnt++;
		BelkiTick[0] = gettickcount();
		Belki[0] = UMsg->Dt.DB[0];
		RolkaExist[0] = true;
	}
	if (UMsg->MsgID == msgRollPressR) {
		msgRollPressRCnt++;
		BelkiTick[1] = gettickcount();
		Belki[1] = UMsg->Dt.DB[0];
		RolkaExist[1] = true;
	}
	if (IsBelkiUp()) {
		if (IsRolkiOn()) {
			if (AwRolkiTick == 0)
				AwRolkiTick = gettickcount();
		}
	} else {
		AwRolkiTick = 0;
	}
}

void AwariaTick() {
	dword TT;
	dword Tm;

	TT = gettickcount();

	if (DevCfg.R.AwariaCzNajazdu) {
		if (IsRolkiOn() && IsBelkiUp()) {
			if (AwRolkiTick != 0 && TT - AwRolkiTick > CfgAwarCzNajazduTime) {
				printf("TT=%u Tick=%u Del=%u\r\n", TT, AwRolkiTick, CfgAwarCzNajazduTime);
				AwRolkiTick = 0;
				AwariaRolkiOff(awROLKI);
			}
		}
		if (IsRolkiLostInfo()) {
			if (IsRolkiOn()) {
				AwariaRolkiOff(awROLKI_INFO);
			}
		}
	}

	if (TSysDataStrmClass::GetCmmchannel() == chUSB) {
		if (IsConnectingToPC && DevCfg.R.UsbReconnect) {
			Tm = (dword) (1000 * DevCfg.R.UsbReconnectTime * (UsbReConnectCnt + 1));
			if (TT > AwPcOutTickUSB && TT - AwPcOutTickUSB > Tm) {
				if (UsbReConnectCnt < 3) {
					UsbReConnectCnt++;
					TUsbClass::SetHdConnectState(false);
					wait(200);
					printf("USB Reconnect N=%u Tm=%u\r\n", UsbReConnectCnt, Tm);
					TUsbClass::SetHdConnectState(true);
					AwPcOutTickUSB = gettickcount() + 5000;
				} else {
					IsConnectingToPC = false;
				}
			}
		}
	}

	if (DevCfg.R.AwariaPcOut) {
		if (TT - AwPcOutTick > CfgAwarPcOutTime) {
			if (ReadOuts() != 0) {
				AwariaOff(awPCOUT);
			}
		}
	}
}

//------------------------------------------------------
// sterowanie falownikami przez MODBUS
//------------------------------------------------------

// rozkazy steruj¹ce falownikiem
enum {
	falTURNOFF = 1,
	falTURN_FORW_SPEED1,
	falTURN_FORW_SPEED2,
	falTURN_BACK_SPEED1,
	falTURN_BACK_SPEED2,
	falTURN_EXITSUPPORT,
	falTURN_FORW,
	falTURN_BACK,
	falTURNOFFFREE
};

enum {
	falfTURN_ON,
	falfTURN_OFF,
	falfSPEED
};

TCanUsrMsg FalownRpl;

bool SterFalownikAckFunc(TWrRegItem *Item) {
	printf("Falownik_End=%d\r\n", Item->Result);
	InitMsg(&FalownRpl, HOST_ID, msgHostSterFalownik);
	FalownRpl.Dt.DB[0] = Item->DevId;
	FalownRpl.Dt.DB[1] = Item->userID;
	FalownRpl.Dt.DW[1] = Item->Result;
	FalownRpl.Len = 4;
	return (DataStream->SendStdMsg(&FalownRpl) == stOK);
}

void SterFalownik(TCanUsrMsg *Msg) {
	word freq;
	int pos;
	word Cmd;
	byte FalownDevID;
	byte FalownCmd;

	FalownDevID = Msg->Dt.DB[0];
	FalownCmd = Msg->Dt.DB[1];

	pos = FalownDevID;
	if (pos != fal_LEFT && pos != fal_RIGHT)
		pos = 0;

	InitAnsw(&FalownRpl, Msg);
	FalownRpl.Dt.DW[0] = Msg->Dt.DW[0];  //NrFalownika, Komenda

	switch (FalownCmd) {
	case falTURNOFF:
		ModbusMaster->PushBufWrReg(&SterFalownikAckFunc, falfTURN_OFF, 0/*Delay*/, FalownDevID, LG_REG_CMD, LG_CMD_TURNOFF);
		FalownikRun[pos] = false;
		break;
	case falTURNOFFFREE:
		ModbusMaster->PushBufWrReg(&SterFalownikAckFunc, falfTURN_OFF, 0/*Delay*/, FalownDevID, LG_REG_CMD, LG_CMD_TURNOFFFREE);
		FalownikRun[pos] = false;
		break;
	case falTURN_FORW:
	case falTURN_BACK:
	case falTURN_FORW_SPEED1:
	case falTURN_FORW_SPEED2:
	case falTURN_BACK_SPEED1:
	case falTURN_BACK_SPEED2:
	case falTURN_EXITSUPPORT:
		if (DevCfg.R.AwariaCzNajazdu == false || IsBelkiUp() == false) {
			if (FMotocyklMode && FalownDevID == fal_RIGHT) {
				// sterowanie prawym falownikiem w trybie MOTOCYKL - b³¹d
				FalownRpl.Dt.DW[1] = stMotocyklMode;
				FalownRpl.Len = 4;
				DataStream->SendStdMsg(&FalownRpl);
			} else {
				FalownikRun[pos] = true;
				if (FalownCmd != falTURN_FORW && FalownCmd != falTURN_BACK) {
					if (FalownCmd == falTURN_EXITSUPPORT)
						freq = (word) (100 * DevCfg.R.FalFreqExitSupport);
					else if (FalownCmd == falTURN_FORW_SPEED1 || FalownCmd == falTURN_BACK_SPEED1)
						freq = (word) (100 * DevCfg.R.FalFreqSpeed1);
					else
						freq = (word) (100 * DevCfg.R.FalFreqSpeed2);
					ModbusMaster->PushBufWrReg(&SterFalownikAckFunc, falfSPEED, 40/*Delay*/, FalownDevID, LG_REG_FREQ, freq);
				}

				if (FalownCmd == falTURN_FORW_SPEED1 || FalownCmd == falTURN_FORW_SPEED2 || FalownCmd == falTURN_EXITSUPPORT || FalownCmd == falTURN_FORW)
					Cmd = LG_CMD_TURN_FORW;
				else
					Cmd = LG_CMD_TURN_BACK;
				ModbusMaster->PushBufWrReg(&SterFalownikAckFunc, falfTURN_ON, 0/*Delay*/, FalownDevID, LG_REG_CMD, Cmd);
			}
		} else {
			// b³ad - belki nie sa wcisniête
			FalownRpl.Dt.DW[1] = stBelkiUp;
			FalownRpl.Len = 4;
			DataStream->SendStdMsg(&FalownRpl);
		}
		break;
	}
}

//------------------------------------------------------
// Uniwersalne wysy³anie komend prze Modbus
//------------------------------------------------------

bool MdbDoneFlag;
byte MdbDevID;
word MdbAdr;
word MdbVal[20];
int MdbResult;
byte MdbDevFun;

TCanUsrMsg MdbRpl;

// zwraca FALSE gdy siê nie da wys³ac komunikatu prze USB
bool ModbusAckFunc(TWrRegItem *Item) {
//printf("ModbusAckFunc, st=%d\r\n",Item->Result);

	if (Item->Fun == fnRdReg)
		InitMsg(&MdbRpl, HOST_ID, msgRdMdbReg);
	else
		InitMsg(&MdbRpl, HOST_ID, msgWrMdbReg);
	MdbRpl.Ack = true;

	MdbRpl.Dt.DW[2] = MdbVal[0];
	MdbRpl.Dt.DW[3] = (word) Item->Result;
	MdbRpl.Len = 8;
	return (DataStream->SendStdMsg(&MdbRpl) == stOK);
}

//------------------------------------------------------
// Obs³uga komend CAN
//------------------------------------------------------

dword LastPcAliveTick;
volatile bool noAnswPcAlive;

static int ReplyMyMsg(TCanUsrMsg *Rpl, TCanUsrMsg *Msg) {
	int Cnt;
	byte state, nr;
	byte w;
	word st;
	TVer Ver;

	if (Msg->Ack)
		return (0);
	if (!(Msg->AckReq))
		return (0);

	Cnt = 1;
	switch (Msg->MsgID) {
	case msgGetServices:
		InitAnsw(Rpl, Msg);
		Rpl->Len = 2;
		Rpl->Dt.DB[0] = srvHOST;
		Rpl->Dt.DB[1] = DevCfg.R.HDLiniaType;  // typ linii: 0-z Falownikami, 1-bez falowników 2-linia ciê¿arowa MAHA
		break;
	case msgRdMdbReg:
		printf("msgRdMdbReg\r\n");
		MdbDoneFlag = false;
		MdbDevFun = msgRdMdbReg;
		MdbDevID = Msg->Dt.DW[0];
		MdbAdr = Msg->Dt.DW[1];
		//printf("ReadReg, DevID=%u, MdbAdr=%u\r\n",MdbDevID,MdbAdr);
		ModbusMaster->PushBufRdReg(&ModbusAckFunc, 0, 0/*Delay*/, MdbDevID, MdbAdr, MdbVal);
		Cnt = 0;
		break;
	case msgWrMdbReg:
		MdbDevFun = msgWrMdbReg;
		MdbDevID = Msg->Dt.DW[0];
		MdbAdr = Msg->Dt.DW[1];
		MdbVal[0] = Msg->Dt.DW[2];
		//printf("WriteReg, DevID=%u, MdbAdr,Val=%u,%u\r\n",MdbDevID,MdbAdr,MdbVal[0]);
		ModbusMaster->PushBufWrReg(&ModbusAckFunc, 0, 0/*Delay*/, MdbDevID, MdbAdr, MdbVal[0]);
		Cnt = 0;
		InitAnsw(&MdbRpl, Msg);
		break;
	case msgHostSterFalownik:
		printf("msgFalownik\r\n");
		SterFalownik(Msg);
		Cnt = 0;
		break;
	case msgHostSetOut:  //sterowanie przekaŸnikami
		state = Msg->Dt.DB[0];
		nr = Msg->Dt.DB[1];
		printf("%u: msgHostSetOut nr=%u  state=%u\r\n", gettickcount(), nr, state);
		state = OnOffOutputs(nr, state);
		InitAnsw(Rpl, Msg);
		Rpl->Dt.DB[0] = state;
		Rpl->Dt.DB[1] = nr;
		Rpl->Len = 2;
		break;
	case msgHostSterBus:  //sterowanie zasilanie magistrali CAN
		state = Msg->Dt.DB[0];
		printf("msgHostSterBus state=%u\r\n", state);
		switch (state) {
		case 0:
			TurnBusPower(false);
			break;
		case 1:
			TurnBusPower(true);
			break;
		}
		InitAnsw(Rpl, Msg);
		Rpl->Dt.DB[0] = GetBusPower();
		Rpl->Len = 1;
		break;
	case msgHostLedOut:  //sterowanie lampkami na KIOSKU
		nr = Msg->Dt.DB[1];
		w = ReadLamps();
		switch (Msg->Dt.DB[0]) {
		case 0:
			w &= ~(1 << nr);
			break;
		case 1:
			w |= 1 << nr;
			break;
		}
		SetLamps(w);
		InitAnsw(Rpl, Msg);
		Rpl->Dt.DB[1] = Msg->Dt.DB[1];
		Rpl->Dt.DB[0] = ((w & (1 << nr)) != 0);
		Rpl->Len = 2;
		break;
	case msgHostBuzzer:  // Host sterowanie BUZZEREM
		Buzzer(50);
		printf("Buzzer\r\n");
		Cnt = 0;
		break;
	case msgPilotCfgMode: // w³¹czenie trybu konfiguracji pilotów
		InitAnsw(Rpl, Msg);
		if (Msg->SubMsg == 0) {
			PilotSetMode(Msg->Dt.DB[0]);
			Rpl->Dt.DB[0] = GetPilotCfgMode();
			Rpl->Len = 1;
		}
		break;
	case msgPilotSpecMsg:
		if (Msg->SubMsg == 1) {
			printf("PC->PltSrv: %02X %02X %02X %02X %02X %02X\r\n", Msg->Dt.DB[0], Msg->Dt.DB[1], Msg->Dt.DB[2], Msg->Dt.DB[3], Msg->Dt.DB[4], Msg->Dt.DB[5]);
			//wait(1000);
			StartPilotSend(Msg->Dt.DB);
			Cnt = 0;  // odpowiedŸ póŸniej - jak przyjdzie z pilota
		}
		break;

		//ZigBee
	case msgZigBeeBrodcast:
		ZigBeeDev->doScan();
		Cnt = 0;  // odpowiedŸ póŸniej - po sekundzie
		break;
	case msgZigBeeOnOffMeasure:
		st = ZigBeeDev->doOnOffDeviceType(Msg->Dt.DB[0], Msg->Dt.DB[1], Msg->Dt.DB[2]);
		InitAnsw(Rpl, Msg);
		Rpl->Dt.DB[0] = Msg->Dt.DB[0];  //DevNr
		Rpl->Dt.DB[1] = (Msg->Dt.DB[1] != 0) && (st == 0);
		Rpl->Dt.DB[2] = -st;            //status
		Rpl->Len = 2;
		break;
	case msgZigBeeGetParams:
		Cnt = ZigBeeDev->CanSendParams(Rpl, Msg);
		if (Cnt < 0) {
			InitAnsw(Rpl, Msg);
			Rpl->Dt.DB[0] = 255;  //niedopuszczalna wartoœæ DevNr
			Rpl->Len = 1;
			Cnt = 1;
		}
		break;
	case msgZigBeeKalibr:
		if (Msg->Dt.DB[1] < 100) {
			// uruchomienie kalibracji
			ZigBeeDev->doStartKalibr(Msg->Dt.DB[0], Msg->Dt.DB[1], Msg->Dt.DF[1], true);
		} else {
			// ustawienie parametrów
			switch (Msg->Dt.DB[1] - 100) {
			case 0:
				ZigBeeDev->doSetDevDumping(Msg->Dt.DB[0], Msg->Dt.DB[2]);
				break;
			}
		}
		Cnt = 0;  // odpowiedŸ póŸniej - po wykonaniu kalibracji, lub TimeOut
		break;
	case msgZigBeeSoftVer:
		if (ZigBeeDev->GetSoftVer(Msg->Dt.DB[0], &Ver)) {
			InitAnsw(Rpl, Msg);
			Rpl->Dt.DB[0] = Msg->Dt.DB[0];  //DevNr
			Rpl->Dt.DW[2] = Ver.Ver;
			Rpl->Dt.DW[3] = Ver.Rev;
			Rpl->Len = 8;
			Rpl++;
			InitAnsw(Rpl, Msg);
			Rpl->SubMsg = 1;
			Rpl->Dt.DB[0] = Msg->Dt.DB[0];  //DevNr
			Rpl->Dt.DC[1] = PackTime(&(Ver.Tm));
			Rpl->Len = 8;
			Cnt = 2;
		} else {
			InitAnsw(Rpl, Msg);
			Rpl->Dt.DB[0] = 255;  //niedopuszczalna wartoœæ DevNr
			Rpl->Len = 1;
		}
		break;
	case msgZigBeeGetStatus:
		st = ZigBeeDev->doRdStatus(Msg->Dt.DB[0]);
		if (st != stOK) {
			InitAnsw(Rpl, Msg);
			Rpl->Dt.DB[0] = Msg->Dt.DB[0];  //DevType
			Rpl->Dt.DB[1] = -st;            //status
			Rpl->Len = 2;
		} else
			Cnt = 0;  // odpowiedŸ póŸniej - po odczytaniu
		break;
	case msgPcAlive:
		AwPcOutTickUSB = AwPcOutTick = gettickcount();
		UsbReConnectCnt = 0;
		if (!noAnswPcAlive) {
			InitAnsw(Rpl, Msg);
		} else {
			Cnt = 0;  // bez odpowiedzi
		}
		if (DevCfg.R.UsbTickShow)
			printf("<%u> ", AwPcOutTick - LastPcAliveTick);
		LastPcAliveTick = AwPcOutTick;
		break;
	case msgProgStartStop:
		IsConnectingToPC = Msg->Dt.DB[0];
		printf("msgProgStartStop=%u\r\n", IsConnectingToPC);
		InitAnsw(Rpl, Msg);
		break;
	case msgRdKeyLog:
		KeyLog->ProceedMsg(Msg);
		break;
	case msgProtocolVer:
		printf("msgSetProtocolVer=%u\r\n", Msg->Dt.DB[0]);
		InitAnsw(Rpl, Msg);
		Rpl->Dt.DB[1] = DataStream->setUsbProtocolVer(Msg->Dt.DB[0]);
		Rpl->Dt.DB[0] = DataStream->getProtocolVer();
		Rpl->Len = 2;
		break;
	default:
		Cnt = 0;
		break;
	}
	return (Cnt);
}

//funkcja wywo³ywana z DataStream

int GlProceedMsg(TCanUsrMsg *replayBuf, TCanUsrMsg *Msg) {

	int n = ReplyStdMsg(replayBuf, Msg);
	if (n == 0)
		n = ReplyMyMsg(replayBuf, Msg);

	if (Msg->MsgID == msgSynchMiliSek) {
		ZigBeeDev->doSynchTime();
	}
	return n;
}

void StartPomiarFunc(bool MotocyklMode) {
	FMotocyklMode = MotocyklMode;
}

byte ReadOuts() {
	const Pin *aPin;
	int cnt;

	GetPLSInfo(&aPin, &cnt);

	byte mask = 0x01;
	byte w = 0;
	for (int i = 0; i < cnt; i++) {
		if (PIO_Get(aPin))
			w |= mask;
		aPin++;
		mask <<= 1;
	}
	return w;
}
__NO_INIT byte OutputShadow;
dword CopyToOutputsTick;
dword doAfterEnginesTick;

typedef struct {
	dword LastSpeedTick;
	dword tickSterOut;
	dword tickSterDelay;
	byte delayNr;
	bool state;
} TOutTm;

TOutTm outTmLewy;
TOutTm outTmPrawy;

void SetOutputsHd(byte v) {
	const Pin *aPin;
	int cnt;

	OutputShadow = v;
	GetPLSInfo(&aPin, &cnt);

	byte mask = 0x01;
	for (int i = 0; i < cnt; i++) {
		PIO_Out(aPin, v & mask);
		aPin++;
		mask <<= 1;
	}
}

void SetOutputs(byte v) {
	SetOutputsHd(v);
}

byte setBit(byte w, byte bitNr, byte state) {
	switch (state) {
	case 1:
		w |= (1 << bitNr);
		break;
	case 0:
		w &= ~(1 << bitNr);
		break;
	}
	return w;
}

// state = 	0 - wy³¹cz
//         	1 - za³¹cz
//			2 - tylko pobierz stan
bool OnOffOutputs(byte nr, byte state) {

	bool DoSter = true;
	if ((DevCfg.R.HDLiniaType == ltOSOBOWA || DevCfg.R.HDLiniaType == ltCIEZAROWA_MAHA) && DevCfg.R.AwariaCzNajazdu && state != 0) {
		if (FMotocyklMode) {
			switch (nr) {
			case strHAMPRAWY_PRZOD:
			case strHAMPRAWY_TYL:
				DoSter = false;
				break;
			case strHAMLEWY_PRZOD:
			case strHAMLEWY_TYL:
				if (IsBelkiUp())
					DoSter = false;
				break;
			}
		} else {
			if (IsBelkiUp() && ((nr == strHAMLEWY_PRZOD) || (nr == strHAMLEWY_TYL) || (nr == strHAMPRAWY_PRZOD) || (nr == strHAMPRAWY_TYL))) {
				DoSter = false;
			}
		}

	}
	if (DoSter && ((state == 0) || (state == 1))) {
		if (DevCfg.R.HDLiniaType != ltCIEZAROWA_MAHA) {
			OutputShadow = setBit(OutputShadow, nr, state);
			CopyToOutputsTick = gettickcount();
		} else {
			int dt;

			switch (nr) {
			case strHAMLEWY_PREDKOSC:
				if ((OutputShadow & ((1 << strHAMLEWY_PRZOD) | (1 << strHAMLEWY_TYL))) == 0) {
					OutputShadow = setBit(OutputShadow, strHAMLEWY_PREDKOSC, state);
					CopyToOutputsTick = gettickcount();
					outTmLewy.LastSpeedTick = gettickcount();
				}
				break;
			case strHAMPRAWY_PREDKOSC:
				if ((OutputShadow & ((1 << strHAMPRAWY_PRZOD) | (1 << strHAMPRAWY_TYL))) == 0) {
					OutputShadow = setBit(OutputShadow, strHAMPRAWY_PREDKOSC, state);
					CopyToOutputsTick = gettickcount();
					outTmPrawy.LastSpeedTick = gettickcount();
				}
				break;
			case strHAMLEWY_PRZOD:
			case strHAMLEWY_TYL:
				dt = 250 - (gettickcount() - outTmLewy.LastSpeedTick);
				if (dt > 50) {
					outTmLewy.tickSterOut = gettickcount();
					outTmLewy.tickSterDelay = dt;
					outTmLewy.delayNr = nr;
					outTmLewy.state = state;
					printf("%u: LewyOrder dl=%u\r\n", outTmLewy.tickSterOut, outTmLewy.tickSterDelay);
				} else {
					OutputShadow = setBit(OutputShadow, nr, state);
					CopyToOutputsTick = gettickcount();
				}
				return state;
			case strHAMPRAWY_PRZOD:
			case strHAMPRAWY_TYL:
				dt = 250 - (gettickcount() - outTmPrawy.LastSpeedTick);
				if (dt > 50) {
					outTmPrawy.tickSterOut = gettickcount();
					outTmPrawy.tickSterDelay = dt;
					outTmPrawy.delayNr = nr;
					outTmPrawy.state = state;
					printf("%u: PrawyOrder dl=%u\r\n", outTmPrawy.tickSterOut, outTmPrawy.tickSterDelay);
				} else {
					OutputShadow = setBit(OutputShadow, nr, state);
					CopyToOutputsTick = gettickcount();
				}
				return state;
			case strAMORTYZ_LEWY:
			case strAMORTYZ_PRAWY:
				OutputShadow = setBit(OutputShadow, nr, state);
				CopyToOutputsTick = gettickcount();
				break;

			}
		}
	}

	return ((OutputShadow & (1 << nr)) != 0);
}

void tickOnOffOutputs() {
	if (CopyToOutputsTick) {
		//opóŸnienie 50ms sterowania wyjœciamu
		if (gettickcount() - CopyToOutputsTick > 50) {
			CopyToOutputsTick = 0;
			SetOutputs(OutputShadow);
			doAfterEnginesTick = gettickcount();
		}
	}

	// opóŸnienie sterowania przekaŸnikami po prze³aczenu prêdkosci - strona Lewa
	if (outTmLewy.tickSterOut != 0) {
		if (gettickcount() - outTmLewy.tickSterOut > outTmLewy.tickSterDelay) {
			outTmLewy.tickSterOut = 0;
			OutputShadow = setBit(OutputShadow, outTmLewy.delayNr, outTmLewy.state);
			SetOutputs(OutputShadow);
			doAfterEnginesTick = gettickcount();
			printf("%u: LewyOut Out=%02X\r\n", gettickcount(), OutputShadow);
		}
	}

	// opóŸnienie sterowania przekaŸnikami po prze³aczenu prêdkosci - strona Prawa
	if (outTmPrawy.tickSterOut != 0) {
		if (gettickcount() - outTmPrawy.tickSterOut > outTmPrawy.tickSterDelay) {
			outTmPrawy.tickSterOut = 0;
			OutputShadow = setBit(OutputShadow, outTmPrawy.delayNr, outTmPrawy.state);
			SetOutputs(OutputShadow);
			doAfterEnginesTick = gettickcount();
			printf("%u: PrawyOut Out=%02X\r\n", gettickcount(), OutputShadow);
		}
	}

	if (doAfterEnginesTick != 0) {
		if (gettickcount() - doAfterEnginesTick > 250) {
			Rfm12b->DoAfterEngines();
			ZigBeeDev->DoAfterEngines();
			doAfterEnginesTick = 0;
		}
	}

}

void AwariaOff(byte Reason) {
	TCanUsrMsg Msg;
	bool doOff;

	switch (Reason) {
	case awMODBUS_NOWORK:
		if (DevCfg.R.OffFalByModbus == TRUE_SIGN) {
			doOff = true;
		} else {
			doOff = false;
		}
		break;
	default:
		doOff = true;
		break;
	}
	if (doOff) {
		SetOutputs(0);
	}
	printf("%s: doOff=%u\r\n", __func__, doOff);
	InitMsg(&Msg, HOST_ID, msgAwariaOff);
	Msg.Dt.DB[0] = Reason;
	Msg.Dt.DB[1] = doOff;
	Msg.Len = 2;
	DataStream->SendStdMsg(&Msg);
}

byte ReadLamps() {
	byte w = 0;
	const Pin *pin = GetLampsPin();

	if (pin != NULL) {
		if (PIO_Get(&pin[0]))
			w |= 0x01;
		if (PIO_Get(&pin[1]))
			w |= 0x02;
	}
	return (w);
}

void SetLamps(byte v) {
	const Pin *pin = GetLampsPin();

	if (pin != NULL) {
		PIO_Out(&pin[0], v & 0x01);
		PIO_Out(&pin[1], v & 0x02);
	}
}

void SetError(int err) {
	if (FErrorNr == errOk) {
		FErrorNr = err;
	}
}

//-----------------------------------------------------------------------------
// Synchronizacja z 50Hz
//-----------------------------------------------------------------------------
#define S50_TIMER             AT91C_BASE_TC0
#define S50_TIMER_ID          AT91C_ID_TC0

const Pin *synch50Pin;
int synch50cntUP;
int synch50cntDN;
bool synch50State;
dword RelayDelayTick; //przeliczona nastawa DevCfg.R.RelayDelayTime na mikrosekundy

dword getMicroSek() {
	dword piir;
	dword T1, T2;

	do {
		T1 = gettickcount();
		piir = PIT_GetPIIR();
		T2 = gettickcount();
	} while (T1 != T2);

	dword piv = PIT_GetMode() & 0xfffff;
	dword cpiv = piir & 0xfffff;

	dword us = (cpiv * 1000) / piv;

	us += (T1 % 1000) * 1000;

	return (us);
}

//-----------------------------------------------------------------------------
// EverySekProc
//-----------------------------------------------------------------------------

void SendSynch50Msg() {
//wys³anie message
	TCanUsrMsg Msg;

	InitMsg(&Msg, HOST_ID, msgSynch50Notify);
	Msg.Dt.DB[0] = synch50State;
	Msg.Len = 1;
	SendStreamMsg(&Msg);
}

void EverySekProc() {
// komunikaty CAN
	static int StdMsgCntMem;
	static int IrqMsgCntMem;

	StdMsgCntPerSek = StdMsgCnt - StdMsgCntMem;
	IrqMsgCntPerSek = IrqMsgCnt - IrqMsgCntMem;
	StdMsgCntMem = StdMsgCnt;
	IrqMsgCntMem = IrqMsgCnt;
}

word ReadInputs() {
	static word m;
	static byte b;
	static dword TT = 0;

	if (NIR.HdwVer == HDW6) {
		if (gettickcount() - TT > 500) {
			b = 0;
			if (Pcf8574->ReadInputs(&b) == stOK) {
				TT = gettickcount();
				b = (~b);
			}
		}
		m = b;
		if (PIO_Get(&pinsProgBlk[0]) == 0)
			m |= 0x100;
		return m;
	} else if (NIR.HdwVer == HDW9) {
		return 0;
	} else
		return ReadInputsHDW2_5();
}

//-----------------------------------------------------------------------------
// Shell
//-----------------------------------------------------------------------------
static byte MenuNr = 'M';

CSTR TakStr = "TAK";
CSTR NieStr = "NIE";

CSTR TakNieStr(bool q) {
	if (q)
		return (TakStr);
	else
		return (NieStr);
}

static void ShowStatus() {
	printf("CanID=%u\r\n", MyID);
	printf("MotocyklMode=%u\r\n", FMotocyklMode);
	printf("Falowniki: Left=%u, Right=%u\r\n", FalownikRun[fal_LEFT], FalownikRun[fal_RIGHT]);
	printf("ErrorNr=%u\r\n", FErrorNr);
	printf("UsbProtocolVer=%u\r\n", DataStream->getProtocolVer());
	printf("£acze Eth=%u\r\n", TSysDataStrmClass::GetCmmchannel());

	printf("Odebrane z CAN\r\n");
	printf("  StdMsgCnt=%u, (%u/sek)\r\n", StdMsgCnt, StdMsgCntPerSek);
	printf("  IrqMsgCnt=%u, (%u/sek)\r\n", IrqMsgCnt, IrqMsgCntPerSek);
	printf("Odebrane z PC\r\n");
	printf("  StdMsgCnt=%u\r\n", DataStream->StdFrameCnt);
	printf("  IrqMsgCnt=%u\r\n", DataStream->IrqFrameCnt);
	printf("Wys³ane do PC\r\n");
	printf("  StdMsgCnt=%u\r\n", DataStream->SndStdFrameCnt);
	printf("  IrqMsgCnt=%u\r\n", DataStream->SndIrqFrameCnt);
	ModbusMaster->ShowStatus();
}

void shHeap() {
	const THeapInfo *info = SysGetHeapInfo();

	dword ptr = info->start;
	for (int i = 0; i < (int) info->cnt; i++) {
		THeapHeader *head = (THeapHeader*) ptr;
		int sz = head->size - sizeof(THeapHeader);
		ptr -= head->size;
		head = (THeapHeader*) ptr;
		printf("%2u.[%11s] A=0x%06x S=%d\r\n", i, head->name, (dword) (ptr + sizeof(THeapHeader)), sz);
		wait(20);
	}
	printf("Info=0x%06x  Start = 0x%06x\r\n", (dword) info, info->start);
	dword n = info->start - info->ptr;
	printf("Used=%d (0x%06x)\r\n", n, n);
	n = info->ptr - info->end;
	printf("Free=%d (0x%06x)\r\n", n, n);
}

static void ShowCfg() {
	switch (DevCfg.R.HDLiniaType) {
	case ltCIEZAROWA:
		printf("Linia ciê¿arowa\r\n");
		break;
	case ltOSOBOWA:
		printf("Linia osobowa\r\n");
		break;
	case ltCIEZAROWA_MAHA:
		printf("Linia ciê¿arowa (MAHA)\r\n");
		break;
	default:
		printf("Typ linii : %u (nieznany)\r\n", DevCfg.R.HDLiniaType);
		break;
	};
	printf("Typ falownika           :%u\r\n", DevCfg.R.FalownikType);
	printf("Kana³ pilota radiowego  :%u\r\n", DevCfg.R.ChannelNr);
	printf("Kana³ ZigBee            :%u\r\n", DevCfg.R.ZigBeeChannel);
	printf("Tumienie nad.ZigBee     :%u dB\r\n", DevCfg.R.ZigBeeDumping);
	printf("Falownik Freq1          :%f[Hz]\r\n", DevCfg.R.FalFreqSpeed1);
	printf("Falownik Freq2          :%f[Hz]\r\n", DevCfg.R.FalFreqSpeed2);
	printf("Falownik Wspomaganie    :%f[Hz]\r\n", DevCfg.R.FalFreqExitSupport);
	printf("Awaria klawiszem pilota :%s\r\n", TakNieStr(DevCfg.R.AwariaKey));
	printf("Awaria zjazd z rolek    :%s, %f[sek]\r\n", TakNieStr(DevCfg.R.AwariaCzNajazdu), DevCfg.R.AwarCzNajazduTime);
	printf("Awaria po³¹czenie PC    :%s, %f[sek]\r\n", TakNieStr(DevCfg.R.AwariaPcOut), DevCfg.R.AwarPcOutTime);
	printf("USB Reconnect           :%s, %f[sek]\r\n", TakNieStr(DevCfg.R.UsbReconnect), DevCfg.R.UsbReconnectTime);
	printf("FalOffByModbus          :%s\r\n", TakNieStr(DevCfg.R.OffFalByModbus == TRUE_SIGN));
	printf("useDhcp:%u\r\n", DevCfg.R.ipCfg.useDhcp);
	printf("IP     :%s\r\n", IpToStr(NULL, DevCfg.R.ipCfg.IP));
	printf("Mask   :%s\r\n", IpToStr(NULL, DevCfg.R.ipCfg.Mask));
	printf("Gate   :%s\r\n", IpToStr(NULL, DevCfg.R.ipCfg.GateWay));

}

volatile byte gbad_val;
extern "C" void doAbort() {
	printf("ABORT\r\n");
	wait(1000);
	volatile byte *pt = (volatile byte*) (0x10300000);
	gbad_val = *pt;
}

static void MainMenu(char Key) {
	char buf[40];
	word w;
	int st;

	switch (Key) {
	case 'z':
		MenuNr = 'Z';
		break;
	case 'g':
		MenuNr = 'G';
		break;
	case 'e':
		MenuNr = 'E';
		break;
	case 'R':
		SysReset();
		break;
	case 'W':
		printf("TestWatchDog'a\r\n");
		for (;;)
			;
		break;
	case 's':
		ShowStatus();
		break;
	case 'c':
		ShowCfg();
		break;
	case 'C':
		printf("Clear CFG\r\n");
		ClearDevCfgData();
		break;
	case 'l':
		printf("Wyzerowane\r\n");
		StdMsgCnt = 0;
		IrqMsgCnt = 0;
		DataStream->StdFrameCnt = 0;
		DataStream->IrqFrameCnt = 0;
		DataStream->SndStdFrameCnt = 0;
		DataStream->SndIrqFrameCnt = 0;
		break;
	case '1':
	case '2':
	case '3':
	case '4':
	case '5':
	case '6':
		w = ReadOuts();
		w ^= (0x01 << (Key - '1'));
		SetOutputs(w);
		printf("Outs = %s\r\n", BinStr(buf, w, 6));
		break;
	case 'i':
		w = ReadInputs();
		printf("Inputs=%s\r\n", BinStr(buf, w, 9));
		break;
	case '+':
		ZigBeeDev->SetDumping(ZigBeeDev->Dumping() + 1);
		printf("T³umienie nadajnika ZigBee : %u dB\r\n", ZigBeeDev->Dumping());
		break;
	case '-':
		ZigBeeDev->SetDumping(ZigBeeDev->Dumping() - 1);
		printf("T³umienie nadajnika ZigBee : %u dB\r\n", ZigBeeDev->Dumping());
		break;
	case 'r':
		PilotSetMode(true);
		printf("Pilot w trybie konfiguracji / pilot serwisowy\r\n");
		break;
	case 'm':
		PilotSetMode(false);
		printf("Pilot w trybie normalnym\r\n");
		break;
	case 'U':
		printf("USB - zalaczone\r\n");
		TUsbClass::SetHdConnectState(true);
		break;
	case 'Y':
		printf("USB - wylaczone\r\n");
		TUsbClass::SetHdConnectState(false);
		break;
	case 'B':
		DevCfg.R.UsbReconnect = !DevCfg.R.UsbReconnect;
		wait(250);
		WritePcDevCfgData();
		printf("USB Reconnect :%s\r\n", TakNieStr(DevCfg.R.UsbReconnect));
		break;
	case 'Q':
		noAnswPcAlive = !noAnswPcAlive;
		printf("Blokuj odpowiedzi :%u\r\n", noAnswPcAlive);
		break;
	case 'S':
		DevCfg.R.UsbTickShow = !DevCfg.R.UsbTickShow;
		wait(250);
		WritePcDevCfgData();
		printf("USB ShowPcTick :%s\r\n", TakNieStr(DevCfg.R.UsbTickShow));
		SendErrNotifyMsg1(ntfChgShowpcTick, DevCfg.R.UsbTickShow);
		break;
	case 'T':
		LM75Dev->ReadTemp();
		printf("Temp=%.1f\r\n", LM75Dev->Temper);
		break;
	case '8':
		if (Pcf8574 != NULL) {
			st = Pcf8574->SetOutputs(0);
			printf("Set PcfOUTS=0x00, st=%d\r\n", st);
		}
		break;
	case '9':
		if (Pcf8574 != NULL) {
			st = Pcf8574->SetOutputs(0xff);
			printf("Set PcfOUTS=0xff, st=%d\r\n", st);
		}
		break;
	case 'h':
		shHeap();
		break;
	case 'x':
		doAbort();
		break;

	default:
	case 13:
		printf("\n\n----MENU------\r\n");
		printf("z - >> ZigBeeMenu\r\n");
		printf("g - >> LogMenu\r\n");
		printf("e - >> EthMenu\r\n");
		printf("R - reboot\r\n");
		printf("W - Test WatchDog\r\n");
		printf("s - status\r\n");
		printf("1,2,3,4,5,6 - przekaŸniki\r\n");
		printf("i - Czytaj wejœcia\r\n");
		printf("c - pokaz konfiguracje urz¹dzenia\r\n");
		printf("C - zeruj konfiguracje\r\n");
		printf("m - obs³uga pilota w trybie normalnym\r\n");
		printf("r - obs³uga pilota w trybie konfiguracji\r\n");
		printf("l - zeruj liczniki\r\n");
		printf("U - zalacz USB\r\n");
		printf("Y - wylacz USB\r\n");
		printf("+/- - zmieñ t³uminienie nadajnika w czujniku\r\n");
		printf("B - On/OFF Blokada USB reconnect\r\n");
		printf("S - On/OFF show USB PcTick\r\n");
		printf("Q - Blokuj odpowiedz na msgPcAlive (watchDog PC)\r\n");
		printf("T - Temperatura\r\n");
		printf("8 - Pcf outputs = 0\r\n");
		printf("9 - Pcf outputs = 1\r\n");
		printf("h - pokaz pamiec\r\n");
		printf("x - ABORT\r\n");
		break;
	}

}

void Shell(char key) {
	printf("%c\r\n", key);
	switch (MenuNr) {
	case 'Z':
		if (ZigBeeDev->Shell(key))
			MenuNr = 'M';
		break;
	case 'G':
		if (KeyLog->Shell(key))
			MenuNr = 'M';
		break;
	case 'E':
		if (Ethernet->Shell(key))
			MenuNr = 'M';
		break;
	case 'M':
	default:
		MainMenu(key);
		break;
	}
	printf(">");
}

//-----------------------------------------------------------------------------
// UdpSocket
//-----------------------------------------------------------------------------
class TermUdp: public UdpSocket {
protected:
	virtual void onDataRecived(dword recIp, word recPort, const byte *Buf, word len);
public:
	TermUdp();
	bool active() {
		return (dstPort != 0);
	}
};
TermUdp::TermUdp() :
		UdpSocket::UdpSocket(0x100, 0x100) {
	SET_OWN_NAME("TermUdp");
	open(8041);
	dstPort = 0;
	dstIp = 0;
}

void TermUdp::onDataRecived(dword recIp, word recPort, const byte *Buf, word len) {
	this->dstIp = recIp;
	this->dstPort = recPort;

	char buf[30];
	std::printf("Udp:(%s) %s:%u\r\n", Buf, IpToStr(buf, recIp), recPort);
}

//-----------------------------------------------------------------------------
// Main
//-----------------------------------------------------------------------------

void CheckSysCfg() {
	static TSysCfg ASysCfg;

	if (SysCfg.R.DevTyp != MY_DEV_TYP || SysCfg.R.DevTypVer != NIR.HdwVer) {
		ASysCfg = SysCfg;
		ASysCfg.R.DevTyp = MY_DEV_TYP;
		ASysCfg.R.DevTypVer = NIR.HdwVer;
		strcpy(ASysCfg.R.Name, "Host");
		ASysCfg.R.DebugCons = 1;
		ASysCfg.R.CanID = 1;
		WriteSysCfgData(&ASysCfg);
	}
}

void CheckLocal() {
	static word LastInputs;
	word Inp;
	TCanUsrMsg Msg;

	Inp = ReadInputs();
	if (Inp != LastInputs) {
		LastInputs = Inp;
		InitMsg(&Msg, HOST_ID, msgHostKeyState);
		Msg.Dt.DW[0] = Inp;
		Msg.Len = 2;
		DataStream->SendStdMsg(&Msg);
	}

}

void ZeroDeviceState(void) {

}

// Dodatkowa informacja o konfiguracji urz¹dzenia
// nr= [0..3]
byte GetDevInfoSpecData(byte nr) {
	switch (nr) {
	case 0:
		return (DevCfg.R.HDLiniaType);
	}
	return (0);
}

void SendDeviceState(void) {
	TCanUsrMsg Msg;
	byte w;
	int i;

// stan przekaŸników
	w = ReadOuts();
	for (i = 0; i < 6; i++) {
		InitMsg(&Msg, HOST_ID, msgHostSetOut);
		Msg.Dt.DB[0] = ((w & (0x01 << i)) != 0);
		Msg.Dt.DB[1] = i;
		Msg.Len = 2;
		DataStream->SendStdMsg(&Msg);
	}

// stan Lampek na kiosku
	w = ReadLamps();
	for (i = 0; i < 2; i++) {
		InitMsg(&Msg, HOST_ID, msgHostLedOut);
		Msg.Dt.DB[0] = ((w & (0x01 << i)) != 0);
		Msg.Dt.DB[1] = i;
		Msg.Len = 2;
		DataStream->SendStdMsg(&Msg);
	}

// stan zasilania magistrali CAN
	InitMsg(&Msg, HOST_ID, msgHostSterBus);
	Msg.Dt.DB[0] = GetBusPower();
	Msg.Len = 1;
	DataStream->SendStdMsg(&Msg);

// stan klawiszy na kiosku
	InitMsg(&Msg, HOST_ID, msgHostKeyState);
	Msg.Dt.DW[0] = ReadInputs();
	Msg.Len = 2;
	DataStream->SendStdMsg(&Msg);

// stan DIP-SWITCH'a
	InitMsg(&Msg, HOST_ID, msgHostDipSwitch);
	Msg.Dt.DW[0] = ReadJumpers();
	Msg.Len = 2;
	DataStream->SendStdMsg(&Msg);

// stan pilota
	InitMsg(&Msg, HOST_ID, msgPilotCfgMode);
	Msg.Dt.DB[0] = GetPilotCfgMode();
	Msg.Len = 1;
	DataStream->SendStdMsg(&Msg);

	InitMsg(&Msg, HOST_ID, msgMyConfig);
	Msg.Len = 8;
	Msg.SubMsg = 1;
	Msg.Dt.DB[0] = TSysDataStrmClass::GetCmmchannel();
	Msg.Dt.DB[1] = DataStream->getProtocolVer();
	Msg.Dt.DB[2] = DevCfg.R.ipCfg.useDhcp;
	Msg.Dt.DC[1] = DevCfg.R.ipCfg.IP;

	InitMsg(&Msg, HOST_ID, msgMyConfig);
	Msg.Len = 8;
	Msg.SubMsg = 2;
	Msg.Dt.DC[0] = DevCfg.R.ipCfg.Mask;
	Msg.Dt.DC[1] = DevCfg.R.ipCfg.GateWay;
	DataStream->SendStdMsg(&Msg);

//stan synch50
	SendSynch50Msg();
}

int MainLoopCnt;
int tmp = 1;
int stPcf;

char* FTermBuf;

static void LedFunc(void) {
	static int LedPhase = 0;

	if (LedPhase & 0x01) {
		LED1_ON;       //SetLed(1,true);
		if (LedPhase < 2 * FErrorNr) {
			LED2_ON;       //SetLed(2,true);
		}
	} else {
		LED1_OFF;       //SetLed(1,false);
		LED2_OFF;       //SetLed(2,false);
	}
	if (++LedPhase >= (2 * FErrorNr) + 4) {
		LedPhase = 0;
	}
}

byte getLm75Adr() {
	switch (NIR.HdwVer) {
	case HDW9:
		return (LM75_HDW9_ADR);
	case HDW6:
		return (LM75_HDW6_ADR);
	case HDW5:
		return (LM75_HDW5_ADR);
	}
	return (LM75_HDW2_ADR);
}

extern "C" void tickMainSys() {
	LoopSign = 0x300;
	SysTick();
	LoopSign = 0x301;
	DataStream->tick();
	LoopSign = 0x303;
	ModbusMaster->tick();
	LoopSign = 0x304;
	if (Ethernet != NULL)
		Ethernet->tick();
	LoopSign = 0x305;
}

extern byte _data_end;

const MAC MacAdress_zero = {
	0x1C,
	0x6F,
	0x65,
	0x52,
	0xFC,
	0xDA };
MAC MacAdress;

int LoopCnt = 0;

int main(void) {
	word SM[12];

	SM[0] = LoopSign;
	SM[1] = Loop2Sign;
	SM[2] = 0;
	SM[3] = Start1Sign;
	SM[4] = Start2Sign;
	SM[5] = 0;
	SM[6] = Irq1Sign;
	SM[7] = Irq2Sign;
	SM[8] = Irq3Sign;

	SM[9] = NIR.SysAbortSign & 0xffff;
	SM[10] = NIR.SysAbortRegPC >> 16;
	SM[11] = NIR.SysAbortRegPC & 0xffff;

	if (!NIR.HotStart) {
		LoopSign = 0;
		Loop2Sign = 0;
		Start1Sign = 0;
		Start2Sign = 0;
		Irq1Sign = 0;
		Irq2Sign = 0;
		Irq3Sign = 0;
	}

	LoopSign = 0x100;
	InitCPPclass();
	LoopSign = 0x101;
	PIO_InitializeInterrupts();
	InitHAL();
	LoopSign = 0x102;
	InitHardware();
	SysSetHeapEnd((dword) &_data_end);
	SysRegTimerHandler(TimerIrq);
	LoopSign = 0x103;
	OutputShadow = 0x00;

	FTermBuf = (char*) malloc_nm(1024, "TermBuf");
	SysTermRegisterBuf(FTermBuf, 1024);
	LoopSign = 0x104;

	CheckSysCfg();
	LoopSign = 0x105;

	if (!InitDevCfgData()) {
		SetError(errNoDevCfg);
	}
	LoopSign = 0x106;

	ModbusMaster = new TModbusMaster(1);
	LoopSign = 0x107;
	ModbusMaster->Init(9600, true);
	LoopSign = 0x108;
	Welcome("HOST");
	LoopSign = 0x109;

	KeyLog = new TKeyLog();
	LoopSign = 0x10A;

	IIcBus = new TIIcBus(AT91C_BASE_TWI);
	LM75Dev = new TLM75Dev(IIcBus, getLm75Adr());
	if (NIR.HdwVer == HDW6) {
		Pcf8574 = new TPcf8574(IIcBus, 0x40);
	}

	MyID = SysCfg.R.CanID;
	AwariaInit();
	LoopSign = 0x10C;

	CanStdMsg = new TCanMsgClass(false);
	CanStdMsg->Init();
	LoopSign = 0x10E;

	CanIrqMsg = new TCanMsgClass(true);
	CanIrqMsg->Init();
	LoopSign = 0x10F;

	Rfm12b = new TRfm12b();
	Rfm12b->Init(mdRECIVER, DevCfg.R.ChannelNr);
	LoopSign = 0x110;

	ZigBeeDev = new TZigBeeDevice();
	if (!ZigBeeDev->Init(false, DevCfg.R.ZigBeeChannel + 11, 17, DevCfg.R.ZigBeeDumping)) {
		SetError(errZigBee);
	}
	if (NIR.HdwVer == HDW6) {
		stPcf = Pcf8574->CheckDev();
		if (stPcf != stOK) {
			Pcf8574->SetAdr(0x70);
			stPcf = Pcf8574->CheckDev();
		}
	}

	if (NIR.HdwVer == HDW5 || NIR.HdwVer == HDW6 || NIR.HdwVer == HDW9) {
		bool rmii = false;
		if (NIR.HdwVer == HDW5)
			rmii = true;
		printf("rmii=%u\r\n", rmii);
		LoopSign = 0x121;
		memcpy(MacAdress, MacAdress_zero, sizeof(MacAdress));
		long ns = 100+getNS_as_long();
		MacAdress[5] = ns & 0xff;
		MacAdress[4] = (ns >> 8) & 0xff;
		Ethernet = new TEthernet(BOARD_MCK, &MacAdress, rmii);
		LoopSign = 0x122;
		Ethernet->Init();
	}
	LoopSign = 0x10D;
	DataStream = new TDataStream();
	LoopSign = 0x10E;
	if (Ethernet != NULL) {
		certusSocket = new CertusSocket();
	}

	LoopSign = 0x111;

	AwPcOutTickUSB = gettickcount() + 5000;
	LoopSign = 0x112;

	LED3_OFF;
	LED4_OFF;
	TurnBusPower(true);
	LoopSign = 0x113;

	dword LastTmSendNtf = gettickcount();
	dword TT = LastTmSendNtf;

	LoopSign = 0x114;

	LED1_ON;
	LED2_ON;
	LED3_ON;
	LED4_ON;
	wait(100);
	LED1_OFF;
	LED2_OFF;
	LED3_OFF;
	LED4_OFF;

	SendErrNotifyMsg1(ntfDevStart, 0);
	if (NIR.HotStart) {
		SendInfoMsg(1, SM[0], SM[1], SM[2]);  //LoopSign
		SendInfoMsg(2, SM[3], SM[4], SM[5]);  //StartSign
		SendInfoMsg(3, SM[6], SM[7], SM[8]);  //irq
		SendInfoMsg(4, SM[9], SM[10], SM[11]);  //ABORT
	}

	while (1) {

		tickMainSys();
		AwariaTick();
		CheckLocal();
		LoopSign = 0x205;
		tickOnOffOutputs();

		// wysy³anie danych z magistrali CAN do PC'ta
		TCanUsrMsg UMsg;
		if (CanStdMsg->RdMsg(&UMsg)) {
			StdMsgCnt++;
			ReadMessagesInHost(&UMsg);
			DataStream->SendStdMsg(&UMsg);
		}
		if (CanIrqMsg->RdMsg(&UMsg)) {
			IrqMsgCnt++;
			ReadMessagesInHost(&UMsg);
			DataStream->SendIrqMsg(&UMsg);
		}
		LoopSign = 0x206;

		if (gettickcount() - TT > 250) {
			TT = gettickcount();
			MainLoopCnt++;
			LedFunc();
		}
		LoopSign = 0x208;

		PilotTick();
		LoopSign = 0x209;
		ZigBeeDev->Tick();
		LoopSign = 0x20A;

		if (flag1sek) {
			flag1sek = false;
			LoopCnt++;
			EverySekProc();
		}
		LoopSign = 0x20B;

		if (flag100ms) {
			flag100ms = false;
		}

		char Key;
		if (SysTermGetKey(&Key)) {
			Shell(Key);
		}
		LoopSign = 0x20C;

		ExecSysFlags();
		LoopSign = 0x20D;

		if (NIR.HdwVer == HDW2) {
			if (GetBusPower() != GlBusPowerState) {
				TurnBusPower(GlBusPowerState);
				if (gettickcount() - LastTmSendNtf > 100) {
					SendErrNotifyMsg1(ntfBusPowerErr, GlBusPowerState);
					LastTmSendNtf = gettickcount();
					printf("BusPowerError\r\n");
				}
			}
		}
	}
}

