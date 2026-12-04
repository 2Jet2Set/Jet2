/* Exception control transfers, from the XDK CRT trnsctrl translation unit.
   Copyright (c) 1993-2001 Microsoft Corporation. All rights reserved.
   Size optimization matches the library object in the 4134 XBE. */
// CompileFlags: /O1giy /GF /GX /Gy
#include "mtdll.h"
#include "trnsctrl.h"

// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef enum _EXCEPTION_DISPOSITION {
    ExceptionContinueExecution, ExceptionContinueSearch,
    ExceptionNestedException, ExceptionCollidedUnwind
} EH_EXCEPTION_DISPOSITION;

typedef void (__cdecl *SE_TRANSLATOR)(unsigned, _EXCEPTION_POINTERS *);
void __cdecl _inconsistency();
#define pFrameInfoChain (*((FRAMEINFO **)&(_getptd()->_pFrameInfoChain)))

/* This original transfer intentionally replaces EBP (compiler warning C4731).
   Unlink the dispatcher's marker and transfer directly into the saved frame. */
// Address: 0x0017bf86
// Status: matching
void __stdcall _JumpToContinuation(void *target, EHRegistrationNode *pRN) {
    register long targetEBP = (long)pRN + sizeof(EHRegistrationNode);
    __asm {
        mov ebx, FS:[0]
        mov eax, [ebx]
        mov FS:[0], eax
        mov eax, target
        mov ebx, pRN
        mov esp, [ebx-4]
        mov ebp, targetEBP
        jmp eax
    }
}

/* Calls a member function with 'this' in ECX: pop the stub's own arguments
   and tail-jump to the target. The constructor-copy variants fold into this
   one body in the link. */
