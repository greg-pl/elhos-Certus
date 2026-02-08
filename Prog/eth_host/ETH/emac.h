#ifndef __EMAC_MODULE__
#define __EMAC_MODULE__

#include "gtypes.h"
#include "aic.h"

#define ATR_ALIGN_8 __attribute__((packed, aligned(8)))
#define ATR_ALIGN_8BT __attribute__((aligned(8)))

typedef byte ATR_ALIGN_8BT byte8a;

enum {
	ercNO_FUNC = 0,
	ercBASE_L1 = 100,
	ercBASE_L2 = 200,
	ercBASE_L3 = 300
};

typedef struct {
	dword addr;
	dword status;
}ATR_ALIGN_8 TEmacRxTDescriptor;

/// Descriptors for RX (required aligned by 8)
class TRxDescriptor {
	enum {
		EMAC_RX_UNITSIZE = 128,
	};
private:
	word Fidx;
	word FBufCnt;  // zadeklarowana iloœæ buforów
	volatile TEmacRxTDescriptor *DescTab;
	word mUnitSize;
public:
	//EMAC_RxCallback rxCb; /// Callback function to be invoked once a frame has been received
	TRxDescriptor(word aBufCnt, word aUnitSize);
	inline void IncPtr();
	inline word IncPtr(word ptr);
	inline word idx() {
		return (Fidx);
	}
	inline dword GetTab() {
		return ((dword) DescTab);
	}
	int Poll(byte *pFrame, dword frameSize, dword *pRcvSize);
	void ShowDsTable();

};

typedef struct _EmacTxTDescriptor {
	dword addr;
	dword status;
}ATR_ALIGN_8 EmacTxTDescriptor;

class TTxDescriptor {
private:
	enum {
		EMAC_TX_UNITSIZE = 1518,
	/// Buffer Size:Size for ETH frame length
	};
	word FBufCnt;
	word mUnitSize;
	volatile EmacTxTDescriptor *DescTab; /// Descriptors for TX (required aligned by 8)
	void IncHead();

public:
	word mHead;                           /// Circular buffer head pointer incremented by the upper layer (buffer to be sent)
	word mTail;
	TTxDescriptor(word aBufCnt, word aUnitSize);
	word getTail();
	inline dword GetTab() {
		return ((dword) DescTab);
	}
	bool isEmpty() {
		return (mHead == getTail());
	}
	dword GetTailStatus() {
		return (DescTab[getTail()].status);
	}
	word getSpace();
	bool isFull();
	bool isReadyFor(word len);

	void ShiftTailForUsed();
	int putBuffer(void *pBuffer, word size);
	void ShowDsTable();
	void ShowShort();

};

typedef struct {
	dword irqcnt;
	dword phyirqcnt;
	// TX errors
	dword tx_packets;    /// Total Number of packets sent
	dword tx_comp;       /// Packet complete
	dword tx_errors;     /// TX errors ( Retry Limit Exceed )
	dword collisions;    /// Collision
	dword tx_exausts;    /// Buffer exhausted
	dword tx_underruns;  /// Under Run, not able to read from memory
	// RX errors
	dword rx_packets;    /// Total Number of packets RX
	dword rx_poolpackets;    /// Total Number of packets RX
	dword rx_eof;        /// No EOF error
	dword rx_ovrs;       /// Over Run, not able to store to memory
	dword rx_bnas;       /// Buffer is not available
} EmacStats;

class TEmac {

private:
	enum {
		RX_BUFFERS = 32,              	// Number of buffer for RX, be carreful: MUST be 2^n
		RX_BUFFERS_UNITSIZE = 128,		// RX_BUFFERS * EMAC_RX_UNITSIZE > EMAC_FRAME_LENTGH_MAX
		TX_BUFFERS = 32,               	// Number of buffer for TX, be carreful: MUST be 2^n
		TX_BUFFERS_UNITSIZE = 128,
	};
	byte FPhyAddress;
protected:
	TRxDescriptor *RxDescriptor;
	TTxDescriptor *TxDescriptor;
	volatile EmacStats EmacStatistics;
	bool WaitPhy();
public:
	//PHY
	enum {
		EMAC_FRAME_LENTGH_MAX = 1536
	/// The MAC can support frame lengths up to 1536 bytes.
	};

	bool SetMdcClock(dword mck);
	void EnableMdio(void);
	void DisableMdio(void);
	void EnableMII(void);
	void EnableRMII(void);
	bool ReadPhy(byte PhyAddress, byte Address, dword *pValue);
	bool ReadPhy(byte Address, dword *pValue);
	bool WritePhy(byte PhyAddress, byte Address, dword Value);
	bool WritePhy(byte Address, dword Value);
	void SetPhyAddr(byte PhyAddress);
	byte getPhyAddress() {
		return FPhyAddress;
	}
	void SetLinkSpeed(byte speed, byte fullduplex);
public:
	//MAC
	TEmac();
	virtual ~TEmac() {
	}
	void HdInit(const byte *pMacAddress, bool enableCAF, bool enableNBC);
	void IrqHandler(void);
	int HdSend(void *pBuffer, dword size);
	int EMAC_Poll(byte *pFrame, dword frameSize, dword *pRcvSize);
	void GetStatistics(EmacStats *pStats, byte reset);
	int HdPoll(byte *pFrame, dword frameSize, dword *pRcvSize);
	bool isFreeFor(word len);
	void tick();

};

#endif

