// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _errno and __doserrno. dos/mterrno.c
   (_MT build): the per-thread error values live in the _tiddata block. */
#include "mtdll.h"

// Address: 0x0017fbdf
// Status: matching
int *__cdecl _errno(void) {
    return &(_getptd()->_terrno);
}

// Address: 0x0017fbe8
// Status: matching
unsigned long *__cdecl __doserrno(void) {
    return &(_getptd()->_tdoserrno);
}
