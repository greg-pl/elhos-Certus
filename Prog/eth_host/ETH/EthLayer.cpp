#include "stdlib.h"
#include "string.h"
#include "stdio.h"
#include "stdarg.h"

#include "gtypes.h"
#include "makros.h"
#include "board.h"
#include "ErrorsDef.h"
#include "noinit.h"
#include "miniip.h"
#include "SysCallBoot.h"
#include "DP83848.h"
#include "StrUtils.h"
#include "SysCfg.h"

#include "config.h"
#include "main.h"
#include "EthLayer.h"

byte ethDebug;
bool mEthShowFrameInfo;

#define FI(w) {if (mEthShowFrameInfo) { w; }}

static TEthernet *meEth;

extern "C" bool isBrodcastMac(MAC mac) {

	if (mac[0] != 0xff)
		return 0;
	if (mac[1] != 0xff)
		return 0;
	if (mac[2] != 0xff)
		return 0;
	if (mac[3] != 0xff)
		return 0;
	if (mac[4] != 0xff)
		return 0;
	if (mac[5] != 0xff)
		return 0;
	return 1;
}

TEthernet::TEthernet(dword mck, const MAC *aMac, bool aRmiiMode) :
		TEmac::TEmac() {
	SET_OWN_NAME("__TEthernet");
	meEth = this;
	Fmck = mck;
	enableCAF = false;
	enableNBC = false;
	Phy = new TPHY();
	udpSocketList = new UdpSocketList();
	arpTable = new ArpTable();
	mEthRxBuf = (byte*) malloc_nm(EMAC_FRAME_LENTGH_MAX, "EthBuffer");
	mEthWrBuf = (byte*) malloc_nm(EMAC_FRAME_LENTGH_MAX, "ethWrBuffer");
	FRmiiMode = aRmiiMode;
	memcpy(&mMac, aMac, sizeof(MAC));
	pk_id = 0x500;
	reconfigTCP();

	dhcp = new DhcpSocket();
	cfgSck = new ConfigSocket();
}

int TEthernet::Init() {
	int st;

	//PIO_Configure(EmacPins, PIO_LISTSIZE(EmacPins));
	Start2Sign = 0x4001;
	HdInit(mMac, enableCAF, enableNBC);
	Start2Sign = 0x4002;
	st = Phy->Init(this, Fmck, FRmiiMode); // Init Phy driver
	Start2Sign = 0x4003;
	return st;
}

void TEthernet::ResetPhy() {
	Phy->HwResetPhy();
}

int TEthernet::SendEthLayer(word protLen, const MAC *dstMac, word Len) {
	TEthHeader* eth = (TEthHeader*) (void*) mEthWrBuf;
	eth->et_protlen = SWAP16(protLen);
	memcpy(eth->et_dest, dstMac, 6);
	memcpy(eth->et_src, mMac, 6);
	Len += sizeof(TEthHeader);
	return HdSend(eth, Len);
}

int gArpNoFoundCnt4;
// dane s¹ ju¿ skopiowane do bufora do wysy³ania
int TEthernet::SendIpLayerMem(byte proto, dword dstIP, int size) {
	int maxSz = EMAC_FRAME_LENTGH_MAX - (sizeof(TEthHeader) + sizeof(TIpHeader));
	if (size > maxSz)
		size = maxSz;

	const MAC *mac = arpTable->getMAC(dstIP);
	if (mac == NULL) {
		gArpNoFoundCnt4++;
		arpTable->startFindMAC(dstIP);
		return stArpNoMacAdr;
	}
	word size2 = size + sizeof(TIpHeader);

	TIpHeader* iph = MK_IP_HEADER(mEthWrBuf);

	iph->ip_v = 0x04; // header version
	iph->ip_hl = sizeof(TIpHeader) >> 2; // header length
	iph->ip_tos = 0; // type of service
	//printf("ip_len: %u\n", so->wholeLen);
	iph->ip_len = SWAP16(size2);		// total length
	iph->ip_id = SWAP16(pk_id);		// identification
	pk_id++;
	iph->ip_off = 0; // fragment offset field
	if (proto == IP_PROTO_IGMP) {
		iph->ip_ttl = 1;  // time to live
	} else {
		iph->ip_ttl = 0x40;
	}

	iph->ip_p = proto; // protocol
	iph->ip_dst = dstIP;  //???
	iph->ip_src = DevCfg.R.ipCfg.IP;  //???  // Source IP address
	iph->ip_sum = 0;
	iph->ip_sum = SWAP16(udpHeaderCkSum(iph, sizeof(TIpHeader)));
	return SendEthLayer(ETH_PROT_IP, mac, size2);
}

