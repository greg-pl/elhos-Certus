#ifndef NOTRACE
#define NOTRACE
#endif

#include "string.h"
#include "trace.h"
#include "dbgu.h"
#include "aic.h"
#include "pio_it.h"

#include "board.h"
#include "gtypes.h"
#include "USBHdDriver.h"
#include "USBGenericRequest.h"
#include "ErrorsDef.h"
#include "noinit.h"

// ---------------------------------
// dyskusja na temat  SET_CSR
// ---------------------------------
// http://www.keil.com/forum/15376/
// ---------------------------------

/*
 Macros: UDP_CSR register access
 CLEAR_CSR - Clears the specified bit(s) in the UDP_CSR register.
 SET_CSR - Sets the specified bit(s) in the UDP_CSR register.
 */

int csr_flag;

extern "C" void PinUp(byte pinNr);
extern "C" void PinDn(byte pinNr);

int CsrHistClr[25];
int CsrHistSet[25];
int csrSetErr;
int csrClearErr;

#define CLEAR_CSR(endpoint, flags) \
    { \
        volatile unsigned int reg; \
        int n;\
        \
        csr_flag=0x103;\
        reg = AT91C_BASE_UDP->UDP_CSR[endpoint]; \
        reg &= ~(flags); \
        reg |= (AT91C_UDP_RX_DATA_BK0 | AT91C_UDP_RX_DATA_BK1); \
        AT91C_BASE_UDP->UDP_CSR[endpoint] = reg; \
        n=0;\
        while ( (AT91C_BASE_UDP->UDP_CSR[endpoint] & (flags)) == (flags) )\
        { if (++n>20) {csrClearErr++;  break;}; };\
        CsrHistClr[n]++;\
        csr_flag=0x104;\
    }

#define SET_CSR(endpoint, flags) \
    { \
        volatile unsigned int reg; \
        int n;\
        \
        csr_flag=0x101;\
        reg = AT91C_BASE_UDP->UDP_CSR[endpoint] ; \
        reg |= (flags); \
        reg |= (AT91C_UDP_RX_DATA_BK0 | AT91C_UDP_RX_DATA_BK1); \
        AT91C_BASE_UDP->UDP_CSR[endpoint] = reg; \
        n=0;\
        while ( (AT91C_BASE_UDP->UDP_CSR[endpoint] & (flags)) != (flags) )\
        { if (++n>20) {csrSetErr++;  break;}; };\
        CsrHistSet[n]++;\
        csr_flag=0x102;\
    }

void SET_CSR2(byte endpoint, dword flags) {
	volatile unsigned int reg;

	csr_flag = 0x101;
	reg = AT91C_BASE_UDP->UDP_CSR[endpoint];
	reg |= (flags);
	reg |= (AT91C_UDP_RX_DATA_BK0 | AT91C_UDP_RX_DATA_BK1);
	AT91C_BASE_UDP->UDP_CSR[endpoint] = reg;
	while ((AT91C_BASE_UDP->UDP_CSR[endpoint] & (flags)) != (flags))
		;

	csr_flag = 0x102;
}

/* interrupt locking policy */
#define ARM_INT_KEY_TYPE         unsigned int

#ifdef __thumb__

#define ARM_INT_LOCK(key_)   ((key_) = ARM_int_lock_SYS())
#define ARM_INT_UNLOCK(key_) (ARM_int_unlock_SYS(key_))

ARM_INT_KEY_TYPE ARM_int_lock_SYS(void);
void ARM_int_unlock_SYS(ARM_INT_KEY_TYPE key);

#else
//        asm("MSR cpsr_c,#(0x1F | 0x80 | 0x40)");
#define ARM_INT_LOCK(key_)   ({ \
        asm("MRS %0,cpsr" : "=r" (key_)); \
        asm("MSR cpsr_c,#(0x13 | 0x80 | 0x40)"); \
    })
#define ARM_INT_UNLOCK(key_) asm("MSR cpsr_c,%0" : : "r" (key_))

#endif

volatile int NopCnt;

