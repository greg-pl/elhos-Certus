#ifndef _MINIIP_H
#define _MINIIP_H

#include "_ansi.h"
#include "gtypes.h"

//-----------------------------------------------------------------------------
//         Define
//-----------------------------------------------------------------------------

/// Ethernet types
#define ETH_PROT_IP             0x0800 // 2048  (0x0800) IPv4
#define ETH_PROT_ARP            0x0806 // 2054  (0x0806) ARP
// 32923 (0x8019) Appletalk
// 34525 (0x86DD) IPv6

/// ARP OP codes
#define ARP_REQUEST             0x0001
#define ARP_REPLY               0x0002

/// IP protocoles
// http://www.iana.org/assignments/protocol-numbers
#define IP_PROT_ICMP            1
#define IP_PROTO_IGMP			2
#define IP_PROT_IP              4
#define IP_PROT_TCP             6
#define IP_PROT_UDP             17

/// ICMP types
// http://www.iana.org/assignments/icmp-parameters
#define ICMP_ECHO_REPLY         0x00 // Echo reply (used to ping)
// 1 and 2  Reserved
#define ICMP_DEST_UNREACHABLE   0x03 // Destination Unreachable
#define ICMP_SOURCE_QUENCH      0x04 // Source Quench
#define ICMP_REDIR_MESSAGE      0x05 // Redirect Message
#define ICMP_ALT_HOST_ADD       0x06 // Alternate Host Address
//  0x07    Reserved
#define ICMP_ECHO_REQUEST       0x08 // Echo Request
#define ICMP_ROUTER_ADV         0x09 // Router Advertisement
#define ICMP_ROUTER_SOL         0x0A // Router Solicitation
#define ICMP_TIME_EXC           0x0B // Time Exceeded
#define ICMP_PARAM_PB           0x0C // Parameter Problem: Bad IP header
#define ICMP_TIMESTAMP          0x0D // Timestamp
#define ICMP_TIMESTAMP_REP      0x0E // Timestamp Reply
#define ICMP_INFO_REQ           0x0F // Information Request
#define ICMP_INFO_REPLY         0x10 // Information Reply
#define ICMP_ADD_MASK_REQ       0x11 // Address Mask Request
#define ICMP_ADD_MASK_REP       0x12 // Address Mask Reply
//  0x13    Reserved for security
//  0X14 through 0x1D Reserved for robustness experiment
#define ICMP_TRACEROUTE         0x1E // Traceroute
#define ICMP_DAT_CONV_ERROR     0x1F // Datagram Conversion Error
#define ICMP_MOB_HOST_RED       0x20 // Mobile Host Redirect
#define ICMP_W_A_Y              0x21 // Where-Are-You (originally meant for IPv6)
#define ICMP_H_I_A              0x22 // Here-I-Am (originally meant for IPv6)
#define ICMP_MOB_REG_REQ        0x23 // Mobile Registration Request
#define ICMP_MOB_REG_REP        0x24 // Mobile Registration Reply
#define ICMP_DOM_NAME_REQ       0x25 // Domain Name Request
#define ICMP_DOM_NAME_REP       0x26 // Domain Name Reply
#define ICMP_SKIP_ALGO_PROT     0x27 // SKIP Algorithm Discovery Protocol, Simple Key-Management for Internet Protocol
#define ICMP_PHOTURIS           0x28 // Photuris, Security failures
#define ICMP_EXP_MOBIL          0x29 // ICMP for experimental mobility protocols such as Seamoby [RFC4065]
// 0x2A through 0xFF  Reserved

//-----------------------------------------------------------------------------
//         Macros
//-----------------------------------------------------------------------------

/// Swap 2 bytes of a word
#define SWAP16(x)   ((((x) & 0xff) << 8) | ((x) >> 8))


//-----------------------------------------------------------------------------
//         Types
//-----------------------------------------------------------------------------
typedef byte MAC[6];
typedef unsigned long IPM;  // dword w porz¹dku BigEndian


/// Ethernet header structure
typedef struct _EthHdr {
	MAC  et_dest; /// Destination node
	MAC  et_src;  /// Source node
	word et_protlen; /// Protocol or length
}__attribute__ ((packed)) __attribute__ ((aligned (2))) TEthHeader;  // GCC: 14 bytes

