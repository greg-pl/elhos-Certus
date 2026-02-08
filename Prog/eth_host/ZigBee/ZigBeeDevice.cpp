#include "stdio.h"
#include "string.h"
#include "ZigBeeDevice.h"
#include "gtypes.h"
#include "main.h"
#include "AplStdMessages.h"

#define DEV_PAN_ID  0x0a0a

word rdWord(byte *p) {
	return (p[1] << 8 | p[0]);
}

byte *wrDWord(byte *p, dword w) {
	*p++ = w;
	*p++ = w >> 8;
	*p++ = w >> 16;
	*p++ = w >> 24;
	return (p);
}

byte *wrFloat(byte *p, float f) {
	dword *pw;

	pw = (dword*) (void*) &f;
	return (wrDWord(p, *pw));
}

TZigBeeDevice::TZigBeeDevice() :
		TZigBee::TZigBee() {
	SET_OWN_NAME("TZigBeeDevice");
	FAktivDev = 0;
	FDeviceCnt = 0;
	memset(&DevTab, 0, sizeof(DevTab));
	FScanTick = 0;
	FScanCnt = 0;
	FZigBeeZeroTick = 0;
	FReInitTick = 0;

	mDebug = 0;
}

void TZigBeeDevice::NextDev() {
	if (FDeviceCnt != 0) {
		if (++FAktivDev == FDeviceCnt)
			FAktivDev = 0;
	} else
		FAktivDev = 0;
}

void TZigBeeDevice::PrevDev() {
	if (FDeviceCnt != 0) {
		if (FAktivDev == 0)
			FAktivDev = FDeviceCnt;
		FAktivDev--;
	} else
		FAktivDev = 0;
}

int TZigBeeDevice::FindDev(byte *adr) {
	int n = 0;

	while (n < FDeviceCnt) {
		if (memcmp(adr, DevTab[n].Adr, ADR_LEN) == 0) {
			return n;
		}
		n++;
	}
	return -1;
}

bool TZigBeeDevice::doScan_1() {
	byte buf[1];

	buf[0] = 'E';
	return BroadcastPacket(buf, 1, false);
}

bool TZigBeeDevice::doScan() {
	FAktivDev = 0;
	FDeviceCnt = 0;
	memset(&DevTab, 0, sizeof(DevTab));
	FScanTick = gettickcount();
	FScanCnt = 0;
	return doScan_1();
}

bool TZigBeeDevice::doSynchTime() {
	byte buf[1];

	FZigBeeZeroTick = gettickcount();
	buf[0] = 'T';
	return BroadcastPacket(buf, 1, false);
}

void TZigBeeDevice::MyBuidDataHeader(MAC_TRANS_PARAM *tParam, byte *DstAddr) {
	BuidDataHeader(tParam, DEV_PAN_ID, DstAddr);
}

bool TZigBeeDevice::doStartKalibr(byte DevNr, byte Nr, float Val, bool FromCAN) {
	MAC_TRANS_PARAM tParam;
	byte buf[6];

	if (FromCAN) {
		FCANKalibr.StartTick = gettickcount();
		FCANKalibr.DevNr = DevNr;
		FCANKalibr.PkNr = Nr;
	}

	if (DevNr >= FDeviceCnt)
		return (false);
	MyBuidDataHeader(&tParam, DevTab[DevNr].Adr);

	buf[0] = 'K';
	buf[1] = Nr;
	wrFloat(&buf[2], Val);
	return SendPacket(&tParam, buf, 6);
}

bool TZigBeeDevice::FRdStatus(byte DevNr) {
	MAC_TRANS_PARAM tParam;
	byte buf[2];

	if (DevNr >= FDeviceCnt)
		return (false);
	MyBuidDataHeader(&tParam, DevTab[DevNr].Adr);
	buf[0] = 'S';
	return SendPacket(&tParam, buf, 1);
}

bool TZigBeeDevice::FStartMeasure(byte DevNr, byte TimeInterval) {
	MAC_TRANS_PARAM tParam;
	byte buf[4];

	if (DevNr >= FDeviceCnt)
		return (false);

	DevTab[DevNr].Measuring = true;
	DevTab[DevNr].DataCnt = 0;
	DevTab[DevNr].MeasureTick = gettickcount();
	DevTab[DevNr].DataRecTick = gettickcount();

	DevTab[DevNr].SendErrMsgCnt = 0;

	buf[0] = 'W';
	buf[1] = cmW_ON;
	buf[2] = TimeInterval; // czas pomiêdzy kolejnymi pomiarami w [ms]
	buf[3] = MEAS_IN_FRAME; // ilosc danych w ramce
	MyBuidDataHeader(&tParam, DevTab[DevNr].Adr);
	return SendPacket(&tParam, (byte*) buf, 4);
}

