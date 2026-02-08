#include <string.h>
#include <stdlib.h>

#include <gtypes.h>
#include <board.h>
#include <pio.h>
#include <trace.h>
#include <aic.h>

#include "can.h"
#include "main.h"

//------------------------------------------------------------------------------
//         Local definitions
//------------------------------------------------------------------------------
// CAN state

enum {
	CAN_DISABLED = 0,
	CAN_HALTED,
	CAN_IDLE,
	CAN_SENDING,
	CAN_RECEIVING,
};

char IDStrBuf[40];

extern "C" char *IDStr(dword ID) {
	char Ack, AckReq;

	if (GET_ACK(ID))
		Ack = 'A';
	else
		Ack = '-';

	if (GET_ACK_REQ(ID))
		AckReq = 'R';
	else
		AckReq = '-';

	snprintf(IDStrBuf, sizeof(IDStrBuf), "%u.%u.%u.(%u.%u).%c%c", GET_SERVICE_ID(ID), GET_CONSUMER_ID(ID), GET_PRODUCER_ID(ID), GET_MSG_ID(ID),
			GET_SUB_MSG_ID(ID), Ack, AckReq);
	return (IDStrBuf);
}

extern "C" void ShowMsg(const char *txt, TCanMsg *Msg) {
	printf("%s: ID=%s DL=%08X DH=%08X Len=%u\r\n", txt, IDStr(Msg->ID), Msg->DL, Msg->DH, Msg->LEN);
}

TErrCnt ErrCnt;

//------------------------------------------------------------------------------
//  TMailBox
//------------------------------------------------------------------------------
TMailBox::TMailBox(TMailBoxOwner *aMailBoxOwner, THdCan *aHdCan, int MsgCnt, bool DirMode) {
	SET_OWN_NAME("TMailBox");
	FMailBoxOwner = aMailBoxOwner;
	FHdCan = aHdCan;
	FMsgCnt = MsgCnt;
	FDirMode = DirMode;
	MsgBuf = (TCanMsg*) malloc_nm(MsgCnt * sizeof(TCanMsg), "Mem_MailBox");
	FHeadPtr = 0;
	FTailPtr = 0;
	FState = CAN_IDLE;
	VerB = true;
}

void TMailBox::SetBoxMode(bool verB, byte aPriority) {
	VerB = verB;
	Priority = (Priority & 0x0f) << 16;
}

void TMailBox::Push(TCanMsg *Item) {
	MsgBuf[FHeadPtr] = *Item;
	/*
	 if (FDirMode==RD_MAILBOX)
	 ShowMsg("RPush",Item);
	 else
	 ShowMsg("WPush",Item);
	 */
	if (++FHeadPtr == FMsgCnt)
		FHeadPtr = 0;
	if (FDirMode == RD_MAILBOX) {
		FMailBoxOwner->OnReciveMsg();   // zg³aszane tylko dla MailBox'a typu RECIVE
										// w momencie odbioru ramki i w³o¿enia jej do kolejki
	}
}

bool TMailBox::PopNoNotify(TCanMsg *Item) {
	if (FTailPtr != FHeadPtr) {
		*Item = MsgBuf[FTailPtr];
		/*
		 if (FDirMode==RD_MAILBOX)
		 ShowMsg("RPop",Item);
		 else
		 ShowMsg("WPop",Item);
		 */
		if (++FTailPtr == FMsgCnt)
			FTailPtr = 0;
		return (true);
	}
	return (false);
}

bool TMailBox::Pop(TCanMsg *Item) {
	bool q;

	q = PopNoNotify(Item);
	if (q && FDirMode == WR_MAILBOX) {
		FMailBoxOwner->OnSendMsg(); // zg³aszane tylko dla MailBox'a typu SEND
									// w momencie odbioru danych z kolejki
	}
	return (q);
}

bool TMailBox::Empty() {
	return (FTailPtr == FHeadPtr);
}

bool TMailBox::AnyFree() {
	int n = FHeadPtr;
	if (++n == FMsgCnt)
		n = 0;
	return (FTailPtr != n);
}

void TMailBox::Clear() {
	FHeadPtr = 0;
	FTailPtr = 0;
}

byte TMailBox::StartListen(dword ID, dword MAM) {
	return (FHdCan->StartListen(FboxNr, ID, MAM));
}

void TMailBox::StopListen() {
	FHdCan->StopListen(FboxNr);
}

