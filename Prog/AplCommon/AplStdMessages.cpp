#include <string.h>
#include <stdio.h>

#include "AplStdMessages.h"
#include "SysCfg.h"
#include "StrUtils.h"
#include "AplCommon.h"
#include "main.h"
#include "leds.h"

#define DD(w1,w2)  (((w1 & 0xffff)<<16) | (w2 & 0xffff))
dword KalibWindowTick;

void InitMsg(TCanUsrMsg *Msg, byte DevID, byte MsgID) {
	memset(Msg, 0, sizeof(TCanUsrMsg));
	Msg->MsgID = MsgID;
	Msg->DevID = DevID;
}

void InitMsgAck(TCanUsrMsg *Msg, byte DevID, byte MsgID) {
	memset(Msg, 0, sizeof(TCanUsrMsg));
	Msg->MsgID = MsgID;
	Msg->DevID = DevID;
	Msg->Ack = true;
}

void InitAnsw(TCanUsrMsg *Rpl, TCanUsrMsg *Que) {
	memset(Rpl, 0, sizeof(TCanUsrMsg));
	Rpl->DevID = Que->DevID;
	Rpl->MsgID = Que->MsgID;
	Rpl->Ack = true;
}

/*
 typedef struct {
 bool Brodcast;
 bool Ack;
 bool AckReq;
 byte DevID;
 byte MsgID;
 byte SubMsg;  //4 bits
 byte Len;     //3 bits
 union {
 dword DC[2];
 word  DW[4];
 word  DB[8];
 }Dt;
 }TCanUsrMsg;
 */

bool DoLedAnsw = 1;

int ReplyStdMsg(TCanUsrMsg *Rpl, TCanUsrMsg *Msg) {
	TVer Ver;
	int Cnt;

	if (Msg->Ack)
		return (0);
	if (!(Msg->AckReq))
		return (0);

	Cnt = 1;
	switch (Msg->MsgID) {
	case msgDevId:          // Scan
		printf("get msgDevId\r\n");
		InitAnsw(Rpl, Msg);
		Rpl->Dt.DW[0] = SysCfg.R.DevTypVer;
		Rpl->Dt.DW[1] = SysCfg.R.DevTyp;
		Rpl->Dt.DB[4] = GetDevInfoSpecData(0);
		Rpl->Dt.DB[5] = GetDevInfoSpecData(1);
		Rpl->Dt.DB[6] = GetDevInfoSpecData(2);
		Rpl->Dt.DB[7] = GetDevInfoSpecData(3);
		Rpl->Len = 8;
		break;
	case msgZeroState:
		InitAnsw(Rpl, Msg);
		ZeroDeviceState();
		break;
	case msgPomiarStart:
		InitAnsw(Rpl, Msg);
		StartPomiarFunc(Msg->Dt.DB[0]);  //MotocyklMode
		break;
	case msgVer:
		InitAnsw(Rpl, Msg);
		Rpl->Len = 8;
		GetMainSoftVer(&Ver);
		Rpl->Dt.DW[0] = Ver.Rev;
		Rpl->Dt.DW[1] = Ver.Ver;
		Rpl->Dt.DC[1] = PackTime(&(Ver.Tm));
		Rpl++;

		InitAnsw(Rpl, Msg);
		Rpl->SubMsg = 1;
		Rpl->Len = 8;
		GetStartSoftVer(&Ver);
		Rpl->Dt.DW[0] = Ver.Rev;
		Rpl->Dt.DW[1] = Ver.Ver;
		Rpl->Dt.DC[1] = PackTime(&(Ver.Tm));

		Cnt = 2;
		break;

	case msgSynchMiliSek:
		zeromilisek();
		InitAnsw(Rpl, Msg);
		printf("Msg: zeromilisek\r\n");
		break;

	case msgGetName:
		InitAnsw(Rpl, Msg);
		Rpl->Len = 8;
		memcpy(Rpl->Dt.DB, &(SysCfg.R.Name[0]), 8);
		Rpl++;

		InitAnsw(Rpl, Msg);
		Rpl->SubMsg = 1;
		Rpl->Len = 8;
		memcpy(Rpl->Dt.DB, &(SysCfg.R.Name[8]), 8);
		Rpl++;

		InitAnsw(Rpl, Msg);
		Rpl->SubMsg = 2;
		Rpl->Len = 8;
		memcpy(Rpl->Dt.DB, SysCfg.R.NS, 8);
		Rpl++;

		InitAnsw(Rpl, Msg);
		Rpl->SubMsg = 3;
		Rpl->Len = 8;
		Rpl->Dt.DW[0] = SysCfg.R.PilotNr;
		Rpl->Dt.DC[1] = SysCfg.R.KalibrTime;
		Rpl++;

		Cnt = 4;
		break;
	case msgLed:
		switch (Msg->Dt.DB[0]) {
		case 0:
			LED1_OFF;
			break;
		case 1:
			LED1_ON;
			break;
		}
		InitAnsw(Rpl, Msg);
		Rpl->Dt.DB[0] = LED1_RD;
		Rpl->Len = 1;
		break;
	case msgState:
		SendDeviceState();
		InitAnsw(Rpl, Msg);
		Rpl->Len = 1;
		if (LED1_RD)
			Rpl->Dt.DB[0] |= 0x01;
		break;
	case msgWrKalibInfo:
		SaveKalibInfo(Msg->Dt.DC[1], Msg->Dt.DW[1]);
		KalibWindowTick = gettickcount();
		InitAnsw(Rpl, Msg);
		break;
	case msgExecReset:
		printf("Msg: msgExecReset\r\n");
		ResetTm(1000);
		InitAnsw(Rpl, Msg);
		break;

	default:
		Cnt = 0;
		break;
	}
	return (Cnt);
}

void SendErrNotifyMsg(word ErrCode, word var1, int var2) {
	TCanUsrMsg Msg;

	InitMsg(&Msg, HOST_ID, msgErrorNotify);
	Msg.Dt.DW[0] = ErrCode;
	Msg.Dt.DW[1] = var1;
	Msg.Dt.DC[1] = var2;
	Msg.Len = 8;
#ifdef HOST
	SendStreamMsg(&Msg);
#else
	SendStdMessage(&Msg);
#endif
}

void SendErrNotifyMsg1(word ErrCode, word var1) {
	TCanUsrMsg Msg;

	InitMsg(&Msg, HOST_ID, msgErrorNotify);
	Msg.Dt.DW[0] = ErrCode;
	Msg.Dt.DW[1] = var1;
	Msg.Len = 4;
#ifdef HOST
	SendStreamMsg(&Msg);
#else
	SendStdMessage(&Msg);
#endif
}

void SendInfoMsg(word infoNr, word var1, word var2, word var3) {
	TCanUsrMsg Msg;

	InitMsg(&Msg, HOST_ID, msgBusInfo);
	Msg.Dt.DW[0] = infoNr;
	Msg.Dt.DW[1] = var1;
	Msg.Dt.DW[2] = var2;
	Msg.Dt.DW[3] = var3;
	Msg.Len = 8;
#ifdef HOST
	SendStreamMsg(&Msg);
#else
	SendStdMessage(&Msg);
#endif
}