bool TZigBeeDevice::FContMeasure(byte DevNr) {
	MAC_TRANS_PARAM tParam;
	byte buf[2];

	if (DevNr >= FDeviceCnt)
		return (false);
	DevTab[DevNr].MeasureTick = gettickcount();

	buf[0] = 'W';
	buf[1] = cmW_CONT;
	MyBuidDataHeader(&tParam, DevTab[DevNr].Adr);
	return SendPacket(&tParam, (byte*) buf, 2);
}

bool TZigBeeDevice::FStopMeasure(byte DevNr) {

	if (DevNr >= FDeviceCnt)
		return false;
	DevTab[DevNr].Measuring = false;

	byte buf[4];
	buf[0] = 'W';
	buf[1] = cmW_OFF;
	MAC_TRANS_PARAM tParam;
	MyBuidDataHeader(&tParam, DevTab[DevNr].Adr);
	return SendPacket(&tParam, (byte*) buf, 2);
}

int TZigBeeDevice::doSetDevDumping(byte DevNr, byte aDumping) {
	if (DevNr >= FDeviceCnt)
		return stZigDevNoFound;

	MAC_TRANS_PARAM tParam;
	MyBuidDataHeader(&tParam, DevTab[DevNr].Adr);

	byte buf[2];
	buf[0] = 'O';
	buf[1] = aDumping;
	if (!SendPacket(&tParam, buf, 2))
		return stZigBeeBusy;
	return stOK;
}

void TZigBeeDevice::DoAfterEngines() {
	FReInitTick = gettickcount();
}

#define MAX_ZIGBEE_DATA 40

typedef struct {
	byte Cmd;
	byte DevType;
	byte DevVer;
	byte Dumping;                      //^-4
	TVer Ver;                          //^-16
	TKalibrDt KalibrDt;                 //^-32
	byte Name[ZIGBEE_DEV_NAME_SIZE];   //^-64
	TKalibrPt KalibrVBat;               //^-72
	TKalibrPt KalibrV12;                //^-80
	word StartCnt;                     //^-82
	word PowerOnResetCnt;              //^-84
	word ExternalResetCnt;             //^-86
	word BrownOutResetCnt;             //^-88
	word WatchDogResetCnt;             //^-90
	word JtagResetCnt;                 //^-92
}__attribute__ ((packed)) TZigEFrame;

typedef struct {
	byte Cmd;
	byte Status;
	word VBat;
	byte scan_time;
	byte send_count;
	byte dumping;
	word StartCnt;
	word PowerOnResetCnt;
	word ExternalResetCnt;
	word BrownOutResetCnt;
	word WatchDogResetCnt;
	word JtagResetCnt;
	word DBG1;
	word DBG2;
}__attribute__ ((packed)) TZigSFrame;

typedef struct {
	byte Cmd;
	byte Cnt;       // ilosc danych
	byte ScanTime;
	byte SeqNr;     // numer kolejny
	dword Time;      // czas w milisekundach
	word Data[MAX_ZIGBEE_DATA];
}__attribute__ ((packed)) TZigDFrame;

typedef struct {
	byte Cmd;
	byte PkNr;
	TKalibrPt Kalibr;
}__attribute__ ((packed)) TZigKFrame;