/// ARP header structure
typedef struct _ArpHdr {
	word ar_hrd;     /// Format of hardware address
	word ar_pro;     /// Format of protocol address
	byte ar_hln;     /// Length of hardware address
	byte ar_pln;     /// Length of protocol address
	word ar_op;      /// Operation
	MAC  ar_sha;  // Sender hardware address
	IPM  ar_spa;  // Sender protocol address
	MAC  ar_tha;  // Target hardware address
	IPM  ar_tpa;  // Target protocol address
}__attribute__ ((packed)) TArpHeader;  // GCC

/// IP Header structure
typedef struct _IPheader {
	byte ip_hl:4, 	  // header version
		 ip_v:4;	  // header length
	byte ip_tos;     // type of service
	word ip_len;    // total length
	word ip_id;     // identification
	word ip_off;    // fragment offset field
	byte ip_ttl;     // time to live
	byte ip_p;       // protocol
	word ip_sum;    // checksum
	IPM ip_src;    			  // Source IP address
	IPM ip_dst;    		      // Destination IP address
}__attribute__ ((packed)) __attribute__ ((aligned (2))) TIpHeader;    // GCC: 20 bytes

typedef struct _UdpHeader {
	word udp_src;    /// UDP source port
	word udp_dst;    /// UDP destination port
	word udp_len;    /// Length of UDP packet
	word udp_xsum;   /// Checksum
}__attribute__ ((packed)) __attribute__ ((aligned (2))) TUdpHeader;    // GCC: 16 bytes

/// ICMP echo header structure
typedef struct _IcmpEchoHdr {
	byte type;       /// type of message
	byte code;       /// type subcode
	word cksum;      /// ones complement cksum of struct
	word id;         /// identifier
	word seq;        /// sequence number
}__attribute__ ((packed)) __attribute__ ((aligned (2))) TIcmpEchoHeader;    // GCC

/// Ethernet packet structure
typedef struct _EthPacket {
	TEthHeader EthHdr;
	TArpHeader ArpHdr;
}__attribute__ ((packed)) EthPacket, *PEthPacket;  // GCC

// Pseudo Header for CheckSum calculation
typedef struct __attribute__ ((packed))  {
	dword ph_src_addr;
	dword ph_dest_addr;
	byte ph_zero;
	byte ph_protocol;
	word ph_len;
}pseudo_hdr;

typedef struct __attribute__((__packed__)) {
	byte op;
	byte htype;
	byte hlen;
	byte hops;
	dword xid;
	word secs;
	word flags;
	IPM ciaddr;
	IPM yiaddr;
	IPM siaddr;
	IPM giaddr;
	char chaddr[16];
	char sname[64];
	char file[128];
	char magic[4];
	char opt[3];
} DhcpMessage;

#define MK_ETH_HEADER(w) (TEthHeader*) ((dword) (w))

#define MK_ARP_HEADER(w) (TArpHeader*) ((dword) (w) + sizeof(TEthHeader))
#define MK_IP_HEADER(w) (TIpHeader*) ((dword) (w) + sizeof(TEthHeader))
#define MK_ICMP_HEADER(w)  (TIcmpEchoHeader*) ((dword) (w) + sizeof(TEthHeader) + sizeof(TIpHeader))
#define MK_UDP_HEADER(w)  (TUdpHeader*) ((dword) (w) + sizeof(TEthHeader) + sizeof(TIpHeader))
#define LEN_UDP_HEADER    (sizeof(TEthHeader) + sizeof(TIpHeader) + sizeof(TUdpHeader))
#define MK_UDP_DATA(w)    (byte*) ((dword) (w) + LEN_UDP_HEADER)

#define MK_TCP_HEADER(w)  (TTcpHeader*) ((dword) (w) + sizeof(TEthHeader) + sizeof(TIpHeader))

//-----------------------------------------------------------------------------
//         Global functions
//-----------------------------------------------------------------------------

_BEGIN_STD_C

extern word IcmpChksum(word * p, int len);
extern char *IpToStr(char *buf, dword ip);

extern char *MacToStr(char *buf, byte *mac);

extern dword DSwap(dword a);
extern word RdWordLE(const byte *p);
extern dword RdDwordBE(const byte *p);
extern dword RdDWordLE(const byte *p);
extern void WrDWordBE(byte *p, dword w);


extern word MkIPChksum(dword sum);


extern dword AddIPChksum(dword ss, const void *pv, int len);
extern int udpHeaderCkSum(void *buf1, short len);
extern bool StrToIp(const char *buf, dword *pd);
extern dword StrToIpFun(const char *buf);


_END_STD_C

//

#endif
