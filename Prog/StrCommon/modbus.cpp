#include "_ansi.h"
#include "string.h"

#include "board.h"
#include "ErrorsDef.h"
#include "modbus.h"
#include "main.h"
#include "makros.h"

#include "modbustools.h"

#include "noinit.h"

//-----------------------------------------------------------------------------
// inicjalizacja DBGU
//-----------------------------------------------------------------------------
TModbus::TModbus() {
	SET_OWN_NAME("TModbus");
	RecTime = 0;
	SndPtr = 0;
	RecPtr = 0;
	SndCnt = 0;
	RecCnt = 0;
}

void TModbus::IrqRXChar(void) {
	byte ch;

	ch = AT91C_BASE_DBGU->DBGU_RHR;
	if (RecPtr>=0 && RecPtr < RX_BUF_SIZE) {
		RecBuf[RecPtr++] = ch;
	}
	RecTime = 3;
}

void TModbus::IrqTXChar(void) {
	if (SndPtr>=0 && SndPtr < SndCnt) {
		AT91C_BASE_DBGU->DBGU_THR = SndBuf[SndPtr++];
	} else {
		AT91C_BASE_DBGU->DBGU_IDR = AT91C_US_TXRDY; // wy³¹czenie przerwañ od nadajnika
		//SYG_TXON=0;
	}
}

void TModbus::StartSend(void) {
	//SYG_TXON=1;
	SndPtr = 0;
	AT91C_BASE_DBGU->DBGU_THR = SndBuf[SndPtr++];
	AT91C_BASE_DBGU->DBGU_IER = AT91C_US_TXRDY; // w³¹czenie przerwañ od nadajnika
}

void TModbus::ISR(void) {
	dword status;

	status = AT91C_BASE_DBGU->DBGU_CSR;   // odczyt statusu
	if (status & AT91C_US_RXRDY)
		IrqRXChar();
	if (status & AT91C_US_TXRDY)
		IrqTXChar();
}

void TModbus::Init(dword mode, dword baudrate, dword mck) {
	// Reset & disable receiver and transmitter, disable interrupts
	AT91C_BASE_DBGU->DBGU_CR = AT91C_US_RSTRX | AT91C_US_RSTTX;
	AT91C_BASE_DBGU->DBGU_IDR = 0xFFFFFFFF;

	// Configure baud rate
	AT91C_BASE_DBGU->DBGU_BRGR = mck / (baudrate * 16);

	// Configure mode register
	AT91C_BASE_DBGU->DBGU_MR = mode;

	// Disable DMA channel
	AT91C_BASE_DBGU->DBGU_PTCR = AT91C_PDC_RXTDIS | AT91C_PDC_TXTDIS;

	// Enable receiver and transmitter
	AT91C_BASE_DBGU->DBGU_CR = AT91C_US_RXEN | AT91C_US_TXEN;

	// w³aczenie przerwañ
	AT91C_BASE_DBGU->DBGU_IER = AT91C_US_RXRDY;

	RecPtr = 0;
	SndPtr = 0;

}

void TModbus::Tick(void) {
	if (RecTime) {
		RecTime--;
		if (!RecTime) {
			RecCnt = RecPtr;
			RecPtr = 0;
			Proceed();
		}
	}
//  testowe wypuszczanie znaku co 100ms
//  -----------------------------------------
	/*
	 static byte sndBt=0;
	 static dword memTT;

	 if (gettickcount()-memTT>100)
	 {
	 memTT = gettickcount();
	 AT91C_BASE_DBGU->DBGU_THR=sndBt++;
	 }
	 */
}

void TModbus::Proceed(void) {
	if (RecBuf[0] == MODBUS_NR) {
		SndCnt = TModbusFrames::BuildReplay(RecBuf, RecCnt, SndBuf);
		if (SndCnt != 0)
			StartSend();
	}
}
