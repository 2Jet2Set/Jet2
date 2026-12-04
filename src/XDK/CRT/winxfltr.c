// CompileFlags: /O1giy /Ob2 /GF /Gy
/* libcmt's winxfltr.obj (_MT, Win32). The image keeps
   the exception-action table, with _First_FPE_Indx, _Num_FPE, _XcptActTabSize and
   _XcptActTabCount behind it; _XcptFilter and xcptlookup are unused, dropped by /OPT:REF. */
#include "fold_winxfltr.h"
#include "mtdll.h"

#define NULL 0
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define EXCEPTION_EXECUTE_HANDLER 1
#define EXCEPTION_CONTINUE_EXECUTION (-1)
#define _FPE_INVALID 0x81
#define _FPE_DENORMAL 0x82
#define _FPE_ZERODIVIDE 0x83
#define _FPE_OVERFLOW 0x84
#define _FPE_UNDERFLOW 0x85
#define _FPE_INEXACT 0x86
#define _FPE_STACKOVERFLOW 0x8a
#define FPECODE ptd->_tfpecode
#define PXCPTINFOPTRS ptd->_tpxcptinfoptrs

typedef void (__cdecl * _PHNDLR)(int);
typedef struct _EXCEPTION_POINTERS *PEXCEPTION_POINTERS;
long __stdcall UnhandledExceptionFilter(PEXCEPTION_POINTERS);

struct _XCPT_ACTION {
    unsigned long XcptNum;
    int SigNum;
    _PHNDLR XcptAction;
};

#define STATUS_ACCESS_VIOLATION         ((long)0xC0000005L)
#define STATUS_ILLEGAL_INSTRUCTION      ((long)0xC000001DL)
#define STATUS_PRIVILEGED_INSTRUCTION   ((long)0xC0000096L)
#define STATUS_FLOAT_DENORMAL_OPERAND   ((long)0xC000008DL)
#define STATUS_FLOAT_DIVIDE_BY_ZERO     ((long)0xC000008EL)
#define STATUS_FLOAT_INEXACT_RESULT     ((long)0xC000008FL)
#define STATUS_FLOAT_INVALID_OPERATION  ((long)0xC0000090L)
#define STATUS_FLOAT_OVERFLOW           ((long)0xC0000091L)
#define STATUS_FLOAT_STACK_CHECK        ((long)0xC0000092L)
#define STATUS_FLOAT_UNDERFLOW          ((long)0xC0000093L)
#define SIGILL  4
#define SIGFPE  8
#define SIGSEGV 11
#define SIG_DFL (_PHNDLR)0
#define SIG_IGN (_PHNDLR)1
#define SIG_DIE (_PHNDLR)5

// Address: 0x0022F198
struct _XCPT_ACTION _XcptActTab[] = {
        { (unsigned long)STATUS_ACCESS_VIOLATION,         SIGSEGV, SIG_DFL },
        { (unsigned long)STATUS_ILLEGAL_INSTRUCTION,      SIGILL,  SIG_DFL },
        { (unsigned long)STATUS_PRIVILEGED_INSTRUCTION,   SIGILL,  SIG_DFL },
        { (unsigned long)STATUS_FLOAT_DENORMAL_OPERAND,   SIGFPE,  SIG_DFL },
        { (unsigned long)STATUS_FLOAT_DIVIDE_BY_ZERO,     SIGFPE,  SIG_DFL },
        { (unsigned long)STATUS_FLOAT_INEXACT_RESULT,     SIGFPE,  SIG_DFL },
        { (unsigned long)STATUS_FLOAT_INVALID_OPERATION,  SIGFPE,  SIG_DFL },
        { (unsigned long)STATUS_FLOAT_OVERFLOW,           SIGFPE,  SIG_DFL },
        { (unsigned long)STATUS_FLOAT_STACK_CHECK,        SIGFPE,  SIG_DFL },
        { (unsigned long)STATUS_FLOAT_UNDERFLOW,          SIGFPE,  SIG_DFL },
};

