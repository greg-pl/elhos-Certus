#include "string.h"
#include "stdio.h"

#include "ErrorsDef.h"
#include "CrcFunc.h"
#include "SysCall.h"
#include "main.h"
#include "ADS8344.h"
#include "Config.h"

TDevCfg DevCfg;

static TDevCfg HdDevCfg PRODUC2_SEC;

const char *LeftRigthStr(byte s) {
	static const char Right[] = "Right";
	static const char Left[] = "Left";

	if (s == sideRIGHT)
		return (Right);
	return (Left);
}

void ClearScaleDevCfgData() {
	int i, j;

	for (i = 0; i < 2; i++) {
		memset(&DevCfg.R.S[i], 0, sizeof(TScaleDevCfg_Sz));

		for (j = 0; j < 4; j++) {
			DevCfg.R.S[i].ScaleDevCfg.AnInputNr[j] = 4 * i + j;
			DevCfg.R.S[i].ScaleDevCfg.WspSkali[j] = 1.0;
			DevCfg.R.S[i].ScaleDevCfg.AnZero[j] = 0;
		}
		DevCfg.R.S[i].ScaleDevCfg.P1.Val = 500.0; //500kg
		DevCfg.R.S[i].ScaleDevCfg.P1.InpVal = 6000;  // 10%
	}
}

static bool InitBinAcCfg() {
	bool clr;
	int i;

	clr = false;
	for (i = 0; i < 8; i++) {
		if (DevCfg.R.B.BinAsAcCfg.RHigh[i] == 0)
			clr = true;
	}
	if (clr) {
		for (i = 0; i < 8; i++) {
			DevCfg.R.B.BinAsAcCfg.RHigh[i] = 717;  //70%
			DevCfg.R.B.BinAsAcCfg.RLow[i] = 307;   //30%
		}
	}
	return (clr);
}

bool InitDevCfgData() {
	bool st;
	int i, j;
	int ErrCd;
	TDamperDevCfg *dc;
	bool doWr;

	st = false;
	doWr = false;
	if (TCrc::Check((byte*) (&HdDevCfg), sizeof(HdDevCfg))) {
		ErrCd = 0;
		DevCfg = HdDevCfg;
		for (i = 0; i < 2; i++) {
			if (DevCfg.R.L[i].RollDevCfg.PressBitNr >= DIG_CHANNEL_CNT)
				ErrCd = 10 + i;
			if (DevCfg.R.L[i].RollDevCfg.RollBitNr >= DIG_CHANNEL_CNT)
				ErrCd = 12 + i;
			if (DevCfg.R.L[i].RollDevCfg.AnInutNr >= AC_CHANNEL_CNT)
				ErrCd = 14 + i;
		}
		for (i = 0; i < 2; i++) {
			dc = &DevCfg.R.M[i].DamperDevCfg;
			if (dc->AnInutNr >= AC_CHANNEL_CNT)
				ErrCd = 20 + i;
			if (dc->DeactivTime == 0 || dc->DeactivTime > 5000) {
				dc->DeactivTime = 500;
				doWr = true;
			}
		}
		if (DevCfg.R.C.ConvergenceDevCfg.PressNajazdNr >= DIG_CHANNEL_CNT)
			ErrCd = 30;
		if (DevCfg.R.C.ConvergenceDevCfg.PressZjazdNr >= DIG_CHANNEL_CNT)
			ErrCd = 31;
		if (DevCfg.R.C.ConvergenceDevCfg.AnInutNr >= AC_CHANNEL_CNT)
			ErrCd = 32;
		if (DevCfg.R.C.ConvergenceDevCfg.PressMode > 2)
			ErrCd = 33;

		for (i = 0; i < 2; i++) {
			for (j = 0; j < 4; j++) {
				if (DevCfg.R.S[i].ScaleDevCfg.AnInputNr[j] >= AC_CHANNEL_CNT)
					ErrCd = 40 + 4 * i + j;
			}
		}

		st = (ErrCd == 0);
		if (ErrCd != 0)
			printf("CfgError, Code=%u\r\n", ErrCd);
	}
	if (!st) {
		ClearDevCfgData();
	}
	if (InitBinAcCfg() || doWr) {
		WriteDevCfgData();
		printf("WriteDevCfg\r\n");
	}

	return (st);
}

