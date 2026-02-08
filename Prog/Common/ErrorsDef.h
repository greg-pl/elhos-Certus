#ifndef __ERRORS_BOARD__
#define __ERRORS_BOARD__

#include "_ansi.h"

#define stOK                    0
#define stUserBreak             -1
#define stEndOfFile   				  -2
#define stCrcError	            -3
#define stParamError            -4
#define stModHostOff            -5
#define stSettingsErr           -6
#define stProducerErr           -7
#define stBusy                  -8
#define stModHostWorking        -9

#define flpLOCK_ERR             -10
#define flpPROG_ERR             -11

#define stIIC_NO_ACK            -30
#define stIIC_WP_ERR            -31
#define stIicRtcInvalid         -32

#define stOutFifoFull				-40

#define stUSB_Base                     -60
#define stUSB_Locked                   (stUSB_Base-0)  // USBD_STATUS_LOCKED - Endpoint/device is already busy.
#define stUSB_Aborted                  (stUSB_Base-1)  // USBD_STATUS_ABORTED - Operation has been aborted.
#define stUSB_Reset                    (stUSB_Base-2)  // USBD_STATUS_RESET - Operation has been aborted because the device has
#define stUSBNotConfigured             (stUSB_Base-3)
#define stUSB_MEMUnknown               (stUSB_Base-4)
#define stUSB_MEMBadPar                (stUSB_Base-5)
#define stUSB_BufferFull               (stUSB_Base-6)


#define stCAN_Base                     -70
#define stCAN_Busy                     (stCAN_Base-1)
#define stCAN_BadRplFun                (stCAN_Base-2)
#define stCAN_BadCtrlNr                (stCAN_Base-3)
#define stCAN_TimeOut                  (stCAN_Base-4)
#define stCAN_NoHost                   (stCAN_Base-5)

#define stModbusHost_Base              -90
#define stMdbHTimeOut                  (stModbusHost_Base-1)
#define stMdbHCrcErr                   (stModbusHost_Base-2)
#define stMdbHReplBadID                (stModbusHost_Base-3)
#define stMdbHReplBadFun               (stModbusHost_Base-4)
#define stMdbHErr                      (stModbusHost_Base-5) //rezerwacja na 8 kodów

#define stApplication_Base              -100
#define stUnknownKalibrPoint           (stApplication_Base-1)
#define stWriteCfgError                (stApplication_Base-2)
#define stKalibrLocked                 (stApplication_Base-3)

#define stZigBee_Base                   -110
#define stZigBee_TRX_FAIL               (stZigBee_Base-1)
#define stZigBee_TX_FAIL                (stZigBee_Base-2)
#define stZigBee_RX_FAIL                (stZigBee_Base-3)
#define stZigBee_INVALID_INPUT          (stZigBee_Base-4)
#define stZigBeeBusy                    (stZigBee_Base-5)
#define stZigDevNoFound                 (stZigBee_Base-6)
#define stZigDevNoReplay                (stZigBee_Base-7)

#define stFunc_Base                      -120
#define stBelkiUp                        (stFunc_Base-1)
#define stMotocyklMode                   (stFunc_Base-2)

#define stEth_Base                        -130
#define stPhyNoValidMCK                   (stEth_Base-1)
#define stPhyNoFound                      (stEth_Base-2)
#define stEthRxNoData                     (stEth_Base-3)
#define stEthRecFrameErr                  (stEth_Base-4)
#define stEthInvalidPacket                (stEth_Base-5)
#define stEthTxBufferBusy                 (stEth_Base-6)
#define stEthTooBigFrameRec               (stEth_Base-7)
#define stEthRxFrameTooShort              (stEth_Base-8)
#define stIPUnknownEthFrameType           (stEth_Base-9)
#define stEthTxBufferBusy2                (stEth_Base-10)
#define stEthTxBufferBusy3                (stEth_Base-11)

#define stIP_Base                         -150
#define stIPUnknownARPFrameType           (stIP_Base-0)
#define stIPUnknownICMPFrameType          (stIP_Base-1)
#define stIPUnknownIPFrameType            (stIP_Base-2)
#define stArpNoMacAdr				      (stIP_Base-3)
#define stUdpNoTxBuffer				      (stIP_Base-4)
#define stUdpNoImplemented			      (stIP_Base-5)

#define stCertusSockBase                  -160
#define stCertusTxBufferBusy		      (stCertusSockBase-1)

_BEGIN_STD_C

const char *GetErrStr(int code);

_END_STD_C

#endif
