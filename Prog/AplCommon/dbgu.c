#ifndef NOFPUT

#include "dbgu.h"
#include <stdarg.h>
//#include <board.h>
//#include <main.h>
#include <string.h>
#include <stdio.h>



void SysTermWriteBuf(const char *buf, int size);

void syswritestr(const char *buf)
{
  SysTermWriteBuf(buf,strlen(buf));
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
  char buf[2];

  if ((pStream == stdout) || (pStream == stderr))
  {
    syswritestr(pStr);
    if (aad_n)
    {
      buf[0]='\n';
      buf[1]=0;
      syswritestr(buf);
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

