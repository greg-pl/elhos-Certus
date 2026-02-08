#include "string.h"
#include "stdio.h"

#include "rfm12b.h"
#include "main.h"
#include "leds.h"
#include "ErrorsDef.h"
#include "SysCall.h"
#include "SysCfg.h"
#include "pio.h"
#include "pio_it_us.h"
#include "SysCallBoot.h"
#include "AplCommon.h"
#include "AplStdMessages.h"

static const Pin pins2RADIO[] = {
		PINS2_RADIO
};
static const Pin pins5RADIO[] = {
		PINS5_RADIO
};
static const Pin pins6RADIO[] = {
		PINS6_RADIO
};

TRfm12b *Rfm12bVec;

bool radioIRQ(int Phase, const Pin *, void *Arg) {
	Rfm12bVec->Irq();
	return (true);
}

TRfm12b::TRfm12b() {
	SET_OWN_NAME("TRfm12b");
	switch (NIR.HdwVer) {
	case HDW9:
	case HDW6:
		Fpins = pins6RADIO;
		PIO_Configure(pins6RADIO, PIO_LISTSIZE(pins6RADIO));
		break;
	case HDW5:
		Fpins = pins5RADIO;
		PIO_Configure(pins5RADIO, PIO_LISTSIZE(pins5RADIO));
		break;
	default:
	case HDW2:
		Fpins = pins2RADIO;
		PIO_Configure(pins2RADIO, PIO_LISTSIZE(pins2RADIO));
		break;
	}

	Rfm12bVec = this;
	PIO_ConfigureIt(&Fpins[pinR_IRQ], radioIRQ, phBEFORE, 0);
	FRecivePtr = 0;
	memset(FRecBuf, 0, sizeof(FRecBuf));
	FSending = false;
	FRadioError = false;
	FNoDataFlag = false;
}

__NO_INIT2 int Rfm12IrqCnt;
__NO_INIT2 int Rfm12SndIrqCnt;
__NO_INIT2 int Rfm12IrqRecCnt;

void TRfm12b::IrqReciver() {
	word st;
	int i;
	byte s;

	if (FRecivePtr >= MSG_LEN || FRecivePtr < 0)
		FRecivePtr = 0;
	if (FRecivePtr == 0) {
		FReciveTm = gettickcount();
	}
	FRecBuf[FRecivePtr++] = Recive(&st);
	if (FRecivePtr == MSG_LEN) {
		s = SUMA_SHIFT;
		for (i = 0; i < MSG_LEN; i++) {
			s += FRecBuf[i];
		}
		if (s == 0) {
			memcpy(RecData, &FRecBuf[1], 6);
			FRecFlag = true;
			LED3_ON;
			FRefreshRegTimer = FTimerLed = gettickcount();
		}
		FIFOReset();
	}
}

void TRfm12b::IrqSender() {
	if (FSendPtr >= 0 && FSendPtr < MSG_LEN_HD) {
		Send(FSendBuf[FSendPtr++]);
		RdStatus();
	} else {
		FSending = false;
		SetPowerMgr_As_Off();
	}
}

void TRfm12b::Irq() {
	dword TT;

	if (!rdIRQ()) {
		if (FWorkMode == mdRECIVER) {
			Rfm12IrqRecCnt++;
			IrqReciver();
		} else {
			Rfm12SndIrqCnt++;
			IrqSender();
		}
		Rfm12IrqCnt++;
	}
	// sprawdzenie czy nie ma zbyt du¿o przerwañ od odbiornika pilota radiowego
	TT = gettickcount();
	if (TT != FLastIrqTick) {
		FIrqCnt = 0;
	}
	FLastIrqTick = TT;
	FIrqCnt++;
	if (FIrqCnt > 10)  // iloœæ przerwañ w ci¹gu 1[ms]
			{
		//zablokowanie przerwañ
		DisableIrq();
		FRadioError = true;
	}
}

void TRfm12b::DisableIrq() {
	PIO_DisableIt(&Fpins[pinR_IRQ]);
}

void TRfm12b::EnableIrq() {
	PIO_EnableIt(&Fpins[pinR_IRQ]);
}

void TRfm12b::setSCK(bool state) {
	PIO_Out(&Fpins[pinR_SCK], state);
	PIO_Out(&Fpins[pinR_SCK], state);
	PIO_Out(&Fpins[pinR_SCK], state);
}

void TRfm12b::setSEL(bool state) {
	PIO_Out(&Fpins[pinR_SEL], state);
}

void TRfm12b::setSDI(bool state) {
	PIO_Out(&Fpins[pinR_SDI], state);
}

void TRfm12b::Reset() {
	PIO_Out(&Fpins[pinR_RST], false);
	wait(4);
	PIO_Out(&Fpins[pinR_RST], true);
	wait(4);
}

