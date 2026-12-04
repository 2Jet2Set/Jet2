// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _statfp, _clrfp, _ctrlfp and _set_statfp. fpw32/tran/i386/fpctrl.c. */
#include "fold_fpctrl.h"
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define ISW_INVALID 0x0001
#define ISW_DENORMAL 0x0002
#define ISW_ZERODIVIDE 0x0004
#define ISW_OVERFLOW 0x0008
#define ISW_UNDERFLOW 0x0010
#define ISW_INEXACT 0x0020

// Address: 0x0017f01f
// Status: matching
unsigned int _statfp(void) {
    short status;

    _asm {
        fstsw status
    }
    return status;
}

// Address: 0x0017f02c
// Status: matching
unsigned int _clrfp(void) {
    short status;

    _asm {
        fnstsw status
        fnclex
    }
    return status;
}

// Address: 0x0017f03a
// Status: matching
unsigned int _ctrlfp(unsigned int newctrl, unsigned int _mask) {
    short oldCw;
    short newCw;

    _asm {
        fstcw oldCw
    }
    newCw = (short)((newctrl & _mask) | (oldCw & ~_mask));
    _asm {
        fldcw newCw
    }
    return oldCw;
}

static unsigned long over[3] = {0x0, 0x80000000, 0x4410};
static unsigned long under[3] = {0x1, 0x80000000, 0x3000};

// Address: 0x0017f05e
// Status: matching
void _set_statfp(unsigned int sw) {
    int itmp;
    double tmp;

    if (sw & ISW_INVALID) {
        _asm {
            fld tbyte ptr over
            fistp itmp
            fwait
        }
    }
    if (sw & ISW_OVERFLOW) {
        _asm {
            fstsw ax
            fld tbyte ptr over
            fstp tmp
            fwait
            fstsw ax
        }
    }
    if (sw & ISW_UNDERFLOW) {
        _asm {
            fld tbyte ptr under
            fstp tmp
            fwait
        }
    }
    if (sw & ISW_ZERODIVIDE) {
        _asm {
            fldz
            fld1
            fdivrp st(1), st
            fstp st(0)
            fwait
        }
    }
    if (sw & ISW_INEXACT) {
        _asm {
            fldpi
            fstp tmp
            fwait
        }
    }
}
