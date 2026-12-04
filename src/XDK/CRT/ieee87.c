// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _abstract_cw, _hw_cw, _control87 and _controlfp. fpw32/tran/i386/ieee87.c. The two static conversion helpers take their
   argument in ebx, as the compiler chose for this object. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define IEM_INVALID 0x0001
#define IEM_DENORMAL 0x0002
#define IEM_ZERODIVIDE 0x0004
#define IEM_OVERFLOW 0x0008
#define IEM_UNDERFLOW 0x0010
#define IEM_INEXACT 0x0020
#define IMCW_RC 0x0C00
#define IRC_NEAR 0x0000
#define IRC_DOWN 0x0400
#define IRC_UP 0x0800
#define IRC_CHOP 0x0C00
#define IMCW_PC 0x0300
#define IPC_64 0x0300
#define IPC_53 0x0200
#define IPC_24 0x0000
#define IMCW_IC 0x1000
#define IIC_AFFINE 0x1000
#define _EM_INEXACT 0x00000001
#define _EM_UNDERFLOW 0x00000002
#define _EM_OVERFLOW 0x00000004
#define _EM_ZERODIVIDE 0x00000008
#define _EM_INVALID 0x00000010
#define _EM_DENORMAL 0x00080000
#define _MCW_RC 0x00000300
#define _RC_NEAR 0x00000000
#define _RC_DOWN 0x00000100
#define _RC_UP 0x00000200
#define _RC_CHOP 0x00000300
#define _MCW_PC 0x00030000
#define _PC_64 0x00000000
#define _PC_53 0x00010000
#define _PC_24 0x00020000
#define _MCW_IC 0x00040000
#define _IC_AFFINE 0x00040000

#define ISW_INVALID 0x0001
#define ISW_DENORMAL 0x0002
#define ISW_ZERODIVIDE 0x0004
#define ISW_OVERFLOW 0x0008
#define ISW_UNDERFLOW 0x0010
#define ISW_INEXACT 0x0020
#define _SW_INEXACT 0x00000001
#define _SW_UNDERFLOW 0x00000002
#define _SW_OVERFLOW 0x00000004
#define _SW_ZERODIVIDE 0x00000008
#define _SW_INVALID 0x00000010
#define _SW_DENORMAL 0x00080000
#define CONTEXT_FLOATING_POINT 0x00010008
#define TAG_ALL_EMPTY ((unsigned int) 0xffff);
#include "mtdll.h"
typedef struct { unsigned long ControlWord, StatusWord, TagWord; } FLOATING_SAVE_AREA;
typedef struct { unsigned long ContextFlags; FLOATING_SAVE_AREA FloatSave; } CONTEXT;
typedef struct { void *ExceptionRecord; CONTEXT *ContextRecord; } EXCEPTION_POINTERS, *PEXCEPTION_POINTERS;
#define _pxcptinfoptrs (_getptd()->_tpxcptinfoptrs)
extern void __cdecl _setdefaultprecision(void);

static unsigned int _abstract_sw(unsigned short sw);
static unsigned int _abstract_cw(unsigned short cw);
static unsigned short _hw_cw(unsigned int abstr);

// Not in the image: unused, dropped by /OPT:REF (in libcmt's ieee87.obj).
void _fpreset()
{
    PEXCEPTION_POINTERS excptrs = (PEXCEPTION_POINTERS) _pxcptinfoptrs;

    _asm {
        fninit
    }
    _setdefaultprecision();     // reset precision, usually down to 53 bits
    if (excptrs &&
        excptrs->ContextRecord->ContextFlags & CONTEXT_FLOATING_POINT) {
        // _fpreset has been invoked by a signal handler which in turn
        // has been invoked by the CRT filter routine. In this case
        // the saved fp context should be cleared, so that the change take
        // effect on continuation.

        FLOATING_SAVE_AREA *pFloatSave = &excptrs->ContextRecord->FloatSave;
        pFloatSave->StatusWord = 0;
        pFloatSave->TagWord = TAG_ALL_EMPTY;
    }
}