bool TEthernet::isConnected(){
	return Phy->Connected();
}


void TEthernet::tick() {
	TEmac::tick();
	Loop2Sign = 0x101;
	Phy->tick();
	Loop2Sign = 0x102;
	arpTable->tick();
	Loop2Sign = 0x103;
	if (Phy->Connected()) {
		Loop2Sign = 0x104;
		dword frmSize;
		int st = HdPoll(mEthRxBuf, EMAC_FRAME_LENTGH_MAX, &frmSize);
		Loop2Sign = 0x105;
		if (st == stOK) {
			FI(std::printf("NP:"));
			Loop2Sign = 0x106;
			ProcessPacket(mEthRxBuf, frmSize);
			Loop2Sign = 0x107;
			FI(std::printf("\r\n"));
		}
	}
	udpSocketList->tick();
}

void TEthernet::ShowStatistic() {
	EmacStats stats;

	GetStatistics(&stats, false);
	printf("=== EMAC Statistics ===\n\r");
	printf(" IrqCnt=%u\r\n", stats.irqcnt);
	printf(" .tx_packets = %d\n\r", stats.tx_packets);
	printf(" .tx_comp = %d\n\r", stats.tx_comp);
	printf(" .tx_errors = %d\n\r", stats.tx_errors);
	printf(" .collisions = %d\n\r", stats.collisions);
	printf(" .tx_exausts = %d\n\r", stats.tx_exausts);
	printf(" .tx_underruns = %d\n\r", stats.tx_underruns);
	printf(" .rx_packets = %d\n\r", stats.rx_packets);
	printf(" .rx_poolpackets = %d\n\r", stats.rx_poolpackets);
	printf(" .rx_eof = %d\n\r", stats.rx_eof);
	printf(" .rx_ovrs = %d\n\r", stats.rx_ovrs);
	printf(" .rx_bnas = %d\n\r", stats.rx_bnas);
	wait(100);
	Phy->ShowStatics();
}

void TEthernet::ShowPhyReg() {
	Phy->DumpRegisters();
}

void TEthernet::PhyStartNegotiation() {
	Phy->StartNegotiation();
}

void TEthernet::ProcessPacket(p2BYTE buf, dword pcktSize) {

	TEthHeader *pEth = MK_ETH_HEADER(buf);

	word pkt_format = SWAP16(pEth->et_protlen);
	switch (pkt_format) {
	case ETH_PROT_ARP:
		FI(printf("Arp "));
		arpTable->ProcessPacket(buf, pcktSize);
		break;
	case ETH_PROT_IP:
		FI(printf("IP "));
		IpProcessPacket(buf, pcktSize);
		break;
	}
}

//ping
void TEthernet::IcmpPackets(p2BYTE buf, dword pcktSize) {

	TEthHeader *pEth = MK_ETH_HEADER(buf);
	TIpHeader *pIpHeader = MK_IP_HEADER(buf);
	TIcmpEchoHeader *pIcmpEcho = MK_ICMP_HEADER(buf);

	if (pIcmpEcho->type == ICMP_ECHO_REQUEST)  // if ICMP_ECHO_REQUEST ==> resp = ICMP_ECHO_REPLY
	{
		pIcmpEcho->type = ICMP_ECHO_REPLY;
		pIcmpEcho->code = 0;
		pIcmpEcho->cksum = 0;
		// Checksum of the ICMP Message
		word ip_len = SWAP16(pIpHeader->ip_len);
		int icmp_len = ip_len - 20;
		if (icmp_len % 2) {
			*((byte *) pIcmpEcho + icmp_len) = 0;
			icmp_len++;
		}
		icmp_len /= sizeof(word);

		pIcmpEcho->cksum = SWAP16(IcmpChksum((word *) pIcmpEcho, icmp_len));

		// Swap IP Dest address and IP Source address
		pIpHeader->ip_dst = pIpHeader->ip_src;
		pIpHeader->ip_src = DevCfg.R.ipCfg.IP;
		// Swap Eth Dest address and Eth Source address
		memcpy(pEth->et_dest, pEth->et_src, 6);
		memcpy(pEth->et_src, mMac, 6);

		// send the echo_reply
		int L = ip_len + 14;
		//printf("Ping Reply len=%u", L);
		HdSend(buf, L);
	}
}