void TZigBeeDevice::ProceedMessage() {

	int DevNr = FindDev(rxMessage.SourceAddress);
	//byte *p = rxMessage.Payload;

	if (mDebug >= 2) {
		printf("ZigBee: DevNr=%d ", DevNr);

		if (DevNr < 0)
			printf("Adr0=%u ", rxMessage.SourceAddress[0]);
	}
	if (mDebug >= 3)
		printf("L=%u RSSI=%u LQI=%u ", rxMessage.PayloadSize, rxMessage.PacketRSSI, rxMessage.PacketLQI);

	if (DevNr >= 0) {
		DevTab[DevNr].RSSI_Val = rxMessage.PacketRSSI;
		DevTab[DevNr].LQI_Val = rxMessage.PacketLQI;
		DevTab[DevNr].FrameCnt++;
	}

	switch (rxMessage.Payload[0]) {
	case 'E': { //ramka odpowiedzi na komendê 'Wyszukaj'
		TZigEFrame *pE = (TZigEFrame*) rxMessage.Payload;
		if (DevNr < 0) {
			if (mDebug >= 2)
				printf("AddDev: ");
			if (FDeviceCnt < ZIGBEE_MAX_DEV) {
				DevNr = FDeviceCnt;
				memcpy(DevTab[DevNr].Adr, rxMessage.SourceAddress, ADR_LEN);
				DevTab[DevNr].ZD.DevType = pE->DevType;
				DevTab[DevNr].ZD.DevVer = pE->DevVer;
				DevTab[DevNr].ZD.Ver = pE->Ver;
				DevTab[DevNr].ZD.KalibrDt = pE->KalibrDt;
				DevTab[DevNr].ZD.KalibrVBat = pE->KalibrVBat;
				DevTab[DevNr].ZD.KalibrV12 = pE->KalibrV12;
				memcpy(DevTab[DevNr].ZD.Name, &pE->Name, ZIGBEE_DEV_NAME_SIZE);
				DevTab[DevNr].RSSI_Val = rxMessage.PacketRSSI;
				DevTab[DevNr].LQI_Val = rxMessage.PacketLQI;
				DevTab[DevNr].FrameCnt = 0;
				DevTab[DevNr].ZD.Dumping = pE->Dumping;
				DevTab[DevNr].ZD.StartCnt = pE->StartCnt;
				DevTab[DevNr].ZD.RstCnt.PowerOn = pE->PowerOnResetCnt;
				DevTab[DevNr].ZD.RstCnt.External = pE->ExternalResetCnt;
				DevTab[DevNr].ZD.RstCnt.BrownOut = pE->BrownOutResetCnt;
				DevTab[DevNr].ZD.RstCnt.WatchDog = pE->WatchDogResetCnt;
				DevTab[DevNr].ZD.RstCnt.Jtag = pE->JtagResetCnt;
				FunLiczWspolR(&DevTab[DevNr].ZD.KalibrDt, &DevTab[DevNr].wsp);
				if (mDebug >= 2)
					printf("DevNr=%u, Adr=%u", DevNr, DevTab[DevNr].Adr[0]);
				FDeviceCnt++;
			} else {
				if (mDebug >= 2)
					printf("Za du¿o urz¹dzeñ na ZigBee");
			}
		} else {
			if (mDebug >= 2)
				printf("Juz jest");
		}
		if (DevNr >= 0)
			SendInfoToHost(DevNr);
	}
		break;
	case 'D': {  //ramka danych
		TZigDFrame *pZ = (TZigDFrame*) rxMessage.Payload;
		if (DevNr >= 0) {
			DevTab[DevNr].DataRecTick = gettickcount();
			DevTab[DevNr].DataSeqNr++;
			if (DevTab[DevNr].DataSeqNr != pZ->SeqNr) {
				if (mDebug >= 2)
					printf("Dane, DataErr=%u reqSeqNr=%u recSeqNr=%u ", DevTab[DevNr].DataErrCnt, pZ->SeqNr, DevTab[DevNr].DataSeqNr);
				DevTab[DevNr].DataSeqNr = pZ->SeqNr;
				DevTab[DevNr].DataErrCnt++;
			}
			DevTab[DevNr].DataCnt += pZ->Cnt;
			if (DevTab[DevNr].Measuring) {
				SendDataToHost(DevNr, rxMessage.Payload);
			}
			if (mDebug >= 3) {
				printf("Dane: Cnt=%u, SeqNr=%u Time=%u ", pZ->Cnt, pZ->SeqNr, pZ->Time);
				if (mDebug >= 4)
					for (byte i = 0; i < pZ->Cnt; i++) {
						printf("\r\n%2u. V=%u", i, pZ->Data[i]);
					}
			}
		}
	}
		break;
	case 'S': {  //ramka statusu
		TZigSFrame *pS = (TZigSFrame*) rxMessage.Payload;

		if (mDebug >= 2)
			printf("Status: S=%2X, VBat=%.3f Scantime=%u SendCnt=%u Dumping=%udB StartCnt=%u", pS->Status, pS->VBat / 1000.0, pS->scan_time,
					pS->send_count, pS->dumping, pS->StartCnt);

		if (DevNr >= 0) {
			DevTab[DevNr].ZD.DevStatus = pS->Status;
			DevTab[DevNr].ZD.Dumping = pS->dumping;
			DevTab[DevNr].ZD.StartCnt = pS->StartCnt;
			DevTab[DevNr].ZD.RstCnt.PowerOn = pS->PowerOnResetCnt;
			DevTab[DevNr].ZD.RstCnt.External = pS->ExternalResetCnt;
			DevTab[DevNr].ZD.RstCnt.BrownOut = pS->BrownOutResetCnt;
			DevTab[DevNr].ZD.RstCnt.WatchDog = pS->WatchDogResetCnt;
			DevTab[DevNr].ZD.RstCnt.Jtag = pS->JtagResetCnt;
			DevTab[DevNr].ZD.DBG1 = pS->DBG1;
			DevTab[DevNr].ZD.DBG2 = pS->DBG2;

			SendStatusToHost(DevNr, rxMessage.Payload);

		}
	}
		break;
	case 'T': //odpowiedŸ na ramke synchronizacji czasu
		if (mDebug >= 1)
			printf("TimeAck");
		break;
	case 'O': //odpowiedŸ na ramke ustawiaj¹ca t³umienie
		if (mDebug >= 2)
			printf("SetTlumAck: RSSI=%u,LQI=%u", DevTab[DevNr].RSSI_Val, DevTab[DevNr].LQI_Val);
		DevTab[DevNr].ZD.Dumping = rxMessage.Payload[1];
		SendInfoToHostDumping(DevNr);
		break;

	case 'K': { // potwierdzenie kalibracji
		TZigKFrame* pK = (TZigKFrame*) rxMessage.Payload;
		if (mDebug >= 2) {
			printf("KalibrAck: PkNr=%u, Val=%.3f InpVal=%.1f", pK->PkNr, pK->Kalibr.Val, pK->Kalibr.InpVal);
		}
		SendKalibrToHost(DevNr, rxMessage.Payload);
	}
		break;
	default:
		if (mDebug >= 2)
			printf("CMD=%u", rxMessage.Payload[0]);
		break;
	}
	if (mDebug >= 2)
		printf("\r\n");

}

