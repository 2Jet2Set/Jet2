// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _setdefaultprecision: reset the floating point precision to 53 bits. A call of
   _controlfp from the fpw32 floating point support. */
#include "fold_setprec.h"
#define _MCW_PC 0x00030000
#define _PC_53 0x00010000
unsigned int __cdecl _controlfp(unsigned int newctrl, unsigned int mask);

// Address: 0x0017db1e
// Status: matching
void __cdecl _setdefaultprecision(void) {
    _controlfp(_PC_53, _MCW_PC);
}
