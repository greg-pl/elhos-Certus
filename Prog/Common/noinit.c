#include "noinit.h"
#include "string.h"
#include "stdio.h"

__NO_INIT volatile TNoInitRec NIR;
__FLAGS volatile TSysFlags SFLAGS;
__CFG_CPY dword CfgPcBuf[0x300 / 4];

static dword zeroUserMS;

volatile dword gettickcount(void) {
	return (NIR.timestamp);
}


void zeromilisek(void) {
	zeroUserMS = gettickcount();
}

volatile dword getusertickcount(void) {
	return (gettickcount() - zeroUserMS);
}

void InitSFLAGS() {
	memset((void*) (dword) &SFLAGS, 0, sizeof(SFLAGS));
}

