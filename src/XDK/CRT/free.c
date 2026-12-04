// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* free. heap/free.c, WINHEAP build
   with the small-block heap code absent: the V6 heap path locks the heap and
   would look up the block, but here the lookup is gone and only the lock
   scaffolding and the pHeader test remain. */
#define NULL 0
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define __V6_HEAP 3
typedef void *HANDLE;
extern int __active_heap;
HANDLE __stdcall GetProcessHeap(void);
int __stdcall HeapFree(HANDLE, unsigned long, void *);
void __cdecl _lock(int);
void __cdecl _unlock(int);
#define _HEAP_LOCK 4
#define _mlock _lock
#define _munlock _unlock
#define _crtheap GetProcessHeap()

// Address: 0x0017c965
// Status: matching
void __cdecl free(void *pblock) {
    void *pHeader;

    if (pblock == NULL)
        return;
    if (__active_heap == __V6_HEAP) {
        _mlock(_HEAP_LOCK);
        __try {
            pHeader = NULL;
        } __finally {
            _munlock(_HEAP_LOCK);
        }
        if (pHeader != NULL)
            return;
    }
    HeapFree(_crtheap, 0, pblock);
}
