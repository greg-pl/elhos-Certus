#include <string.h>
#include <stdlib.h>

#include <noinit.h>
#include <trace.h>
#include <assert.h>
#include <errorsdef.h>
#include <makros.h>
#include <aic.h>

#include <board.h>
#include "emac.h"
#include "SysCallBoot.h"

extern word Irq1Sign;
extern word Irq2Sign;
extern word Irq3Sign;

void *align8(void* p) {
	dword a = (dword) p;
	a += 7;
	a >>= 3;
	a <<= 3;
	return (void*) a;
}

//------------------------------------------------------------------------------
//         Definitions
//------------------------------------------------------------------------------
/// The buffer addresses written into the descriptors must be aligned so the
/// last few bits are zero.  These bits have special meaning for the EMAC
/// peripheral and cannot be used as part of the address.
#define EMAC_ADDRESS_MASK   ((dword)0xFFFFFFFC)
#define EMAC_LENGTH_FRAME   ((dword)0x0FFF)    /// Length of frame mask
// receive buffer descriptor bits
#define EMAC_RX_OWNERSHIP_BIT   (1 <<  0) //pole adres
#define EMAC_RX_WRAP_BIT        (1 <<  1) //pole adres
#define EMAC_RX_SOF_BIT         (1 << 14) //pole status
#define EMAC_RX_EOF_BIT         (1 << 15) //pole status
// Transmit buffer descriptor bits
#define EMAC_TX_LAST_BUFFER_BIT (1 << 15)  // pole status
#define EMAC_TX_WRAP_BIT        (1 << 30)  // pole status
#define EMAC_TX_USED_BIT        (1 << 31)  // pole status
//------------------------------------------------------------------------------
//  TRxDescriptor
//------------------------------------------------------------------------------
TRxDescriptor::TRxDescriptor(word aBufCnt, word aUnitSize) {
	SET_OWN_NAME("TRxDescriptor");
	FBufCnt = aBufCnt;
	mUnitSize = aUnitSize;
	Fidx = 0;

	int memLen = FBufCnt * sizeof(TEmacRxTDescriptor);  // tablica wskaŸników
	memLen += FBufCnt * mUnitSize; // tablica buforów
	byte8a *buf = (byte8a*) align8(malloc_nm(memLen + 8, "RxDescBuf"));
	DescTab = (volatile TEmacRxTDescriptor*) buf;

	buf += (FBufCnt * sizeof(TEmacRxTDescriptor));
	for (word i = 0; i < FBufCnt; i++) {
		DescTab[i].addr = (dword) buf & EMAC_ADDRESS_MASK;
		DescTab[i].status = 0;
		buf += mUnitSize;
	}
	DescTab[FBufCnt - 1].addr |= EMAC_RX_WRAP_BIT;
}

void TRxDescriptor::ShowDsTable() {

	printf("======DescTab, P=0x%08X\r\n", (dword) DescTab);
	printf(" Fidx=%u\r\n", Fidx);

	for (word i = 0; i < FBufCnt; i++) {
		printf(" %2u. st=0x%08X adr=0x%08X ", i, DescTab[i].status, DescTab[i].addr);
		if (DescTab[i].addr & EMAC_RX_OWNERSHIP_BIT)
			printf("OWN ");
		if (DescTab[i].addr & EMAC_RX_WRAP_BIT)
			printf("WRAP ");
		if (DescTab[i].status & EMAC_RX_SOF_BIT)
			printf("SOF ");
		if (DescTab[i].status & EMAC_RX_EOF_BIT)
			printf("EOF ");
		printf("\r\n");
	}
}

inline word TRxDescriptor::IncPtr(word ptr) {
	if (++ptr == FBufCnt)
		ptr = 0;
	return ptr;
}