//----------------------------------------------------------------------------------
void TEthernet::IpProcessPacket(p2BYTE buf, dword pcktSize) {
	char buf1[20];
	char buf2[20];

	TEthHeader *pEth = (TEthHeader*) buf;
	TIpHeader *pIpHeader = (TIpHeader*) (buf + 14);
	arpTable->Add(pEth->et_src, pIpHeader->ip_src);

	IpToStr(buf1, pIpHeader->ip_src);
	IpToStr(buf2, pIpHeader->ip_dst);
	FI(printf("SRC:%s,DST:%s,size=%u ", buf1, buf2, pcktSize));
	bool q;
	if (isBrodcastMac(pEth->et_dest)) {
		FI(printf("BR "));
		q = (pIpHeader->ip_dst == IPANYADDR);
		q |= (pIpHeader->ip_dst == mBrodcastAdr);
		q |= (pIpHeader->ip_dst == BRODCASTADDR);
	} else {
		FI(printf("NA "));
		q = (pIpHeader->ip_dst == DevCfg.R.ipCfg.IP);
	}

	if (q) {
		FI(printf(">>"));
		switch (pIpHeader->ip_p) {
		case IP_PROT_ICMP:
			FI(printf("Icmp "));
			IcmpPackets(buf, pcktSize);
			break;
		case IP_PROT_IP:
			FI(printf("IP "));
			break;
		case IP_PROT_TCP:
			FI(printf("TCP "));
			break;
		case IP_PROT_UDP:
			udpSocketList->ProcessPacket(buf, pcktSize);
			break;
		default:
			FI(printf("[%02x] ", pIpHeader->ip_p));
			break;
		}
	}
}

void TEthernet::showShortTxDescr() {
	TxDescriptor->ShowShort();
}

void TEthernet::reconfigTCP() {
	IPM d1 = ~DevCfg.R.ipCfg.Mask;
	IPM d2 = DevCfg.R.ipCfg.IP & DevCfg.R.ipCfg.Mask;
	mBrodcastAdr = d2 | d1;
	//printf("Brodcast Adr=%s\r\n", IpToStr(NULL, mBrodcastAdr));
}

void TEthernet::sendDhcpReq() {
	dhcp->sendReq();
}

bool TEthernet::Shell(char key) {
	int st;
	int nr;

	switch (key) {
	case 27:
		return (true);
	case 'g':
		if (++ethDebug >= 5)
			ethDebug = 0;
		printf("ethDebug=%u\r\n", ethDebug);
		break;
	case 'n':
		mEthShowFrameInfo = !mEthShowFrameInfo;
		printf("ShowFrameInfo=%u\r\n", mEthShowFrameInfo);
		break;

	case 'y':
		Phy->DumpRegisters();
		break;
	case 'l':
		printf("Test PHY leds\r\n");
		Phy->TestLeds();
		break;
	case 'f':
		nr = Phy->FindValidPhy();
		if (nr == 0xff)
			printf("PHY not found\r\n");
		else
			SetPhyAddr(nr);
		break;
	case 'j':
		Phy->StartNegotiation();
		break;
	case 'q':
		printf("Test PHY irq\r\n");
		Phy->TestIrq();
		break;
	case 's':
		ShowStatistic();
		break;
	case 'r':
		RxDescriptor->ShowDsTable();
		break;
	case 't':
		TxDescriptor->ShowDsTable();
		break;

	case 'c':
		printf("Clear statistics\r\n");
		GetStatistics(NULL, true);
		break;

	case 'R':
		printf("Reset PHY\r\n");
		Phy->HwResetPhy();
		break;

	case 'i':
		printf("Init PHY ...");
		st = Phy->Init(this, Fmck, FRmiiMode); // Init Phy driver
		printf("%d\r\n", st);
		break;
	case 'a':
		arpTable->show();
		break;
	case 'h':
		std::printf("send DHCp REQ\r\n");
		sendDhcpReq();
		break;

	default:
		printf("EthMenu\r\n");
		printf("g - ethDebug\r\n");
		printf("n - ShowframeInfo\r\n");
		printf("a - Show ArpTable\r\n");

		printf("y - show PHY registers\r\n");
		printf("l - test PHY LEDS\r\n");
		printf("f - find PHY\r\n");
		printf("R - reset PHY\r\n");
		printf("j - start autonegocjaji\r\n");
		printf("q - test PHY irq\r\n");
		printf("c - ClearStatistic\r\n");
		printf("s - ShowStatistic\r\n");
		printf("r - Show RxFrames\r\n");
		printf("t - Show TxFrames\r\n");
		printf("i - init PHY\r\n");
		printf("h - sendDhcpReq\r\n");
		break;

	};
	return (false);

}

//--------------------------------------------------------------------------
//  UdpSocketList
//--------------------------------------------------------------------------