#define SET_CSR_TXPKTRDY(endpoint) \
    { \
        volatile unsigned int reg; \
        reg = AT91C_BASE_UDP->UDP_CSR[endpoint] ; \
        reg |= AT91C_UDP_TXPKTRDY; \
        reg |= (AT91C_UDP_RX_DATA_BK0 | AT91C_UDP_RX_DATA_BK1); \
        AT91C_BASE_UDP->UDP_CSR[endpoint] = reg; \
        NopCnt++; \
        NopCnt++; \
        NopCnt++; \
        NopCnt++; \
    }

//---------------------------------------------------------------------------------
//  TEndPoint
//---------------------------------------------------------------------------------
TEndPoint::TEndPoint(TEndPointOwner *aOwner, TUSBHdDriver *aDriver, byte epnum) {
	SET_OWN_NAME("TEndPoint");
	FOwner = aOwner;
	Feptnum = epnum;
	FDriver = aDriver;
}

bool TEndPoint::IsWorking() {
	return ((Fstate == epRECEIVING) || (Fstate == epSENDING));
}

void TEndPoint::EndOfTransfer(char status) {
	byte tmp;

	if (IsWorking()) {
		Ftransfer.Status = status;
		trace_LOG(trace_INFO, "EoT ");
		tmp = Fstate;
		Fstate = epIDLE;
		switch (tmp) {
		case epRECEIVING:
			FOwner->OnDataRecived(this, &Ftransfer);
			break;
		case epSENDING:
			FOwner->OnDataSended(this, &Ftransfer);
			break;
		}
	}
}

void TEndPoint::ClearRxFlag() {
	// Clear flag and change banks
	if (Fbank == 0) {
		//CLEAR_CSR(eptnum, AT91C_UDP_RX_DATA_BK0);
		AT91C_BASE_UDP->UDP_CSR[Feptnum] &= ~AT91C_UDP_RX_DATA_BK0;
		while ((AT91C_BASE_UDP->UDP_CSR[Feptnum] & AT91C_UDP_RX_DATA_BK0) == AT91C_UDP_RX_DATA_BK0)
			;

		if (BOARD_USB_ENDPOINTS_BANKS(Feptnum) > 1) {
			Fbank = 1;
		}
	} else {
		//CLEAR_CSR(Feptnum, AT91C_UDP_RX_DATA_BK1);
		AT91C_BASE_UDP->UDP_CSR[Feptnum] &= ~AT91C_UDP_RX_DATA_BK1;
		while ((AT91C_BASE_UDP->UDP_CSR[Feptnum] & AT91C_UDP_RX_DATA_BK1) == AT91C_UDP_RX_DATA_BK1)
			;
		Fbank = 0;
	}
}

void TEndPoint::WritePayload() {
	int size;

	// Get the number of bytes to send
	size = Ftransfer.remaining;
	if (size > FMaxPackedSize) {
		size = FMaxPackedSize;
	}

	// Update transfer descriptor information
	Ftransfer.buffered += size;
	Ftransfer.remaining -= size;

	// Write packet in the FIFO buffer
	while (size > 0) {
		AT91C_BASE_UDP->UDP_FDR[Feptnum] = *(Ftransfer.data);
		Ftransfer.data++;
		size--;
	}
}

/*
 Function: UDP_ReadPayload - Reads a data payload from the current FIFO buffer of an endpoint.
 Parameters: size - Size of the data to read.
 */
void TEndPoint::ReadPayload(int size) {
	// Check that the requested size is not bigger than the remaining transfer
	if (size > Ftransfer.remaining) {
		Ftransfer.buffered += size - Ftransfer.remaining;
		size = Ftransfer.remaining;
	}

	// Update transfer descriptor information
	Ftransfer.remaining -= size;
	Ftransfer.transferred += size;

	while (size > 0) // Retrieve packet
	{
		*(Ftransfer.data) = (char) AT91C_BASE_UDP->UDP_FDR[Feptnum];
		Ftransfer.data++;
		size--;
	}
}

void TEndPoint::ResetEndpoint() {
	Ftransfer.data = 0;
	Ftransfer.transferred = -1;
	Ftransfer.buffered = -1;
	Ftransfer.remaining = -1;
	Ftransfer.Sender = 0;
	Ftransfer.Tag = 0;

	// Reset endpoint state
	Fbank = 0;
	Fstate = epDISABLED;
}

