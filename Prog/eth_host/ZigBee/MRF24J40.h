#ifndef __TMRF24_MODULE__
#define __TMRF24_MODULE__

#include "gtypes.h"
#include "MCHP_MAC.h"
#include "MRF24J40Def.h"
#include "pio.h"

enum {
	RX_PACKET_SIZE = 127,
	MAX_DUMPING = 39,
	MRF24_SHORT_MEM_SIZE = 0x40,
	MRF24_LONG_MEM_SIZE = 0x4C,
};

class TMrf24 {
private:
	const Pin *Fpins;
	byte WrBuf[4];
	byte RdBuf[4];
	volatile bool FWorking;
	volatile bool FIrqDone;
	void setReset(bool state);
	void setWake(bool state);
	void ReadWriteBuf(byte spiCs, const void *w_data, void *r_data, int len);
	void WrShortCmd(byte Adr, byte Val);
	byte RdShortCmd(byte Adr);
	void WrLongCmd(word Adr, byte Val);
	byte RdLongCmd(word Adr);
	void InitSpi(void);
private:
	byte FChannel;
	byte FDumping;
	volatile MRF24J40_STATUS MRF24J40Status;
	word MAC_PANID;
	word myNetworkAddress;
public:
	void IntFunc();
	void SpiIrq();
public:
	MACINIT_PARAM MACInitParams;
	byte RxBuffer[RX_PACKET_SIZE];
	byte IEEESeqNum;
	volatile word failureCounter;
protected:
	word getWord(byte *p);
	MAC_RECEIVED_PACKET MACRxPacket;
	void Mrf24Tick();
	void WrCSMACR(byte a);
public:
	TMrf24();
	bool RdINT();
	bool InitHardware(byte aChannel, byte aDumping);
	bool InitHardware();
	bool HdInit(MACINIT_PARAM *initValue);
	void ResetPulse();

	bool HdSetChannel(byte channel, byte offsetFreq);
	bool SetDumping(int aDumping);
	byte Dumping() {
		return FDumping;
	}

	bool HdSetAltAddress(word Address, word PANID);
	void HdDiscardPacket(void);

	bool HdSendPacket(MAC_TRANS_PARAM *Param, byte *MACPayload, byte MACPayloadLen);
	bool HdReceivedPacket(void);
	bool HdPowerState(byte PowerState);
	void RdShortMem(byte *mem);
	void RdLongMem(byte *mem);
};

#endif
