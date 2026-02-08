#include "string.h"
#include "stdio.h"
#include "stdlib.h"

#include "ErrorsDef.h"
#include "CrcFunc.h"
#include "SysCall.h"
#include "Config.h"
#include "MRF24J40.h"
#include "SysCfg.h"
#include "MiniIP.h"

TDevCfg DevCfg;

static TDevCfg HdDevCfg PRODUC2_SEC;

static void LoadDefaultIP() {
	DevCfg.R.ipCfg.IP = StrToIpFun("192.168.1.197");
	DevCfg.R.ipCfg.GateWay = StrToIpFun("192.168.1.1");
	DevCfg.R.ipCfg.Mask = StrToIpFun("255.255.255.0");
}

static bool KorektCfg() {
	bool q = false;

	if (DevCfg.R.ChannelNr == 0) {
		DevCfg.R.ChannelNr = 1;
		q = true;
	}
	if (DevCfg.R.FalFreqSpeed1 == 0) {
		DevCfg.R.FalFreqSpeed1 = 45.00;
		q = true;
	}
	if (DevCfg.R.FalFreqSpeed2 == 0) {
		DevCfg.R.FalFreqSpeed2 = 90.00;
		q = true;
	}
	if (DevCfg.R.FalFreqExitSupport == 0) {
		DevCfg.R.FalFreqExitSupport = 5.00;
		q = true;
	}
	if (DevCfg.R.HDLiniaType != ltCIEZAROWA && DevCfg.R.HDLiniaType != ltOSOBOWA && DevCfg.R.HDLiniaType != ltCIEZAROWA_MAHA) {
		DevCfg.R.HDLiniaType = ltCIEZAROWA;
		q = true;
	}
	if (DevCfg.R.ZigBeeDumping > MAX_DUMPING) {
		DevCfg.R.ZigBeeDumping = 0;
		q = true;
	}
	if (DevCfg.R.ZigBeeChannel > 15) {
		DevCfg.R.ZigBeeChannel = 15;
		q = true;
	}
	if (DevCfg.R.UsbReconnectTime < 0.5) {  // to w zasadzie nie zachodzi

		// s³uzy do wykrycia stanu, gdy by³a poprzednia wersja softu
		DevCfg.R.UsbReconnectTime = 0.8;
		DevCfg.R.UsbReconnect = true;
		q = true;
	}

	if (DevCfg.R.ipCfg.IP==0 || DevCfg.R.ipCfg.IP==0xffffffff || DevCfg.R.ipCfg.Mask==0 || DevCfg.R.ipCfg.Mask==0xffffffff){
		LoadDefaultIP();
		q = true;
	}

	return (q);
}

bool InitDevCfgData() {
	bool st;

	st = true;

	if (TCrc::Check((byte*) (&HdDevCfg), sizeof(HdDevCfg)) == false) {
		ClearDevCfgData();
		st = false;
	}
	DevCfg = HdDevCfg;
	if (KorektCfg())
		WriteDevCfgData();
	return (st);
}

long getNS_as_long(){
	return atol(SysCfg.R.NS);
}

bool ClearDevCfgData() {
	memset(&DevCfg, 0, sizeof(DevCfg));
	DevCfg.R.ipCfg.useDhcp = true;
	int nr = atol(SysCfg.R.NS);
	if (nr == 0) {
		int n = strlen(SysCfg.R.NS);
		if (n > 0) {
			nr = SysCfg.R.NS[n - 1];
		} else {
			nr = 101;
		}
	}

	LoadDefaultIP();

	KorektCfg();
	return (WriteDevCfgData());
}

bool WriteDevCfgData() {
	TCrc::Set((byte*) &DevCfg, sizeof(DevCfg) - 2);
	return (ExtProgFlash((dword*)(void*) &HdDevCfg, (dword*)(void*) &DevCfg, sizeof(HdDevCfg)) == stOK);
}

bool WritePcDevCfgData() {
	return (ExtProgFlash((dword*)(void*) &HdDevCfg, (dword*)(void*) &CfgPcBuf, sizeof(HdDevCfg)) == stOK);
}