void TEndPoint::DisableEndpoint() {
	// Disable each endpoint, terminating any pending transfer
	EndOfTransfer(stUSB_Aborted);
	Fstate = epDISABLED;
}

/*
 Returns: 1 if the current transfer on the given endpoint is complete; otherwise
 0.
 */
bool TEndPoint::IsTransferFinished() {
	// Check if it is a Control endpoint
	//  -> Control endpoint must always finish their transfer with a zero-length
	//     packet
	if ((AT91C_BASE_UDP->UDP_CSR[Feptnum] & AT91C_UDP_EPTYPE) == AT91C_UDP_EPTYPE_CTRL) {
		return (Ftransfer.buffered < FMaxPackedSize);
	} else  // Other endpoints only need to transfer all the data
	{
		return ((Ftransfer.buffered <= FMaxPackedSize) && (Ftransfer.remaining == 0));
	}
}

void TEndPoint::ReadRequest(TUSBRequest *request) {
	byte *data, a;
	byte i;

	data = (byte *) &(request->R);
	for (i = 0; i < 8; i++) {
		a = (byte) AT91C_BASE_UDP->UDP_FDR[0];
		*data++ = a;
	}
}

#define UDP_RXDATA              (AT91C_UDP_RX_DATA_BK0 | AT91C_UDP_RX_DATA_BK1)

void TEndPoint::HdIrqHandler() {
	TUSBRequest request;
	dword status;
	word size;

	trace_LOG(trace_INFO, "Ept%d ", Feptnum);

	status = AT91C_BASE_UDP->UDP_CSR[Feptnum];

	// Handle interrupts`
	// IN packet sent
	if ((status & AT91C_UDP_TXCOMP) != 0) {
		trace_LOG(trace_INFO, "Wr ");
		if (Fstate == epSENDING) {
			if (IsTransferFinished()) {
				trace_LOG(trace_INFO, "%d ", Ftransfer.buffered);

				Ftransfer.transferred += Ftransfer.buffered;
				Ftransfer.buffered = 0;

				// Disable interrupt if this is not a control endpoint
				if ((status & AT91C_UDP_EPTYPE) != AT91C_UDP_EPTYPE_CTRL) {
					AT91C_BASE_UDP->UDP_IDR = 1 << Feptnum;
				}

				EndOfTransfer(stOK);
				CLEAR_CSR(Feptnum, AT91C_UDP_TXCOMP);
			} else {
				// Transfer remaining data
				trace_LOG(trace_INFO, "%d ", FMaxPackedSize);

				Ftransfer.transferred += FMaxPackedSize;
				Ftransfer.buffered -= FMaxPackedSize;

				// Send next packet
				if (BOARD_USB_ENDPOINTS_BANKS(Feptnum) == 1) {
					// No double buffering
					WritePayload();
					SET_CSR_TXPKTRDY(Feptnum);
					CLEAR_CSR(Feptnum, AT91C_UDP_TXCOMP);
				} else {
					// Double buffering
					SET_CSR_TXPKTRDY(Feptnum);
					CLEAR_CSR(Feptnum, AT91C_UDP_TXCOMP);
					WritePayload();
				}
			}
		} else {
			// Acknowledge interrupt
			CLEAR_CSR(Feptnum, AT91C_UDP_TXCOMP);
		}
	}

	// OUT packet received
	if ((status & UDP_RXDATA) != 0) {
		trace_LOG(trace_INFO, "Rd ");

		// Check that the endpoint is in Receiving state
		if (Fstate != epRECEIVING) {
			// Check if an ACK has been received on a Control endpoint
			if (((status & AT91C_UDP_EPTYPE) == AT91C_UDP_EPTYPE_CTRL) && ((status & AT91C_UDP_RXBYTECNT) == 0)) {
				// Acknowledge the data and finish the current transfer
				trace_LOG(trace_INFO, "Ack ");
				ClearRxFlag();
				EndOfTransfer(stOK);
			} else if ((status & AT91C_UDP_FORCESTALL) != 0) // Check if the data has been STALLed
					{
				// Discard STALLed data
				trace_LOG(trace_INFO, "Disc ");
				ClearRxFlag();
			} else  // NAK the data
			{
				trace_LOG(trace_INFO, "Nak ");
				AT91C_BASE_UDP->UDP_IDR = 1 << Feptnum;
			}
		} else  // Endpoint is in Read state
		{
			// Retrieve data and store it into the current transfer buffer
			size = (word) (status >> 16);
			trace_LOG(trace_INFO, "%d ", size);
			ReadPayload(size);
			ClearRxFlag();

			// Check if the transfer is finished
			if ((Ftransfer.remaining == 0) || (size < FMaxPackedSize)) {
				// Disable interrupt if this is not a control endpoint
				if ((status & AT91C_UDP_EPTYPE) != AT91C_UDP_EPTYPE_CTRL) {
					AT91C_BASE_UDP->UDP_IDR = 1 << Feptnum;
				}
				EndOfTransfer(stOK);
			}
		}
	}

	// SETUP packet received
	if ((status & AT91C_UDP_RXSETUP) != 0) {
		trace_LOG(trace_INFO, "Stp ");

		// If a transfer was pending, complete it
		// Handles the case where during the status phase of a control write
		// transfer, the host receives the device ZLP and ack it, but the ack
		// is not received by the device
		EndOfTransfer(stOK);
		ReadRequest(&request);

		// Set the DIR bit before clearing RXSETUP in Control IN sequence
		if (request.GetDirection() == USBGenericRequest_IN) {
			SET_CSR(Feptnum, AT91C_UDP_DIR);
		}CLEAR_CSR(Feptnum, AT91C_UDP_RXSETUP);

		FDriver->RequestReceived(&request);
	}

	// STALL sent
	if ((status & AT91C_UDP_STALLSENT) != 0) {
		trace_LOG(trace_INFO, "Sta ");
		// If the endpoint is not halted, clear the STALL condition
		CLEAR_CSR(Feptnum, AT91C_UDP_STALLSENT);
		if (Fstate != epHALTED) {
			CLEAR_CSR(Feptnum, AT91C_UDP_FORCESTALL);
		}
	}
}

