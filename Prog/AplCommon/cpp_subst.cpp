#include "_ansi.h"
#include "stdio.h"
#include "reent.h"
#include "gtypes.h"
#include "SysCall.h"
#include "noinit.h"


//--------------------------------------------------------------------
_BEGIN_STD_C

/*
void abort(void);
void _sbrk_r(void);
void _lseek_r(void);
void _write_r(void);
void _read_r(void);
void _close_r(void);
void _fstat_r(void);
*/
int isatty(int __fildes);
_END_STD_C




void *_sbrk_r _PARAMS ((struct _reent *r, ptrdiff_t incr))
{
  return malloc_nm(incr,"__sbrk");
}


int _close_r _PARAMS ((struct _reent *, int))
{
  return (-1);
}



_off_t _lseek_r _PARAMS ((struct _reent *, int, _off_t, int))
{
  return (0);
}

_ssize_t _write_r _PARAMS ((struct _reent *, int, const void *, size_t))
{
  return (0);
}

_ssize_t _read_r _PARAMS ((struct _reent *, int, void *, size_t))
{
  return (0);
}


int _fstat_r _PARAMS ((struct _reent *, int, struct stat *))
{
  return (-1);
}

//int _EXFUN(isatty, (int __fildes ))
int isatty(int __fildes)
{
  return 0;
}

void abort(void)
{
  while(1)
  {

  }
}

//--------------------------------------------------------------------
// zminimalizowanie kodu w przypadku C++
// why ->  http://www.embedded.com/columns/technicalinsights/201001729
//--------------------------------------------------------------------

extern "C" void *malloc(size_t incr)
{
  return malloc_nm(incr,"__malloc");
}

extern "C" void free(void *)
{


}
void *operator new (size_t size) throw()
{
  return malloc_nm(size,"__new");
}

void operator delete(void *p) throw()
{
  free(p);
}

extern "C" int __aeabi_atexit(void *object, void (*destructor)(void *), void *dso_handle)
{
   return(0);
}

