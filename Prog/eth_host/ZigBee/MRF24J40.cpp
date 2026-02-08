#include "stdio.h"
#include "string.h"
#include "board.h"

#include "ZigBee.h"
#include "pio.h"
#include "pio_it_us.h"
#include "SysCallBoot.h"
#include "main.h"
#include "AplCommon.h"
#include "MCHP_MAC.h"
#include "MRF24J40.h"

#include "main.h"
#include "leds.h"

/************************ VARIABLES ********************************/

#define FAILURE_COUNTER 100

#ifdef ENABLE_SECURITY
unsigned char mySecurityKey[16] = {SECURITY_KEY_00, SECURITY_KEY_01, SECURITY_KEY_02, SECURITY_KEY_03, SECURITY_KEY_04,
	SECURITY_KEY_05, SECURITY_KEY_06, SECURITY_KEY_07, SECURITY_KEY_08, SECURITY_KEY_09, SECURITY_KEY_10, SECURITY_KEY_11,
	SECURITY_KEY_12, SECURITY_KEY_13, SECURITY_KEY_14, SECURITY_KEY_15}; // The 16-byte security key used in the
// security module.
unsigned char mySecurityLevel = SECURITY_LEVEL;// The security level used in the security module.
// The security level is defined in IEEE 802.15.4 specification
// It can be from 1 to 7.
unsigned char myKeySequenceNumber = KEY_SEQUENCE_NUMBER;// The sequence number of security key. Used to identify
// the security key

DWORD_VAL OutgoingFrameCounter;

byte tmpSourceLongAddress[MY_ADDRESS_LENGTH];
DWORD_VAL tmpFrameCounter;

#include "WirelessProtocols/MCHP_API.h"
#endif

#define ENABLE_PA_LNA 1

#define ZIGBEE_CS           0
#define ZIGBEE_SPCK          8000000

//------------------------------------------------------------------------------
//    Macros dla SPI
//------------------------------------------------------------------------------

/// Calculates the value of the SCBR field of the Chip Select Register given
/// MCK and SPCK.
#define SPID_CSR_SCBR(mck, spck)    ((((mck) / (spck)) << 8) & AT91C_SPI_SCBR)

/// Calculates the value of the DLYBS field of the Chip Select Register given
/// the delay in ns and MCK.
#define SPID_CSR_DLYBS(mck, delay) \
    ((((((delay) * ((mck) / 1000000)) / 1000) + 1)  << 16) & AT91C_SPI_DLYBS)

/// Calculates the value of the DLYBCT field of the Chip Select Register given
/// the delay in ns and MCK.
#define SPID_CSR_DLYBCT(mck, delay) \
    ((((((delay) / 32 * ((mck) / 1000000)) / 1000) + 1) << 24) & AT91C_SPI_DLYBCT)

#define SPID_CSR_BITS(bits) ((bits - 8) << 4)

/// SPI chip select configuration value.
#define CSR             (AT91C_SPI_NCPHA | \
	                       SPID_CSR_DLYBCT(BOARD_MCK, 0) | \
                         SPID_CSR_DLYBS(BOARD_MCK, 5) | \
                         SPID_CSR_SCBR(BOARD_MCK, ZIGBEE_SPCK) | \
                         SPID_CSR_BITS(8))

//--------------------------------------------------------------------
// TMrf24
//--------------------------------------------------------------------
static const Pin pins2ZIGBEE[] = {
PINS2_SPI };
static const Pin pins5ZIGBEE[] = {
PINS5_SPI };

static TMrf24 *ZigBeeVec;

bool ZigBeeIRQ(int Phase, const Pin *, void *Arg) {
	ZigBeeVec->IntFunc();
	return (true);
}

static void ZigBeeSpiIRQ(void) {
	Irq1Sign = 0x9001;
	ZigBeeVec->SpiIrq();
	Irq1Sign = 0x9002;
}

TMrf24::TMrf24() {
	SET_OWN_NAME("TMrf24");
	if (NIR.HdwVer >= HDW5) {
		Fpins = pins5ZIGBEE;
		PIO_Configure(Fpins, PIO_LISTSIZE(pins5ZIGBEE));
	} else {
		Fpins = pins2ZIGBEE;
		PIO_Configure(Fpins, PIO_LISTSIZE(pins2ZIGBEE));
	}
	ZigBeeVec = this;
//	PIO_ConfigureIt(&Fpins[pin_Z_INT], ZigBeeIRQ, phBEFORE, 0);
//	PIO_EnableIt(&Fpins[pin_Z_INT]);
	FDumping = 0;
	FChannel = 11;
	IEEESeqNum = 0;
	myNetworkAddress = 0;
	MAC_PANID = 0;
}

bool TMrf24::RdINT() {
	return PIO_GetInput(&Fpins[pin_Z_INT]);
}

void TMrf24::setReset(bool state) {
	PIO_Out(&Fpins[pin_Z_RST], state);
}

void TMrf24::setWake(bool state) {
	PIO_Out(&Fpins[pin_Z_WAKE], state);
}