// Address: 0x0017bfb6
// Status: matching
__declspec(naked) void __stdcall _CallMemberFunction0(void *pthis, void *pmfn) {
    __asm {
        pop eax
        pop ecx
        xchg [esp], eax
        jmp eax
    }
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's trnsctrl.obj).
__declspec(naked) void __stdcall _CallMemberFunction1(void *pthis, void *pmfn, void *pthat) {
    __asm {
        pop eax
        pop ecx
        xchg [esp], eax
        jmp eax
    }
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's trnsctrl.obj).
__declspec(naked) void __stdcall _CallMemberFunction2(void *pthis, void *pmfn, void *pthat, int val2) {
    __asm {
        pop eax
        pop ecx
        xchg [esp], eax
        jmp eax
    }
}

extern "C" long __stdcall RtlUnwind(void *, void *, void *, void *);

/* Unwind to pRN, then restore the dispatcher's frame chain head.
   (Original pragma: optimize("g", off) - workaround for DOLPH:3322.) */
// Address: 0x0017bfbd
// Status: matching
#pragma optimize("g", off)
void __stdcall _UnwindNestedFrames(EHRegistrationNode *pRN, EHExceptionRecord *pExcept) {
    void *pReturnPoint;
    EHRegistrationNode *pDispatcherRN;
    __asm {
        mov esi, dword ptr FS:[0]
        mov pDispatcherRN, esi
    }
    __asm mov pReturnPoint, offset ReturnPoint
    RtlUnwind(pRN, pReturnPoint, pExcept, 0);
ReturnPoint:
    PER_FLAGS(pExcept) &= ~EXCEPTION_UNWINDING;
    __asm {
        mov edi, dword ptr FS:[0]
        mov ebx, pDispatcherRN
        mov [ebx], edi
        mov dword ptr FS:[0], ebx
    }
}
#pragma optimize("", on)

extern "C" EH_EXCEPTION_DISPOSITION __cdecl __InternalCxxFrameHandler(
    EHExceptionRecord *, EHRegistrationNode *, void *, DispatcherContext *,
    FuncInfo *, int, EHRegistrationNode *, int);

/* The compiler passes FuncInfo in EAX; the thunk forwards it as an argument. */
// Address: 0x0017c00f
// Status: matching
extern "C" __declspec(naked) EH_EXCEPTION_DISPOSITION __cdecl __CxxFrameHandler(
    EHExceptionRecord *pExcept, EHRegistrationNode *pRN, void *pContext,
    DispatcherContext *pDC) {
    FuncInfo *pFuncInfo;
    EH_EXCEPTION_DISPOSITION result;
    __asm {
        push ebp
        mov ebp, esp
        sub esp, __LOCAL_SIZE
        push ebx
        push esi
        push edi
        cld
        mov pFuncInfo, eax
    }
    result = __InternalCxxFrameHandler(pExcept, pRN, pContext, pDC,
                                      pFuncInfo, 0, 0, 0);
    __asm {
        pop edi
        pop esi
        pop ebx
        mov eax, result
        mov esp, ebp
        pop ebp
        ret 0
    }
}

/* The i386 setjmp buffer (setjmpex.h) the longjmp unwind reads. */
struct _JUMP_BUFFER {
    unsigned long Ebp;
    unsigned long Ebx;
    unsigned long Edi;
    unsigned long Esi;
    unsigned long Esp;
    unsigned long Eip;
    unsigned long Registration;
    unsigned long TryLevel;
    unsigned long Cookie;
    unsigned long UnwindFunc;
    unsigned long UnwindData[6];
};

extern "C" void __FrameUnwindToState(EHRegistrationNode *, DispatcherContext *, FuncInfo *, __ehstate_t);

/* Entry point for the local unwind required by longjmp when setjmp is used in the same function as C++ EH. */
// Not in the image: unused, dropped by /OPT:REF (in libcmt's trnsctrl.obj).
extern "C" void __stdcall __CxxLongjmpUnwind(_JUMP_BUFFER *jbuf) {
    __FrameUnwindToState((EHRegistrationNode *)jbuf->Registration, (DispatcherContext *)NULL,
                         (FuncInfo *)jbuf->UnwindData[0], (__ehstate_t)jbuf->TryLevel);
}

struct CatchGuardRN {
    EHRegistrationNode *pNext;
    void *pFrameHandler;
    FuncInfo *pFuncInfo;
    EHRegistrationNode *pRN;
    int CatchDepth;
};

static EH_EXCEPTION_DISPOSITION __cdecl CatchGuardHandler(EHExceptionRecord *, CatchGuardRN *, void *, void *);

/* Run a catch funclet under a guard frame so a rethrow inside it is seen. */
// Address: 0x0017c1f6
// Status: matching
void *__cdecl _CallCatchBlock2(EHRegistrationNode *pRN, FuncInfo *pFuncInfo,
                               void *handlerAddress, int CatchDepth, unsigned long NLGCode) {
    CatchGuardRN CGRN = { 0, (void *)CatchGuardHandler, pFuncInfo, pRN, CatchDepth + 1 };
    __asm {
        mov eax, FS:[0]
        mov CGRN.pNext, eax
        lea eax, CGRN
        mov FS:[0], eax
    }
    void *continuationAddress = _CallSettingFrame(handlerAddress, pRN, NLGCode);
    __asm {
        mov eax, CGRN.pNext
        mov FS:[0], eax
    }
    return continuationAddress;
}

/* Frame handler for the catch guard: forwards to the internal handler. */
// Address: 0x0017c045
// Status: matching
static EH_EXCEPTION_DISPOSITION __cdecl CatchGuardHandler(
    EHExceptionRecord *pExcept, CatchGuardRN *pRN, void *pContext, void *) {
    __asm cld;
    return __InternalCxxFrameHandler(pExcept, pRN->pRN, pContext, 0, pRN->pFuncInfo,
                                     pRN->CatchDepth, (EHRegistrationNode *)pRN, 0);
}

struct TranslatorGuardRN {
    EHRegistrationNode *pNext;
    void *pFrameHandler;
    FuncInfo *pFuncInfo;
    EHRegistrationNode *pRN;
    int CatchDepth;
    EHRegistrationNode *pMarkerRN;
    void *pContinue;
    void *ESP;
    void *EBP;
    int DidUnwind;
};

static EH_EXCEPTION_DISPOSITION __cdecl TranslatorGuardHandler(EHExceptionRecord *, TranslatorGuardRN *, void *, void *);

#define __pSETranslator (*((SE_TRANSLATOR *)&(_getptd()->_translator)))

/* Call the user's structured-exception translator under a guard frame. */
// Address: 0x0017c247
// Status: matching
#pragma optimize("g", off)
int __cdecl _CallSETranslator(EHExceptionRecord *pExcept, EHRegistrationNode *pRN,
                              void *pContext, DispatcherContext *pDC, FuncInfo *pFuncInfo,
                              int CatchDepth, EHRegistrationNode *pMarkerRN) {
    TranslatorGuardRN TGRN = { 0, (void *)TranslatorGuardHandler, pFuncInfo, pRN,
                               CatchDepth, pMarkerRN, 0, 0, 0, 0 };
    __asm {
        mov TGRN.pContinue, offset ExceptionContinuation
        mov TGRN.ESP, esp
        mov TGRN.EBP, ebp
        mov eax, FS:[0]
        mov TGRN.pNext, eax
        lea eax, TGRN
        mov FS:[0], eax
    }
    int DidTranslate = 1;
    _EXCEPTION_POINTERS pointers = { pExcept, pContext };
    __pSETranslator(PER_CODE(pExcept), &pointers);
    DidTranslate = 0;
ExceptionContinuation:
    if (TGRN.DidUnwind) {
        __asm {
            mov ebx, FS:[0]
            mov eax, [ebx]
            mov ebx, TGRN.pNext
            mov [ebx], eax
            mov FS:[0], ebx
        }
    } else {
        __asm {
            mov eax, TGRN.pNext
            mov FS:[0], eax
        }
    }
    return DidTranslate;
}
#pragma optimize("g", on)

/* Frame handler for the translator guard: on a search pass, run the internal
   handler for the guarded frame, then transfer back into _CallSETranslator. */
// Address: 0x0017c069
// Status: matching
static EH_EXCEPTION_DISPOSITION __cdecl TranslatorGuardHandler(
    EHExceptionRecord *pExcept, TranslatorGuardRN *pRN, void *pContext, void *) {
    __asm cld;
    if (IS_UNWINDING(PER_FLAGS(pExcept))) {
        pRN->DidUnwind = 1;
        return ExceptionContinueSearch;
    } else {
        __InternalCxxFrameHandler(pExcept, pRN->pRN, pContext, 0, pRN->pFuncInfo,
                                  pRN->CatchDepth, pRN->pMarkerRN, 1);
        if (!pRN->DidUnwind) {
            _UnwindNestedFrames((EHRegistrationNode *)pRN, pExcept);
        }
        __asm {
            mov ebx, pRN
            mov esp, [ebx]TranslatorGuardRN.ESP
            mov ebp, [ebx]TranslatorGuardRN.EBP
            jmp [ebx]TranslatorGuardRN.pContinue
        }
        return ExceptionContinueSearch;
    }
}

/* Select try blocks at the requested catch nesting depth. */
// Address: 0x0017c0da
// Status: matching
TryBlockMapEntry *__cdecl _GetRangeOfTrysToCheck(
    FuncInfo *pFuncInfo, int CatchDepth, int curState,
    unsigned *pStart, unsigned *pEnd) {
    TryBlockMapEntry *pEntry = pFuncInfo->pTryBlockMap;
    unsigned start = pFuncInfo->nTryBlocks;
    unsigned end = start;
    unsigned end1 = end;
    while (CatchDepth >= 0) {
        if (start == (unsigned)-1) _inconsistency();
        start--;
        if (pEntry[start].tryHigh < curState && curState <= pEntry[start].catchHigh
            || start == (unsigned)-1) {
            CatchDepth--;
            end = end1;
            end1 = start;
        }
    }
    *pStart = ++start;
    *pEnd = end;
    if (end > pFuncInfo->nTryBlocks || start > end) _inconsistency();
    return &pEntry[start];
}

/* Link this catch frame into the current thread's frame chain. */
// Address: 0x0017c154
// Status: matching
FrameInfo *__cdecl _CreateFrameInfo(FrameInfo *pFrameInfo, void *pExceptionObject) {
    pFrameInfo->pExceptionObject = pExceptionObject;
    pFrameInfo->pNext = (pFrameInfo < pFrameInfoChain) ? pFrameInfoChain : 0;
    pFrameInfoChain = pFrameInfo;
    return pFrameInfo;
}

/* Keep an exception object alive while a linked catch frame still refers to it. */
// Address: 0x0017c18d
// Status: matching
int __cdecl IsExceptionObjectToBeDestroyed(void *pExceptionObject) {
    FrameInfo *pFrameInfo;
    for (pFrameInfo = pFrameInfoChain; pFrameInfo != 0; pFrameInfo = pFrameInfo->pNext) {
        if (pFrameInfo->pExceptionObject == pExceptionObject)
            return 0;
    }
    return 1;
}

/* Remove the frame and any nested frames above it in the chain. */
// Address: 0x0017c1ae
// Status: matching
void __cdecl _FindAndUnlinkFrame(FrameInfo *pFrameInfo) {
    if (pFrameInfo != pFrameInfoChain) _inconsistency();
    for (FrameInfo *pCurFrameInfo = pFrameInfoChain;
         pCurFrameInfo != 0; pCurFrameInfo = pCurFrameInfo->pNext) {
        if (pFrameInfo == pCurFrameInfo) {
            pFrameInfoChain = pCurFrameInfo->pNext;
            return;
        }
    }
    _inconsistency();
}
