// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* terminate, unexpected and _inconsistency. eh/hooks.cpp (_XBOX build): terminate calls the per-thread terminate handler under
   a catch-all, then bugchecks with STATUS_UNHANDLED_EXCEPTION. */
#include "fold_hooks.h"
#include "mtdll.h"

#define NULL 0
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define EXCEPTION_EXECUTE_HANDLER 1
#define STATUS_UNHANDLED_EXCEPTION 0xC0000144L
#define EHTRACE_ENTER_MSG(x)
#define EHTRACE_ENTER

typedef void(__cdecl *terminate_function)();
typedef void(__cdecl *unexpected_function)();
typedef void(__cdecl *_inconsistency_function)();

#define __pTerminate (*((terminate_function *)&(_getptd()->_terminate)))
#define __pUnexpected (*((unexpected_function *)&(_getptd()->_unexpected)))
extern "C" __declspec(dllimport) void __stdcall KeBugCheck(unsigned long);
/* KeBugCheck is called through the import pointer; the original ends terminate with an
   int3 and no frame epilogue, which VC7 emits only for a call it knows does not return. */
// Layout: stand-in (a made-up forced-inline noreturn wrapper of KeBugCheck, written only for the int3 and the missing epilogue)
__declspec(noreturn) static __forceinline void BugCheck(unsigned long code) {
    KeBugCheck(code);
}

__declspec(noreturn) void __cdecl terminate();
extern "C" _inconsistency_function __pInconsistency;
_inconsistency_function __pInconsistency = &terminate;

// Address: 0x0017e38f
// Status: matching
void __cdecl terminate(void) {
    EHTRACE_ENTER_MSG("No exit");
    if (__pTerminate) {
        __try {
            __pTerminate();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    BugCheck((unsigned long)STATUS_UNHANDLED_EXCEPTION);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's hooks.obj).
void __cdecl unexpected(void) {
    EHTRACE_ENTER;
    if (__pUnexpected)
        __pUnexpected();
    terminate();
}

// Address: 0x0017e3cb
// Status: matching
void __cdecl _inconsistency(void) {
    EHTRACE_ENTER;
    if (__pInconsistency)
        __try {
            __pInconsistency();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    terminate();
}