void TZigBeeDevice::Tick() {
	TCanUsrMsg Msg;

	if (FScanTick) {
		if (FScanCnt < 3) {
			if (gettickcount() - FScanTick > (dword) ((1 + FScanCnt) * 200)) {
				FScanCnt++;
				doScan_1();
			}
		}

		if (gettickcount() - FScanTick > 1000) {
			FScanTick = 0;
			doSynchTime();  // synchronizacja czasu po Scan

			InitMsg(&Msg, HOST_ID, msgZigBeeBrodcast);
			Msg.Ack = true;
			Msg.Dt.DB[0] = FDeviceCnt;
			Msg.Len = 1;
			SendStreamMsg(&Msg);
		}
	}

	for (byte i = 0; i < FDeviceCnt; i++) {
		if (DevTab[i].StatusTick) {
			if (gettickcount() - DevTab[i].StatusTick > 1000) {
				DevTab[i].StatusTick = 0;

				InitMsg(&Msg, HOST_ID, msgZigBeeGetStatus);
				Msg.Ack = true;
				Msg.Dt.DB[0] = i;
				Msg.Dt.DB[1] = stZigDevNoReplay;
				Msg.Len = 2;
				SendStreamMsg(&Msg);
			}
		}
		if (DevTab[i].Measuring) {
			if (gettickcount() - DevTab[i].MeasureTick > TIME_MESURE_CONT) {
				FContMeasure(i);
			}
			if (gettickcount() - DevTab[i].DataRecTick > TIME_NODATA) {
				DevTab[i].DataRecTick = gettickcount();
				if (DevTab[i].SendErrMsgCnt < MAX_ERR_MSG) {
					DevTab[i].SendErrMsgCnt++;
					SendErrNotifyMsg(ntfZigBeeNoData, i, DevTab[i].SendErrMsgCnt);
				}
			}
		}
	}

	if (MessageAvailable()) {
		ProceedMessage();
		DiscardMessage();
	}

	// TimeOut dla kalibracji wywo³anej przez CAN
	if (FCANKalibr.StartTick) {
		if (gettickcount() - FCANKalibr.StartTick > 5000) { // 5 sekund na wykonanie kalibracji
			FCANKalibr.StartTick = 0;
			InitMsg(&Msg, HOST_ID, msgZigBeeKalibr);
			Msg.Ack = true;
			Msg.Dt.DB[0] = FCANKalibr.DevNr;
			Msg.Dt.DB[1] = FCANKalibr.PkNr;
			Msg.Dt.DB[2] = -stZigDevNoReplay;
			Msg.Len = 3;
			SendStreamMsg(&Msg);
		}
	}
	if (FReInitTick != 0) {
		if (gettickcount() - FReInitTick > 5) {
			FReInitTick = 0;
			Init(); // inicjaalizacja ZigBee po prze³¹czniu silników
			printf("ZigBeeInit\r\n");
		}
	}

}

