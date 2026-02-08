#ifndef __CONFIG_MODULE__
#define __CONFIG_MODULE__

#include "gtypes.h"
#include "_ansi.h"

_BEGIN_STD_C

#define PRODUC2_SEC  __attribute__ ((section (".producer2")))
enum {
	ltCIEZAROWA = 0,   // linia z falownikami
	ltOSOBOWA = 1,     // linia bez falowników
	ltCIEZAROWA_MAHA = 2,
// linia bez falowników

};

#define TRUE_SIGN  0x4C

typedef struct {
	byte useDhcp;
	byte free[3];
	dword IP;
	dword Mask;
	dword GateWay;
} IpCfg2;

typedef union {
	struct {
		int ChannelNr;              // 0  numer kana³u pilota radiowego
		int FalownikType;           // 4  typ falownika
		float FalFreqSpeed1;        // 8  czêstotliwoœæ ustawina na falowniku dla 2.5[km/h]
		float FalFreqSpeed2;        // 12 czêstotliwoœæ ustawina na falowniku dla 5[km/h]
		byte HDLiniaType;           // 16  typ linii: 0-z Falownikami(linia ciê¿arowa), 1-bez falowników(linia osobowa)
		byte AwariaKey;             // 17  czy obs³ugiwaæ klawisz awaryjnego wy³¹czenia
		byte AwariaCzNajazdu;       // 18  czy wy³¹czaæ rolki od czujnika najazdu
		byte AwariaPcOut;           // 19  czy wy³aczaæ rolki od braku aktywnoœci PC'ta
		float FalFreqExitSupport;   // 20  czêstotliwoœæ falownika podczas wspomagania wyjazdu
		float AwarCzNajazduTime;    // 24  czas opó¿nienia wy³¹czenia awaryjnego po zjechaniu z rolek
		float AwarPcOutTime;        // 28  czas opó¿nienia wy³¹czenia awaryjnego po zaniku komnukacji z PC
		byte ZigBeeDumping;         // 32  t³umienie mocy nadajnika ZigBee
		byte ZigBeeChannel;         // 33  numer kana³u nadajnika ZigBee
		byte UsbReconnect;          // 34  Czy blokowaæ resetowanie USB
		byte UsbTickShow;           // 35
		float UsbReconnectTime;     // 36  czas opó¿nienia wy³¹czenia awaryjnego po zaniku komnukacji z PC
		byte Input50Hz;             // 40  Wejœcie I1 jako wejœcie 50Hz
		byte OffFalByModbus;		// 41  Wy³¹cz falowniki, gdy brak z nimi konfiguracji
		byte Free[2];
		float RelayDelayTime;       // 44  Czas zw³oki dla przekaŸników RM96
		IpCfg2 ipCfg;
	}__attribute__ ((packed)) R;
	struct {
		byte buf[0x300 - 4];
		word Space;
		word CRC;
	} R2;
} TDevCfg; // 0x300=768 bytes;

extern TDevCfg DevCfg;

extern bool InitDevCfgData();
extern bool WriteDevCfgData();
extern bool ClearDevCfgData();
extern bool WritePcDevCfgData();
extern long getNS_as_long();

_END_STD_C


#endif