void TMrf24::InitSpi(void) {
	// Enable peryphial clock
	AT91C_BASE_PMC->PMC_PCER = 1 << AT91C_ID_SPI0;

	// Execute a software reset of the SPI
	AT91C_BASE_SPI0->SPI_CR = AT91C_SPI_SWRST;

	// Configure SPI in Master Mode with No CS selected !!!
	AT91C_BASE_SPI0->SPI_MR =
	AT91C_SPI_MSTR | AT91C_SPI_MODFDIS | AT91C_SPI_PCS;

	// Disable the PDC transfer
	AT91C_BASE_SPI0->SPI_PTCR = AT91C_PDC_RXTDIS | AT91C_PDC_TXTDIS;

	// Enable the SPI
	AT91C_BASE_SPI0->SPI_CR = AT91C_SPI_SPIEN;

	//Set Irq Vector
	AIC_ConfigureIT(AT91C_ID_SPI0, 5, ZigBeeSpiIRQ);

	//Enable IRQ
	AIC_EnableIT(AT91C_ID_SPI0);

	// Configure the SPI chip select for the serial flash
	AT91C_BASE_SPI0->SPI_CSR[ZIGBEE_CS] = CSR;

	//Dezaktywowanie uDMA
	AT91C_BASE_SPI0->SPI_RPR = 0;
	AT91C_BASE_SPI0->SPI_RCR = 0;
	AT91C_BASE_SPI0->SPI_TPR = 0;
	AT91C_BASE_SPI0->SPI_TCR = 0;
	AT91C_BASE_SPI0->SPI_RNPR = 0;
	AT91C_BASE_SPI0->SPI_RNCR = 0;
	AT91C_BASE_SPI0->SPI_TNPR = 0;
	AT91C_BASE_SPI0->SPI_TNCR = 0;

}

int SPI_RDRCnt;

void TMrf24::ReadWriteBuf(byte spiCs, const void *w_data, void *r_data,
		int len) {
	dword spiMr;

	// Disable transmitter and receiver
	AT91C_BASE_SPI0->SPI_PTCR = AT91C_PDC_RXTDIS | AT91C_PDC_TXTDIS;

	// Write to the MR register
	spiMr = AT91C_BASE_SPI0->SPI_MR;
	spiMr |= AT91C_SPI_PCS;
	spiMr &= ~((1 << spiCs) << 16);
	AT91C_BASE_SPI0->SPI_MR = spiMr;

	// Initialize the two SPI PDC buffer
	AT91C_BASE_SPI0->SPI_RPR = (int) r_data;
	AT91C_BASE_SPI0->SPI_RCR = len;
	AT91C_BASE_SPI0->SPI_TPR = (int) w_data;
	AT91C_BASE_SPI0->SPI_TCR = len;

	AT91C_BASE_SPI0->SPI_RNPR = 0;
	AT91C_BASE_SPI0->SPI_RNCR = 0;
	AT91C_BASE_SPI0->SPI_TNPR = 0;
	AT91C_BASE_SPI0->SPI_TNCR = 0;

	// Clear RDRF Flag
	if (AT91C_BASE_SPI0->SPI_SR & 0x0001) {
		SPI_RDRCnt++;
	}

//#pragma GCC diagnostic ignored "-Wunused-variable"
	dword a = AT91C_BASE_SPI0->SPI_RDR;
//#pragma GCC diagnostic warning "-Wunused-variable"

	// Enable transmitter and receiver
	AT91C_BASE_SPI0->SPI_PTCR = AT91C_PDC_RXTEN | AT91C_PDC_TXTEN;

	// Enable buffer complete interrupt
	FWorking = true;
	FIrqDone = false;
	AT91C_BASE_SPI0->SPI_IER = AT91C_SPI_RXBUFF;
	LED4_ON;
}

void TMrf24::SpiIrq() {
	dword spiSr;

	// Read the status register
	spiSr = AT91C_BASE_SPI0->SPI_SR;
	if (spiSr & AT91C_SPI_RXBUFF) {
		// Disable transmitter and receiver
		AT91C_BASE_SPI0->SPI_PTCR = AT91C_PDC_RXTDIS | AT91C_PDC_TXTDIS;

		// Disable buffer complete interrupt
		AT91C_BASE_SPI0->SPI_IDR = AT91C_SPI_RXBUFF;
		LED4_OFF;
		FIrqDone = true;
		FWorking = false;
	}
}

/*
 int SndCnt;
 byte SndBuf[] = {0x31,0x11,0x11,0,0,0,0};
 byte RecBuf[20];
 */

void TMrf24::WrShortCmd(byte Adr, byte Val) {
	WrBuf[0] = ((Adr & 0x3F) << 1) | 0x01;
	WrBuf[1] = Val;
	ReadWriteBuf(ZIGBEE_CS, WrBuf, RdBuf, 2);
	while (!FIrqDone) {

	}
}

byte TMrf24::RdShortCmd(byte Adr) {
	WrBuf[0] = ((Adr & 0x3F) << 1);
	WrBuf[1] = 0;
	ReadWriteBuf(ZIGBEE_CS, WrBuf, RdBuf, 2);
	while (!FIrqDone) {

	}
	return RdBuf[1];
}

