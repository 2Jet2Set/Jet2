// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* Copyright (c) 1993-2001 Microsoft Corporation. All rights reserved.
   Unhandled exception filter that turns an unhandled C++ exception into terminate(),
   checked against the 4134 XBE. */
#include "fold_unhandld.h"
#include "ehdata.h"

// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define EXCEPTION_CONTINUE_SEARCH 0

struct EXCEPTION_POINTERS {
    EHExceptionRecord *ExceptionRecord;
    void *ContextRecord;
};
typedef long(__stdcall *LPTOP_LEVEL_EXCEPTION_FILTER)(EXCEPTION_POINTERS *);

__declspec(noreturn) void __cdecl terminate();
extern "C" int __cdecl _ValidateExecute(int(__stdcall *)());
extern "C" LPTOP_LEVEL_EXCEPTION_FILTER __stdcall SetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER);
extern "C" long __stdcall _CxxUnhandledExceptionFilter(EXCEPTION_POINTERS *pPtrs);
extern "C" int __cdecl _CxxSetUnhandledExceptionFilter(void);
extern "C" void __cdecl _CxxRestoreUnhandledExceptionFilter(void);

typedef int (__cdecl *_PIFV)(void);
typedef void (__cdecl *_PVFV)(void);

#pragma data_seg(".CRT$XIY")
static _PIFV pinit = &_CxxSetUnhandledExceptionFilter;

#pragma data_seg(".CRT$XTB")
static _PVFV pterm = &_CxxRestoreUnhandledExceptionFilter;

#pragma data_seg()

static LPTOP_LEVEL_EXCEPTION_FILTER pOldExceptFilter;

// If the exception is ours, call terminate(); otherwise chain to the previous
// filter (or continue the search when there was none).
// Address: 0x0018071a
// Status: matching
extern "C" long __stdcall _CxxUnhandledExceptionFilter(EXCEPTION_POINTERS *pPtrs) {
    if (PER_IS_MSVC_EH(pPtrs->ExceptionRecord)) {
        terminate();
    } else {
        if (pOldExceptFilter != NULL && _ValidateExecute((int(__stdcall *)())pOldExceptFilter)) {
            return pOldExceptFilter(pPtrs);
        } else {
            return EXCEPTION_CONTINUE_SEARCH;
        }
    }
}

// Address: 0x00180760
// Status: matching
extern "C" int __cdecl _CxxSetUnhandledExceptionFilter(void) {
    pOldExceptFilter = SetUnhandledExceptionFilter(&_CxxUnhandledExceptionFilter);
    return 0;
}

// Address: 0x00180772
// Status: matching
extern "C" void __cdecl _CxxRestoreUnhandledExceptionFilter(void) {
    SetUnhandledExceptionFilter(pOldExceptFilter);
}
