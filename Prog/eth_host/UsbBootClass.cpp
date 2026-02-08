#include "UsbCallBoot.h"
#include "UsbBootClass.h"
#include "sysExec.h"
#include "main.h"

bool TUsbClass::RdyToWrite() {
	return (USBCALL(__RdyToWrite()));
}

bool TUsbClass::IsConnected() {
	return (USBCALL(__IsConnected()));
}
void TUsbClass::SetHdConnectState(bool Connect) {
	if (USB_FUNC->ver >= 2)
		USBCALL(__SetHdConnectState(Connect));
}

