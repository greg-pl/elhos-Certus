#ifndef __DATASTRM_CALL_BOOT_MODULE__
#define __DATASTRM_CALL_BOOT_MODULE__

#include "gtypes.h"
#include "noinit.h"


typedef struct {
	const byte *frame;
	int len;
} FrameInfo;

#ifdef __cplusplus

enum CmmChannel { //
	chOFF=0,
	chUSB=1,
	chETH=2,
};


typedef bool (*TOtherFrameVec)(const FrameInfo *frInfo);
typedef void (*_SetHdConnect)(bool Connect);
typedef int  (*_DSWriteBuf)(const FrameInfo *frInfo);
typedef bool (*_IsPlaceFor)(int len);

typedef struct {
	_SetHdConnect SetHdConnect;
	_DSWriteBuf WriteToOutBuf;
	_IsPlaceFor isPlaceForSend;
} TEthInterface;




typedef void (*_DSRegFrameFunc)(TOtherFrameVec aOtherFrameVec);
typedef void (*_DSRegEthInterface)(const TEthInterface *aEthInterface);
typedef bool (*_DSPutFromEthMessage)(const FrameInfo *frameInfo);
typedef CmmChannel (*_DSGetCmmchannel)(void);


#define DATASTRM_INTERF_DEF_VER 1

typedef struct{
    int                     vec_cnt;
    int                     ver;
    _DSGetCmmchannel	    __DSGetCmmchannel; //aktualnie u¿ywany kana³ komunikacyjny
    _DSRegFrameFunc         __RegFrameFunc; //przes³anie z czêci START do MAIN ramki obs³ugiwanej w czêsci MAIN
    _DSRegEthInterface	    __DSRegEthInterface; // rejestraca interfacu ethernetowego
    _IsPlaceFor		    	__DSIsPlaceFor; //sprawdza czy jest miejsce w buforze do wysy³ania
    _DSWriteBuf             __WriteBuf; //wys³anie Message w formie tekstowej przez USB lub ETH
    _DSPutFromEthMessage	__DSPutFromEthMessage; //przes³anie message odebranego z ETH
    _SetHdConnect			__SetHdConnect; //1 - po³aczenie aktywne

} TDataStrmCallFuncTab;


#endif

#endif
