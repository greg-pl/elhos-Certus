#include "gtypes.h"
#include "MiniIp.h"
#include "stdio.h"
#include "stdlib.h"

word IcmpChksum(word *p, int len) {
	int i, t;

	for (i = 0, t = 0; i < len; i++, p++) {

		t += SWAP16(*p);
	}
	t = (t & 0xffff) + (t >> 16);

	return (~t);
}


char *IpToStr(char *buf, dword ip) {
	static char myBuf[20];
	if (buf==NULL)
		buf = myBuf;
	sprintf(buf, "%u.%u.%u.%u", ip & 0xff, (ip >> 8) & 0xff, (ip >> 16) & 0xff, (ip >> 24) & 0xff);
	return buf;
}

char *MacToStr(char *buf, byte *mac) {
	static char myBuf[20];
	if (buf==NULL)
		buf = myBuf;
	sprintf(buf, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
	return buf;
}

extern "C" word RdWordLE(const byte *p) {
	return (p[0] | (p[1] << 8));
}

extern "C" dword DSwap(dword a) {
	return RdDwordBE((byte*) &a);
}

extern "C" dword RdDwordBE(const byte *p) {
	dword a;

	a = ((int) p[0]) << 24;
	a |= ((int) p[1]) << 16;
	a |= ((int) p[2]) << 8;
	a |= ((int) p[3]);
	return a;
}

extern "C" dword RdDWordLE(const byte *p) {
	dword a;

	a = ((int) p[0]);
	a |= ((int) p[1]) << 8;
	a |= ((int) p[2]) << 16;
	a |= ((int) p[3]) << 24;
	return a;
}

extern "C" void WrDWordBE(byte *p, dword w) {
	p[0] = w >> 24;
	p[1] = w >> 16;
	p[2] = w >> 8;
	p[3] = w;
}

dword AddIPChksum(dword ss, const void *pv, int len) {
	word w;

	if (((dword) pv & 0x0001) == 0) {
		//printf("P-AddSum: adr=%x l=%u\n", (dword) pv, len);
		const word* pw = (word*)(dword) pv;
		while (len > 0) {
			if (len == 1) {
				w = *pw & 0x00ff;
				ss += SWAP16(w);
				len = 0;
				break;
			}
			w = *pw++;
			//printf("%c%c ", w >> 8, w & 0xff);
			ss += SWAP16(w);
			len -= 2;
		}
	} else {
		//printf("N-AddSum: adr=%x l=%u\n", (dword) pv, len);
		const byte* p = (byte*)(dword) pv;
		while (len > 0) {
			if (len == 1) {
				w = *p << 8;
				ss += w;
				len = 0;
				break;
			}
			w = RdWordLE(p);
			ss += w;
			p += 2;
			len -= 2;
		}

	}

	return ss;
}

extern "C" word MkIPChksum(dword sum) {

	while (sum >> 16) {
		sum = (sum & 0xffff) + (sum >> 16);
	}
	word ss = sum;
	ss = ~ss;
	return SWAP16(ss);
}

int udpHeaderCkSum(void *buf1, short len) {
	word *buf = (word*) buf1;
	int chksum16, chksum = 0;

	while (len > 0) {
		if (len == 1)
			chksum16 = ((*buf) & 0x00FF);
		else
			chksum16 = (*buf);
		chksum = chksum + SWAP16(chksum16);
		buf++;
		len -= 2;
	}
	return (~(chksum + ((chksum & 0xFFFF0000) >> 16)) & 0xFFFF);
}

bool StrToIp(const char *buf, dword *pd) {
	dword ip = 0;
	char bb[5];
	int a;
	int krp = 0;

	const char* s = buf;
	for (int i = 0; i < 4; i++) {
		char* d = bb;
		while (*s) {
			if (*s == '.') {
				s++;
				krp++;
				break;
			}
			*d++ = *s++;
		}
		*d = 0;
		a = atoi(bb);
		if (a < 0 || a > 255) {
			return false;
		}
		ip = (ip << 8) | (a & 0xff);
	}
	*pd = DSwap(ip);
	return (krp == 3);

}

dword StrToIpFun(const char *buf) {
	dword ip;
	if (StrToIp(buf, &ip))
		return ip;
	else
		return 0;
}