bool ClearDevCfgData() {
	int i, j;

	printf("ClearDevCfgData\r\n");
	memset(&DevCfg, 0, sizeof(DevCfg));

	for (i = 0; i < 2; i++) {
		DevCfg.R.L[i].RollDevCfg.AnInutNr = 0;
		DevCfg.R.L[i].RollDevCfg.PressBitNr = 0;
		DevCfg.R.L[i].RollDevCfg.RollBitNr = 1;

		DevCfg.R.L[i].RollDevCfg.RollDiameter = 50;
		DevCfg.R.L[i].RollDevCfg.RollImpCnt = 4;
		DevCfg.R.L[i].RollDevCfg.Kalibr.Z0.InpVal_Close = 7 * 65536 / 8;
		DevCfg.R.L[i].RollDevCfg.Kalibr.Z0.InpVal_Open = 65536 / 8;
		DevCfg.R.L[i].RollDevCfg.Kalibr.P1.Val = 5000.0;
		DevCfg.R.L[i].RollDevCfg.Kalibr.P1.InpVal = 65535;
	}
	for (i = 0; i < 2; i++) {
		DevCfg.R.M[i].DamperDevCfg.AnInutNr = 1;
		DevCfg.R.M[i].DamperDevCfg.DeadZone = 10.0;
		DevCfg.R.M[i].DamperDevCfg.DeactivTime = 500;
		// kalibracja wed³ug masy
		for (j = 0; j < AMOR_KALIBR_CNT; j++) {
			DevCfg.R.M[i].DamperDevCfg.KalibrTab[j].Val = -1;
			DevCfg.R.M[i].DamperDevCfg.KalibrTab[j].InpVal = -1;
		}
		DevCfg.R.M[i].DamperDevCfg.KalibrTab[0].Val = 0.0;
		DevCfg.R.M[i].DamperDevCfg.KalibrTab[0].InpVal = 0;
		DevCfg.R.M[i].DamperDevCfg.KalibrTab[1].Val = 500.0;
		DevCfg.R.M[i].DamperDevCfg.KalibrTab[1].InpVal = 65535;
		// kalibracja wed³ug przesuniêcia
		DevCfg.R.M[i].DamperDevCfg.KalibrLn.P0.Val = 0;        // wartoœæ nieu¿ywana, musi byæ równa zero
		DevCfg.R.M[i].DamperDevCfg.KalibrLn.P0.InpVal = 2000;
		DevCfg.R.M[i].DamperDevCfg.KalibrLn.P1.Val = 10.0;     //10[mm]
		DevCfg.R.M[i].DamperDevCfg.KalibrLn.P1.InpVal = 10000;
	}

	DevCfg.R.C.ConvergenceDevCfg.AnInutNr = 2;
	DevCfg.R.C.ConvergenceDevCfg.PressMode = 2;
	DevCfg.R.C.ConvergenceDevCfg.PressNajazdNr = 2;
	DevCfg.R.C.ConvergenceDevCfg.PressZjazdNr = 3;
	DevCfg.R.C.ConvergenceDevCfg.DeadZone = 0.5;
	DevCfg.R.C.ConvergenceDevCfg.Kalibr.P0.Val = 0.0;
	DevCfg.R.C.ConvergenceDevCfg.Kalibr.P0.InpVal = 0;
	DevCfg.R.C.ConvergenceDevCfg.Kalibr.P1.Val = 10.0;
	DevCfg.R.C.ConvergenceDevCfg.Kalibr.P1.InpVal = 65535;

	ClearScaleDevCfgData();

	for (i = 0; i < 8; i++) {
		DevCfg.R.B.BinAsAcCfg.RHigh[i] = 700;
		DevCfg.R.B.BinAsAcCfg.RLow[i] = 300;
	}

	return (WriteDevCfgData());
}

bool WriteDevCfgData() {
	DevCfg.R2.Ver = 2;
	TCrc::Set((byte*) &DevCfg, sizeof(DevCfg) - 2);
	return (ExtProgFlash((dword*) &HdDevCfg, (dword*) &DevCfg, sizeof(HdDevCfg)) == stOK);
}

bool WritePcDevCfgData() {
	return (ExtProgFlash((dword*) &HdDevCfg, (dword*) &CfgPcBuf, sizeof(HdDevCfg)) == stOK);
}

