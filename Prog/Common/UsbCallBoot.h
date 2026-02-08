#ifndef __USB_CALL_BOOT_MODULE__
#define __USB_CALL_BOOT_MODULE__

#include "gtypes.h"
#include "noinit.h"



typedef bool (*_IsConnected)(void);
typedef bool (*_RdyToWrite)(void);
typedef void (*_SetHdConnectState)(bool Connect);

#define USB_INTERF_DEF_VER 3

typedef struct{
    int                     vec_cnt;
    int                     ver;
    _IsConnected            __IsConnected;
    _RdyToWrite             __RdyToWrite;
    _SetHdConnectState      __SetHdConnectState;
} TUsbCallFuncTab;



#endif
