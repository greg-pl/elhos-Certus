#ifndef __ETHER_MODULE__
#define __ETHER_MODULE__

#include "emac.h"
#include "DP83848.h"
#include "aic.h"
#include "pio_it_us.h"
#include "SysCallBoot.h"

#include "MiniIp.h"

typedef byte a2byte __attribute__ ((aligned (2)));
typedef byte a4byte __attribute__ ((aligned (4)));

typedef a2byte* p2BYTE;
typedef a4byte* p4BYTE;

class TEthernet;

typedef struct {
	MAC Mac;
	dword IP;
	dword lastUseTick;
} ArpItem;

typedef struct {
	byte findRepCnt;
	byte free[3];
	dword IP;
	dword startFindingTick;
	dword lastFindActTick;
} ArpFindItem;

class ArpTable {
private:
	enum {
		ARP_TAB_LEN = 64,
		FIND_TAB_LEN = 5,
		FIND_PERIOD_TIME = 1000,
		FIND_DELAY_TIME = 10000,
		FIND_REP_MAX = 3,
	};
	ArpItem* arpTable;
	ArpFindItem* findTab;
	ArpItem* findByIp(dword ip);
	ArpItem* findByMac(MAC mac);
	ArpItem* findFreeItem();
	ArpItem* findLastUseItem();
	ArpFindItem* findInFindTab(dword ip);
	int  SendArpReq(dword ip);
	void remooveFromFindTab(dword ip);


public:
	ArpTable();
	bool isKnownIP(dword ip);
	void Add(MAC mac, dword ip);
	void Add2(const byte *mac, const byte *ip);
	const MAC *getMAC(dword ip);
	void ProcessPacket(p2BYTE buf, dword pcktSize);
	void startFindMAC(dword ip);
	void show();
	void tick();
};

class UdpSocket {
	friend class UdpSocketList;
private:
	enum {
		UDP_SPACE = sizeof(TEthHeader) + sizeof(TIpHeader) + sizeof(TUdpHeader), //50 bytes
		MAX_NO_MAC = 5
	};
	word mPort;
	bool mOpen;
	struct {
		int size;
		int ptr;
		int retry;
		byte *buf;
		int noIpCnt; // nie znany IP w tablic ARP
		bool mDelayedWrite;
		dword delayTick;
		dword wrBufferTick;
	} tx;
	struct {
		int size;
		int ptr;
		byte *buf;
	} rx;
	void ProcessPacket(p2BYTE buf, dword pcktSize);
	void FillUdpHeader(TUdpHeader *udp, const byte *adr, int size);
	int sendInter();

protected:
	int sendMem(const byte *adr, int size);
	virtual void tick();
	virtual void onDataRecived(dword recIp, word recPort, const byte *Buf, word len);
	char *outBuffer() {
		return (char*) tx.buf;
	}
public:
	dword dstIp;
	word dstPort;
	UdpSocket(int rxSize, int txSize);
	virtual ~UdpSocket() {

	}
	void open(word aMyPort);
	void close();
	bool isKnownIP(dword IP);
	int sendTo(dword recIp, word recPort, const byte *buf, word len);
	int send(const byte *buf, word len);
	int sendstr(const char *buf);
	int sendOwnBuf(word len);
	int sendOwnBuf();
	int printf(const char *pFormat, ...);
	void setDelayTime(dword tm);
};

class UdpSocketList {
private:
	enum {
		SOCK_CNT = 6,
	};
	UdpSocket* tab[SOCK_CNT];
public:
	UdpSocketList();
	bool addSocket(UdpSocket *socket);
	void ProcessPacket(p2BYTE buf, dword pcktSize);
	void tick();
	static dword mkIpPseudoHeaderSum(dword srcAdr, dword dstAdr, byte protocol, int len);
	static dword mkIpPseudoHeaderSum(dword dstAdr, byte protocol, int len);

};

class DhcpSocket: public UdpSocket {
private:
	enum {
		DHCP_SERVER_PORT = 67,
		DHCP_CLIENT_PORT = 68,
		dhcpDISCOVER = 1,
		dhcOFFER = 2,
		dhcpREQUEST = 3,
		dhcpACK = 5,
		dhcpINFORM = 8,
	};
protected:
	virtual void onDataRecived(dword recIp, word recPort, const byte *Buf, word len);
public:
	DhcpSocket();
	bool sendReq();
};

class ConfigSocket: public UdpSocket {
private:
	enum {
		PORT_NR = 8001,
	};
protected:
	virtual void onDataRecived(dword recIp, word recPort, const byte *Buf, word len);
public:
	ConfigSocket();
};

class TEthernet: public TEmac {
private:
	enum {
		EMAC_RCV_OFFSET = 0,
	};

	dword Fmck;
	IPM mBrodcastAdr;
private:
	word pk_id;
	UdpSocketList *udpSocketList;
	ArpTable *arpTable;
	byte *mEthRxBuf;
	byte *mEthWrBuf;
	TPHY *Phy;
	bool FRmiiMode;
	MAC mMac;
	DhcpSocket *dhcp;
	ConfigSocket *cfgSck;
	void SendDhcpReq();
protected:
	void ProcessPacket(p2BYTE buf, dword pcktSize);
	void IpProcessPacket(p2BYTE buf, dword pcktSize);
	void IcmpPackets(p2BYTE buf, dword pcktSize);
	int UdpPackets(p2BYTE buf, dword pcktSize);

public:
	bool enableCAF;       // When set to 1, all valid frames are received.
	bool enableNBC;       // When set to 1, frames addressed to the broadcast address of all ones are not received.
public:
	enum {
		IPANYADDR = 0,
		BRODCASTADDR = 0xffffffff,
	};
	TEthernet(dword mck, const MAC *aMac, bool aRmiiMode);

	virtual ~TEthernet() {

	}
	const MAC *getMAC() {
		return &mMac;
	}
	int Init();
	void tick();
	void ShowPhyReg();
	void ShowStatistic();
	void ResetPhy();
	void PhyStartNegotiation();
	bool Shell(char key);
	void addUdpSocket(UdpSocket *socket) {
		udpSocketList->addSocket(socket);
	}
	bool isKnownIP(dword ip) {
		return arpTable->isKnownIP(ip);
	}
	byte *getWrBuf() {
		return mEthWrBuf;
	}
	int SendIpLayerMem(byte proto, dword dstIP, int size);
	int SendEthLayer(word protLen, const MAC *dstMac, word Len);
	void sendDhcpReq();
	void reconfigTCP();
	bool isConnected();
public:
	void showShortTxDescr();
};

extern byte ethDebug;
extern "C" void showShortTxDescr();

#endif

