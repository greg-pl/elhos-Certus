#ifndef __USB_BOOTCLASS_MODULE__
#define __USB_BOOTCLASS_MODULE__

#include "gtypes.h"
#include "UsbCallBoot.h"

class TUsbClass {
public:
	static bool RdyToWrite();
	static bool IsConnected();
	static void SetHdConnectState(bool Connect);
};

#endif