ArpTable::ArpTable() {
	SET_OWN_NAME("ArpTable");
	int N = ARP_TAB_LEN * sizeof(ArpItem);
	arpTable = (ArpItem*) malloc_nm(N, "ArpTable_Buf");
	memset(arpTable, 0, N);
	N = FIND_TAB_LEN * sizeof(ArpFindItem);
	findTab = (ArpFindItem*) malloc_nm(N, "ArpFind_Buf");
	memset(findTab, 0, N);
}

int gArpNoFoundCnt2;
int gArpNoFoundCnt5;
ArpItem GArpTable[10];

ArpItem* ArpTable::findByIp(dword ip) {
	for (int i = 0; i < ARP_TAB_LEN; i++) {
		if (arpTable[i].IP == ip) {
			ArpItem* item = &arpTable[i];
			if (item == NULL) {
				gArpNoFoundCnt5++;
			}
			return item;
		}
	}
	gArpNoFoundCnt2++;
	return NULL;
}

ArpItem* ArpTable::findByMac(MAC mac) {
	for (int i = 0; i < ARP_TAB_LEN; i++) {
		if (memcmp(mac, arpTable[i].Mac, sizeof(MAC)) == 0) {
			return &arpTable[i];
		}
	}
	return NULL;
}
int gArpNoFoundCnt6;
bool ArpTable::isKnownIP(dword ip) {
	if (ip == 0xffffffff)
		return true;
	if (findByIp(ip) != NULL)
		return true;
	memcpy(GArpTable,arpTable,sizeof(GArpTable));
	gArpNoFoundCnt6++;
	startFindMAC(ip);
	return false;
}

ArpItem* ArpTable::findFreeItem() {
	for (int i = 0; i < ARP_TAB_LEN; i++) {
		if (arpTable[i].IP == 0) {
			return &arpTable[i];
		}
	}
	return NULL;
}

ArpItem* ArpTable::findLastUseItem() {
	dword TT = gettickcount();
	dword tmMax = 0;
	dword n = 0;
	for (int i = 0; i < ARP_TAB_LEN; i++) {
		dword tm1 = TT - arpTable[i].lastUseTick;
		if (tm1 > tmMax) {
			tmMax = tm1;
			n = i;
		}
	}
	return &arpTable[n];
}

void ArpTable::Add(MAC mac, dword ip) {
	ArpItem *item;
	item = findByMac(mac);
	if (item != NULL) {
		item->IP = ip;
		item->lastUseTick = gettickcount();
		return;
	}

	item = findByIp(ip);
	if (item != NULL) {
		memcpy(item->Mac, mac, sizeof(MAC));
		item->lastUseTick = gettickcount();
		return;
	}
	item = findFreeItem();
	if (item == NULL)
		item = findLastUseItem();
	item->IP = ip;
	memcpy(item->Mac, mac, sizeof(MAC));
	item->lastUseTick = gettickcount();
	remooveFromFindTab(ip);
}

void ArpTable::Add2(const byte *mac, const byte *ip) {
	dword IP = RdDwordBE(ip);
	MAC nMac;
	memcpy(nMac, mac, 6);
	Add(nMac, IP);
}

const MAC BRODCAST_MAC = {
	0xff,
	0xff,
	0xff,
	0xff,
	0xff,
	0xff };

int gArpNoFoundCnt;
int gArpNoFoundCnt3;

const MAC *ArpTable::getMAC(dword ip) {
	if (ip == 0xffffffff)
		return &BRODCAST_MAC;

	ArpItem *item = findByIp(ip);
	if (item != NULL) {
		item->lastUseTick = gettickcount();
		return &(item->Mac);
	} else {
		gArpNoFoundCnt++;
		ArpItem *item2 = findByIp(ip);
		if (item2 == NULL) {
			gArpNoFoundCnt3++;
		}
		return NULL;
	}
}

void ArpTable::ProcessPacket(p2BYTE buf, dword pcktSize) {

	TEthHeader *pEth = MK_ETH_HEADER(buf);
	TArpHeader *pArp = MK_ARP_HEADER(buf);

	word cd = SWAP16(pArp->ar_op);
	switch (cd) {
	case ARP_REQUEST:
		const MAC *aMac;
		aMac = meEth->getMAC();
		FI(printf("Req size=%u ", pcktSize));
		// ARP REPLY operation
		pArp->ar_op = SWAP16(ARP_REPLY);
		//MAC
		memcpy(pEth->et_dest, pEth->et_src, 6);
		memcpy(pArp->ar_tha, pArp->ar_sha, 6);
		memcpy(pEth->et_src, aMac, 6);
		memcpy(pArp->ar_sha, aMac, 6);

		//IP
		pArp->ar_tpa = pArp->ar_spa;
		pArp->ar_spa = DevCfg.R.ipCfg.IP;

		meEth->HdSend(buf, pcktSize);
		break;
	case ARP_REPLY:
		FI(printf("Rpl "));
		break;
	default:
		FI(printf("[%04x] ", cd));
		break;
	}
}