int TRxDescriptor::Poll(byte *pFrame, dword frameSize, dword *pRcvSize) {

	bool SOF = false;
	// odszukanie bitu START
	while ((dword) (DescTab[Fidx].addr) & EMAC_RX_OWNERSHIP_BIT) {
		if (DescTab[Fidx].status & EMAC_RX_SOF_BIT) {
			SOF = true;
			break;
		}
		DescTab[Fidx].addr &= ~(EMAC_RX_OWNERSHIP_BIT);
		Fidx = IncPtr(Fidx);
	}
	if (!SOF)
		return (stEthRxNoData);
	// odszukanie bitu STOP
	bool EOFrame = false;
	bool ERR = false;
	word tmpIdx = Fidx;
	while (DescTab[tmpIdx].addr & EMAC_RX_OWNERSHIP_BIT) {
		if (DescTab[tmpIdx].status & EMAC_RX_EOF_BIT) {
			EOFrame = true;
			break;
		}
		tmpIdx = IncPtr(tmpIdx);
		if (tmpIdx == Fidx) {
			ERR = true;
			break;
		}
	}

	if (ERR) {
		while (Fidx != tmpIdx) {
			DescTab[Fidx].addr &= ~(EMAC_RX_OWNERSHIP_BIT);
			Fidx = IncPtr(Fidx);
		}
		return stEthTooBigFrameRec;
	}
	if (!EOFrame)
		return stEthRxNoData;

	//printf("Fidx=%u, tmpIdx=%u\r\n", Fidx, tmpIdx);
	dword wsk = 0;
	int st = stOK;
	while (true) {
		int L = mUnitSize;
		if (Fidx == tmpIdx) {
			*pRcvSize = (DescTab[Fidx].status & EMAC_LENGTH_FRAME);
			int L1 = *pRcvSize - wsk;
			if (L1 > L)
				st = stEthRecFrameErr;
			L = MIN(L,L1);
		}
		if (wsk + L > frameSize) {
			L = frameSize - wsk;
			st = stEthRxFrameTooShort;
		}
		if (L > 0) {
			dword adr = (dword) (DescTab[Fidx].addr);
			adr &= EMAC_ADDRESS_MASK;
			memcpy(&pFrame[wsk], (void*) adr, L);
			wsk += L;
		}

		DescTab[Fidx].addr &= ~(EMAC_RX_OWNERSHIP_BIT);
		bool q = (Fidx == tmpIdx);
		Fidx = IncPtr(Fidx);
		if (q)
			break;
	}
	return st;
}

//------------------------------------------------------------------------------
// TTxDescriptor
//------------------------------------------------------------------------------
TTxDescriptor::TTxDescriptor(word aBufCnt, word aUnitSize) {
	SET_OWN_NAME("TTxDescriptor");
	FBufCnt = aBufCnt;
	mUnitSize = aUnitSize;

	mHead = 0;
	mTail = 0;
	int memLen = FBufCnt * sizeof(EmacTxTDescriptor);
	memLen += FBufCnt * mUnitSize;

	byte8a *buf = (byte8a*) align8(malloc_nm(memLen + 8, "TxDescBuf"));

	DescTab = (volatile EmacTxTDescriptor*) buf;

	buf += FBufCnt * sizeof(EmacTxTDescriptor);

	for (word i = 0; i < FBufCnt; i++) {
		DescTab[i].addr = (dword) buf & EMAC_ADDRESS_MASK;
		DescTab[i].status = EMAC_TX_USED_BIT;
		buf += mUnitSize;
	}
	DescTab[FBufCnt - 1].status |= EMAC_TX_WRAP_BIT;
}

void TTxDescriptor::IncHead() {
	if (++mHead == FBufCnt)
		mHead = 0;
}

word TTxDescriptor::getSpace() {
	int n = mTail - mHead;
	if (n <= 0)
		n += FBufCnt;
	n--;
	return n;
}

bool TTxDescriptor::isReadyFor(word len) {
	int k = (len + mUnitSize - 1) / mUnitSize;
	int k2 = getSpace();
	bool q = (k <= k2);
	return q;

}