void TMrf24::WrLongCmd(word Adr, byte Val) {
	WrBuf[0] = 0x80 | ((Adr >> 3) & 0x7f);
	WrBuf[1] = ((Adr << 5) & 0xE0) | 0x10;
	WrBuf[2] = Val;
	ReadWriteBuf(ZIGBEE_CS, WrBuf, RdBuf, 3);
	while (!FIrqDone) {

	}
}

byte TMrf24::RdLongCmd(word Adr) {
	WrBuf[0] = 0x80 | ((Adr >> 3) & 0x7f);
	WrBuf[1] = ((Adr << 5) & 0xE0);
	WrBuf[2] = 0;
	ReadWriteBuf(ZIGBEE_CS, WrBuf, RdBuf, 3);
	while (!FIrqDone) {
	}
	return RdBuf[2];
}

void TMrf24::ResetPulse() {
	setReset(false);
	wait(2);
	setReset(true);
}

bool TMrf24::InitHardware(byte aChannel, byte aDumping) {
	FChannel = aChannel;
	FDumping = aDumping;
	return InitHardware();
}

bool TMrf24::InitHardware(void) {
	InitSpi();

	// first perform a hardware reset
	ResetPulse();

	setWake(false);
	wait(2);

	/* do a soft reset */
	WrShortCmd(SOFTRST, 0x07);

	dword TT = gettickcount();
	byte cmd;
	do {
		cmd = RdShortCmd(SOFTRST);
		if ((gettickcount() - TT) > 500) {
			return false;
		}
	} while ((cmd & 0x07) != 0x00);

	for (volatile word j = 0; j < 1000; j++) {
	}

	/* flush the RX fifo */
	WrShortCmd(RXFLUSH, 0x01);

	/* Program the short MAC Address, 0xffff */
	WrShortCmd(SADRL, 0x0c);
	WrShortCmd(SADRH, 0x0c);
	WrShortCmd(PANIDL, 0x0a);
	WrShortCmd(PANIDH, 0x0a);

	/* Program Long MAC Address*/
	for (byte i = 0; i < 8; i++) {
		WrShortCmd(EADR0 + i, MACInitParams.PAddress[i]);
	}

	/* select the correct channel */
	WrLongCmd(RFCTRL0, 0x03);
	WrLongCmd(RFCTRL1, 0x02);

	/* setup */
	WrLongCmd(RFCTRL2, 0x80);

#if defined(ENABLE_PA_LNA) && defined(MRF24J40MB)
	// There are special MRF24J40 transceiver output power
	// setting for Microchip MRF24J40MB module.
#if APPLICATION_SITE == EUROPE
	// MRF24J40 output power set to be -14.9dB
	WrLongCmd(RFCTRL3, 0x70);
#else
	// MRF24J40 output power set to be -1.9dB
	WrLongCmd(RFCTRL3, 0x18);
#endif
#else
	// power level to be 0dBms
	WrLongCmd(RFCTRL3, 0x00);
#endif

	/* program RSSI ADC with 2.5 MHz clock */
	WrLongCmd(RFCTRL6, 0x90);

	WrLongCmd(RFCTRL7, 0x80);

	WrLongCmd(RFCTRL8, 0x10);

	WrLongCmd(SCLKDIV, 0x01);

	/* Program CCA mode using RSSI */
	WrShortCmd(BBREG2, 0x80);
	/* Enable the packet RSSI */
	WrShortCmd(BBREG6, 0x40);
	/* Program CCA, RSSI threshold values */
	WrShortCmd(RSSITHCCA, 0x60);

#if defined(ENABLE_PA_LNA)

	WrLongCmd(TESTMODE, 0x0F);

#endif

	WrShortCmd(FFOEN, 0x98);
	WrShortCmd(TXPEMISP, 0x95);

	// wait until the MRF24J40 in receive mode
	do {
		cmd = RdLongCmd(RFSTATE);
	} while ((cmd & 0xE0) != 0xA0);

	WrShortCmd(INTMSK, 0xE6);

#ifdef ENABLE_INDIRECT_MESSAGE
	WrShortCmd(WRITE_ACKTMOUT, 0xB9);
#endif

	// Make RF communication stable under extreme temperatures
	WrLongCmd(RFCTRL0, 0x03);
	WrLongCmd(RFCTRL1, 0x02);

	HdSetChannel(FChannel, 0);

	// Define TURBO_MODE if more bandwidth is required
	// to enable radio to operate to TX/RX maximum
	// 625Kbps
#ifdef TURBO_MODE

	WrShortCmd(BBREG0, 0x01);
	WrShortCmd(BBREG3, 0x38);
	WrShortCmd(BBREG4, 0x5C);

	WrShortCmd(RFCTL,0x04);
	WrShortCmd(RFCTL,0x00);

#endif
	SetDumping(FDumping);
	return true;
}

word TMrf24::getWord(byte *p) {
	word w = *p++;
	w |= (*p << 8);
	return (w);
}