void ArpTable::show() {
	dword TT = gettickcount();

	int n = 0;
	for (int i = 0; i < ARP_TAB_LEN; i++) {
		if (arpTable[i].IP != 0) {
			const char *txt = IpToStr(NULL, arpTable[i].IP);
			int n1 = strlen(txt);
			if (n1 > n)
				n = n1;
		}
	}

	for (int i = 0; i < ARP_TAB_LEN; i++) {
		printf("%u.", i);
		if (arpTable[i].IP != 0) {
			printf("%*s %s Tm=%u", n, IpToStr(NULL, arpTable[i].IP), MacToStr(NULL, arpTable[i].Mac), TT - arpTable[i].lastUseTick);
		}
		printf("\r\n");
	}
}



int ArpTable::SendArpReq(dword ip) {
	int st = stEthTxBufferBusy2;
	std::printf("%s:%s ", __func__, IpToStr(NULL, ip));
	int sz = sizeof(TEthHeader) + sizeof(TArpHeader);
	if (meEth->isFreeFor(sz)) {
		std::printf("1 ");
		byte *buf = meEth->getWrBuf();
		TArpHeader *pArp = MK_ARP_HEADER(buf);

		pArp->ar_hrd = SWAP16(0x0001); 			// Format of hardware address
		pArp->ar_pro = SWAP16(ETH_PROT_IP);		// Format of protocol address
		pArp->ar_hln = 6;							// Length of hardware address
		pArp->ar_pln = 4;						    // Length of protocol address
		pArp->ar_op = SWAP16(ARP_REQUEST);			// Operation
		memcpy(pArp->ar_tha, BRODCAST_MAC, 6);
		memcpy(pArp->ar_sha, meEth->getMAC(), 6);
		pArp->ar_tpa = ip;
		pArp->ar_spa = DevCfg.R.ipCfg.IP;
		st = meEth->SendEthLayer(ETH_PROT_ARP, &BRODCAST_MAC, sizeof(TArpHeader));
	}
	std::printf("\r\n");
	return st;
}

void ArpTable::remooveFromFindTab(dword ip){
	ArpFindItem* item=findInFindTab(ip);
	if (item!=NULL){
		item->IP = 0;
	}
}

ArpFindItem* ArpTable::findInFindTab(dword ip) {
	for (int i = 0; i < FIND_TAB_LEN; i++) {
		if (findTab[i].IP != ip) {
			return &findTab[i];
		}
	}
	return NULL;
}

void ArpTable::startFindMAC(dword ip) {
	ArpFindItem *item =findInFindTab(ip);
	if (item!=NULL)
		return;

	dword TT= gettickcount();
	int pos=-1;

	//poszukiwanie wolnej pozycji
	for (int i = 0; i < FIND_TAB_LEN; i++) {
		if (findTab[i].IP == TEthernet::IPANYADDR) {
			pos = i;
			break;
		}
	}

	//poszukiwanie najstarszej pozycji
	if (pos<0){
		dword maxDt=0;
		for (int i = 0; i < FIND_TAB_LEN; i++) {
			dword dT = TT-findTab[i].startFindingTick;
			if (dT>maxDt) {
				maxDt = dT;
				pos = i;
			}
		}
	}

	if (pos>=0){
		findTab[pos].IP=ip;
		findTab[pos].findRepCnt =0;
		findTab[pos].startFindingTick = TT;
		findTab[pos].lastFindActTick = TT;
		SendArpReq(ip);
	}
}

void ArpTable::tick() {
	dword TT = gettickcount();
	for (int i = 0; i < FIND_TAB_LEN; i++) {
		if (findTab[i].IP != TEthernet::IPANYADDR) {
			if (findTab[i].findRepCnt < FIND_REP_MAX) {
				if (TT-findTab[i].lastFindActTick>FIND_PERIOD_TIME){
					if (SendArpReq(findTab[i].IP)==stOK){
						findTab[i].findRepCnt++;
					}
					findTab[i].lastFindActTick = TT;

				}
			} else {
				if (TT-findTab[i].startFindingTick>FIND_DELAY_TIME){
					findTab[i].IP = 0;
				}
			}
		}
	}

}