void ShowCfg() {
	int i, j;
	char buf[30];
	float a;

	printf("Versja = %u\r\n", DevCfg.R2.Ver);
	for (i = 0; i < 2; i++) {
		printf("RollDevCfg %u\r\n", i + 1);
		printf("  Enabled    = %u\r\n", DevCfg.R.L[i].RollDevCfg.Enabled);
		printf("  AnInputNr  = %u\r\n", DevCfg.R.L[i].RollDevCfg.AnInutNr + 1);
		printf("  PressBitNr = %u\r\n", DevCfg.R.L[i].RollDevCfg.PressBitNr + 1);
		printf("  RollBitNr  = %u\r\n", DevCfg.R.L[i].RollDevCfg.RollBitNr + 1);

		printf("  RollDiameter = %.1f[mm]\r\n", DevCfg.R.L[i].RollDevCfg.RollDiameter);
		printf("  RollImpCnt   = %u\r\n", DevCfg.R.L[i].RollDevCfg.RollImpCnt);
		printf("  Kalib.Z0.Cls = %.2f[%%]\r\n", 100.0 * (DevCfg.R.L[i].RollDevCfg.Kalibr.Z0.InpVal_Close / 65536));
		printf("  Kalib.Z0.Opn = %.2f[%%]\r\n", 100.0 * (DevCfg.R.L[i].RollDevCfg.Kalibr.Z0.InpVal_Open / 65536));
		printf("  Kalib.P1.Val = %.3f[mm]\r\n", DevCfg.R.L[i].RollDevCfg.Kalibr.P1.Val);
		printf("  Kalib.P1.IVal= %.2f[%%]\r\n", 100.0 * (DevCfg.R.L[i].RollDevCfg.Kalibr.P1.InpVal / 65535));
	}

	for (i = 0; i < 2; i++) {
		printf("DamperCfg %u\r\n", i + 1);
		printf("  Enabled    = %u\r\n", DevCfg.R.M[i].DamperDevCfg.Enabled);
		printf("  AnInputNr  = %u\r\n", DevCfg.R.M[i].DamperDevCfg.AnInutNr + 1);
		printf("  DeadZone   = %.f[mm]\r\n", DevCfg.R.M[i].DamperDevCfg.DeadZone);
		// kalibracja wed³ug przesuniêcia
		printf("  Kalib.L0.Val = %.3f[mm]\r\n", DevCfg.R.M[i].DamperDevCfg.KalibrLn.P0.Val);
		printf("  Kalib.L0.IVal= %.2f[%%]\r\n", 100.0 * (DevCfg.R.M[i].DamperDevCfg.KalibrLn.P0.InpVal / 65536));
		printf("  Kalib.L1.Val = %.3f[mm]\r\n", DevCfg.R.M[i].DamperDevCfg.KalibrLn.P1.Val);
		printf("  Kalib.L1.IVal= %.2f[%%]\r\n", 100.0 * (DevCfg.R.M[i].DamperDevCfg.KalibrLn.P1.InpVal / 65536));
		// kalibracja wed³ug masy
		for (j = 0; j < AMOR_KALIBR_CNT; j++) {
			a = DevCfg.R.M[i].DamperDevCfg.KalibrTab[j].Val;
			if (a < 0)
				strcpy(buf, "OFF");
			else
				snprintf(buf, sizeof(buf), "%.3f[kg]", a);
			printf("  Kalib.P%u.Val = %s\r\n", j, buf);

			a = DevCfg.R.M[i].DamperDevCfg.KalibrTab[j].InpVal;
			if (a < 0)
				strcpy(buf, "OFF");
			else
				snprintf(buf, sizeof(buf), "%.2f[%%]", 100.0 * a / 65536);
			printf("  Kalib.P%u.IVal= %s\r\n", j, buf);
		}
	}

	printf("ConvergenceDev\r\n");
	printf("  Enabled    = %u\r\n", DevCfg.R.C.ConvergenceDevCfg.Enabled);
	printf("  AnInputNr  = %u\r\n", DevCfg.R.C.ConvergenceDevCfg.AnInutNr + 1);
	printf("  PressMode  = %u\r\n", DevCfg.R.C.ConvergenceDevCfg.PressMode);
	printf("  PressNajazdNr = %u\r\n", DevCfg.R.C.ConvergenceDevCfg.PressNajazdNr + 1);
	printf("  PressZjazdNr  = %u\r\n", DevCfg.R.C.ConvergenceDevCfg.PressZjazdNr + 1);
	printf("  DeadZone      = %.1f[mm]\r\n", DevCfg.R.C.ConvergenceDevCfg.DeadZone);
	printf("  Kalib.P0.Val  = %.1f[mm]\r\n", DevCfg.R.C.ConvergenceDevCfg.Kalibr.P0.Val);
	printf("  Kalib.L1.IVal = %.2f[%%]\r\n", 100.0 * (DevCfg.R.C.ConvergenceDevCfg.Kalibr.P0.InpVal / 65535));
	printf("  Kalib.P0.Val  = %.1f[mm]\r\n", DevCfg.R.C.ConvergenceDevCfg.Kalibr.P1.Val);
	printf("  Kalib.L1.IVal = %.2f[%%]\r\n", 100.0 * (DevCfg.R.C.ConvergenceDevCfg.Kalibr.P1.InpVal / 65535));

	printf("Binary_input_as_AC\r\n");
	for (i = 0; i < 8; i++) {
		printf("  Bin%u : AcOn=%u  %4u-%u\r\n", i + 1, DevCfg.R.B.BinAsAcCfg.Enab[i], DevCfg.R.B.BinAsAcCfg.RLow[i], DevCfg.R.B.BinAsAcCfg.RHigh[i]);
	}

}

