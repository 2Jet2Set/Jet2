// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* realloc. heap/realloc.c, WINHEAP
   build with the small-block heap lookup absent (see free.c). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned int size_t;
#define NULL 0
#define _HEAP_MAXREQ 0xFFFFFFE0
#define __V6_HEAP 3
#define BYTES_PER_PARA 16
typedef void *HANDLE;
extern int __active_heap;
extern int _newmode;
HANDLE __stdcall GetProcessHeap(void);
void *__stdcall RtlReAllocateHeap(HANDLE, unsigned long, void *, unsigned long);
void __cdecl _lock(int);
void __cdecl _unlock(int);
void *__cdecl malloc(size_t);
void __cdecl free(void *);
int __cdecl _callnewh(size_t);
#define _HEAP_LOCK 4
#define _mlock _lock
#define _munlock _unlock
#define _crtheap GetProcessHeap()
#define HeapReAlloc RtlReAllocateHeap

// Address: 0x0017e64c
// Status: matching
void *__cdecl realloc(void *pBlock, size_t newsize) {
    void *pvReturn;
    void *pHeader;

    if (pBlock == NULL)
        return malloc(newsize);
    if (newsize == 0) {
        free(pBlock);
        return NULL;
    }
    if (__active_heap == __V6_HEAP) {
        for (;;) {
            pvReturn = NULL;
            if (newsize <= _HEAP_MAXREQ) {
                _mlock(_HEAP_LOCK);
                __try {
                    pHeader = NULL;
                } __finally {
                    _munlock(_HEAP_LOCK);
                }
                if (pHeader == NULL) {
                    if (newsize == 0)
                        newsize = 1;
                    newsize = (newsize + BYTES_PER_PARA - 1) & ~(BYTES_PER_PARA - 1);
                    pvReturn = HeapReAlloc(_crtheap, 0, pBlock, newsize);
                }
            }
            if (pvReturn || _newmode == 0)
                return pvReturn;
            if (!_callnewh(newsize))
                return NULL;
        }
    }
    for (;;) {
        pvReturn = NULL;
        if (newsize <= _HEAP_MAXREQ) {
            if (newsize == 0)
                newsize = 1;
            pvReturn = HeapReAlloc(_crtheap, 0, pBlock, newsize);
        }
        if (pvReturn || _newmode == 0)
            return pvReturn;
        if (!_callnewh(newsize))
            return NULL;
    }
}
