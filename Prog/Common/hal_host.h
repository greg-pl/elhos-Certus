#ifndef __HAL_HOST__
#define __HAL_HOST__

#include "_ansi.h"
#include "gtypes.h"

_BEGIN_STD_C

extern bool GlBusPowerState;

void InitHAL(void);
void GetPLSInfo(const Pin **ptr, int *cnt);

void TurnBusPower(bool state);
bool GetBusPower(void);
bool GetBusPowerKey(void);
void setPin(int nr, bool q);
void setBuzzer(int v);
const Pin *GetLampsPin(void);
const Pin *getSynch50Pin();
word ReadInputsHDW2_5();
byte ReadJumpers();


_END_STD_C


#endif
