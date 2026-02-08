#include "stdio.h"

#include "gtypes.h"
#include "noinit.h"

#include "pio.h"
#include "board.h"
#include "StrUtils.h"
#include "SysCfg.h"
#include "main.h"
#include "hal_host.h"

const Pin pins2LED[] = {
		PIN2_LEDS
};

const Pin pins5LED[] = {
		PIN5_LEDS
};
const Pin pin5TEST[] = {
		PIN5_TEST
};

const Pin pins2SYSTEM[] = {
		PIN2_SYSTEM
};

const Pin pins5SYSTEM[] = {
		PIN5_SYSTEM };


#ifdef HOST

const Pin pins2INP[] = {
		PIN2_INPS
};

const Pin pins2LAMPS[] = {
		PIN2_LMPS
};

const Pin pins2JMPS[] = {
		PIN2_JPS
};

const Pin pins2PLS[] = {
		PIN2_PLS
};


const Pin pins5INP[] = {
		PIN5_INPS
};

const Pin pins5PLS[] = {
		PIN5_PLS
};
const Pin pins9PLS[] = {
		PIN9_PLS
};

const Pin pin6Ext[] = {
		PIN6_EXT_PINS
};


const Pin pins5LAMPS[] = {
		PIN5_LMPS
};

#endif


#ifdef ETHERNET
const Pin *pinETH;
const Pin *pinPHY;

//V5
const Pin pin5ETH[] = {PINS5_ETH};
const Pin pin5PHY[] = {PINS5_PHY};
//V6
const Pin pin6ETH[] = {PINS6_ETH};
const Pin pin6PHY[] = {PINS6_PHY};

#endif


const Pin *pinsLeds;
const Pin *pinsTest;
const Pin *SystemPin;

void InitHAL(void) {
	if (NIR.HdwVer >= HDW5) {

#ifdef HOST
		if (NIR.HdwVer == HDW5){ //ok
			PIO_Configure(pins5INP, PIO_LISTSIZE(pins5INP));
		}
		if (NIR.HdwVer == HDW6) {
			PIO_Configure(pin6Ext, PIO_LISTSIZE(pin6Ext));
		}

		if (NIR.HdwVer == HDW5 || NIR.HdwVer == HDW6) {
			PIO_Configure(pins5LAMPS, PIO_LISTSIZE(pins5LAMPS));
			PIO_Configure(pins5PLS, PIO_LISTSIZE(pins5PLS));
		}
		if (NIR.HdwVer == HDW9) {
			PIO_Configure(pins9PLS, PIO_LISTSIZE(pins9PLS));
		}

#endif
		SystemPin = pins5SYSTEM;
		PIO_Configure(SystemPin, PIO_LISTSIZE(pins5SYSTEM));  //1 pin

		PIO_Configure(pin5TEST, PIO_LISTSIZE(pin5TEST));
		pinsTest = pin5TEST;

		PIO_Configure(pins5LED, PIO_LISTSIZE(pins5LED));
		pinsLeds = pins5LED;
#ifdef ETHERNET
		if (NIR.HdwVer==HDW5)
		{
			PIO_Configure(pin5ETH,PIO_LISTSIZE(pin5ETH));
			PIO_Configure(pin5PHY,PIO_LISTSIZE(pin5PHY));
			pinETH = pin5ETH;
			pinPHY = pin5PHY;
		}
		else if (NIR.HdwVer==HDW6 || NIR.HdwVer==HDW9)
		{
			PIO_Configure(pin6ETH,PIO_LISTSIZE(pin6ETH));
			PIO_Configure(pin6PHY,PIO_LISTSIZE(pin6PHY));
			pinETH = pin6ETH;
			pinPHY = pin6PHY;
		}
#endif
	} else {
		//PIO_Configure(pinTEST_V2,PIO_LISTSIZE(pinTEST_V2));
		//pinsTest = pinTEST_V2;
		pinsLeds = pins2LED;
		PIO_Configure(pinsLeds, PIO_LISTSIZE(pins2LED));  //1 pin
		SystemPin = pins2SYSTEM;
		PIO_Configure(SystemPin, PIO_LISTSIZE(pins2SYSTEM));  //7 pinów

#ifdef HOST
		PIO_Configure(pins2INP, PIO_LISTSIZE(pins2INP));
		PIO_Configure(pins2LAMPS, PIO_LISTSIZE(pins2LAMPS));
		PIO_Configure(pins2JMPS, PIO_LISTSIZE(pins2JMPS));

		PIO_Configure(pins2PLS, PIO_LISTSIZE(pins2PLS));
#endif
	}
}
#ifdef HOST