void TEndPoint::HdConfigureEndpoint(byte type, bool direction, word size) {
	FMaxPackedSize = size;
	ARM_INT_KEY_TYPE int_lock_key;

	// Abort the current transfer is the endpoint was configured and in
	// Write or Read state
	EndOfTransfer(stUSB_Reset);
	Fstate = epIDLE;

	// Reset Endpoint Fifos
	AT91C_BASE_UDP->UDP_RSTEP |= (1 << Feptnum);
	AT91C_BASE_UDP->UDP_RSTEP &= ~(1 << Feptnum);

	// Configure endpoint
	ARM_INT_LOCK(int_lock_key);
	// lock interrupts
	SET_CSR(Feptnum, (dword)(AT91C_UDP_EPEDS | (type << 8) | ((direction & 0x01) << 10)));
	//!!Tu wisi
	ARM_INT_UNLOCK(int_lock_key);
	// put interrupt lock back into previous state
	if (type == TUSBDescr::CONTROL) {
		AT91C_BASE_UDP->UDP_IER = (1 << Feptnum);
	} trace_LOG(trace_INFO, "CfgEpt%d ", Feptnum);
}

int TEndPoint::HdWrite(const void *Sender, int Tag, const void *data, dword size) {
	// Check that the endpoint is in Idle state
	if (Fstate != epIDLE) {
		return (stUSB_Locked);
	}

	trace_LOG(trace_INFO, "Write%d(%u) ", Feptnum, size);

	// Setup the transfer descriptor
	Ftransfer.data = (char *) data;
	Ftransfer.remaining = size;
	Ftransfer.buffered = 0;
	Ftransfer.transferred = 0;
	Ftransfer.Sender = Sender;
	Ftransfer.Tag = Tag;

	// Send the first packet
	Fstate = epSENDING;
	while ((AT91C_BASE_UDP->UDP_CSR[Feptnum] & AT91C_UDP_TXPKTRDY) == AT91C_UDP_TXPKTRDY)
		;
	WritePayload();
	SET_CSR_TXPKTRDY(Feptnum);

	// If double buffering is enabled and there is data remaining,
	// prepare another packet
	if ((BOARD_USB_ENDPOINTS_BANKS(Feptnum) > 1) && (Ftransfer.remaining > 0)) {
		WritePayload();
	}

	// Enable interrupt on endpoint
	AT91C_BASE_UDP->UDP_IER = 1 << Feptnum;

	return (stOK);
}