//--------------------------------------------------------------------------
//  UdpSocketList
//--------------------------------------------------------------------------

UdpSocketList::UdpSocketList() {
	SET_OWN_NAME("UdpSocketList");
	for (int i = 0; i < SOCK_CNT; i++) {
		tab[i] = NULL;
	}
}

bool UdpSocketList::addSocket(UdpSocket *socket) {
	for (int i = 0; i < SOCK_CNT; i++) {
		if (tab[i] == NULL) {
			tab[i] = socket;
			return true;
		}
	}
	return false;
}

void UdpSocketList::ProcessPacket(p2BYTE buf, dword pcktSize) {

	TUdpHeader *pUdpHeader = MK_UDP_HEADER(buf);
	word srcPort = SWAP16(pUdpHeader->udp_src);
	word dstPort = SWAP16(pUdpHeader->udp_dst);
	FI(printf("UDP S=%u D=%u", srcPort, dstPort));

	for (int i = 0; i < SOCK_CNT; i++) {
		if (tab[i] != NULL) {
			if (tab[i]->mPort == dstPort && tab[i]->mOpen) {
				tab[i]->ProcessPacket(buf, pcktSize);
			}
		}
	}
}

void UdpSocketList::tick() {
	for (int i = 0; i < SOCK_CNT; i++) {
		if (tab[i] != NULL) {
			tab[i]->tick();
		}
	}
}

dword UdpSocketList::mkIpPseudoHeaderSum(dword srcAdr, dword dstAdr, byte protocol, int len) {
	pseudo_hdr hdr;
	hdr.ph_dest_addr = dstAdr;
	hdr.ph_src_addr = srcAdr;
	hdr.ph_zero = 0;
	hdr.ph_protocol = protocol;
	hdr.ph_len = SWAP16( len);
	return AddIPChksum(0, &hdr, sizeof(pseudo_hdr));
}

dword UdpSocketList::mkIpPseudoHeaderSum(dword dstAdr, byte protocol, int len) {
	return mkIpPseudoHeaderSum(DevCfg.R.ipCfg.IP, dstAdr, protocol, len);
}

//--------------------------------------------------------------------------
//  UdpSocket
//--------------------------------------------------------------------------
extern "C" void qtxt(const char *txt);
UdpSocket::UdpSocket(int rxSize, int txSize) {
	SET_OWN_NAME("UdpSocket");
	Start2Sign = 0x2001;

	rx.size = rxSize;
	rx.buf = NULL;
	rx.ptr = 0;

	tx.size = txSize;
	tx.buf = NULL;
	tx.delayTick = 5;
	tx.mDelayedWrite = false;
	Start2Sign = 0x2002;

	if (rx.size != 0) {
		rx.buf = (byte*) malloc_nm(rx.size, "Udp_RxBuf");
	}
	if (tx.size != 0) {
		tx.buf = (byte*) malloc_nm(tx.size, "Udp_TxBuf");
	}
	Start2Sign = 0x2003;
	meEth->addUdpSocket(this);
	Start2Sign = 0x2004;
}



void UdpSocket::onDataRecived(dword recIp, word recPort, const byte *Buf, word len) {

}

void UdpSocket::open(word aMyPort) {
	mOpen = true;
	mPort = aMyPort;
	tx.ptr = 0;
	tx.noIpCnt = 0;
	tx.retry = 0;
	tx.delayTick = 5;
}
void UdpSocket::close() {
	mOpen = false;
}

void UdpSocket::setDelayTime(dword tm) {
	tx.delayTick = tm;
	tx.mDelayedWrite = (tx.delayTick != 0);
}

bool UdpSocket::isKnownIP(dword IP) {
	return meEth->isKnownIP(IP);
}

void UdpSocket::ProcessPacket(p2BYTE buf, dword pcktSize) {
	TIpHeader* pIp = MK_IP_HEADER(buf);
	TUdpHeader* pUdp = MK_UDP_HEADER(buf);

	word srcPort = SWAP16(pUdp->udp_src);
	dword srcIP = pIp->ip_src;

	if (rx.size != 0) {
		// przekopiowanie danych do w³asnego bufora
		int len = pcktSize - UDP_SPACE;
		if (len > rx.size) {
			len = rx.size;
		}
		memcpy(rx.buf, &buf[UDP_SPACE], len);
		onDataRecived(srcIP, srcPort, rx.buf, len);
	} else {
		onDataRecived(srcIP, srcPort, &buf[UDP_SPACE], pcktSize - UDP_SPACE);
	}
}

