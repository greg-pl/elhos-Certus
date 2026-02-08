#include "stdio.h"
#include "string.h"

#include "CanBootClass.h"
#include "main.h"
#include "noinit.h"
#include "SysExec.h"
#include "ErrorsDef.h"

TCanMsgClass::TCanMsgClass(bool IrqCannel) {  //true=kana³_IRQ   false_kana³_STD
	SET_OWN_NAME("TCanMsgClass");
	FIrqCannel = IrqCannel;
}

void TCanMsgClass::RegSignal(bool *aFlag) {
	if (FIrqCannel)
		CANCALL(__RegIrqMessageSignalFlag)(aFlag);
	else
		CANCALL(__RegStdMessageSignalFlag)(aFlag);
}

void TCanMsgClass::SendMsg(TCanUsrMsg *Msg) {
	if (FIrqCannel) {
		//ShowUMsg("Irq",Msg);
		CANCALL(__SendIrqCanMessage)(Msg);
	} else {
		//ShowUMsg("Std",Msg);
		CANCALL(__SendStdCanMessage)(Msg);
	}
}

bool TCanMsgClass::PopMsg(TCanUsrMsg *Msg) {
	if (FIrqCannel)
		return (CANCALL(__PopIrqCanMessage)(Msg));
	else
		return (CANCALL(__PopStdCanMessage)(Msg));
}

void TCanMsgClass::Init() {
	RegSignal(&Flag);
}

bool TCanMsgClass::RdMsg(TCanUsrMsg *Msg) {
	bool q;

	if (Flag) {
		q = PopMsg(Msg);
		if (!q)
			Flag = false;
		return (q);
	}
	return (false);
}

//----------------------------------------------------

void ShowUMsg(const char *Caption, TCanUsrMsg *Msg) {
	printf("%s: ID=%03u.%u, Dev=%u, B%u,A%u,R%u, (L%u,%u,%u)\r\n", Caption, Msg->MsgID, Msg->SubMsg, Msg->DevID, Msg->Brodcast, Msg->Ack, Msg->AckReq, Msg->Len,
			Msg->Dt.DC[0], Msg->Dt.DC[1]);
}