int TEndPoint::HdRead(const void *Sender, int Tag, void *data, dword size) {
	if (Fstate != epIDLE) {
		return (stUSB_Locked);
	}

	trace_LOG(trace_INFO, "Read%u(%u) ", (unsigned int) Feptnum, size);

	// Endpoint enters Receiving state
	Fstate = epRECEIVING;

	// Set the transfer descriptor
	Ftransfer.data = (char*) data;
	Ftransfer.remaining = size;
	Ftransfer.buffered = 0;
	Ftransfer.transferred = 0;
	Ftransfer.Sender = Sender;
	Ftransfer.Tag = Tag;

	// Enable interrupt on endpoint
	AT91C_BASE_UDP->UDP_IER = 1 << Feptnum;

	return (stOK);
}

void TEndPoint::HdHalt() {
	// Check that endpoint is enabled and not already in Halt state
	if ((Fstate != epDISABLED) && (Fstate != epHALTED)) {
		trace_LOG(trace_INFO, "Halt%d ", Feptnum);

		// Abort the current transfer if necessary
		EndOfTransfer(stUSB_Aborted);

		// Put endpoint into Halt state
		SET_CSR(Feptnum, AT91C_UDP_FORCESTALL);
		Fstate = epHALTED;

		// Enable the endpoint interrupt
		AT91C_BASE_UDP->UDP_IER = 1 << Feptnum;
	}
}

void TEndPoint::HdUnhalt() {
	// Check if the endpoint is enabled
	if (Fstate != epDISABLED) {
		trace_LOG(trace_INFO, "Unhalt%d ", Feptnum);

		// Return endpoint to Idle state
		Fstate = epIDLE;

		// Clear FORCESTALL flag
		CLEAR_CSR(Feptnum, AT91C_UDP_FORCESTALL);

		// Reset Endpoint Fifos, beware this is a 2 steps operation
		AT91C_BASE_UDP->UDP_RSTEP |= 1 << Feptnum;
		AT91C_BASE_UDP->UDP_RSTEP &= ~(1 << Feptnum);
	}
}

bool TEndPoint::HdIsHalted() {
	if (Fstate == epHALTED) {
		return (true);
	} else {
		return (false);
	}
}

int TEndPoint::HdStall() {
	// Check that endpoint is in Idle state
	if (Fstate != epIDLE) {
		trace_LOG(trace_WARNING, "USBD_Stall: Endpoint%d locked\n\r", Feptnum);
		return (stUSB_Locked);
	} trace_LOG(trace_INFO, "Stall%d ", Feptnum);SET_CSR(Feptnum, AT91C_UDP_FORCESTALL);

	return (stOK);
}

//---------------------------------------------------------------------------------
//  TUSBHdDriver
//---------------------------------------------------------------------------------

int UsbCnt, VBusCnt;
const Pin USBPin[] = {
		PIN_USB
};
word VBusIrqFlag;
word UsbIrqFlag;

TUSBHdDriver *pUSBHdDriver;

void USB_ISR() {
	UsbIrqFlag = 0x101;
	UsbCnt++;
	pUSBHdDriver->HdInterruptHandler();
	UsbIrqFlag = 0x102;
}

void ISR_Vbus(const Pin *pin) {
	VBusIrqFlag = 0x101;
	VBusCnt++;
	pUSBHdDriver->VBusInterruptHandler();
	VBusIrqFlag = 0x102;
}

TUSBHdDriver::TUSBHdDriver() {
	byte i;

	pUSBHdDriver = this;
	for (i = 0; i < BOARD_USB_NUMENDPOINTS; i++) {
		endpoints[i] = NULL;
	}
}

