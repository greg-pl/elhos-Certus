#ifndef DBGU_H
#define DBGU_H

#include "_ansi.h"
#include "gtypes.h"
#include "stdio.h"
#include "SysCallBoot.h"

_BEGIN_STD_C

extern signed int fputs_uni(const char *pStr, FILE *pStream,bool aad_n);
extern void syswritestr(const char *buf);

#undef putchar
#undef getchar



_END_STD_C

#endif 

