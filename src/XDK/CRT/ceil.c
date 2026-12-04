// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* ceil. fpw32/tran/ceil.c (_XBOX
   build). The transcendental control word newcw is rounding-up on top of the
   internal control word ICW. */
#include "fold_ceil.h"
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned int uintptr_t;
#define ICW 0x133f
#define IMCW 0xffff
#define IMCW_RC 0x0c00
#define IRC_UP 0x0800
#define IEM_INEXACT 0x0020
#define D_EXP(x) ((unsigned short *)&(x) + 3)
#define IS_D_SPECIAL(x) ((*D_EXP(x) & 0x7ff0) == 0x7ff0)
#define T_PINF 1
#define T_NINF 2
#define T_QNAN 3
#define T_SNAN 4
#define FP_I 0x08
#define FP_P 0x10
#define OP_CEIL 0x0c
#define _s2qnan(x) ((x) + 1.0)
#define _rstorfp(cw) _ctrlfp(cw, IMCW)
#define RETURN(fpcw, result) return _rstorfp(fpcw), (result)
#define RETURN_INEXACT1(op, arg1, res, cw)    \
    if (cw & IEM_INEXACT) {                   \
        _rstorfp(cw);                         \
        return res;                           \
    } else {                                  \
        return _except1(FP_P, op, arg1, res, cw); \
    }

uintptr_t __cdecl _ctrlfp(uintptr_t, uintptr_t);
int __cdecl _sptype(double);
double __cdecl _frnd(double);
double __cdecl _except1(int, int, double, double, uintptr_t);
double __cdecl _handle_qnan1(unsigned int, double, uintptr_t);

static uintptr_t newcw = (ICW & ~IMCW_RC) | (IRC_UP & IMCW_RC);

// Address: 0x0017c54f
// Status: matching
double __cdecl ceil(double x) {
    uintptr_t savedcw;
    double result;

    /* save user fp control word */
    savedcw = _ctrlfp(newcw, IMCW); /* round up */

    /* check for infinity or NAN */
    if (IS_D_SPECIAL(x)) {
        switch (_sptype(x)) {
        case T_PINF:
        case T_NINF:
            RETURN(savedcw, x);
        case T_QNAN:
            return _handle_qnan1(OP_CEIL, x, savedcw);
        default: // T_SNAN
            return _except1(FP_I, OP_CEIL, x, _s2qnan(x), savedcw);
        }
    }

    result = _frnd(x); /* round according to the current rounding mode */
    if (result == x) {
        RETURN(savedcw, result);
    } else {
        RETURN_INEXACT1(OP_CEIL, x, result, savedcw);
    }
}