void TMailBox::SendFirstFrame() {
	TCanMsg CanMsg;

	if (FState == CAN_IDLE) {
		if (PopNoNotify(&CanMsg)) {
			//ShowMsg("SendFirstFrame",&CanMsg);
			FHdCan->Write(FboxNr, &CanMsg);
		}
	}
}

//------------------------------------------------------------------------------
//  THdCan
//------------------------------------------------------------------------------
THdCan *HdCanVec;

void CAN_Handler() {
	HdCanVec->Handler();
}

THdCan::THdCan() {
	SET_OWN_NAME("THdCan");
	for (int i = 0; i < NUM_MAILBOX_MAX; i++) {
		mBox[i] = NULL;
	}
}

void THdCan::AddMailBoxObj(TMailBox *MailBox) {
	for (int n = 0; n < NUM_MAILBOX_MAX; n++) {
		if (mBox[n] == NULL) {
			mBox[n] = MailBox;
			mBox[n]->FboxNr = n;
			return;
		}
	}
	// brak wolnego MailBox'a -> fatal error
	abort();
}

void THdCan::ErrorHandling(dword status) {
	if (status & AT91C_CAN_ERRA) {
		//trace_LOG( trace_ERROR, "-E- (CAN) CAN is in active Error Active mode\n\r");
		ErrCnt.ErrorActiveMode++;
	} else if (status & AT91C_CAN_ERRP) {
		//trace_LOG( trace_ERROR, "-E- (CAN) CAN is in Error Passive mode\n\r");
		ErrCnt.ErrorPasiveMode++;
	} else if (status & AT91C_CAN_BOFF) {
		//trace_LOG( trace_ERROR, "-E- (CAN) CAN is in Buff Off mode\n\r");
		ErrCnt.BuffOffMode++;
		AT91C_BASE_CAN->CAN_MR &= ~AT91C_CAN_CANEN;  // CAN Controller Disable
		AT91C_BASE_CAN->CAN_MR |= AT91C_CAN_CANEN;   // CAN Controller Enable
	}

	// Error for Frame dataframe
	// CRC error
	if (status & AT91C_CAN_CERR) {
		//trace_LOG( trace_ERROR, "-E- (CAN) CRC Error\n\r");
		ErrCnt.CrcError++;
	}
	// Bit-stuffing error
	else if (status & AT91C_CAN_SERR) {
		//trace_LOG( trace_ERROR, "-E- (CAN) Stuffing Error\n\r");
		ErrCnt.StuffError++;
	}
	// Bit error
	else if (status & AT91C_CAN_BERR) {
		//trace_LOG( trace_ERROR, "-E- (CAN) Bit Error\n\r");
		ErrCnt.BitError++;
	}
	// Form error
	else if (status & AT91C_CAN_FERR) {
		//trace_LOG( trace_ERROR, "-E- (CAN) Form Error\n\r");
		ErrCnt.FormError++;
	}
	// Acknowledgment error
	else if (status & AT91C_CAN_AERR) {
		//trace_LOG( trace_ERROR, "-E- (CAN) Acknowledgment Error\n\r");
		ErrCnt.AckError++;
	}

	// Error interrupt handler
	// Represent the current status of the CAN bus and are not latched.
	// See CAN, par. Error Interrupt Handler
	// AT91C_CAN_WARN
	// AT91C_CAN_ERRA
}

//------------------------------------------------------------------------------
// Generic CAN Interrupt handler
//------------------------------------------------------------------------------

int BoxIrqCntWr[8];
int BoxIrqCnt[8];
int SndIrqCnt;