void TZigBeeDevice::SendDataToHost(byte DevNr, byte *Data) {

	TZigDFrame *pZ = (TZigDFrame*) Data;

	TCanUsrMsg Msg;
	InitMsg(&Msg, HOST_ID, msgZigBeeData);
	Msg.Dt.DB[0] = DevNr;
	Msg.Dt.DB[1] = pZ->ScanTime;
	Msg.Dt.DB[2] = pZ->SeqNr;
	Msg.Dt.DB[3] = DevTab[DevNr].DataErrCnt;
	Msg.Dt.DC[1] = pZ->Time;
	Msg.Len = 8;
	SendStreamMsg(&Msg);

	for (int i = 0; i < (2 * MEAS_IN_FRAME / 8); i++) {
		InitMsg(&Msg, HOST_ID, msgZigBeeData);
		Msg.SubMsg = 1 + i;
		memcpy(Msg.Dt.DB, &(pZ->Data[4 * i]), 8);
		Msg.Len = 8;
		SendStreamMsg(&Msg);
	}
}

void TZigBeeDevice::SendKalibrToHost(byte DevNr, byte *Data) {
	TCanUsrMsg Msg;
	TZigKFrame *pK;

	pK = (TZigKFrame*) Data;
	if (FCANKalibr.StartTick) {
		FCANKalibr.StartTick = 0;

		InitMsg(&Msg, HOST_ID, msgZigBeeKalibr);
		Msg.Ack = true;
		Msg.Dt.DB[0] = DevNr;
		Msg.Dt.DB[1] = pK->PkNr;
		Msg.Dt.DB[2] = stOK;
		Msg.Dt.DF[1] = pK->Kalibr.InpVal;
		Msg.Len = 8;
		SendStreamMsg(&Msg);
	}
}

void TZigBeeDevice::SendStatusToHost(byte DevNr, byte *Data) {
	TCanUsrMsg Msg;
	TZigSFrame *pS;

	pS = (TZigSFrame*) Data;
	InitMsg(&Msg, HOST_ID, msgZigBeeGetStatus);
	Msg.Ack = true;
	Msg.Dt.DB[0] = DevNr;
	Msg.Dt.DB[1] = stOK;
	Msg.Dt.DB[2] = pS->Status;
	Msg.Dt.DB[3] = DevTab[DevNr].ZD.Dumping;
	Msg.Dt.DF[1] = pS->VBat / 1000.0;
	Msg.Len = 8;
	SendStreamMsg(&Msg);

	InitMsg(&Msg, HOST_ID, msgZigBeeGetStatus);
	Msg.SubMsg = 1;
	Msg.Dt.DB[0] = DevNr;
	Msg.Dt.DB[1] = DevTab[DevNr].RSSI_Val;
	Msg.Dt.DB[2] = DevTab[DevNr].LQI_Val;
	Msg.Dt.DB[3] = DevTab[DevNr].FrameCnt & 0xff;
	Msg.Dt.DW[2] = DevTab[DevNr].ZD.DBG1;
	Msg.Dt.DW[3] = DevTab[DevNr].ZD.DBG2;
	Msg.Len = 8;
	SendStreamMsg(&Msg);

	InitMsg(&Msg, HOST_ID, msgZigBeeGetStatus);
	Msg.SubMsg = 2;
	Msg.Dt.DB[0] = DevNr;
	Msg.Dt.DB[1] = 0;
	Msg.Dt.DW[1] = DevTab[DevNr].ZD.StartCnt;
	Msg.Dt.DW[2] = DevTab[DevNr].ZD.RstCnt.PowerOn;
	Msg.Dt.DW[3] = DevTab[DevNr].ZD.RstCnt.External;
	Msg.Len = 8;
	SendStreamMsg(&Msg);

	InitMsg(&Msg, HOST_ID, msgZigBeeGetStatus);
	Msg.SubMsg = 3;
	Msg.Dt.DB[0] = DevNr;
	Msg.Dt.DB[1] = 0;
	Msg.Dt.DW[1] = DevTab[DevNr].ZD.RstCnt.BrownOut;
	Msg.Dt.DW[2] = DevTab[DevNr].ZD.RstCnt.WatchDog;
	Msg.Dt.DW[3] = DevTab[DevNr].ZD.RstCnt.Jtag;
	Msg.Len = 8;
	SendStreamMsg(&Msg);
}