bool TMrf24::HdReceivedPacket(void) {
	//If the stack TX has been busy for a long time then
	//time out the TX because we may have missed the interrupt
	//and don't want to lock up the stack forever
	if (MRF24J40Status.bits.TX_BUSY) {
		if (failureCounter >= FAILURE_COUNTER) {
			failureCounter = 0;
			MRF24J40Status.bits.TX_BUSY = 0;
		} else {
			failureCounter++;
		}
	}

	if (MRF24J40Status.bits.RX_BUFFERED == 1) {
		byte addrMode;
		bool bIntraPAN = true;

		if ((RxBuffer[1] & 0x40) == 0) {
			bIntraPAN = false;
		}
		MACRxPacket.flags.Val[0] = 0;
		MACRxPacket.altSourceAddress = false;

		//Determine the start of the MAC payload
		addrMode = RxBuffer[2] & 0xCC;
		switch (addrMode) {
		case 0xC8: //short dest, long source for P2P only broadcast allows short destination address
			if (RxBuffer[6] == 0xFF && RxBuffer[7] == 0xFF) {
				MACRxPacket.flags.bits.broadcast = 1;
			}
			MACRxPacket.flags.bits.sourcePrsnt = 1;

			if (bIntraPAN) // check if it is intraPAN
			{
				MACRxPacket.SourcePANID = getWord(&RxBuffer[4])
						| (((word) RxBuffer[5]) >> 8);
				MACRxPacket.SourceAddress = &(RxBuffer[8]);

				MACRxPacket.PayloadLen = RxBuffer[0] - 19;
				MACRxPacket.Payload = &(RxBuffer[16]);
			} else {
				MACRxPacket.SourcePANID = getWord(&RxBuffer[8]);
				MACRxPacket.SourceAddress = &(RxBuffer[10]);
				MACRxPacket.PayloadLen = RxBuffer[0] - 21;
				MACRxPacket.Payload = &(RxBuffer[18]);
			}
			break;

		case 0xCC: // long dest, long source
			MACRxPacket.flags.bits.sourcePrsnt = 1;
			if (bIntraPAN) // check if it is intraPAN
			{
				//rxFrame.flags.bits.intraPAN = 1;
				MACRxPacket.SourcePANID = getWord(&RxBuffer[4]);
				MACRxPacket.SourceAddress = &(RxBuffer[14]);
				MACRxPacket.PayloadLen = RxBuffer[0] - 25;
				MACRxPacket.Payload = &(RxBuffer[22]);
			} else {
				MACRxPacket.SourcePANID = getWord(&RxBuffer[14]);
				MACRxPacket.SourceAddress = &(RxBuffer[16]);
				MACRxPacket.PayloadLen = RxBuffer[0] - 27;
				MACRxPacket.Payload = &(RxBuffer[24]);
			}
			break;
		case 0x80:      // short source only. used in beacon
		{
			MACRxPacket.flags.bits.broadcast = 1;
			MACRxPacket.flags.bits.sourcePrsnt = 1;
			MACRxPacket.altSourceAddress = true;
			MACRxPacket.SourcePANID = getWord(&RxBuffer[4]);
			MACRxPacket.SourceAddress = &(RxBuffer[6]);
			MACRxPacket.PayloadLen = RxBuffer[0] - 11;
			MACRxPacket.Payload = &(RxBuffer[8]);
		}
			break;

		case 0x88: // short dest, short source
			if (RxBuffer[6] == 0xFF && RxBuffer[7] == 0xFF) {
				MACRxPacket.flags.bits.broadcast = 1;
			}
			MACRxPacket.flags.bits.sourcePrsnt = 1;
			MACRxPacket.altSourceAddress = true;
			if (bIntraPAN == false) {
				MACRxPacket.SourcePANID = getWord(&RxBuffer[8]);
				MACRxPacket.SourceAddress = &(RxBuffer[10]);
				MACRxPacket.PayloadLen = RxBuffer[0] - 15;
				MACRxPacket.Payload = &(RxBuffer[12]);
			} else {
				MACRxPacket.SourcePANID = getWord(&RxBuffer[4]);
				MACRxPacket.SourceAddress = &(RxBuffer[8]);
				MACRxPacket.PayloadLen = RxBuffer[0] - 13;
				MACRxPacket.Payload = &(RxBuffer[10]);
			}
			break;

		case 0x8C:  // long dest, short source
			MACRxPacket.flags.bits.sourcePrsnt = 1;
			MACRxPacket.altSourceAddress = true;
			if (bIntraPAN) // check if it is intraPAN
			{
				MACRxPacket.SourcePANID = getWord(&RxBuffer[4]);
				MACRxPacket.SourceAddress = &(RxBuffer[13]);
				MACRxPacket.PayloadLen = RxBuffer[0] - 19;
				MACRxPacket.Payload = &(RxBuffer[16]);
			} else {
				MACRxPacket.SourcePANID = getWord(&RxBuffer[13]);
				MACRxPacket.SourceAddress = &(RxBuffer[15]);
				MACRxPacket.PayloadLen = RxBuffer[0] - 21;
				MACRxPacket.Payload = &(RxBuffer[18]);
			}
			break;
		case 0x08: //dest-short, source-none
			// all other addressing mode will not be supported in P2P
		default:
			// not valid addressing mode or no addressing info
			HdDiscardPacket();
			return (false);
		}
		if (RxBuffer[1] & 0x08) {
			HdDiscardPacket(); //zniszcz pakiet gdy jest szyfrowany, pakiety tylko nie szyfrowane
			return false;
		}

		// check the frame type. Only the data and command frame type
		// are supported. Acknowledgement frame type is handled in
		// MRF24J40 transceiver hardware.
		switch (RxBuffer[1] & 0x07) // check frame type
		{
		case 0x01:  // data frame
			MACRxPacket.flags.bits.packetType = PACKET_TYPE_DATA;
			break;
		case 0x03:  // command frame
			MACRxPacket.flags.bits.packetType = PACKET_TYPE_COMMAND;
			break;
		case 0x00:
			// use reserved packet type to represent beacon packet
			MACRxPacket.flags.bits.packetType = PACKET_TYPE_RESERVE;
			break;
		default:    // not support frame type
			HdDiscardPacket();
			return false;
		}
		MACRxPacket.LQIValue = RxBuffer[RxBuffer[0] - 1];
		MACRxPacket.RSSIValue = RxBuffer[RxBuffer[0]];
		return true;
	}
	return false;
}