void THdCan::Handler() {
	AT91S_CAN_MB *CAN_Mailbox;
	dword status;
	dword can_msr;
	dword mTyp;
	byte n;
	TCanMsg CanMsg;

	status = (AT91C_BASE_CAN->CAN_SR) & (AT91C_BASE_CAN->CAN_IMR);
	AT91C_BASE_CAN->CAN_IDR = status;

	if (status & AT91C_CAN_WAKEUP) {
		FSynchFlag = true;
	}

	else if ((status & 0x0000FFFF) != 0)    // Mailbox event ?
			{
		for (n = 0; n < NUM_MAILBOX_MAX; n++) {
			CAN_Mailbox = &(AT91C_BASE_CAN->CAN_MB0);
			CAN_Mailbox += n;
			can_msr = CAN_Mailbox->CAN_MB_MSR;

			if (can_msr & AT91C_CAN_MRDY) {
				SndIrqCnt++;
				BoxIrqCnt[n]++;

				mTyp = (CAN_Mailbox->CAN_MB_MMR) & AT91C_CAN_MOT;

				if ((mTyp == AT91C_CAN_MOT_RX) || (mTyp == AT91C_CAN_MOT_RXOVERWRITE) || (mTyp == AT91C_CAN_MOT_PRODUCER)) {
					CanMsg.ID = CAN_Mailbox->CAN_MB_MID;
					//CanMsg.FID = CAN_Mailbox->CAN_MB_MFID;
					CanMsg.DL = CAN_Mailbox->CAN_MB_MDL;
					CanMsg.DH = CAN_Mailbox->CAN_MB_MDH;
					CanMsg.LEN = (can_msr >> 16) & 0xF;
					CAN_Mailbox->CAN_MB_MCR = AT91C_CAN_MTCR;  // uruchomienie odbioru nastêpnej wiadomoœci
					AT91C_BASE_CAN->CAN_IER = (1 << n);        // odblokowanie przerwañ
					//printf("Irq, boxNr=%u\r\n",n);
					if (mBox[n] != NULL) {
						mBox[n]->Push(&CanMsg);
					}
				} else if ((mTyp == AT91C_CAN_MOT_TX) || (mTyp == AT91C_CAN_MOT_CONSUMER)) {
					BoxIrqCntWr[n]++;
					if (mBox[n] != NULL) {
						if (mBox[n]->Pop(&CanMsg)) {
							Write(n, &CanMsg);
						} else
							mBox[n]->FState = CAN_IDLE;
					} else
						mBox[n]->FState = CAN_IDLE;
				}
			}
		}
	}
	if (status & 0xFFCF0000) {
		ErrorHandling(status);
	}
}

bool THdCan::Write(byte boxNr, TCanMsg *Msg) {
	AT91S_CAN_MB *CAN_Mailbox;

	//printf("CanWrite: boxNr=%u ",boxNr);
	//ShowMsg("W",Msg);

	CAN_Mailbox = &(AT91C_BASE_CAN->CAN_MB0);
	CAN_Mailbox += boxNr;

	CAN_Mailbox->CAN_MB_MCR = 0x00;
	CAN_Mailbox->CAN_MB_MMR = 0x00;
	CAN_Mailbox->CAN_MB_MAM = 0;

	if (mBox[boxNr]->VerB) {
		CAN_Mailbox->CAN_MB_MID = AT91C_CAN_MIDE | (Msg->ID & AT91C_CAN_MIDvB);
	} else {
		CAN_Mailbox->CAN_MB_MID = ((Msg->ID) << 18) & AT91C_CAN_MIDvA;
	}

	CAN_Mailbox->CAN_MB_MMR = AT91C_CAN_MOT_TX | mBox[boxNr]->Priority;
	CAN_Mailbox->CAN_MB_MDL = Msg->DL;
	CAN_Mailbox->CAN_MB_MDH = Msg->DH;
	CAN_Mailbox->CAN_MB_MCR = ((Msg->LEN) & 0x0f) << 16;

	mBox[boxNr]->FState = CAN_SENDING;

	AT91C_BASE_CAN->CAN_TCR = (1 << boxNr);
	AT91C_BASE_CAN->CAN_IER = (1 << boxNr);

	return (true);
}

void THdCan::StopListen(byte boxNr) {
	AT91S_CAN_MB *CAN_Mailbox;

	CAN_Mailbox = &(AT91C_BASE_CAN->CAN_MB0);
	CAN_Mailbox += boxNr;

	AT91C_BASE_CAN->CAN_IDR |= (1 << boxNr);      // blokada przerwañ
	CAN_Mailbox->CAN_MB_MMR = AT91C_CAN_MOT_DIS;  // wy³¹czenie MailBox'a

	mBox[boxNr]->FState = CAN_IDLE;
}

