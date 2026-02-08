#include "_ansi.h"
#include "stdio.h"
#include "string.h"

#include "reent.h"
#include "gtypes.h"
#include "SysCallBoot.h"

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

#define ALLIGN_4(w)  if (w & 0x03) {w = (w & 0xfffffffc) +4;}

THeapInfo heap;

extern "C" void sys_setheapend(dword h_end)
{
  heap.end = h_end;
}


//przydzielanie pamiêci z góry w dó³
//

extern "C" void *malloc_nm(word size, const char *name) {
	extern byte _heap; /* Defined by the linker */
	extern byte _heap_end; /* Defined by the linker */

	size += sizeof(THeapHeader);

	if (heap.ptr == 0) {
		heap.ptr = (dword) &_heap_end - 4 - sizeof(THeapHeader);
		ALLIGN_4(heap.ptr);
		heap.start = heap.ptr;
		heap.end = (dword) &_heap;
		ALLIGN_4(heap.end);
	}

	ALLIGN_4(size);

	if (heap.ptr - size > heap.end) {
		// rozmiar wpisywany jest do aktualnego rekordu informacyjnego
		((THeapHeader*) (heap.ptr))->size = size;

		heap.ptr -= size;

		// nazwa wpisywana jest do nastêpnego rekordu informacyjnego
		THeapHeader *header = (THeapHeader*) heap.ptr;
		strncpy(header->name, name, sizeof(header->name));
		header->name[sizeof(header->name) - 1] = 0;

		heap.cnt++;
		return ((void *) (heap.ptr + sizeof(THeapHeader)));
	} else
		return (NULL);
}

extern "C" const THeapInfo *get_heap_info()
{
  return &heap;
}



void *_sbrk_r _PARAMS ((struct _reent *r, ptrdiff_t incr)) {
	return malloc_nm(incr,"sbrk");
}

int _close_r _PARAMS ((struct _reent *, int))
{
	return (-1);
}

_off_t _lseek_r _PARAMS ((struct _reent *, int, _off_t, int))
{
	return (0);
}

_ssize_t _write_r _PARAMS((struct _reent *, int, const void *, size_t))
{
	return (0);
}

_ssize_t _read_r _PARAMS((struct _reent *, int, void *, size_t))
{
	return (0);
}

int _fstat_r _PARAMS((struct _reent *, int, struct stat *))
{
	return (-1);
}

//int _EXFUN(isatty, (int __fildes ))
int isatty(int __fildes) {
	return 0;
}

void abort(void) {
	while (1) {

	}
}

//--------------------------------------------------------------------
// zminimalizowanie kodu w przypadku C++
// why ->  http://www.embedded.com/columns/technicalinsights/201001729
//--------------------------------------------------------------------

extern "C" void *malloc(size_t incr) {
	return malloc_nm(incr, "_malloc");
}

extern "C" void free(void *) {

}
void *operator new(size_t size) throw () {
	return malloc_nm(size, "_new");
}

void operator delete(void *p) throw () {
	free(p);
}

extern "C" int __aeabi_atexit(void *object, void(*destructor)(void *), void *dso_handle) {
	return (0);
}

