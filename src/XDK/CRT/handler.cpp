// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _callnewh: only the old-style new handler path is present in this XBE
   (there is no ANSI handler; _set_new_handler and _query_new_handler are unused and
   dropped by /OPT:REF). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned int size_t;
#define NULL 0
typedef int(__cdecl *_PNH)(size_t);
extern "C" _PNH _pnhHeap;
#define _HEAP_LOCK 4
extern "C" void __cdecl _lock(int);
extern "C" void __cdecl _unlock(int);
#define _mlock _lock
#define _munlock _unlock

// Not in the image: unused, dropped by /OPT:REF (in libcmt's handler.obj).
_PNH __cdecl _set_new_handler(_PNH pnh) {
    _PNH pnhOld;

    _mlock(_HEAP_LOCK);
    pnhOld = _pnhHeap;
    _pnhHeap = pnh;
    _munlock(_HEAP_LOCK);
    return pnhOld;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's handler.obj).
_PNH __cdecl _query_new_handler(void) {
    return _pnhHeap;
}

// Address: 0x0017f1bc
// Status: matching
extern "C" int __cdecl _callnewh(size_t size) {
    {
        _PNH pnh = _pnhHeap;
        if ((pnh == NULL) || ((*pnh)(size) == 0))
            return 0;
    }
    return 1;
}

// Address: 0x00265200
_PNH _pnhHeap;
