// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _heap_alloc, _nh_malloc and malloc. heap/malloc.c (WINHEAP build, small-block heap code absent in this XBE).
   malloc is _nh_malloc with the _newmode flag. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned int size_t;
#define NULL 0
#define _HEAP_MAXREQ 0xFFFFFFE0
#define __SYSTEM_HEAP 1
#define BYTES_PER_PARA 16
typedef void *HANDLE;
typedef struct _pnh_unused _PNH_unused;
extern int __active_heap;
extern int _newmode;
HANDLE __stdcall GetProcessHeap(void);
void *__stdcall RtlAllocateHeap(HANDLE, unsigned long, unsigned long);
#define _crtheap GetProcessHeap()
#define HeapAlloc RtlAllocateHeap
int __cdecl _callnewh(size_t);

// Address: 0x0017c900
// Status: matching
void *__cdecl _heap_alloc(size_t size) {
    if (size == 0)
        size = 1;
    if (__active_heap != __SYSTEM_HEAP)
        size = (size + BYTES_PER_PARA - 1) & ~(BYTES_PER_PARA - 1);
    return HeapAlloc(_crtheap, 0, size);
}

// Address: 0x0017c927
// Status: matching
void *__cdecl _nh_malloc(size_t size, int nhFlag) {
    void *pvReturn;

    if (size > _HEAP_MAXREQ)
        return NULL;
    for (;;) {
        if (size <= _HEAP_MAXREQ)
            pvReturn = _heap_alloc(size);
        else
            pvReturn = NULL;
        if (pvReturn || nhFlag == 0)
            return pvReturn;
        if (!_callnewh(size))
            return NULL;
    }
}

// Address: 0x0017c953
// Status: matching
void *__cdecl malloc(size_t size) {
    return _nh_malloc(size, _newmode);
}



extern int __active_heap;