void UdpSocket::FillUdpHeader(TUdpHeader *udp, const byte *adr, int size) {
	dword sum = UdpSocketList::mkIpPseudoHeaderSum(dstIp, IP_PROT_UDP, size + sizeof(TUdpHeader));

	udp->udp_dst = SWAP16(dstPort);
	udp->udp_src = SWAP16(mPort);
	udp->udp_len = SWAP16(size+sizeof(TUdpHeader));
	udp->udp_xsum = 0;
	sum = AddIPChksum(sum, udp, sizeof(TUdpHeader));
	sum = AddIPChksum(sum, adr, size);
	udp->udp_xsum = MkIPChksum(sum);
}

dword udpFlag;
int gArpNoFoundCnt7;

int UdpSocket::sendMem(const byte *adr, int size) {
//printf("%s size=%u", __func__, size);

	FI(std::printf("q1 "));
	if (!isKnownIP(dstIp)) {
		FI(std::printf("q2 "));
		tx.noIpCnt++;
		gArpNoFoundCnt7++;
		std::printf("NotFnd ip=%s\r\n", IpToStr(NULL, dstIp));
		return stArpNoMacAdr;
	}

	if (meEth->isFreeFor(size + UDP_SPACE)) {
		FI(std::printf("q3 "));
		byte *dst = meEth->getWrBuf();
		TUdpHeader *udp = MK_UDP_HEADER(dst);
		FillUdpHeader(udp, adr, size);
		udp++;
		memcpy(udp, adr, size); // skopiowanie danych do bufora
		return meEth->SendIpLayerMem(IP_PROT_UDP, dstIp, size + sizeof(TUdpHeader));
	}
	return stEthTxBufferBusy3;
}

int UdpSocket::sendOwnBuf() {
	int st = sendMem(tx.buf, tx.ptr);
	if (st==stOK){
		tx.ptr = 0;
	}
	return st;
}

int UdpSocket::sendOwnBuf(word len) {
	tx.ptr = len;
	return sendOwnBuf();
}

int UdpSocket::sendInter() {
	if (!tx.mDelayedWrite) {
		return sendOwnBuf();
	} else {
		tx.wrBufferTick = gettickcount();
		return stOK;
	}
}

int UdpSocket::send(const byte *buf, word len) {

	int st;
	tx.noIpCnt = 0;
	tx.retry = 0;

	if (tx.size > 0) {
		//wersja z buforowaniem
		int n = MIN(len, tx.size - tx.ptr);
		memcpy(&tx.buf[tx.ptr], buf, n);
		tx.ptr += n;
		st = sendInter();
	} else {
		st = sendMem(buf,len);
	}
	return st;
}

int UdpSocket::sendstr(const char *buf) {
	return send((const byte*) buf, strlen(buf));
}


//extern signed int snprintf(char *pString, size_t length, const char *pFormat, ...);
//int	_EXFUN(vsnprintf, (char *__restrict, size_t, const char *__restrict, __VALIST) _ATTRIBUTE ((__format__ (__printf__, 3, 0))));


int UdpSocket::printf(const char *pFormat, ...) {
	va_list ap;
	if (tx.size > 0 && tx.ptr < tx.size) {
		va_start(ap, pFormat);
		tx.ptr = vsnprintf((char*) &tx.buf[tx.ptr], tx.size - tx.ptr, pFormat,  ap);
		va_end(ap);
		return sendInter();
	} else
		return stUdpNoTxBuffer;
}

int UdpSocket::sendTo(dword recIp, word recPort, const byte *buf, word len) {
	dstIp = recIp;
	dstPort = recPort;
	return send(buf, len);
}

void UdpSocket::tick() {
	if (tx.ptr != 0) {
		bool q = true;
		if (tx.mDelayedWrite) {
			q = (gettickcount() - tx.wrBufferTick > tx.delayTick);
		}
		if (q) {
			if (sendMem(tx.buf, tx.ptr)) {
				tx.ptr = 0;
			} else {
				if (tx.noIpCnt == MAX_NO_MAC) {
					tx.ptr = 0;
					std::printf("UDP Unknow host");
				}
				if (++tx.retry) {
					tx.ptr = 0;
					std::printf("UDP throw data");
				}

			}
		}
	}
}

//--------------------------------------------------------------------------------------------

ConfigSocket::ConfigSocket() :
		UdpSocket::UdpSocket(0, 100) {
	SET_OWN_NAME("ConfigSocket");
	open(PORT_NR);
}

