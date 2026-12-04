// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* calloc. heap/calloc.c, WINHEAP build
   with the small-block heap code absent. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned int size_t;
#define NULL 0
#define _HEAP_MAXREQ 0xFFFFFFE0
#define __V6_HEAP 3
#define BYTES_PER_PARA 16
#define HEAP_ZERO_MEMORY 8
typedef void *HANDLE;
extern int __active_heap;
extern int _newmode;
HANDLE __stdcall GetProcessHeap(void);
void *__stdcall RtlAllocateHeap(HANDLE, unsigned long, unsigned long);
int __cdecl _callnewh(size_t);
#define _crtheap GetProcessHeap()
#define HeapAlloc RtlAllocateHeap

// Address: 0x00180d39
// Status: matching
void *__cdecl calloc(size_t num, size_t size) {
    size_t size_orig;
    void *pvReturn;

    size_orig = size = size * num;
    if (size == 0)
        size = 1;
    for (;;) {
        pvReturn = NULL;
        if (size <= _HEAP_MAXREQ) {
            if (__active_heap == __V6_HEAP) {
                if (size <= _HEAP_MAXREQ)
                    size = (size + BYTES_PER_PARA - 1) & ~(BYTES_PER_PARA - 1);
            }
            if (pvReturn == NULL)
                pvReturn = HeapAlloc(_crtheap, HEAP_ZERO_MEMORY, size);
        }
        if (pvReturn || _newmode == 0)
            return pvReturn;
        if (!_callnewh(size))
            return NULL;
    }
}
