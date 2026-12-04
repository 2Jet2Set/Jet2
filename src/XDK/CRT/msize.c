// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _msize. heap/msize.c, WINHEAP build
   with the small-block heap lookup absent (see free.c). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned int size_t;
#define NULL 0
#define __V6_HEAP 3
typedef void *HANDLE;
extern int __active_heap;
HANDLE __stdcall GetProcessHeap(void);
unsigned long __stdcall RtlSizeHeap(HANDLE, unsigned long, void *);
void __cdecl _lock(int);
void __cdecl _unlock(int);
#define _HEAP_LOCK 4
#define _mlock _lock
#define _munlock _unlock
#define _crtheap GetProcessHeap()
#define HeapSize RtlSizeHeap

// Address: 0x0017e807
// retval is uninitialized when the V6 path finds a header (original defect: the lookup is
// absent here, so the path is dead; compiled as in the original).
// Status: matching
size_t __cdecl _msize(void *pblock) {
    size_t retval;
    void *pHeader;

    if (__active_heap == __V6_HEAP) {
        _mlock(_HEAP_LOCK);
        __try {
            pHeader = NULL;
        } __finally {
            _munlock(_HEAP_LOCK);
        }
        if (pHeader != NULL)
            goto done;
    }
    retval = (size_t)HeapSize(_crtheap, 0, pblock);
done:
    return retval;
}