void TMrf24::HdDiscardPacket(void) {
	//re-enable the ACKS
	MRF24J40Status.bits.RX_BUFFERED = 0;
}

byte GTxbuf[0x100];

bool TMrf24::HdSendPacket(MAC_TRANS_PARAM *Param, byte *MACPayload,
		byte MACPayloadLen) {

	MAC_TRANS_PARAM transParam = *Param;

	if (transParam.flags.bits.broadcast) {
		transParam.altDestAddr = true;
	}

	if (transParam.flags.bits.secEn) {
		transParam.altSrcAddr = false;
	}

	byte frameCtrl_L = 0;
	if (transParam.flags.bits.packetType == PACKET_TYPE_COMMAND) {
		frameCtrl_L = 0x03;
	} else if (transParam.flags.bits.packetType == PACKET_TYPE_DATA) {
		frameCtrl_L = 0x01;
	}

	// decide the header length for different addressing mode
	bool IntraPAN;
	byte headerLength;
	if ((transParam.DestPANID == MAC_PANID) && (MAC_PANID != 0xFFFF)) {
		headerLength = 5;
		frameCtrl_L |= 0x40;
		IntraPAN = true;
	} else {
		headerLength = 7;
		IntraPAN = false;
	}

	headerLength += 2;

	if (transParam.altDestAddr) {
		headerLength += 2;
	} else {
		headerLength += 8;
	}

	if (transParam.altSrcAddr) {
		headerLength += 2;
	} else {
		headerLength += 8;
	}

	if (transParam.flags.bits.secEn) {
		frameCtrl_L |= 0x08;
	}

	if (transParam.flags.bits.ackReq && !transParam.flags.bits.broadcast) {
		frameCtrl_L |= 0x20;
	}

	// use PACKET_TYPE_RESERVE to represent beacon. Fixed format for beacon packet
	if (transParam.flags.bits.packetType == PACKET_TYPE_RESERVE) {
		frameCtrl_L = 0x00;
		headerLength = 7;
		IntraPAN = false;
		transParam.altSrcAddr = true;
		transParam.flags.bits.ackReq = false;
	}

	byte loc = 0;
	WrLongCmd(loc++, headerLength);  // set header length
	// set packet length
	if (transParam.flags.bits.secEn) {
		WrLongCmd(loc++, headerLength + MACPayloadLen + 5);
	} else {
		WrLongCmd(loc++, headerLength + MACPayloadLen);
	}

	WrLongCmd(loc++, frameCtrl_L);  // set frame control LSB

	// set frame control MSB
	if (transParam.flags.bits.packetType == PACKET_TYPE_RESERVE) {
		WrLongCmd(loc++, 0x80); //frameCtrl_H
		// sequence number
		WrLongCmd(loc++, IEEESeqNum++);
	} else {
		if (transParam.altDestAddr && transParam.altSrcAddr) {
			WrLongCmd(loc++, 0x88); //frameCtrl_H
		} else if (transParam.altDestAddr && transParam.altSrcAddr == 0) {
			WrLongCmd(loc++, 0xC8); //frameCtrl_H
		} else if (transParam.altDestAddr == 0 && transParam.altSrcAddr == 1) {
			WrLongCmd(loc++, 0x8C); //frameCtrl_H
		} else {
			WrLongCmd(loc++, 0xCC); //frameCtrl_H
		}

		// sequence number
		WrLongCmd(loc++, IEEESeqNum++);

		// destination PANID
		WrLongCmd(loc++, transParam.DestPANID & 0xff);
		WrLongCmd(loc++, transParam.DestPANID >> 8);

		// destination address
		if (transParam.flags.bits.broadcast) {
			WrLongCmd(loc++, 0xFF);
			WrLongCmd(loc++, 0xFF);
		} else {
			if (transParam.altDestAddr) {
				WrLongCmd(loc++, transParam.DestAddress[0]);
				WrLongCmd(loc++, transParam.DestAddress[1]);
			} else {
				for (int i = 0; i < 8; i++) {
					WrLongCmd(loc++, transParam.DestAddress[i]);
				}
			}
		}
	}

	if (IntraPAN == false) {
		WrLongCmd(loc++, MAC_PANID & 0xff);
		WrLongCmd(loc++, MAC_PANID >> 8);
	}

	// source address
	if (transParam.altSrcAddr) {
		WrLongCmd(loc++, myNetworkAddress & 0xff);
		WrLongCmd(loc++, myNetworkAddress >> 8);
	} else {
		for (int i = 0; i < 8; i++) {
			WrLongCmd(loc++, MACInitParams.PAddress[i]);
		}
	}
	// write the payload
	for (int i = 0; i < MACPayloadLen; i++) {
		WrLongCmd(loc++, MACPayload[i]);
	}

	//odczyt nadawanej ramki
	for (int i = 0; i < loc; i++) {
		GTxbuf[frameCtrl_L] = RdLongCmd(i);
	}

	MRF24J40Status.bits.TX_BUSY = 1;

	// set the trigger value
	int trig;
	if (transParam.flags.bits.ackReq && !transParam.flags.bits.broadcast) {
		trig = 0x05;
		MRF24J40Status.bits.TX_PENDING_ACK = 1;
	} else {
		trig = 0x01;
		MRF24J40Status.bits.TX_PENDING_ACK = 0;
	}

	if (transParam.flags.bits.secEn) {
		trig |= 0x02;
	}

	// now trigger the transmission
	WrShortCmd(TXNMTRIG, trig);

	return true;
}