bool TRfm12b::rdSDO() {
	return (PIO_GetInput(&Fpins[pinR_SDO]));
}


bool TRfm12b::rdIRQ() {
	return (PIO_GetInput(&Fpins[pinR_IRQ]));
}


word TRfm12b::WrtCmd(word aCmd) {
	byte i;
	word temp;
	word mask;

	setSCK(false);
	setSEL(false);

	temp = 0;
	mask = 0x8000;
	for (i = 0; i < 16; i++) {
		setSDI(aCmd & mask);
		setSCK(true);

		if (rdSDO()) {
			temp |= mask;
		}
		setSCK(false);

		mask >>= 1;
	};
	setSCK(false);
	setSEL(true);
	setSDI(false);
	return (temp);
}

word TRfm12b::RdStatus() {
	return (WrtCmd(0x0000));
}

void TRfm12b::SetCfg(bool enabTX, bool RXfifo, byte Band, byte Load) {
	word Cmd;

	// Band Freq
	// 0    Reserved
	// 1    433[MHz]
	// 2    868[MHz]
	// 3    915[MHz]

	// Load
	// Cp = (8.5 + load*0.5)pF

	Cmd = 0x8000 | ((Band & 0x03) << 4) | (Load & 0x0f);
	if (enabTX)
		Cmd |= 0x80; //Enable TX register
	if (RXfifo)
		Cmd |= 0x40; //Enable RX FIFO buffer
	WrtCmd(Cmd);
}

void TRfm12b::SetPowerMgr(bool rec, bool ebb, bool trans, bool synth, bool osc, bool batery, bool wake_up, bool clkOut) {
	word Cmd;

	Cmd = 0x8200;
	if (rec)
		Cmd |= 0x0080;  //Enable receiver
	if (ebb)
		Cmd |= 0x0040;  //Enable base band block
	if (trans)
		Cmd |= 0x0020;  //Enable transmitter
	if (synth)
		Cmd |= 0x0010;  //Enable synthesizer
	if (osc)
		Cmd |= 0x0008;  //Enable crystal oscillator
	if (batery)
		Cmd |= 0x0004;  //Enable low battery detector
	if (wake_up)
		Cmd |= 0x0002;  //Enable wake-up timer
	if (clkOut)
		Cmd |= 0x0001;  //Disable clock output of CLK pin
	WrtCmd(Cmd);
}

void TRfm12b::SetPowerMgr_As_Sender() {
	//WrtCmd(0x8239); //!er,!ebb,ET,ES,EX,!eb,!ew,DC
	SetPowerMgr(false, false, true, true, true, false, false, true); //!er,!ebb,ET,ES,EX,!eb,!ew,DC
}

void TRfm12b::SetPowerMgr_As_Reciver() {
	//WrtCmd(0x8299); //er,!ebb,ET,ES,EX,!eb,!ew,DC
	SetPowerMgr(true, false, false, true, true, false, false, true); //!er,!ebb,ET,ES,EX,!eb,!ew,DC
}

void TRfm12b::SetPowerMgr_As_Off() {
	SetPowerMgr(false, false, false, false, true, false, false, true); //!er,!ebb,ET,ES,EX,!eb,!ew,DC
}

void TRfm12b::SetFrequency(byte ChannelNr) {
	word Cmd;
	word freq;

	FChannelNr = ChannelNr;
	FRefreshRegTimer = gettickcount();

	freq = 80 + ChannelNr * 40;

	//433band: Fc=430+F*0.0025 MHz
	//868band: Fc=860+F*0.0050 MHz
	//915band: Fc=900+F*0.0075 MHz
	//36<F<3903

	if (freq < 36)
		freq = 36;
	if (freq > 3903)
		freq = 3903;
	Cmd = 0xA000 | (freq & 0xfff);
	WrtCmd(Cmd);
}

void TRfm12b::SetDataRate(bool cs, byte dr) {
	word Cmd;

	//BR=10000000/29/(dr+1)/(1+cs*7)
	Cmd = 0xC600 | (dr & 0x7f);
	if (cs)
		Cmd |= 0x80;
	WrtCmd(Cmd);
}

void TRfm12b::SetReciveCtrl(bool P16, byte BandBendw, byte VDI_Time, byte LNA_Gain, byte DRSSI) {
	word Cmd;

	Cmd = 0x9000;
	if (P16)
		Cmd |= 0x0400;
	Cmd |= ((BandBendw & 0x07) << 5);
	Cmd |= ((VDI_Time & 0x03) << 8);
	Cmd |= ((LNA_Gain & 0x03) << 3);
	Cmd |= (LNA_Gain & 0x07);
	WrtCmd(Cmd);
}