byte THdCan::StartListen(byte boxNr, dword ID, dword MAM) {
	AT91S_CAN_MB *CAN_Mailbox;

	CAN_Mailbox = &(AT91C_BASE_CAN->CAN_MB0);
	CAN_Mailbox += boxNr;

	CAN_Mailbox->CAN_MB_MCR = 0x00;
	CAN_Mailbox->CAN_MB_MMR = 0x00;

	if (mBox[boxNr]->VerB) {
		CAN_Mailbox->CAN_MB_MID = AT91C_CAN_MIDE | (ID & AT91C_CAN_MIDvB);
		CAN_Mailbox->CAN_MB_MAM = AT91C_CAN_MIDE | (MAM & AT91C_CAN_MIDvB);
		//printf("VerB %08X\r\n",AT91C_CAN_MIDE);
	} else {
		CAN_Mailbox->CAN_MB_MID = (ID << 18) & AT91C_CAN_MIDvA;
		CAN_Mailbox->CAN_MB_MAM = (MAM << 18) & AT91C_CAN_MIDvA;
	}

	CAN_Mailbox->CAN_MB_MDL = 0;
	CAN_Mailbox->CAN_MB_MDH = 0;
	CAN_Mailbox->CAN_MB_MMR = AT91C_CAN_MOT_RX;

	mBox[boxNr]->FState = CAN_RECEIVING;

	AT91C_BASE_CAN->CAN_IER |= (1 << boxNr);
	//printf("CanListen: Nr=%u,ID=%s[%08X]",boxNr,IDStr(ID),ID);
	//printf(" MAM=%s[%08X]\r\n",IDStr(MAM),MAM);

	return (true);
}

//------------------------------------------------------------------------------
/// Disable CAN and enter in low power
//------------------------------------------------------------------------------
void THdCan::Disable(void) {
	AIC_DisableIT(AT91C_ID_CAN);                      // Disable the interrupt on the interrupt controller
	AT91C_BASE_CAN->CAN_IDR = 0x1FFFFFFF;             // disable all IT
	AT91C_BASE_CAN->CAN_MR |= AT91C_CAN_LPM;          // Enable Low Power mode
	AT91C_BASE_PMC->PMC_PCDR = (1 << AT91C_ID_PIOA);  // Disable clock for CAN PIO
	AT91C_BASE_PMC->PMC_PCDR = (1 << AT91C_ID_CAN);   // Disable the CAN0 controller peripheral clock
}

//------------------------------------------------------------------------------
/// baudrate calcul
/// \param baudrate Baudrate value
///                 allowed values: 1000, 800, 500, 250, 125, 50, 25, 10
/// \return return 1 in success, otherwise return 0
//------------------------------------------------------------------------------

bool THdCan::BaudRateCalculate(dword baudrate) {
	dword BRP;
	dword PROPAG;
	dword PHASE1;
	dword PHASE2;
	dword SJW;
	dword t1t2;

	AT91C_BASE_CAN->CAN_BR = 0;

	BRP = (BOARD_MCK / (baudrate * 1000 * 16)) - 1;
	//trace_LOG( trace_DEBUG, "BRP = 0x%X\n\r", BRP);
	// timing Delay:
	// Delay Bus Driver: 50 ns
	// Delay Receiver:   30 ns
	// Delay Bus Line:  110 ns
	if ((16 * baudrate * 2 * (50 + 30 + 110) / 1000000) >= 1) {
		PROPAG = (16 * baudrate * 2 * (50 + 30 + 110) / 1000000) - 1;
	} else {
		PROPAG = 0;
	}
	//trace_LOG( trace_DEBUG, "PROPAG = 0x%X\n\r", PROPAG);

	t1t2 = 15 - (PROPAG + 1);
	//trace_LOG( trace_DEBUG, "t1t2 = 0x%X\n\r", t1t2);

	if ((t1t2 & 0x01) == 0x01) {
		// ODD
		//trace_LOG( trace_DEBUG, "ODD\n\r");
		PHASE1 = ((t1t2 - 1) / 2) - 1;
		PHASE2 = PHASE1 + 1;
	} else {
		// EVEN
		//trace_LOG( trace_DEBUG, "EVEN\n\r");
		PHASE1 = (t1t2 / 2) - 1;
		PHASE2 = PHASE1;
	}
	//trace_LOG( trace_DEBUG, "PHASE1 = 0x%X\n\r", PHASE1);
	//trace_LOG( trace_DEBUG, "PHASE2 = 0x%X\n\r", PHASE2);

	if (1 > (4 / (PHASE1 + 1))) {
		//trace_LOG( trace_DEBUG, "4*Tcsc\n\r");
		SJW = 3;
	} else {
		//trace_LOG( trace_DEBUG, "Tphs1\n\r");
		SJW = PHASE1;
	}
	//trace_LOG( trace_DEBUG, "SJW = 0x%X\n\r", SJW);
	// Verif
	if (BRP == 0) {
		return (false);
	}
	if ((PROPAG + PHASE1 + PHASE2) != 12) {
		return (false);
	}
	AT91C_BASE_CAN->CAN_BR = (AT91C_CAN_PHASE2 & (PHASE2 << 0)) + (AT91C_CAN_PHASE1 & (PHASE1 << 4)) + (AT91C_CAN_PROPAG & (PROPAG << 8))
			+ (AT91C_CAN_SYNC & (SJW << 12)) + (AT91C_CAN_BRP & (BRP << 16)) + (AT91C_CAN_SMP & (0 << 24));
	return (true);
}