#if defined(ENABLE_ED_SCAN)
/************************************************************************************
 * Function:
 *      byte MiMAC_ChannelAssessment(byte AssessmentMode)
 *
 * Summary:
 *      This function perform the noise detection on current operating channel
 *
 * Description:
 *      This is the primary MiMAC interface for the protocol layer to
 *      perform the noise detection scan. Not all assessment modes are supported
 *      for all RF transceivers.
 *
 * PreCondition:
 *      MiMAC initialization has been done.
 *
 * Parameters:
 *      byte AssessmentMode -   The mode to perform noise assessment. The possible
 *                              assessment modes are
 *                              * CHANNEL_ASSESSMENT_CARRIER_SENSE Carrier sense detection mode
 *                              * CHANNEL_ASSESSMENT_ENERGY_DETECT Energy detection mode
 *
 * Returns:
 *      A byte to indicate the noise level at current channel.
 *
 * Example:
 *      <code>
 *      NoiseLevel = MiMAC_ChannelAssessment(CHANNEL_ASSESSMENT_CARRIER_SENSE);
 *      </code>
 *
 * Remarks:
 *      None
 *
 *****************************************************************************************/
byte MiMAC_ChannelAssessment(byte AssessmentMode)
{
	byte RSSIcheck;

#if defined(ENABLE_PA_LNA)
	WrLongCmd(TESTMODE, 0x08);             // Disable automatic switch on PA/LNA
	WrShortCmd(GPIODIR, 0x0F);// Set GPIO direction
	WrShortCmd(GPIO, 0x0C);// Enable LNA
#endif

	// calculate RSSI for firmware request
	WrShortCmd(WRITE_BBREG6, 0x80);

	// Firmware Request the RSSI
	RSSIcheck = RdShortCmd (READ_BBREG6);
	while ((RSSIcheck & 0x01) != 0x01)
	{
		RSSIcheck = RdShortCmd (READ_BBREG6);
	}

	// read the RSSI
	RSSIcheck = RdLongCmd(0x210);

	// enable RSSI attached to received packet again after
	// the energy scan is finished
	WrShortCmd(WRITE_BBREG6, 0x40);

#if defined(ENABLE_PA_LNA)
	WrShortCmd(GPIO, 0);
	WrShortCmd(GPIODIR, 0x00);
	WrLongCmd(TESTMODE, 0x0F);
#endif

	return RSSIcheck;
}
#endif

dword t1, t2;

bool TMrf24::HdPowerState(byte PowerState) {
	byte results;

	switch (PowerState) {
	case POWER_STATE_DEEP_SLEEP:
		//;clear the WAKE pin in order to allow the device to go to sleep
		setWake(0);

#if defined(ENABLE_PA_LNA)
		WrLongCmd(TESTMODE, 0x08);         // Disable automatic switch on PA/LNA
		WrShortCmd(GPIODIR, 0x0F);        // Set GPIO direction
		WrShortCmd(GPIO, 0x00);           // Disable PA and LNA
#endif

		// make a power management reset to ensure device goes to sleep
		WrShortCmd(SOFTRST, 0x04);

		//;write the registers required to place the device in sleep
		WrShortCmd(TXBCNINTL, 0x80);
		WrShortCmd(RXFLUSH, 0x60);
		WrShortCmd(SLPACK, 0x80);
		break;

	case POWER_STATE_OPERATE:
		//wake up the device
		setWake(1);

		t1 = gettickcount();
		while (true) {
			if (gettickcount() - t1 > 100) {
				InitHardware();
				HdSetChannel(FChannel, 0);
				HdSetAltAddress(myNetworkAddress, MAC_PANID);
				break;
			}

			results = RdShortCmd(ISRSTS);
			if ((results & 0x40) != 0x00) {
				break;
			}
		}

		while (true) {
			// if timeout, assume the device has waken up
			if (gettickcount() - t1 > 100) {
				InitHardware();
				HdSetChannel(FChannel, 0);
				HdSetAltAddress(myNetworkAddress, MAC_PANID);
				break;
			}
			results = RdLongCmd(RFSTATE);
			if ((results & 0xE0) == 0xA0) {
				break;
			}
		}

		WrShortCmd(RFCTL, 0x04);
		WrShortCmd(RFCTL, 0x00);

#if defined(ENABLE_PA_LNA)
		WrShortCmd(GPIO, 0);
		WrShortCmd(GPIODIR, 0x00);
		WrLongCmd(TESTMODE, 0x0F);
#endif
		break;
	default:
		return (false);
	}
	return (true);
}