TUSBHdDriver::~TUSBHdDriver() {

}

void TUSBHdDriver::EnablePeripheralClock() {
	AT91C_BASE_PMC->PMC_PCER = 1 << AT91C_ID_UDP;
}

void TUSBHdDriver::DisablePeripheralClock() {
	AT91C_BASE_PMC->PMC_PCDR = 1 << AT91C_ID_UDP;
}

void TUSBHdDriver::EnableUsbClock() {
	AT91C_BASE_PMC->PMC_SCER = AT91C_PMC_UDP;
}

void TUSBHdDriver::DisableUsbClock() {
	AT91C_BASE_PMC->PMC_SCDR = AT91C_PMC_UDP;
}

void TUSBHdDriver::EnableTransceiver() {
	AT91C_BASE_UDP->UDP_TXVC &= ~AT91C_UDP_TXVDIS;
}

void TUSBHdDriver::DisableTransceiver() {
	AT91C_BASE_UDP->UDP_TXVC |= AT91C_UDP_TXVDIS;
}

void TUSBHdDriver::ResetEndpoints() {
	byte i;

	for (i = 0; i < BOARD_USB_NUMENDPOINTS; i++) {
		endpoints[i]->ResetEndpoint();
	}
}

void TUSBHdDriver::DisableEndpoints() {
	byte i;

	for (i = 0; i < BOARD_USB_NUMENDPOINTS; i++) {
		endpoints[i]->DisableEndpoint();
	}
}

void TUSBHdDriver::HdConfigureEndpoint(TUSBDescr *descriptor) {
	byte eptnum;
	byte type;
	bool direction;
	word size;

	// NULL descriptor -> Control endpoint 0
	if (descriptor == 0) {
		eptnum = 0;
		type = TUSBDescr::CONTROL;
		direction = 0;
		size = BOARD_USB_ENDPOINTS_MAXPACKETSIZE(0);
	} else {
		eptnum = descriptor->GetNumber();
		type = descriptor->GetEndpType();
		direction = descriptor->GetDirection();
		size = descriptor->GetMaxPacketSize();
	}
	endpoints[eptnum]->HdConfigureEndpoint(type, direction, size);
}

void TUSBHdDriver::RequestReceived(TUSBRequest *R) {

}

void TUSBHdDriver::VBusInterruptHandler() {
	trace_LOG(trace_INFO, "VBUS ");

	if (FStartedFlag) {
		if (PIO_Get(&USBPin[pinVBUS])) {
			HdConnect();
		} else {
			HdDisconnect();
		}
	}
}