// funkcja wo³ana z przerwania kontrolera EMAC
void TTxDescriptor::ShiftTailForUsed() {
	Irq2Sign = 0x0101;
	int tail = getTail();
	Irq2Sign = 0x0102;

	Irq3Sign = 0;
	int k = 0;
	while (mTail != tail) {
		dword stat = EMAC_TX_USED_BIT;
		if (mTail == FBufCnt - 1)
			stat |= EMAC_TX_WRAP_BIT;
		DescTab[mTail].status = stat;
		if (++mTail == FBufCnt)
			mTail = 0;
		if (++k > FBufCnt) {
			break;
		}
		Irq3Sign++;
	}
	Irq2Sign = 0x0103;
}

int TTxDescriptor::putBuffer(void *pBuffer, word size) {

	if (size > EMAC_TX_UNITSIZE)
		return stEthInvalidPacket;

	if (pBuffer == NULL || size == 0)
		return stOK;

	if (!isReadyFor(size))
		return stEthTxBufferBusy;

	bool first = true;
	volatile dword *firstAdr = NULL;
	dword firstStat = 0;

	//printf("bH=%u ", mHead);
	while (size > 0) {
		int sz = size;
		if (sz > mUnitSize)
			sz = mUnitSize;

		memcpy((void*) DescTab[mHead].addr, pBuffer, sz);
		pBuffer = (void*) ((dword) pBuffer + sz);
		size -= sz;
		dword stat = sz & EMAC_LENGTH_FRAME;
		if (size == 0)
			stat |= EMAC_TX_LAST_BUFFER_BIT;
		if (mHead == FBufCnt - 1) {
			stat |= EMAC_TX_WRAP_BIT;
		}
		if (first) {
			first = false;
			firstAdr = &(DescTab[mHead].status);
			firstStat = stat;
		} else {
			DescTab[mHead].status = stat;
		}
		IncHead();
	}
	//po wykonaniu wszystkiego informacja o zapisaniu ramki;
	*firstAdr = firstStat;
	//printf("eH=%u ", mHead);
	return stOK;
}

extern "C" void wait(dword dt);

word TTxDescriptor::getTail() {
	dword hdVec = AT91C_BASE_EMAC->EMAC_TBQP;
	word hdTail = (word) ((hdVec - (dword) DescTab) / sizeof(EmacTxTDescriptor));
	return hdTail;
}

void TTxDescriptor::ShowShort() {
	dword hdVec = AT91C_BASE_EMAC->EMAC_TBQP;
	printf("======DescTab\r\n");
	printf(" Head=%u \r\n", mHead);
	printf(" Tail=%u (EMAC_TBQP=%X) \r\n", getTail(), hdVec);
	printf(" Cnt=%u\r\n", getSpace());
}

void TTxDescriptor::ShowDsTable() {

	printf("======DescTab, P=0x%08X\r\n", (dword) DescTab);
	printf(" Head=%u \r\n", mHead);
	dword hdVec = AT91C_BASE_EMAC->EMAC_TBQP;
	printf(" Tail=%u (EMAC_TBQP=%X) \r\n", getTail(), hdVec);
	printf(" Cnt=%u\r\n", getSpace());

	for (word i = 0; i < FBufCnt; i++) {
		//printf(" %2u.%08X st=0x%08X adr=0x%08X ", i, (dword) (&DescTab[i]), DescTab[i].status, DescTab[i].addr);
		printf(" %2u. L=%4u ", i, DescTab[i].status & EMAC_TX_UNITSIZE);
		if (DescTab[i].status & EMAC_TX_USED_BIT)
			printf("USED ");
		if (DescTab[i].status & EMAC_TX_WRAP_BIT)
			printf("WRAP ");
		if (DescTab[i].status & EMAC_TX_LAST_BUFFER_BIT)
			printf("EOF ");
		printf("\r\n");
		if (i % 10 == 9)
			wait(100);
	}
}

//------------------------------------------------------------------------------
// TEmac
//------------------------------------------------------------------------------

TEmac *mEmacVector;

void EmacIRQ() {
	mEmacVector->IrqHandler();
}

int MdiErr;

bool TEmac::WaitPhy() {
	dword TT = gettickcount();
	while ((AT91C_BASE_EMAC->EMAC_NSR & AT91C_EMAC_IDLE) == 0) {
		if (gettickcount() - TT > 4) {
			MdiErr++;
			return (false);
		}
	}
	return (true);
}