/************************************************************************************
 * Function:
 *      bool MiMAC_SetChannel(byte channel, byte offsetFreq)
 *
 * Summary:
 *      This function set the operating channel for the RF transceiver
 *
 * Description:
 *      This is the primary MiMAC interface for the protocol layer to
 *      set the operating frequency of the RF transceiver. Valid channel
 *      number are from 0 to 31. For different frequency band, data rate
 *      and other RF settings, some channels from 0 to 31 might be
 *      unavailable. Paramater offsetFreq is used to fine tune the center
 *      frequency across the frequency band. For transceivers that follow
 *      strict definition of channels, this parameter may be discarded.
 *      The center frequency is calculated as
 *      (LowestFrequency + Channel * ChannelGap + offsetFreq)
 *
 * PreCondition:
 *      Hardware initialization on MCU has been done.
 *
 * Parameters:
 *      byte channel -  Channel number. Range from 0 to 31. Not all channels
 *                      are available under all conditions.
 *      byte offsetFreq -   Offset frequency used to fine tune the center
 *                          frequency. May not apply to all RF transceivers
 *
 * Returns:
 *      A boolean to indicates if channel setting is successful.
 *
 * Example:
 *      <code>
 *      // Set center frequency to be exactly channel 12
 *      MiMAC_SetChannel(12, 0);
 *      </code>
 *
 * Remarks:
 *      None
 *
 *****************************************************************************************/
bool TMrf24::HdSetChannel(byte channel, byte offsetFreq) {
	if (channel < 11 || channel > 26) {
		return false;
	}

#if defined(ENABLE_PA_LNA) && defined(MRF24J40MB)
	if( channel == 26 )
	{
		return false;
	}
#endif
	//printf("\r\nZigBee SetChannel = %u, (%u+11)\r\n",channel,channel-11);
	WrLongCmd(RFCTRL0, ((channel - 11) << 4) | 0x03);
	WrShortCmd(RFCTL, 0x04);
	WrShortCmd(RFCTL, 0x00);
	return (true);
}

/************************************************************************************
 * Function:
 *      bool MiMAC_SetPower(byte outputPower)
 *
 * Summary:
 *      This function set the output power for the RF transceiver
 *
 * Description:
 *      This is the primary MiMAC interface for the protocol layer to
 *      set the output power for the RF transceiver. Whether the RF
 *      transceiver can adjust output power depends on the hardware
 *      implementation.
 *
 * PreCondition:
 *      MiMAC initialization has been done.
 *
 * Parameters:
 *      byte outputPower -  RF transceiver output power.
 *
 * Returns:
 *      A boolean to indicates if setting output power is successful.
 *
 * Example:
 *      <code>
 *      // Set output power to be 0dBm
 *      MiMAC_SetPower(TX_POWER_0_DB);
 *      </code>
 *
 * Remarks:
 *      None
 *
 *****************************************************************************************/
bool TMrf24::SetDumping(int aDumping) {
	byte reg;
	byte tmp;

	if (aDumping < 0)
		aDumping = 0;
	if (aDumping > MAX_DUMPING)
		aDumping = MAX_DUMPING;
	FDumping = aDumping;

	tmp = aDumping % 10;
	reg = (aDumping / 10) << 6;
	if (tmp > 5) {
		reg += 0x38;
	} else if (tmp > 4) {
		reg += 0x30;
	} else if (tmp > 3) {
		reg += 0x28;
	} else if (tmp > 2) {
		reg += 0x20;
	} else if (tmp > 1) {
		reg += 0x18;
	} else if (tmp > 0) {
		reg += 0x10;
	}

	WrLongCmd(RFCTRL3, reg);
	//printf("\r\nZigBee Dumping = %u,reg=0x%02X\r\n",aDumping,reg);
	return true;
}