void TRfm12b::SetDataFilter(bool AutoLock, bool ClockRecovery, bool FilterType, byte DQD) {
	word Cmd;

	Cmd = 0xC228 | (DQD & 0x07);
	if (AutoLock)
		Cmd |= 0x80;
	if (ClockRecovery)
		Cmd |= 0x40;
	if (FilterType)
		Cmd |= 0x10;
	WrtCmd(Cmd);
}

void TRfm12b::SetFifoResetMode(byte irqLevel, bool synPat, bool StrCond, bool FifoEnab, bool DisResMode) {
	word Cmd;

	Cmd = 0xCA00 | ((irqLevel & 0x0f) << 4);
	if (synPat)
		Cmd |= 0x0008;
	if (StrCond)
		Cmd |= 0x0004;
	if (FifoEnab)
		Cmd |= 0x0002;
	if (DisResMode)
		Cmd |= 0x0001;
	WrtCmd(Cmd);
}

void TRfm12b::SetSyncPattern(byte pattern) {
	word Cmd;

	Cmd = 0xCE00 | pattern;
	WrtCmd(Cmd);
}

void TRfm12b::SetAFC(byte mode, byte limit, bool st, bool fi, bool oe, bool en) {
	word Cmd;

	Cmd = 0xC400 | ((mode & 0x03) << 6) | ((limit & 0x03) << 4);
	if (st)
		Cmd |= 0x0008;
	if (fi)
		Cmd |= 0x0004;
	if (oe)
		Cmd |= 0x0002;
	if (en)
		Cmd |= 0x0001;
	WrtCmd(Cmd);
}

void TRfm12b::SetTxCfg(bool mp, byte freq_dev, byte power) {
	word Cmd;

	Cmd = 0x9800 | ((freq_dev & 0x0F) << 4) | (power & 0x07);
	if (mp)
		Cmd |= 0x0100;
	WrtCmd(Cmd);
}

void TRfm12b::SetPll(byte CLK, bool ddy, bool ddit, bool bw0) {
	word Cmd;

	Cmd = 0xCC12 | ((CLK & 0x03) << 5);
	if (ddy)
		Cmd |= 0x0008;
	if (ddit)
		Cmd |= 0x0004;
	if (bw0)
		Cmd |= 0x0001;
	WrtCmd(Cmd);
}

//time - czas w milisekundach
#define MAX_WAKEUP_TIME  (32 * 255)
void TRfm12b::SetWakeUpTimer(bool Enable, word time) {
	word Cmd;
	byte r;

	if (time > MAX_WAKEUP_TIME)
		time = MAX_WAKEUP_TIME;
	r = 0;
	while (time > 255) {
		time >>= 1;
		r++;
	}

	Cmd = 0xE000 | ((r & 0x1f) << 8) | (time & 0xff);
	if (Enable)
		Cmd |= 0x0001;
	WrtCmd(Cmd);
}

void TRfm12b::SetDuty(bool Enable, byte duty) {
	word Cmd;

	Cmd = 0xC800 | ((duty & 0x7f) << 1);
	if (Enable)
		Cmd |= 0x0001;
	WrtCmd(Cmd);
}

void TRfm12b::SetBateryClockDiv(byte freq, byte battery) {
	word Cmd;

	Cmd = 0xC000 | ((freq & 0x07) << 5) | (battery & 0x0f);
	WrtCmd(Cmd);
}

// WorkMode=0 - odbiornik
//          1 - nadajnik
void TRfm12b::Init(bool WorkMode, word ChannelNr) {
	FWorkMode = WorkMode;
	FChannelNr = ChannelNr;
	ReInit(true);
	EnableIrq();
}