void TZigBeeDevice::SendInfoToHostDumping(byte DevNr) {
	TCanUsrMsg Msg;

	InitMsg(&Msg, HOST_ID, msgZigBeeDevInfo);
	Msg.SubMsg = 5;
	Msg.Dt.DB[0] = DevNr;
	Msg.Dt.DB[1] = DevTab[DevNr].ZD.Dumping;
	Msg.Dt.DW[1] = DevTab[DevNr].ZD.StartCnt;
	Msg.Dt.DW[2] = DevTab[DevNr].ZD.RstCnt.PowerOn;
	Msg.Dt.DW[3] = DevTab[DevNr].ZD.RstCnt.External;
	Msg.Len = 8;
	SendStreamMsg(&Msg);
}

void TZigBeeDevice::SendInfoToHost(byte DevNr) {
	TCanUsrMsg Msg;
	int i;

	InitMsg(&Msg, HOST_ID, msgZigBeeDevInfo);
	Msg.Dt.DB[0] = DevNr;
	Msg.Dt.DB[1] = DevTab[DevNr].ZD.DevType;
	Msg.Dt.DB[2] = DevTab[DevNr].ZD.DevVer;
	Msg.Dt.DB[3] = DevTab[DevNr].Adr[0];
	Msg.Dt.DF[1] = 0;
	Msg.Len = 4;
	SendStreamMsg(&Msg);

	for (i = 0; i < 4; i++) {
		InitMsg(&Msg, HOST_ID, msgZigBeeDevInfo);
		Msg.SubMsg = 1 + i;  // 1,2,3,4
		memcpy(Msg.Dt.DB, &DevTab[DevNr].ZD.Name[8 * i], 8);
		Msg.Len = 8;
		SendStreamMsg(&Msg);
	}
	SendInfoToHostDumping(DevNr);

	InitMsg(&Msg, HOST_ID, msgZigBeeDevInfo);
	Msg.SubMsg = 6;
	Msg.Dt.DB[0] = DevNr;
	Msg.Dt.DB[1] = 0;
	Msg.Dt.DW[1] = DevTab[DevNr].ZD.RstCnt.BrownOut;
	Msg.Dt.DW[2] = DevTab[DevNr].ZD.RstCnt.WatchDog;
	Msg.Dt.DW[3] = DevTab[DevNr].ZD.RstCnt.Jtag;
	Msg.Len = 8;
	SendStreamMsg(&Msg);
}

bool TZigBeeDevice::GetSoftVer(byte DevNr, TVer *Ver) {
	if (DevNr >= FDeviceCnt)
		return (false);
	*Ver = DevTab[DevNr].ZD.Ver;
	return (true);
}

int TZigBeeDevice::CanSendParams(TCanUsrMsg *Rpl, TCanUsrMsg *Msg) {
	byte DevNr;

	DevNr = Msg->Dt.DB[0];  //DevNr
	if (DevNr < FDeviceCnt) {
		InitAnsw(Rpl, Msg);
		Rpl->Dt.DB[0] = DevNr;
		Rpl->Dt.DF[1] = DevTab[DevNr].wsp.a;
		Rpl->Len = 8;
		Rpl++;
		InitAnsw(Rpl, Msg);
		Rpl->SubMsg = 1;
		Rpl->Dt.DB[0] = DevNr;
		Rpl->Dt.DF[1] = DevTab[DevNr].wsp.b;
		Rpl->Len = 8;
		Rpl++;
		InitAnsw(Rpl, Msg);
		Rpl->SubMsg = 2;
		Rpl->Dt.DF[0] = DevTab[DevNr].ZD.KalibrDt.P0.InpVal;
		Rpl->Dt.DF[1] = DevTab[DevNr].ZD.KalibrDt.P0.Val;
		Rpl->Len = 8;
		Rpl++;
		InitAnsw(Rpl, Msg);
		Rpl->SubMsg = 3;
		Rpl->Dt.DF[0] = DevTab[DevNr].ZD.KalibrDt.P1.InpVal;
		Rpl->Dt.DF[1] = DevTab[DevNr].ZD.KalibrDt.P1.Val;
		Rpl->Len = 8;
		Rpl++;
		InitAnsw(Rpl, Msg);
		Rpl->SubMsg = 4;
		Rpl->Dt.DF[0] = DevTab[DevNr].ZD.KalibrVBat.InpVal;
		Rpl->Dt.DF[1] = DevTab[DevNr].ZD.KalibrVBat.Val;
		Rpl->Len = 8;
		Rpl++;
		InitAnsw(Rpl, Msg);
		Rpl->SubMsg = 5;
		Rpl->Dt.DF[0] = DevTab[DevNr].ZD.KalibrV12.InpVal;
		Rpl->Dt.DF[1] = DevTab[DevNr].ZD.KalibrV12.Val;
		Rpl->Len = 8;
		Rpl++;
		return (6);
	} else
		return (-1);
}