// Address: 0x0022F210
int _First_FPE_Indx = 3;

// Address: 0x0022F214
int _Num_FPE = 7;

// Address: 0x0022F218
int _XcptActTabSize = sizeof _XcptActTab;

// Address: 0x0022F21C
int _XcptActTabCount = (sizeof _XcptActTab)/sizeof(_XcptActTab[0]);

// Not in the image: unused, dropped by /OPT:REF (in libcmt's winxfltr.obj).
static struct _XCPT_ACTION * __cdecl xcptlookup(unsigned long xcptnum, struct _XCPT_ACTION * pxcptacttab)
{
    struct _XCPT_ACTION *pxcptact = pxcptacttab;

    while ( (pxcptact->XcptNum != xcptnum) &&
            (++pxcptact < pxcptacttab + _XcptActTabCount) ) ;

    if ( (pxcptact >= pxcptacttab + _XcptActTabCount) ||
         (pxcptact->XcptNum != xcptnum) )
        return(NULL);

    return(pxcptact);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's winxfltr.obj).
int __cdecl _XcptFilter(unsigned long xcptnum, PEXCEPTION_POINTERS pxcptinfoptrs)
{
    struct _XCPT_ACTION * pxcptact;
    _PHNDLR phandler;
    void *oldpxcptinfoptrs;
    int oldfpecode;
    int indx;
    _ptiddata ptd = _getptd();

    if ( ((pxcptact = xcptlookup(xcptnum, ptd->_pxcptacttab)) == NULL)
        || (pxcptact->XcptAction == SIG_DFL) )
        return( UnhandledExceptionFilter(pxcptinfoptrs) );

    if ( pxcptact->XcptAction == SIG_DIE ) {
        pxcptact->XcptAction = SIG_DFL;
        return(EXCEPTION_EXECUTE_HANDLER);
    }

    if ( pxcptact->XcptAction == SIG_IGN )
        return(EXCEPTION_CONTINUE_EXECUTION);

    phandler = pxcptact->XcptAction;

    oldpxcptinfoptrs = PXCPTINFOPTRS;
    PXCPTINFOPTRS = pxcptinfoptrs;

    if ( pxcptact->SigNum == SIGFPE ) {
        for ( indx = _First_FPE_Indx ;
              indx < _First_FPE_Indx + _Num_FPE ;
              indx++ )
        {
            ( (struct _XCPT_ACTION *)(ptd->_pxcptacttab) +
              indx )->XcptAction = SIG_DFL;
        }

        oldfpecode = FPECODE;

        if ( pxcptact->XcptNum == STATUS_FLOAT_DIVIDE_BY_ZERO )
            FPECODE = _FPE_ZERODIVIDE;
        else if ( pxcptact->XcptNum == STATUS_FLOAT_INVALID_OPERATION )
            FPECODE = _FPE_INVALID;
        else if ( pxcptact->XcptNum == STATUS_FLOAT_OVERFLOW )
            FPECODE = _FPE_OVERFLOW;
        else if ( pxcptact->XcptNum == STATUS_FLOAT_UNDERFLOW )
            FPECODE = _FPE_UNDERFLOW;
        else if ( pxcptact->XcptNum == STATUS_FLOAT_DENORMAL_OPERAND )
            FPECODE = _FPE_DENORMAL;
        else if ( pxcptact->XcptNum == STATUS_FLOAT_INEXACT_RESULT )
            FPECODE = _FPE_INEXACT;
        else if ( pxcptact->XcptNum == STATUS_FLOAT_STACK_CHECK )
            FPECODE = _FPE_STACKOVERFLOW;

        (*(void (__cdecl *)(int, int))phandler)(SIGFPE, FPECODE);

        FPECODE = oldfpecode;
    }
    else {
        pxcptact->XcptAction = SIG_DFL;
        (*phandler)(pxcptact->SigNum);
    }

    PXCPTINFOPTRS = oldpxcptinfoptrs;

    return(EXCEPTION_CONTINUE_EXECUTION);
}
