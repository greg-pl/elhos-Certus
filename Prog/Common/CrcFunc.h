#ifndef __CRCFUNC_MODULE__
#define __CRCFUNC_MODULE__

#include "gtypes.h"

class TCrc{
public:
  static void Set(byte *p, int cnt);
  static word Bild(const byte *p, int cnt);
  static word Proceed(word Crc, byte inp);
  static bool Check(const byte *p, int cnt);
};  


#endif