byte ReadJumpers() {
	byte m = 0;

	if (NIR.HdwVer == HDW2) {
		if (PIO_Get(&pins2JMPS[0]) == 0)
			m |= 0x01;
		if (PIO_Get(&pins2JMPS[1]) == 0)
			m |= 0x02;
		if (PIO_Get(&pins2JMPS[2]) == 0)
			m |= 0x04;
		if (PIO_Get(&pins2JMPS[3]) == 0)
			m |= 0x08;
		return (m);
	} else
		return 0;
}


void GetPLSInfo(const Pin **ptr, int *cnt) {
	if (NIR.HdwVer == HDW5 || NIR.HdwVer == HDW6) {
		*ptr = pins5PLS;
		*cnt = PIO_LISTSIZE(pins5PLS);
	} else if (NIR.HdwVer == HDW9) {
		*ptr = pins9PLS;
		*cnt = PIO_LISTSIZE(pins9PLS);
	} else {
		*ptr = pins2PLS;
		*cnt = PIO_LISTSIZE(pins2PLS);
	}
}



bool GlBusPowerState;

void TurnBusPower(bool state) {
	GlBusPowerState = state;
	if (NIR.HdwVer == HDW2) {
		if (state) {
			PIO_Out(&pins2SYSTEM[pinOFF_VX], true);
			PIO_Out(&pins2SYSTEM[pinON_VX], false);
			PIO_Out(&pins2SYSTEM[pinON_VX], true);
		} else {
			PIO_Out(&pins2SYSTEM[pinON_VX], true);
			PIO_Out(&pins2SYSTEM[pinOFF_VX], false);
			PIO_Out(&pins2SYSTEM[pinOFF_VX], true);
		}
	}
}

bool GetBusPower() {
	if (NIR.HdwVer == HDW2) {
		return (PIO_Get(&pins2SYSTEM[pinST_VX]));
	} else
		return true;
}

bool GetBusPowerKey() {
	if (NIR.HdwVer == HDW2) {
		return ((PIO_Get(&pins2SYSTEM[pinKEY1]) == 0));
	} else
		return false;
}

void setPin(int nr, bool q) {
	const Pin *pin;
	if (NIR.HdwVer == HDW5) //ok
			{
		if ((nr >= 0) & (nr < 3)) {
			pin = &pin5TEST[nr];
			PIO_Out(pin, q);
		}
	}
}

void setBuzzer(int v) {
	switch (v) {
	case 0:
		PIO_Clear(&SystemPin[pinBUZZER]);
		break;
	case 1:
		PIO_Set(&SystemPin[pinBUZZER]);
		break;
	case 2:
		PIO_Cpl(&SystemPin[pinBUZZER]);
		break;
	}
}

const Pin *GetLampsPin() {
	if (NIR.HdwVer == HDW5 || NIR.HdwVer == HDW6)
		return (pins5LAMPS);
	else if (NIR.HdwVer == HDW9)
		return (NULL);
	else
		return (pins2LAMPS);
}

word ReadInputsHDW2_5() {
	word m = 0, mm;
	int i, n;
	const Pin *pin;

	if (NIR.HdwVer == HDW5) //ok
			{
		pin = pins5INP;
		n = PIO_LISTSIZE(pins5INP);
	} else {
		pin = pins2INP;
		n = PIO_LISTSIZE(pins2INP);
	}

	mm = 0x01;
	for (i = 0; i < n; i++) {
		if (PIO_Get(&pin[i]) == 0)
			m |= mm;
		mm <<= 1;
	}
	return (m);
}

#define INPUT_50HZ_PIN_NR     0

const Pin *getSynch50Pin() {
	switch (NIR.HdwVer) {
	case HDW6:
		return (&pin6Ext[H6_SYNCH_PIN]);
	case HDW5:
		return (&pins5INP[INPUT_50HZ_PIN_NR]);
	case HDW9:
		return NULL;
	default:
		return (&pins2INP[INPUT_50HZ_PIN_NR]);
	}
}


#endif
