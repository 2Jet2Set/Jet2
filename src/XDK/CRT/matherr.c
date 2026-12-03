// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _matherr. fpw32/tran/matherr.c: the
   default math error handler, which does nothing and reports the error as not
   handled (so errno is set by the caller). */
#include "fold_matherr.h"
#include "math.h"

// Address: 0x0022F354
int _matherr_flag = 9876;

// Address: 0x00181033
// Status: matching
int __cdecl _matherr(struct _exception *except) {
    return 0;
}
