#include "DataStrmBootClass.h"
#include "SysExec.h"

CmmChannel TSysDataStrmClass::GetCmmchannel() {
	return DATASTRMCALL(__DSGetCmmchannel());
}

void TSysDataStrmClass::RegFrameFunc(TOtherFrameVec aOtherFrameVec) {
	DATASTRMCALL(__RegFrameFunc(aOtherFrameVec));
}

bool TSysDataStrmClass::isPlaceFor(int len){
	return DATASTRMCALL(__DSIsPlaceFor(len));
}

int TSysDataStrmClass::WriteBuf(const FrameInfo *frInfo) {
	return DATASTRMCALL(__WriteBuf(frInfo));
}

void TSysDataStrmClass::RegEthInterface(const TEthInterface *aEthInterface) {
	DATASTRMCALL(__DSRegEthInterface(aEthInterface));
}

bool TSysDataStrmClass::PutFromEthMessage(const FrameInfo *frameInfo) {
	return DATASTRMCALL(__DSPutFromEthMessage(frameInfo));
}

void TSysDataStrmClass::SetHdConnect(bool Connect) {
	DATASTRMCALL(__SetHdConnect(Connect));
}