// Address: 0x00180b84
// Status: matching
static unsigned int _abstract_cw(unsigned short cw) {
    unsigned int abstr = 0;

    if (cw & IEM_INVALID)
        abstr |= _EM_INVALID;
    if (cw & IEM_ZERODIVIDE)
        abstr |= _EM_ZERODIVIDE;
    if (cw & IEM_OVERFLOW)
        abstr |= _EM_OVERFLOW;
    if (cw & IEM_UNDERFLOW)
        abstr |= _EM_UNDERFLOW;
    if (cw & IEM_INEXACT)
        abstr |= _EM_INEXACT;
    if (cw & IEM_DENORMAL)
        abstr |= _EM_DENORMAL;
    switch (cw & IMCW_RC) {
    case IRC_NEAR:
        abstr |= _RC_NEAR;
        break;
    case IRC_UP:
        abstr |= _RC_UP;
        break;
    case IRC_DOWN:
        abstr |= _RC_DOWN;
        break;
    case IRC_CHOP:
        abstr |= _RC_CHOP;
        break;
    }
    switch (cw & IMCW_PC) {
    case IPC_64:
        abstr |= _PC_64;
        break;
    case IPC_53:
        abstr |= _PC_53;
        break;
    case IPC_24:
        abstr |= _PC_24;
        break;
    }
    if (cw & IMCW_IC) {
        abstr |= _IC_AFFINE;
    }
    return abstr;
}

// Address: 0x00180c16
// Status: matching
static unsigned short _hw_cw(unsigned int abstr) {
    unsigned short cw = 0;

    if (abstr & _EM_INVALID)
        cw |= IEM_INVALID;
    if (abstr & _EM_ZERODIVIDE)
        cw |= IEM_ZERODIVIDE;
    if (abstr & _EM_OVERFLOW)
        cw |= IEM_OVERFLOW;
    if (abstr & _EM_UNDERFLOW)
        cw |= IEM_UNDERFLOW;
    if (abstr & _EM_INEXACT)
        cw |= IEM_INEXACT;
    if (abstr & _EM_DENORMAL)
        cw |= IEM_DENORMAL;
    switch (abstr & _MCW_RC) {
    case _RC_NEAR:
        cw |= IRC_NEAR;
        break;
    case _RC_UP:
        cw |= IRC_UP;
        break;
    case _RC_DOWN:
        cw |= IRC_DOWN;
        break;
    case _RC_CHOP:
        cw |= IRC_CHOP;
        break;
    }
    switch (abstr & _MCW_PC) {
    case _PC_64:
        cw |= IPC_64;
        break;
    case _PC_53:
        cw |= IPC_53;
        break;
    case _PC_24:
        cw |= IPC_24;
        break;
    }
    if (abstr & _MCW_IC) {
        cw |= IIC_AFFINE;
    }
    return cw;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's ieee87.obj).
static unsigned int _abstract_sw(unsigned short sw) {
    unsigned int abstr = 0;

    if (sw & ISW_INVALID)
        abstr |= _SW_INVALID;
    if (sw & ISW_ZERODIVIDE)
        abstr |= _SW_ZERODIVIDE;
    if (sw & ISW_OVERFLOW)
        abstr |= _SW_OVERFLOW;
    if (sw & ISW_UNDERFLOW)
        abstr |= _SW_UNDERFLOW;
    if (sw & ISW_INEXACT)
        abstr |= _SW_INEXACT;
    if (sw & ISW_DENORMAL)
        abstr |= _SW_DENORMAL;

    return abstr;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's ieee87.obj).
unsigned int _statusfp()
{
    short status;

    _asm {
        fstsw status
    }
    return _abstract_sw(status);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's ieee87.obj).
unsigned int _clearfp()
{
    short status;

    _asm {
        fnstsw status
        fnclex
    }

    return _abstract_sw(status);
}

// Address: 0x00180ca4
// Status: matching
unsigned int _control87(unsigned int newctrl, unsigned int mask) {
    short oldCw;
    short newCw;
    unsigned int oldabs;
    unsigned int newabs;

    _asm {
        fstcw oldCw
    }
    oldabs = _abstract_cw(oldCw);
    newabs = (newctrl & mask) | (oldabs & ~mask);
    newCw = _hw_cw(newabs);
    _asm {
        fldcw newCw
    }
    return newabs;
}

// Address: 0x00180cd6
// Status: matching
unsigned int _controlfp(unsigned int newctrl, unsigned int mask) {
    return _control87(newctrl, mask & ~_EM_DENORMAL);
}
