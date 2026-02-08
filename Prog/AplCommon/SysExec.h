#ifndef __SYS_EXEC_MODULE__
#define __SYS_EXEC_MODULE__

#include "syscallboot.h"
#include "cancallboot.h"
#include "usbcallboot.h"
#include "datastrmcallboot.h"

#define SYS_FUNC       ((TSysCallFuncTab*)(*((dword*)SYSCALL_TAB_VEC)))
#define SYSCALL(fun)   (SYS_FUNC->fun)

#define CAN_FUNC      ((TCanCallFuncTab*)(*((dword*)CANCALL_TAB_VEC)))
#define CANCALL(fun)   (CAN_FUNC->fun)

#define USB_FUNC      ((TUsbCallFuncTab*)(*((dword*)USBCALL_TAB_VEC)))
#define USBCALL(fun)   (USB_FUNC->fun)

#define DATASTRM_FUNC       ((TDataStrmCallFuncTab*)(*((dword*)DATASTRMCALL_TAB_VEC)))
#define DATASTRMCALL(fun)   (DATASTRM_FUNC->fun)

#endif
