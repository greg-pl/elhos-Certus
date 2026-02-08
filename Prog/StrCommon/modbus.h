#ifndef __MODBUS_BOARD__
#define __MODBUS_BOARD__

#include "_ansi.h"
#include "noinit.h"

#define  MODBUS_NR      1

class TModbus {
private:
	enum {
		RX_BUF_SIZE = 0x100,
		TX_BUF_SIZE = 0x100
	};
	int RecTime;
	int SndCnt, SndPtr, RecCnt, RecPtr;
	byte SndBuf[TX_BUF_SIZE];
	byte RecBuf[RX_BUF_SIZE];

	void IrqRXChar(void);
	void IrqTXChar(void);
	void StartSend(void);
	void Proceed(void);
public:
	TModbus();
	void Init(dword mode, dword baudrate, dword mck);
	void Tick();
	void ISR(void);
};

#endif