bool TEmac::SetMdcClock(dword mck) {
	int clock_dividor;

	if (mck <= 20000000) {
		clock_dividor = AT91C_EMAC_CLK_HCLK_8;          /// MDC clock = MCK/8
	} else if (mck <= 40000000) {
		clock_dividor = AT91C_EMAC_CLK_HCLK_16;         /// MDC clock = MCK/16
	} else if (mck <= 80000000) {
		clock_dividor = AT91C_EMAC_CLK_HCLK_32;         /// MDC clock = MCK/32
	} else if (mck <= 160000000) {
		clock_dividor = AT91C_EMAC_CLK_HCLK_64;         /// MDC clock = MCK/64
	} else {
		trace_LOG(trace_ERROR, "E: No valid MDC clock.\n\r");
		return (false);
	}
	AT91C_BASE_EMAC->EMAC_NCFGR = (AT91C_BASE_EMAC->EMAC_NCFGR & (~AT91C_EMAC_CLK)) | clock_dividor;
	return (true);
}

void TEmac::EnableMdio(void) {
	AT91C_BASE_EMAC->EMAC_NCR |= AT91C_EMAC_MPE;
}

void TEmac::DisableMdio(void) {
	AT91C_BASE_EMAC->EMAC_NCR &= ~AT91C_EMAC_MPE;
}

void TEmac::EnableMII(void) {
	AT91C_BASE_EMAC->EMAC_USRIO = AT91C_EMAC_CLKEN;
}

void TEmac::EnableRMII(void) {
	AT91C_BASE_EMAC->EMAC_USRIO = AT91C_EMAC_CLKEN | AT91C_EMAC_RMII;
}

void TEmac::SetPhyAddr(byte PhyAddress) {
	FPhyAddress = PhyAddress;
}

bool TEmac::ReadPhy(byte PhyAddress, byte Address, dword *pValue) {
	AT91C_BASE_EMAC->EMAC_MAN = (AT91C_EMAC_SOF & (0x01 << 30)) | (AT91C_EMAC_CODE & (2 << 16)) | (AT91C_EMAC_RW & (2 << 28))
			| (AT91C_EMAC_PHYA & ((PhyAddress & 0x1f) << 23)) | (AT91C_EMAC_REGA & (Address << 18));
	if (WaitPhy() == 0) {
		trace_LOG(trace_ERROR, "TimeOut EMAC_ReadPhy\n\r");
		return (false);
	}
	*pValue = (AT91C_BASE_EMAC->EMAC_MAN & 0x0000ffff);
	return (true);
}

bool TEmac::ReadPhy(byte Address, dword *pValue) {
	return ReadPhy(FPhyAddress, Address, pValue);
}

bool TEmac::WritePhy(byte PhyAddress, byte Address, dword Value) {
	AT91C_BASE_EMAC->EMAC_MAN = (AT91C_EMAC_SOF & (0x01 << 30)) | (AT91C_EMAC_CODE & (2 << 16)) | (AT91C_EMAC_RW & (1 << 28))
			| (AT91C_EMAC_PHYA & ((PhyAddress & 0x1f) << 23)) | (AT91C_EMAC_REGA & (Address << 18)) | (AT91C_EMAC_DATA & Value);
	if (WaitPhy() == 0) {
		trace_LOG(trace_ERROR, "TimeOut EMAC_WritePhy\n\r");
		return (false);
	}
	return (true);
}

bool TEmac::WritePhy(byte Address, dword Value) {
	return WritePhy(FPhyAddress, Address, Value);
}

void TEmac::SetLinkSpeed(byte speed, byte fullduplex) {
	dword ncfgr;

	ncfgr = AT91C_BASE_EMAC->EMAC_NCFGR;
	ncfgr &= ~(AT91C_EMAC_SPD | AT91C_EMAC_FD);
	if (speed) {
		ncfgr |= AT91C_EMAC_SPD;
	}
	if (fullduplex) {
		ncfgr |= AT91C_EMAC_FD;
	}
	AT91C_BASE_EMAC->EMAC_NCFGR = ncfgr;
}