//04424 0   192.168.0.171   255.255.255.0     192.168.0.2 R-248
//00007 5 0 192.168.1.197 255.255.255.0 192.168.1.1

void ConfigSocket::onDataRecived(dword recIp, word recPort, const byte *Buf, word len) {
	dstIp = recIp;
	dstPort = recPort;

	char bb[24];
	char bb1[24];
	char bb2[24];

	const char* p = (const char*) Buf;
	byte *p1 = (byte*)(dword)Buf;
	p1[len]=0;


	std::printf("ConfigSocket: Ip=%s: [%s]\r\n", IpToStr(NULL, recIp), Buf);
	p = GetTock2(p, bb, sizeof(bb));
	byte fun = GetInt(&p);
	switch (fun) {
	case 1:
		printf("%s %u %15s %15s %15s %s", SysCfg.R.NS, DevCfg.R.ipCfg.useDhcp, IpToStr(bb, DevCfg.R.ipCfg.IP), IpToStr(bb1, DevCfg.R.ipCfg.Mask),
				IpToStr(bb2, DevCfg.R.ipCfg.GateWay), "HOST");
		break;
	case 5:
		IpCfg2 aCfg;
		bool q;

		aCfg.useDhcp = GetInt(&p);
		GetTock3(&p, bb, sizeof(bb));
		q = StrToIp(bb, &aCfg.IP);
		GetTock3(&p, bb, sizeof(bb));
		q &= StrToIp(bb, &aCfg.Mask);
		GetTock3(&p, bb, sizeof(bb));
		q &= StrToIp(bb, &aCfg.GateWay);
		if (q) {
			DevCfg.R.ipCfg = aCfg;
			WriteDevCfgData();
			meEth->reconfigTCP();
			std::printf("New TCP configuration\n");
		}
		break;
	case 6:
		GetTock3(&p, bb, sizeof(bb));
		if (strcmp(bb, "FIND") == 0) {
			printf("%s 7 HOST CERTUS", SysCfg.R.NS);
		} else if (strcmp(bb, "REBOOT") == 0) {
			printf("%s 7 DOREBOOT", SysCfg.R.NS);
		}
		break;
	}
}

//--------------------------------------------------------------------------------------------

DhcpSocket::DhcpSocket() :
		UdpSocket::UdpSocket(0, 0x100) {
	Start2Sign = 0x3001;
	SET_OWN_NAME("DhcpSocket");
	Start2Sign = 0x3002;
	open(DHCP_CLIENT_PORT);
}

byte DhcpRpl[0x400];
__NO_INIT2 int etTmp1;

void DhcpSocket::onDataRecived(dword recIp, word recPort, const byte *Buf, word len) {

	etTmp1 = 0x0111;
	memset(DhcpRpl, 0, sizeof(DhcpRpl));
	int l1 = len;
	if (l1 > (int) sizeof(DhcpRpl))
		l1 = sizeof(DhcpRpl);
	memcpy(DhcpRpl, Buf, l1);
	etTmp1 = 0x0112;
	std::printf("DHCP:(%u) %s:%u\r\n", len, IpToStr(NULL, recIp), recPort);
	etTmp1 = 0x0113;
}

bool DhcpSocket::sendReq() {
	DhcpMessage dhcpmsg;

	etTmp1 = 0x0101;
	memset(&dhcpmsg, 0, sizeof(dhcpmsg));

	dhcpmsg.op = 1;
	dhcpmsg.htype = 1;
	dhcpmsg.hlen = 6;
	dhcpmsg.hops = 0;
	dhcpmsg.xid = DSwap(1000);
	dhcpmsg.secs = SWAP16(0);
	dhcpmsg.flags = SWAP16(0x8000);
	memcpy(dhcpmsg.chaddr, meEth->getMAC(), 6);
	dhcpmsg.magic[0] = 0x63;
	dhcpmsg.magic[1] = 0x82;
	dhcpmsg.magic[2] = 0x53;
	dhcpmsg.magic[3] = 0x63;
	dhcpmsg.opt[0] = 53;
	dhcpmsg.opt[1] = 1;
	dhcpmsg.opt[2] = dhcpDISCOVER;
	etTmp1 = 0x0102;

	dstPort = DHCP_SERVER_PORT;
	dstIp = StrToIpFun("255.255.255.255");
	etTmp1 = 0x0103;
	send((byte*) &dhcpmsg, sizeof(dhcpmsg));
	etTmp1 = 0x0104;
	std::printf("Dhcp L=%d\r\n", (int) sizeof(dhcpmsg));
	return true;
}

extern "C" void showShortTxDescr() {
	meEth->showShortTxDescr();
}