int TZigBeeDevice::doOnOffDeviceType(byte DevNr, byte OnOff, byte TimeInterval) {

	if (DevNr >= FDeviceCnt)
		return stZigDevNoFound;

	int st = stOK;
	switch (OnOff) {
	case 0:
		if (!FStopMeasure(DevNr))
			st = stZigBeeBusy;
		break;
	case 1:
		if (!FContMeasure(DevNr))
			st = stZigBeeBusy;
		break;
	case 2:
		if (!FStartMeasure(DevNr, TimeInterval))
			st = stZigBeeBusy;
		break;
	}
	return st;
}

int TZigBeeDevice::doRdStatus(byte DevNr) {
	if (DevNr >= FDeviceCnt)
		return stZigDevNoFound;
	if (!FRdStatus(DevNr))
		return stZigBeeBusy;
	return stOK;
}

void ShowKalibPoint(const char *Name, TKalibrPt *pt) {
	printf("   %s: Val=%7.3f   InpVal=%.1f (%.1f%%)\r\n", Name, pt->Val, pt->InpVal, 100.0 * pt->InpVal / 1024.0);
}

byte MRF24ShortMem[MRF24_SHORT_MEM_SIZE];
byte MRF24LongMem[MRF24_LONG_MEM_SIZE];

bool TZigBeeDevice::Shell(char Key) {

	switch (Key) {
	case 27:
		return true;
	case 'g':
		if (++mDebug >= 5)
			mDebug = 0;

		printf("Debug=%u\r\n", mDebug);
		break;
	case '>':
		NextDev();
		printf("CurrDev=%u\r\n", AktivDev());
		break;
	case '<':
		PrevDev();
		printf("CurrDev=%u\r\n", AktivDev());
		break;
	case 'b':
		doScan();
		break;
	case 't':
		doSynchTime();
		break;
	case 's':
		FRdStatus(AktivDev());
		break;
	case 'u':
		FStartMeasure(AktivDev(), TIME_INTERVAL);
		break;
	case 'z':
		FStopMeasure(AktivDev());
		break;
	case 'U':
		printf("Uruchomienie pomiaru w %u czujników\r\n",FDeviceCnt);
		for (int i = 0; i < FDeviceCnt; i++) {
			FStartMeasure(i, TIME_INTERVAL);
		}
		break;
	case 'Z':
		printf("Zatrzymanie pomiaru w %u czujników\r\n",FDeviceCnt);
		for (int i = 0; i < FDeviceCnt; i++) {
			FStopMeasure(i);
		}
		break;
	case 'l':
		for (int i = 0; i < FDeviceCnt; i++) {
			printf("%u. Typ=%u Ver=%u Adr[0]=%u Name=[%s]\r\n", i, DevTab[i].ZD.DevType, DevTab[i].ZD.DevVer, DevTab[i].Adr[0], DevTab[i].ZD.Name);
			char buf[40];
			DtTmToStr(buf, &DevTab[i].ZD.Ver.Tm);
			printf("   Ver. %u.%03u, %s\r\n", DevTab[i].ZD.Ver.Ver, DevTab[i].ZD.Ver.Rev, buf);
			printf("   Tlumienie=%udB Devstatus=0x%02X\r\n", DevTab[i].ZD.Dumping, DevTab[i].ZD.DevStatus);
			printf("   StartCnt=%u (PWR=%u EXT=%u BOR=%u WDG=%u JTG=%u DBG1=%04X DBG2=%04X)\r\n", DevTab[i].ZD.StartCnt, //
					DevTab[i].ZD.RstCnt.PowerOn, //
					DevTab[i].ZD.RstCnt.External, //
					DevTab[i].ZD.RstCnt.BrownOut, //
					DevTab[i].ZD.RstCnt.WatchDog, //
					DevTab[i].ZD.RstCnt.Jtag, //
					DevTab[i].ZD.DBG1, //
					DevTab[i].ZD.DBG2);

			ShowKalibPoint("P0", &DevTab[i].ZD.KalibrDt.P0);
			ShowKalibPoint("P1", &DevTab[i].ZD.KalibrDt.P1);
			printf("   wsp_a=%.4f wsp_b=%4f\r\n", DevTab[i].wsp.a, DevTab[i].wsp.b);
			ShowKalibPoint("VBat", &DevTab[i].ZD.KalibrVBat);
			ShowKalibPoint("V12", &DevTab[i].ZD.KalibrV12);
			waitAndTickSys(200);
		}
		break;
	case 'k':
		for (int i = 0; i < FDeviceCnt; i++) {
			printf("%u. frameCnt=%u ErrCnt=%u SeqNr=%u DataCnt=%u \r\n", i, DevTab[i].FrameCnt, //
					DevTab[i].DataErrCnt, //
					DevTab[i].DataSeqNr, //
					DevTab[i].DataCnt //
					);
		}
		break;
	case 'I':
		printf("Init\r\n");
		Init();
		break;
	case 'R':
		printf("ZigBee reset\r\n");
		ResetPulse();
		break;
	case 'c':
		printf("Claer counters\r\n");
		for (int i = 0; i < FDeviceCnt; i++) {
			DevTab[i].FrameCnt = 0;
			DevTab[i].DataCnt = 0;
			DevTab[i].DataErrCnt = 0;
		}
		break;
	case '0':
		doStartKalibr(AktivDev(), 0, 10, false);
		break;
	case '1':
		doStartKalibr(AktivDev(), 1, 1000, false);
		break;
	case '+': {
		int tl = DevTab[AktivDev()].ZD.Dumping;
		if (tl < MAX_DUMPING) {
			doSetDevDumping(AktivDev(), tl + 1);
			printf("DevNr=%u T³umienie=%udB\r\n", AktivDev(), tl + 1);
		} else
			printf("DevNr=%u MaxT³umienie\r\n", AktivDev());
	}
		break;
	case '-': {
		int tl = DevTab[AktivDev()].ZD.Dumping;
		if (tl > 0) {
			doSetDevDumping(AktivDev(), tl - 1);
			printf("DevNr=%u T³umienie=%udB\r\n", AktivDev(), tl - 1);
		} else
			printf("DevNr=%u brak t³umienia\r\n", AktivDev());
	}
		break;
	case 'd':
		RdShortMem(MRF24ShortMem);
		RdLongMem(MRF24LongMem);

		dumpBytes((dword) 0x00, MRF24ShortMem, MRF24_SHORT_MEM_SIZE);
		dumpBytes((dword) 0x0200, MRF24LongMem, MRF24_LONG_MEM_SIZE);
		break;
	case 'e':
		printf("WrCSMACR(0x13)\r\n");
		WrCSMACR(0x13);
		break;
	case 'o':
		printf("WrCSMACR(0x11)\r\n");
		WrCSMACR(0x11);
		break;

	default:
	case 13:
		printf("\n\n----ZigBee MENU-----\r\n");
		printf("Devnr=%u\r\n", AktivDev());
		printf("Esc - powrót\r\n");
		printf("g - zmieñ Debug\r\n");
		printf("I - Init\r\n");
		printf("R - Reset\r\n");
		printf("c - Clear counters\r\n");
		printf("> - nastêpna czujaka\r\n");
		printf("< - poprzednia czujaka\r\n");
		printf("l - poka¿ tablicê urz¹dzeñ\r\n");
		printf("k - poka¿ tablicê urz¹dzeñ 2\r\n");
		printf("b - brodcast, wyszukaj\r\n");
		printf("t - brodcast, synchronizacja czasu\r\n");
		printf("s - odczyt statusu\r\n");
		printf("u - uruchom pomiar\r\n");
		printf("z - zatrzymaj pomiar\r\n");
		printf("U - uruchom pomiar dla wszystkich\r\n");
		printf("Z - zatrzymaj pomiar dla wszystkich\r\n");
		printf("0 - start kalibracji P0 (val = 10)\r\n");
		printf("1 - start kalibracji P1 (val = 1000)\r\n");
		printf("+/- - zmieñ t³uminienie nadajnika w czujniku\r\n");
		printf("d - Dump Rfm24 Mem (0x%08X)\r\n", (dword) MRF24ShortMem);
		printf("e - CSMACR Error\r\n");
		printf("o - CSMACR Ok\r\n");

		break;
	}
	return false;
}