void TRfm12b::ReInit(bool InsWait) {
	WrtCmd(0x8208);  // w³¹czenie Kwarca
	if (InsWait)
		wait(10);
	//WrtCmd(0x80E7); //EL,EF,868band,12.0pF
	SetCfg(true, true, 2, 7); //EL,EF,866band,12.0pF
	//WrtCmd(0xA640); //frequency select
	SetFrequency(FChannelNr); //868MHz
	//WrtCmd(0xC647); //4.8kbps
	SetDataRate(false, 71);  //4.8kbps
	//WrtCmd(0x94A0); //VDI,FAST,134kHz,0dBm,-103dBm
	SetReciveCtrl(true, 5, 0, 0, 0);  //VDI,FAST,134kHz,0dBm,-103dBm
	//WrtCmd(0xC483); //@PWR,NO RSTRIC,!st,!fi,OE,EN
	SetAFC(2, 0, false, false, true, true); //@PWR,NO RSTRIC,!st,!fi,OE,EN
	//WrtCmd(0x9850); //!mp,90kHz,MAX OUT
	SetTxCfg(false, 5, 0);   //!mp,90kHz,MAX OUT

	if (FWorkMode == mdRECIVER) {
		SetPowerMgr_As_Reciver();
	} else {
		SetPowerMgr_As_Sender();
	}
	//WrtCmd(0xC2AC); //AL,!ml,DIG,DQD4
	SetDataFilter(true, false, false, 4); //AL,!ml,DIG,DQD4
	//WrtCmd(0xCA81); //FIFO8,SYNC,!ff,DR
	SetFifoResetMode(8, false, false, false, true); //FIFO8,SYNC,!ff,DR
	//WrtCmd(0xCED4); //SYNC=2DD4;
	SetSyncPattern(0xD4);   //SYNC=2DD4;
	//WrtCmd(0xCC17); //!OB1,!OB0, LPX,!ddy,DDIT,BW0
	SetPll(0, false, true, true);
	//WrtCmd(0xE000); //NOT USE
	SetWakeUpTimer(false, 0);
	//WrtCmd(0xC800); //NOT USE
	SetDuty(false, 0);
	//WrtCmd(0xC040); //1.66MHz,2.2V
	SetBateryClockDiv(2, 0);  //1.66MHz,2.2V

	if (FWorkMode == mdRECIVER) {
		FIFOReset();
	}
}

void TRfm12b::Send(byte aByte) {
	WrtCmd(0xB800 + aByte);
}

void TRfm12b::SendEx(byte aByte) {
	volatile int i;

	Send(aByte);
	for (i = 0; i < 100; i++) {

	}

	while (rdIRQ())
		;           //wait for TX over
	for (i = 0; i < 100; i++)
		;
}

byte TRfm12b::Recive(word *stat) {
	*stat = RdStatus();
	word w1 = WrtCmd(0xB000);
	return (w1 & 0x00FF);
}

void TRfm12b::FIFOReset() {
	SetFifoResetMode(8, false, false, false, true); //FIFO8,SYNC,!ff,DR
	SetFifoResetMode(8, false, false, true, true); //FIFO8,SYNC,!ff,DR
}

void TRfm12b::SendMsg(const byte *data) {
	byte i;
	byte s;
	TRfRec RfRec;

	RfRec.Sign = FRAME_SIGN;
	memcpy(RfRec.data, data, 6);

	s = SUMA_SHIFT;
	s += RfRec.Sign;
	for (i = 0; i < 6; i++)
		s += RfRec.data[i];
	RfRec.Suma = 256 - s;

	FSendBuf[0] = 0xAA;
	FSendBuf[1] = 0xAA;
	FSendBuf[2] = 0xAA;
	FSendBuf[3] = 0x2D;
	FSendBuf[4] = 0xD4;
	memcpy(&FSendBuf[5], &RfRec, MSG_LEN);
	FSendBuf[5 + MSG_LEN] = 0xAA;
	FSendBuf[6 + MSG_LEN] = 0xAA;

	RdStatus();
	SetPowerMgr_As_Sender();

	FSendPtr = 0;
	Send(FSendBuf[FSendPtr++]);  //wys³anie pierwszego znaku
	FSending = true;

}

void TRfm12b::SetAsSender() {
	FWorkMode = mdSENDER;
	SetPowerMgr_As_Sender();
}

void TRfm12b::SetAsReciver() {
	FWorkMode = mdRECIVER;
	SetPowerMgr_As_Reciver();
	FIFOReset();
}

void TRfm12b::tick() {
	if (FWorkMode == mdRECIVER) {
		if (FRecivePtr != 0) {
			if (gettickcount() - FReciveTm > MAX_FRAME_TIME) {
				FIFOReset();
				FRecivePtr = 0;
			}
		}
		if (!rdIRQ()) {
			RdStatus();
		}
	}
	if (FTimerLed) {
		if (gettickcount() - FTimerLed > 100) {
			FTimerLed = 0;
			LED3_OFF;
		}
	}

	if (gettickcount() - FRefreshRegTimer > MAX_NO_DATA_TIME) {
		FRefreshRegTimer = gettickcount();
		ReInit(false);
		FNoDataFlag = true;
	}
	if (FReInitTimer != 0) {
		if (gettickcount() - FReInitTimer > RE_INIT_AFTER_ENG) {
			FReInitTimer = 0;
			ReInit(false);
		}
	}

	if (FRadioError) {
		FRadioError = false;
		SendErrNotifyMsg1(ntfPilotErr, 0);
		ReInit(true);
		EnableIrq();
	}

}

bool TRfm12b::CheckNoDataFlag() {
	bool q = FNoDataFlag;
	FNoDataFlag = false;
	return (q);
}

void TRfm12b::DoAfterEngines() {
	FReInitTimer = gettickcount();
}

