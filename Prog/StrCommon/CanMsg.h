#ifndef __CAN_MSG_MODULE__
#define __CAN_MSG_MODULE__

#include "Can.h"

class TCanMessage: public TMailBoxOwner {
private:
	TMailBox *RecBox;
	TMailBox *SndBox;
	TMailBox *BrodcastBox;
	THdCan *FHdCan;
	byte FMyID;
	byte FCategory;
	bool FNewMsg;
	bool *FUserSignal;
	void CopyMsg(TCanUsrMsg *dst, TCanMsg *Src, bool Brodcast);
protected:
	virtual void OnReciveMsg();
	virtual void OnSendMsg();
public:
	TCanMessage(byte aMyID, byte Category, THdCan *HdCan, int RecBoxCnt, int SndBoxCnt);
	virtual ~TCanMessage();
	void StartListen();
	void StopListen();
	void Send(byte DstID, byte Len, byte MsgID, dword DL, dword DH);
	void Send(TCanUsrMsg *Msg);
	void SendMsg(TCanUsrMsg *Msg);
	void SetUserFlag(bool *Flag);
	bool PopMsg(TCanUsrMsg *Msg);
	void AddBrodcastRec();
	byte MyID() {
		return (FMyID);
	}
	bool isNewMsg() {
		return FNewMsg;
	}
};

#endif