void TUSBHdDriver::HdInterruptHandler() {
	dword status;
	int eptnum;

	// Get interrupt status
	// Some interrupts may get masked depending on the device state
	status = AT91C_BASE_UDP->UDP_ISR;
	status &= AT91C_BASE_UDP->UDP_IMR;

	if (deviceState < STATE_POWERED) {
		status &= AT91C_UDP_WAKEUP | AT91C_UDP_RXRSM;
		AT91C_BASE_UDP->UDP_ICR = ~status;
	}

	// Return immediately if there is no interrupt to service
	if (status == 0) {
		return;
	}

	// Toggle USB LED if the device is active
	trace_LOG(trace_INFO, "Hlr ");
	if (deviceState >= STATE_POWERED) {
		// LED_Set(USBD_LEDUSB);
	}

	// Service interrupts

	// Start Of Frame (SOF)
	/*
	 if (ISSET(dStatus, AT91C_UDP_SOFINT)) {

	 trace_LOG(trace_DEBUG, "SOF");

	 // Invoke the SOF callback
	 USB_StartOfFrameCallback(pUsb);

	 // Acknowledge interrupt
	 AT91C_BASE_UDP->UDP_ICR = AT91C_UDP_SOFINT;
	 dStatus &= ~AT91C_UDP_SOFINT;
	 }
	 */
	// Suspend
	// This interrupt is always treated last (hence the '==')
	if (status == AT91C_UDP_RXSUSP) {
		trace_LOG(trace_INFO, "Susp ");

		// Don't do anything if the device is already suspended
		if (deviceState != STATE_SUSPENDED) {
			// The device enters the Suspended state
			// Enable wakeup
			AT91C_BASE_UDP->UDP_IER = AT91C_UDP_WAKEUP | AT91C_UDP_RXRSM;

			// Acknowledge interrupt
			AT91C_BASE_UDP->UDP_ICR = AT91C_UDP_RXSUSP;

			// Switch to the Suspended state
			previousDeviceState = deviceState;
			deviceState = STATE_SUSPENDED;
			DisableTransceiver();
			DisablePeripheralClock();
			DisableUsbClock();
			// Invoke the Suspended callback
		}
	} else if ((status & (AT91C_UDP_WAKEUP | AT91C_UDP_RXRSM)) != 0)  // Resume
			{
		trace_LOG(trace_INFO, "Res ");

		// Don't do anything if the device was not suspended
		if (deviceState == STATE_SUSPENDED) {
			// The device enters its previous state
			EnablePeripheralClock();
			EnableUsbClock();

			// Enable the transceiver if the device was past the Default
			// state
			deviceState = previousDeviceState;
			if (deviceState >= STATE_DEFAULT) {
				EnableTransceiver();
			}
		}

		// Clear and disable resume interrupts
		AT91C_BASE_UDP->UDP_ICR = AT91C_UDP_WAKEUP | AT91C_UDP_RXRSM | AT91C_UDP_RXSUSP;
		AT91C_BASE_UDP->UDP_IDR = AT91C_UDP_WAKEUP | AT91C_UDP_RXRSM;
	} else if ((status & AT91C_UDP_ENDBUSRES) != 0)  // End of bus reset
			{
		trace_LOG(trace_INFO, "EoBRes ");
		// The device enters the Default state
		deviceState = STATE_DEFAULT;
		EnableTransceiver();
		ResetEndpoints();
		DisableEndpoints();
		HdConfigureEndpoint(0);

		// Flush and enable the Suspend interrupt
		AT91C_BASE_UDP->UDP_ICR = AT91C_UDP_WAKEUP | AT91C_UDP_RXRSM | AT91C_UDP_RXSUSP;
		AT91C_BASE_UDP->UDP_IER = AT91C_UDP_RXSUSP;

		//// Enable the Start Of Frame (SOF) interrupt if needed
		//if (pUsb->pCallbacks->startOfFrame != 0) {
		//
		//    AT91C_BASE_UDP->UDP_IER = AT91C_UDP_SOFINT;
		//}

		// Invoke the Reset callback

		// Acknowledge end of bus reset interrupt
		AT91C_BASE_UDP->UDP_ICR = AT91C_UDP_ENDBUSRES;
	} else  // Endpoint interrupts
	{
		eptnum = 0;
		while (status != 0) {
			if ((status & (1 << eptnum)) != 0) {
				endpoints[eptnum]->HdIrqHandler();
				status &= ~(1 << eptnum);
			}
			eptnum++;
		}
	}

	trace_LOG(trace_INFO, "\r\n");
}

TEndPoint *TUSBHdDriver::getEndPoint(byte eptnum) {
	return (endpoints[eptnum]);
}

void TUSBHdDriver::AddEndPoint(TEndPoint *ept) {
	endpoints[ept->eptnum()] = ept;
}

void TUSBHdDriver::HdRemoteWakeUp() {
	EnablePeripheralClock();
	EnableUsbClock();
	EnableTransceiver();

	trace_LOG(trace_INFO, "RWUp ");

	// Activates a remote wakeup (edge on ESR), then clear ESR
	AT91C_BASE_UDP->UDP_GLBSTATE |= AT91C_UDP_ESR;
	AT91C_BASE_UDP->UDP_GLBSTATE &= ~AT91C_UDP_ESR;
}