void TEmac::IrqHandler(void) {

	Irq1Sign = 0x0101;
	EmacStatistics.irqcnt++;

//trace_LOG(trace_DEBUG, "EMAC_Handler\n\r");
	dword isr = AT91C_BASE_EMAC->EMAC_ISR & AT91C_BASE_EMAC->EMAC_IMR;
	dword rsr = AT91C_BASE_EMAC->EMAC_RSR;
	dword tsr = AT91C_BASE_EMAC->EMAC_TSR;
	Irq1Sign = 0x0102;

// RX packet
	if ((isr & AT91C_EMAC_RCOMP) || (rsr & AT91C_EMAC_REC)) {
		Irq1Sign = 0x0103;
		dword rxStatusFlag = AT91C_EMAC_REC;

		// Frame received
		EmacStatistics.rx_packets++;

		// Check OVR
		if (rsr & AT91C_EMAC_OVR) {
			rxStatusFlag |= AT91C_EMAC_OVR;
			EmacStatistics.rx_ovrs++;
		}
		// Check BNA
		if (rsr & AT91C_EMAC_BNA) {
			rxStatusFlag |= AT91C_EMAC_BNA;
			EmacStatistics.rx_bnas++;
		}
		// Clear status
		AT91C_BASE_EMAC->EMAC_RSR |= rxStatusFlag;

		Irq1Sign = 0x0104;
	}

// TX packet
	if ((isr & AT91C_EMAC_TCOMP) || (tsr & AT91C_EMAC_COMP)) {
		Irq1Sign = 0x0105;

		dword txStatusFlag = AT91C_EMAC_COMP;
		EmacStatistics.tx_comp++;

		// A frame transmitted
		// Check RLE
		if (tsr & AT91C_EMAC_RLES) {
			txStatusFlag |= AT91C_EMAC_RLES;
			EmacStatistics.tx_errors++;
		}
		// Check COL
		if (tsr & AT91C_EMAC_COL) {
			txStatusFlag |= AT91C_EMAC_COL;
			EmacStatistics.collisions++;
		}
		// Check BEX
		if (tsr & AT91C_EMAC_BEX) {
			txStatusFlag |= AT91C_EMAC_BEX;
			EmacStatistics.tx_exausts++;
		}
		// Check UND
		if (tsr & AT91C_EMAC_UND) {
			txStatusFlag |= AT91C_EMAC_UND;
			EmacStatistics.tx_underruns++;
		}
		// Clear status
		AT91C_BASE_EMAC->EMAC_TSR |= txStatusFlag;
		Irq1Sign = 0x0106;

		// Check the buffers
		TxDescriptor->ShiftTailForUsed();
		Irq1Sign = 0x0107;

	}
	Irq1Sign = 0x0108;
}