//------------------------------------------------------------------------------
/// Wait for CAN synchronisation
/// \return return 1 for good initialisation, otherwise return 0
//------------------------------------------------------------------------------
#define AT91C_CAN_TIMEOUT         100000

bool THdCan::Synchronisation(void) {
	dword tick = 0;

	FSynchFlag = false;

	AT91C_BASE_CAN->CAN_IER = AT91C_CAN_WAKEUP;   // Enable CAN and Wait for WakeUp Interrupt
	AT91C_BASE_CAN->CAN_MR = AT91C_CAN_CANEN;     // CAN Controller Enable
	// Enable Autobaud/Listen mode
	// dangerous, CAN not answer in this mode
	while (!FSynchFlag) {
		tick++;
		if (tick == AT91C_CAN_TIMEOUT) {
			return (false);
		}
	}
	return (true);
}

void THdCan::ResetAllMailbox(void) {
	byte n;
	AT91S_CAN_MB *CAN_Mailbox;

	for (n = 0; n < NUM_MAILBOX_MAX; n++) {
		CAN_Mailbox = &(AT91C_BASE_CAN->CAN_MB0);
		CAN_Mailbox += n;

		CAN_Mailbox->CAN_MB_MCR = 0x00;
		CAN_Mailbox->CAN_MB_MMR = 0x00;
		CAN_Mailbox->CAN_MB_MAM = 0;
		CAN_Mailbox->CAN_MB_MAM &= ~AT91C_CAN_MIDE;
		CAN_Mailbox->CAN_MB_MMR = AT91C_CAN_MOT_DIS;
		CAN_Mailbox->CAN_MB_MDL = 0;
		CAN_Mailbox->CAN_MB_MDH = 0;
		CAN_Mailbox->CAN_MB_MCR = 0;
	}
}

//------------------------------------------------------------------------------
/// Baudrate - allowed values: 1000, 800, 500, 250, 125, 50, 25, 10 (speed in kHz)
//------------------------------------------------------------------------------
static const Pin pins_can[] = {
		PIN_CAN
};

bool THdCan::Init(dword baudrate) {
	PIO_Configure(pins_can, PIO_LISTSIZE(pins_can));  // CAN Transmit Serial Data
	AT91C_BASE_PMC->PMC_PCER = (1 << AT91C_ID_PIOA);  // Enable clock for CAN PIO
	AT91C_BASE_PMC->PMC_PCER = (1 << AT91C_ID_CAN);   // Enable the CAN0 controller peripheral clock

	AT91C_BASE_CAN->CAN_IDR = 0x1FFFFFFF;             // disable all IRQ
	// Configure the AIC for CAN interrupts
	HdCanVec = this;
	AIC_ConfigureIT(AT91C_ID_CAN, 5, CAN_Handler);

	AIC_EnableIT(AT91C_ID_CAN);                       // Enable the interrupt on the interrupt controller

	if (BaudRateCalculate(baudrate) == 0) {
		return (false);
	}

	// Reset all mailbox
	ResetAllMailbox();

	// Enable the interrupt with all error cases
	AT91C_BASE_CAN->CAN_IER = AT91C_CAN_CERR  // (CAN) CRC Error
	| AT91C_CAN_SERR  // (CAN) Stuffing Error
	| AT91C_CAN_BERR  // (CAN) Bit Error
	| AT91C_CAN_FERR  // (CAN) Form Error
	| AT91C_CAN_AERR; // (CAN) Acknowledgment Error

	return (Synchronisation());  // Wait for CAN synchronisation
}