void TUSBHdDriver::HdSetAddress(byte address) //USBD_SetAddress
{
	trace_LOG(trace_INFO, "SetAddr(%d) ", address);

	// Set address
	AT91C_BASE_UDP->UDP_FADDR = AT91C_UDP_FEN | address;

	if (address == 0)  // If the address is 0, the device returns to the Default state
			{
		AT91C_BASE_UDP->UDP_GLBSTATE = 0;
		deviceState = STATE_DEFAULT;
		trace_LOG(trace_INFO,"STATE_DEFAULT ");
	} else  // If the address is non-zero, the device enters the Address state
	{
		AT91C_BASE_UDP->UDP_GLBSTATE = AT91C_UDP_FADDEN;
		deviceState = STATE_ADDRESS;
		trace_LOG(trace_INFO,"STATE_ADDRESS ");
	}
}

void TUSBHdDriver::HdSetConfiguration(byte cfgnum)  //USBD_SetConfiguration
{
	trace_LOG(trace_INFO, "SetCfg(%d) ", cfgnum);

	// If the configuration number if non-zero, the device enters the
	// Configured state
	if (cfgnum != 0) {
		deviceState = STATE_CONFIGURED;
		AT91C_BASE_UDP->UDP_GLBSTATE |= AT91C_UDP_CONFG;
		trace_LOG(trace_INFO,"STATE_CONFIGURED ");
	} else {
		deviceState = STATE_ADDRESS;
		AT91C_BASE_UDP->UDP_GLBSTATE = AT91C_UDP_FADDEN;
		// Abort all transfers
		DisableEndpoints();
		trace_LOG(trace_INFO,"STATE_ADDRESS ");
	}
}

void TUSBHdDriver::HdConnect() //USBD_Connect
{
	trace_LOG(trace_DEBUG, "Conn ");

	if (USBPin[pinPULL_UP].type == PIO_OUTPUT_0) {
		PIO_Set(&USBPin[pinPULL_UP]);
	} else {
		PIO_Clear(&USBPin[pinPULL_UP]);
	}
}

void TUSBHdDriver::HdDisconnect()  //USBD_Disconnect
{
	trace_LOG(trace_DEBUG, "Disc ");
	if (USBPin[pinPULL_UP].type == PIO_OUTPUT_0) {
		PIO_Clear(&USBPin[pinPULL_UP]);
	} else {
		PIO_Set(&USBPin[pinPULL_UP]);
	}
	if (deviceState > STATE_POWERED) {
		deviceState = STATE_POWERED;
	}
}

void TUSBHdDriver::SetHdConnectState(bool Connect) {
	if (Connect)
		HdConnect();
	else
		HdDisconnect();
}

void TUSBHdDriver::HdInit()  //USBD_Init
{
	byte i;

	// Create dla nieu¿ywanych rurek
	for (i = 0; i < BOARD_USB_NUMENDPOINTS; i++) {
		if (endpoints[i] == NULL) {
			trace_LOG(trace_INFO, "AddPipe %u\n\r",i);
			endpoints[i] = new TEndPoint(NULL, this, i);
		}
	}

	ResetEndpoints();  // Reset endpoint structures
	FStartedFlag = false;

	// Configure the pull-up on D+ and disconnect it
	PIO_Configure(USBPin, PIO_LISTSIZE(USBPin));
	PIO_ConfigureIt(&USBPin[pinVBUS], ISR_Vbus);
	PIO_EnableIt(&USBPin[pinVBUS]);          // za³aczenie przerwañ od pinu VBUS

	// Device is in the Attached state
	deviceState = STATE_SUSPENDED;
	previousDeviceState = STATE_POWERED;
	EnablePeripheralClock();
	EnableUsbClock();
	AT91C_BASE_UDP->UDP_IER = AT91C_UDP_WAKEUP;

	AIC_ConfigureIT(AT91C_ID_UDP, 2, USB_ISR);       // Configure interrupts
	AIC_EnableIT(AT91C_ID_UDP);

	HdDisconnect();
}

void TUSBHdDriver::tick() {
	if (!FStartedFlag) {
		if (gettickcount() > 1000) {
			FStartedFlag = true;
			if (PIO_GetInput(&USBPin[pinVBUS]))              // if VBUS present, force the connect
					{
				HdConnect();
			}
		}
	}
}

byte TUSBHdDriver::HdGetState() {
	return (deviceState);
}