/************************************************************************************
 * Function:
 *      bool MiMAC_SetAltAddress(byte *Address, byte *PANID)
 *
 * Summary:
 *      This function set the alternative network address and PAN identifier if
 *      applicable
 *
 * Description:
 *      This is the primary MiMAC interface for the protocol layer to
 *      set alternative network address and/or PAN identifier. This function
 *      call applies to only IEEE 802.15.4 compliant RF transceivers. In case
 *      alternative network address is not supported, this function will return
 *      false.
 *
 * PreCondition:
 *      MiMAC initialization has been done.
 *
 * Parameters:
 *      byte * Address -    The alternative network address of the host device.
 *      byte * PANID -      The PAN identifier of the host device
 *
 * Returns:
 *      A boolean to indicates if setting alternative network address is successful.
 *
 * Example:
 *      <code>
 *      word NetworkAddress = 0x0000;
 *      word PANID = 0x1234;
 *      MiMAC_SetAltAddress(&NetworkAddress, &PANID);
 *      </code>
 *
 * Remarks:
 *      None
 *
 *****************************************************************************************/
bool TMrf24::HdSetAltAddress(word Address, word PANID) {
	MAC_PANID = PANID;
	myNetworkAddress = Address;

	WrShortCmd(SADRL, myNetworkAddress & 0xff);
	WrShortCmd(SADRH, myNetworkAddress >> 8);
	WrShortCmd(PANIDL, MAC_PANID & 0xff);
	WrShortCmd(PANIDH, MAC_PANID >> 8);
	return true;
}

int Mrf24IrqCnt;
int Mrf24RxIrqCnt;
int Mrf24TxIrqCnt;
int Mrf24MemIrq;

void TMrf24::IntFunc() {
	Mrf24IrqCnt++;
	int a = 0;
	if (RdINT())
		a |= 0x01;
	byte IrqSts = RdShortCmd(ISRSTS);
	if (RdINT())
		a |= 0x02;
	Mrf24MemIrq = a;

	//if the TX interrupt was triggered
	if (IrqSts & 0x01) //TXIF
			{
		Mrf24TxIrqCnt++;

		//clear the busy flag indicating the transmission was complete
		MRF24J40Status.bits.TX_BUSY = 0;

		failureCounter = 0;

#ifndef TARGET_SMALL
		//if we were waiting for an ACK
		if (MRF24J40Status.bits.TX_PENDING_ACK) {
			BYTE_VAL results;

			//read out the results of the transmission
			results.Val = RdShortCmd(TXSR);

			if (results.bits.b0 == 1) {
				//the transmission wasn't successful and the number
				//of retries is located in bits 7-6 of TXSR
				MRF24J40Status.bits.TX_FAIL = 1;
			}

			//transmission finished
			//clear that I am pending an ACK, already got it
			MRF24J40Status.bits.TX_PENDING_ACK = 0;
		}
#endif
	}

	//if the RX interrupt was triggered
	if (IrqSts & 0x08) { //RXIF
		Mrf24RxIrqCnt++;
		if (MRF24J40Status.bits.RX_BUFFERED == 0) {
			//If the part is enabled for receiving packets right now
			//(not pending an ACK)
			//indicate that we have a packet in the buffer pending to
			//be read into the buffer from the FIFO
			WrShortCmd(BBREG1, 0x04);

			//get the size of the packet
			//2 more bytes for RSSI and LQI reading
			RxBuffer[0] = RdLongCmd(0x300) + 2;
			if (RxBuffer[0] < RX_PACKET_SIZE) {
				//indicate that data is now stored in the buffer
				MRF24J40Status.bits.RX_BUFFERED = 1;

				//copy all of the data from the FIFO into the RxBuffer, plus RSSI and LQI
				for (byte i = 1; i <= RxBuffer[0] + 2; i++) {
					RxBuffer[i] = RdLongCmd(0x300 + i);
				}
				WrShortCmd(RXFLUSH, 0x01);
			} else {
				//else it was a larger packet than we can receive
				//flush it
				WrShortCmd(RXFLUSH, 0x01);
			}
			// enable radio to receive next packet
			WrShortCmd(BBREG1, 0x00);
		} else {
			//else if the RX is not enabled then we need to flush this packet
			//flush the buffer
			WrShortCmd(RXFLUSH, 0x01);
		}      //end of RX_BUFFERED check
	}

	if (IrqSts & 0x10) { //SECIF
		WrShortCmd(SECCR0, 0x80); // ignore the packet
		//MRF24J40Status.bits.RX_IGNORE_SECURITY = 1;
	}
}

bool TMrf24::HdInit(MACINIT_PARAM *initValue) {
	MACInitParams = *initValue;
	IEEESeqNum = GetRandomizeByte();
	bool st = InitHardware(initValue->Channel, initValue->Dumping);
	MRF24J40Status.Val = 0;
	return (st);
}

void TMrf24::RdShortMem(byte *mem) {
	for (int i = 0; i < MRF24_SHORT_MEM_SIZE; i++) {
		mem[i] = RdShortCmd(i);

	}
}

void TMrf24::RdLongMem(byte *mem) {
	for (int i = 0; i < MRF24_LONG_MEM_SIZE; i++) {
		mem[i] = RdLongCmd(0x200 + i);

	}
}

void TMrf24::WrCSMACR(byte a){
	WrShortCmd(CSMACR,a);
}



void TMrf24::Mrf24Tick(){
	if (!RdINT()){
		IntFunc();
	}

}
