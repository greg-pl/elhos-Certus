#ifndef __DATASTRM_CLASS_MODULE__
#define __DATASTRM_CLASS_MODULE__

#include "DataStrmCallBoot.h"

class TSysDataStrmClass {
public:
	static CmmChannel GetCmmchannel();
	static bool isPlaceFor(int len);
	static int WriteBuf(const FrameInfo *frInfo);
	static void RegFrameFunc(TOtherFrameVec aOtherFrameVec);
	static void RegEthInterface(const TEthInterface *aEthInterface);
	static bool PutFromEthMessage(const FrameInfo *frameInfo);
	static void SetHdConnect(bool Connect);
};


#endif