void TEmac::HdInit(const byte *pMacAddress, bool enableCAF, bool enableNBC) {

	AT91C_BASE_PMC->PMC_PCER = 1 << AT91C_ID_EMAC;  // Power ON
	AT91C_BASE_EMAC->EMAC_NCR = 0;                  // Disable TX & RX and more
	AT91C_BASE_EMAC->EMAC_IDR = ~0;                 // disable

	memset((void*) &EmacStatistics, 0, sizeof(EmacStatistics));

// Set the MAC address
	if (pMacAddress != (byte *) 0) {
		AT91C_BASE_EMAC->EMAC_SA1L = (((dword) pMacAddress[3] << 24) | ((dword) pMacAddress[2] << 16) | ((dword) pMacAddress[1] << 8) | pMacAddress[0]);

		AT91C_BASE_EMAC->EMAC_SA1H = (((dword) pMacAddress[5] << 8) | pMacAddress[4]);
	}

// Now setup the descriptors
	AT91C_BASE_EMAC->EMAC_RBQP = RxDescriptor->GetTab();  // Receive Buffer Queue Pointer Register
	AT91C_BASE_EMAC->EMAC_TBQP = TxDescriptor->GetTab();  // Transmit Buffer Queue Pointer Register
	AT91C_BASE_EMAC->EMAC_NCR = AT91C_EMAC_CLRSTAT;

// Clear all status bits in the receive status register.
	AT91C_BASE_EMAC->EMAC_RSR = (AT91C_EMAC_OVR | AT91C_EMAC_REC | AT91C_EMAC_BNA);

// Clear all status bits in the transmit status register
	AT91C_BASE_EMAC->EMAC_TSR = (AT91C_EMAC_UBR | AT91C_EMAC_COL | AT91C_EMAC_RLES | AT91C_EMAC_BEX | AT91C_EMAC_COMP | AT91C_EMAC_UND);

// Clear interrupts
	AT91C_BASE_EMAC->EMAC_ISR;

// Enable the copy of data into the buffers
// ignore broadcasts, and don't copy FCS.
	AT91C_BASE_EMAC->EMAC_NCFGR |= (AT91C_EMAC_DRFCS | AT91C_EMAC_PAE);

	if (enableCAF) {
		AT91C_BASE_EMAC->EMAC_NCFGR |= AT91C_EMAC_CAF;
	}
	if (enableNBC) {
		AT91C_BASE_EMAC->EMAC_NCFGR |= AT91C_EMAC_NBC;
	}

// Enable Rx and Tx, plus the stats register.
	AT91C_BASE_EMAC->EMAC_NCR |= (AT91C_EMAC_TE | AT91C_EMAC_RE | AT91C_EMAC_WESTAT);

// Setup the interrupts for TX (and errors)
	AT91C_BASE_EMAC->EMAC_IER = AT91C_EMAC_RXUBR | AT91C_EMAC_TUNDR | AT91C_EMAC_RLEX | AT91C_EMAC_TXERR | AT91C_EMAC_TCOMP | AT91C_EMAC_ROVR | AT91C_EMAC_HRESP
			| AT91C_EMAC_RCOMP;

	AIC_ConfigureIT(AT91C_ID_EMAC, AT91C_AIC_SRCTYPE_INT_HIGH_LEVEL, EmacIRQ);
	AIC_EnableIT(AT91C_ID_EMAC);
}

void TEmac::GetStatistics(EmacStats *pStats, byte reset) {

	dword ncrBackup = AT91C_BASE_EMAC->EMAC_NCR & (AT91C_EMAC_TE | AT91C_EMAC_RE);
	AT91C_BASE_EMAC->EMAC_NCR = ncrBackup & ~(AT91C_EMAC_TE | AT91C_EMAC_RE); // Disable TX/RX
	if (pStats != NULL) {
		memcpy(pStats, (void*) &EmacStatistics, sizeof(EmacStats));  // Copy the informations
	}
// Reset the statistics
	if (reset) {
		memset((void*) &EmacStatistics, 0x00, sizeof(EmacStats));
		AT91C_BASE_EMAC->EMAC_NCR = ncrBackup | AT91C_EMAC_CLRSTAT;
	}
	AT91C_BASE_EMAC->EMAC_NCR = ncrBackup; // restore NCR
}

int hdSendSt;
int TEmac::HdSend(void *pBuffer, dword size) {
	int st = TxDescriptor->putBuffer(pBuffer, size);
	hdSendSt = st;
	if (st != stOK)
		return st;

	EmacStatistics.tx_packets++;
	AT91C_BASE_EMAC->EMAC_NCR |= AT91C_EMAC_TSTART;  // Now start to transmit if it is not already done

	return stOK;
}

bool TEmac::isFreeFor(word len) {
	return TxDescriptor->isReadyFor(len);
}

int TEmac::HdPoll(byte *pFrame, dword frameSize, dword *pRcvSize) {
	int st = RxDescriptor->Poll(pFrame, frameSize, pRcvSize);
	if (st != stOK)
		return st;
	EmacStatistics.rx_poolpackets++;
	return stOK;
}

void TEmac::tick() {

}

TEmac::TEmac() {
	mEmacVector = this;
	RxDescriptor = new TRxDescriptor(RX_BUFFERS, RX_BUFFERS_UNITSIZE);
	TxDescriptor = new TTxDescriptor(TX_BUFFERS, TX_BUFFERS_UNITSIZE);
}

