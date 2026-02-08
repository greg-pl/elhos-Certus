#ifndef NOFPUT

#include "dbgu.h"
#include <stdarg.h>
//#include <board.h>
//#include <main.h>
#include <string.h>
#include <stdio.h>


void term_writestr(const char *buf);

void syswritestr(const char *buf)
{
  term_writestr(buf);
}


signed int fputc(signed int c, FILE *pStream)
{
  char buf[2];

  if ((pStream == stdout) || (pStream == stderr))
  {
    buf[0]=c;
    buf[1]=0;
    syswritestr(buf);
    return(c);
  }
  return EOF;
}

signed int fputs_uni(const char *pStr, FILE *pStream,bool aad_n)
{
  if ((pStream == stdout) || (pStream == stderr))
  {
    syswritestr(pStr);
    if (aad_n)
    {
      syswritestr("\n");
    }
  }
  return(strlen(pStr));
}

signed int fputs(const char *pStr, FILE *pStream)
{
  return(fputs_uni(pStr,pStream,true));
}

signed int putchar(signed int c)
{
  return fputc(c, stdout);
}




#endif

