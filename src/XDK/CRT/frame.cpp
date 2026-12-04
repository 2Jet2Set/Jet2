// CompileFlags: /O1giy /Ob1 /GF /GX /Gy
/* Copyright (c) 1993-2001 Microsoft Corporation. All rights reserved.
   The C++ frame handler, checked against the 4134 XBE. Size optimization matches the CRT. */
#include "mtdll.h"
#include "trnsctrl.h"

typedef _EXCEPTION_POINTERS ExceptionPointers;
extern "C" void *__cdecl _exception_info();
extern "C" void *__cdecl memmove(void *, const void *, unsigned);
extern "C" int __cdecl strcmp(const char *, const char *);
extern "C" int __cdecl _abnormal_termination();
void __cdecl _inconsistency();
__declspec(noreturn) void __cdecl terminate();
/* Copy constructors are called as _CallMemberFunction1/2; their identical
   jumps fold into _CallMemberFunction0 in the XBE (one symbol), so the
   one- and two-argument forms are declared here as overloads of that name. */
// Layout: stand-in (the one- and two-argument copy constructor calls are declared as overloads of _CallMemberFunction0 where the runtime calls _CallMemberFunction1 and _CallMemberFunction2)
void __stdcall _CallMemberFunction0(void *, void *, void *);
void __stdcall _CallMemberFunction0(void *, void *, void *, int);
extern "C" void __DestructExceptionObject(EHExceptionRecord *, unsigned char);
extern "C" void __FrameUnwindToState(EHRegistrationNode *, DispatcherContext *, FuncInfo *, int);
#define _pCurrentException (*((EHExceptionRecord **)&(_getptd()->_curexception)))
#define _pCurrentExContext (*((void **)&(_getptd()->_curcontext)))
#define __ProcessingThrow _getptd()->_ProcessingThrow
int __cdecl _ValidateRead(const void *, unsigned = 1);
int __cdecl _ValidateWrite(void *, unsigned = 1);
extern "C" int __cdecl _ValidateExecute(int (__stdcall *)());
struct EXCEPTION_POINTERS;
struct _CONTEXT;
extern "C" long __stdcall _CxxUnhandledExceptionFilter(EXCEPTION_POINTERS *);

// Makes sure the terminate wrapper is dragged in.
// Address: 0x0022ED6C
static void *pMyUnhandledExceptionFilter = &_CxxUnhandledExceptionFilter;

/* Does this catch clause accept the thrown type's conversion? */
// Address: 0x0017db30
// Status: matching
// Quality: stand-in (the property and adjective bits are tested as bare numbers where ehdata.h's CT_, HT_ and TI_ names belong)
static int TypeMatch(HandlerType *pCatch, CatchableType *pCatchable, ThrowInfo *pThrow) {
    if (HT_IS_TYPE_ELLIPSIS(*pCatch)) return 1;
    if (pCatch->pType != pCatchable->pType
        && strcmp(pCatch->pType->name, pCatchable->pType->name) != 0)
        return 0;
    return (!(pCatchable->properties & 2) || (pCatch->adjectives & 8))
        && (!(pThrow->attributes & 1) || (pCatch->adjectives & 1))
        && (!(pThrow->attributes & 2) || (pCatch->adjectives & 2));
}

/* During unwinding, a C++ exception from an unwind action terminates. */
// Address: 0x0017dba2
// Status: matching
static int FrameUnwindFilter(ExceptionPointers *pExPtrs) {
    EHExceptionRecord *pExcept = pExPtrs->ExceptionRecord;
    switch (PER_CODE(pExcept)) {
    case EH_EXCEPTION_NUMBER:
        __ProcessingThrow = 0;
        terminate();
    default:
        return 0;
    }
}

/* Unwind local objects until the registration node reaches targetState. */
// Address: 0x0017dbbd
// Status: matching
extern "C" void __FrameUnwindToState(EHRegistrationNode *pRN, DispatcherContext *pDC,
                                       FuncInfo *pFuncInfo, int targetState) {
    int curState = pRN->state;
    __ProcessingThrow++;
    __try {
        while (curState != targetState) {
            if (!(curState > -1 && curState < pFuncInfo->maxState)) _inconsistency();
            int nxtState = pFuncInfo->pUnwindMap[curState].toState;
            __try {
                if (pFuncInfo->pUnwindMap[curState].action != 0) {
                    pRN->state = nxtState;
                    _CallSettingFrame(pFuncInfo->pUnwindMap[curState].action, pRN, 0x103);
                }
            } __except (FrameUnwindFilter((ExceptionPointers *)_exception_info())) {
            }
            curState = nxtState;
        }
    } __finally {
        if (__ProcessingThrow > 0) __ProcessingThrow--;
    }
    if (curState != targetState) _inconsistency();
    pRN->state = curState;
}

static __inline int ExFilterRethrow(ExceptionPointers *pExPtrs) {
    EHExceptionRecord *pExcept = pExPtrs->ExceptionRecord;
    if (PER_IS_MSVC_EH(pExcept) && PER_PTHROW(pExcept) == 0)
        return 1;
    return 0;
}

/* Call the thrown object's destructor,terminating if it throws during unwind. */
// Address: 0x0017dc84
// Status: matching
// Symbol: ___DestructExceptionObject
extern "C" void __DestructExceptionObject(EHExceptionRecord *pExcept, unsigned char fThrowNotAllowed) {
    if (pExcept != 0 && PER_PTHROW(pExcept)->pmfnUnwind != 0) {
        __try {
            _CallMemberFunction0(PER_PEXCEPTOBJ(pExcept), PER_PTHROW(pExcept)->pmfnUnwind);
        } __except (fThrowNotAllowed ? 1 : 0) {
            terminate();
        }
    }
}

/* Adjust a pointer by a pointer-to-member displacement. */
// Address: 0x0017dcc9
// Status: matching
static void *AdjustPointer(void *pThis, const PMD &pmd) {
    char *pRet = (char *)pThis + pmd.mdisp;
    if (pmd.pdisp >= 0) {
        pRet += *(int *)((char *)*(int *)((char *)pThis + pmd.pdisp) + pmd.vdisp);
        pRet += pmd.pdisp;
    }
    return pRet;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's frame.obj).
bool __uncaught_exception() {
    return (__ProcessingThrow != 0);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's frame.obj).
extern "C" int __cdecl __CxxRegisterExceptionObject(void *ppExcept, void *pStorage) {
    EHExceptionRecord *pExcept;
    FRAMEINFO *pFrameInfo = (FRAMEINFO *)pStorage;
    EHExceptionRecord **ppSaveException;
    void **ppSaveExContext;
    ppSaveException = (EHExceptionRecord **)(&pFrameInfo[1]);
    ppSaveExContext = (void **)(&ppSaveException[1]);
    pExcept = *(EHExceptionRecord **)ppExcept;
    pFrameInfo = _CreateFrameInfo(pFrameInfo, PER_PEXCEPTOBJ(pExcept));
    *ppSaveException = _pCurrentException;
    *ppSaveExContext = _pCurrentExContext;
    _pCurrentException = pExcept;
    __ProcessingThrow--;
    if (__ProcessingThrow < 0)
        __ProcessingThrow = 0;
    return 1;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's frame.obj).
extern "C" int __cdecl __CxxDetectRethrow(void *ppExcept) {
    EHExceptionRecord *pExcept;
    if (!ppExcept)
        return 0;
    pExcept = *(EHExceptionRecord **)ppExcept;
    if (PER_IS_MSVC_EH(pExcept) && PER_PTHROW(pExcept) == 0) {
        *(EHExceptionRecord **)ppExcept = _pCurrentException;
        return 1;
    } else if (*(EHExceptionRecord **)ppExcept == _pCurrentException)
        return 1;
    return 0;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's frame.obj).
extern "C" void __cdecl __CxxUnregisterExceptionObject(void *pStorage, int rethrow) {
    FRAMEINFO *pFrameInfo = (FRAMEINFO *)pStorage;
    EHExceptionRecord **ppSaveException;
    void **ppSaveExContext;
    ppSaveException = (EHExceptionRecord **)(&pFrameInfo[1]);
    ppSaveExContext = (void **)(&ppSaveException[1]);
    _FindAndUnlinkFrame(pFrameInfo);
    if (!rethrow && PER_IS_MSVC_EH(_pCurrentException)
        && IsExceptionObjectToBeDestroyed(PER_PEXCEPTOBJ(_pCurrentException))) {
        __DestructExceptionObject(_pCurrentException, 1);
    }
    _pCurrentException = *ppSaveException;
    _pCurrentExContext = *ppSaveExContext;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's frame.obj).
extern "C" int __cdecl __CxxQueryExceptionSize(void) {
    return sizeof(FRAMEINFO) + sizeof(void *) + sizeof(void *);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's frame.obj).
struct DtorObject { };
extern "C" void __cdecl __CxxCallUnwindDtor(void (DtorObject::*pDtor)(), void *pThis) {
    __try {
        (((DtorObject *)pThis)->*pDtor)();
    } __except (FrameUnwindFilter((ExceptionPointers *)_exception_info())) {
    }
}

/* Run the catch funclet with the exception made current. A rethrow out of the
   funclet unwinds the funclet's own try state. */
// Address: 0x0017dce6
// Status: matching
static void *CallCatchBlock(EHExceptionRecord *pExcept, EHRegistrationNode *pRN, _CONTEXT *pContext,
                            FuncInfo *pFuncInfo, void *handlerAddress, int CatchDepth,
                            unsigned long NLGCode) {
    void *continuationAddress = handlerAddress;
    int ExceptionObjectDestroyed = 0;
    void *saveESP = ((void **)pRN)[-1];
    FRAMEINFO FrameInfo_;
    FRAMEINFO *pFrameInfo = _CreateFrameInfo(&FrameInfo_, PER_PEXCEPTOBJ(pExcept));
    EHExceptionRecord *pSaveException = _pCurrentException;
    void *pSaveExContext = _pCurrentExContext;
    _pCurrentException = pExcept;
    _pCurrentExContext = pContext;
    __try {
        __try {
            continuationAddress = _CallCatchBlock2(pRN, pFuncInfo, handlerAddress, CatchDepth, NLGCode);
        } __except (ExFilterRethrow((ExceptionPointers *)_exception_info())) {
            UnwindMapEntry *pUnwindMap = pFuncInfo->pUnwindMap;
            int cState = pRN->state;
            TryBlockMapEntry *pTryBlockMap = pFuncInfo->pTryBlockMap;
            unsigned int i;
            for (i = 0; i < pFuncInfo->nTryBlocks; i++) {
                if (cState > pTryBlockMap[i].tryHigh && cState <= pTryBlockMap[i].catchHigh) {
                    cState = pTryBlockMap[i].tryHigh + 1;
                    cState = pUnwindMap[cState].toState;
                    break;
                }
            }
            __FrameUnwindToState(pRN, 0, pFuncInfo, cState);
            continuationAddress = 0;
        }
    } __finally {
        ((void **)pRN)[-1] = saveESP;
        _FindAndUnlinkFrame(pFrameInfo);
        _pCurrentException = pSaveException;
        _pCurrentExContext = pSaveExContext;
        if (PER_IS_MSVC_EH(pExcept) && !ExceptionObjectDestroyed && continuationAddress != 0
            && IsExceptionObjectToBeDestroyed(PER_PEXCEPTOBJ(pExcept))) {
            __DestructExceptionObject(pExcept, (unsigned char)_abnormal_termination());
        }
    }
    return continuationAddress;
}

/* Copy or construct the catch parameter from the thrown object. */
// Address: 0x0017de8d
// Status: matching
// Quality: stand-in (the adjective and property bits are bare numbers where ehdata.h's names belong, and the catch buffer is at the raw frame offset 12)
static void BuildCatchObject(EHExceptionRecord *pExcept, void *pRN, HandlerType *pCatch,
                             CatchableType *pConv) {
    if (HT_IS_TYPE_ELLIPSIS(*pCatch)
        || (!pCatch->dispCatchObj && !(pCatch->adjectives & 0x80000000)))
        return;
    void **pCatchBuffer;
    if (pCatch->adjectives & 0x80000000)
        pCatchBuffer = (void **)pRN;
    else
        pCatchBuffer = (void **)((char *)pRN + 12 + pCatch->dispCatchObj);
    __try {
        if (pCatch->adjectives & 8) {
            if (_ValidateRead(PER_PEXCEPTOBJ(pExcept)) && _ValidateWrite(pCatchBuffer)) {
                *pCatchBuffer = PER_PEXCEPTOBJ(pExcept);
                *pCatchBuffer = AdjustPointer(*pCatchBuffer, pConv->thisDisplacement);
            } else {
                _inconsistency();
            }
        } else if (pConv->properties & 1) {
            if (_ValidateRead(PER_PEXCEPTOBJ(pExcept)) && _ValidateWrite(pCatchBuffer)) {
                memmove(pCatchBuffer, PER_PEXCEPTOBJ(pExcept), pConv->sizeOrOffset);
                if (pConv->sizeOrOffset == sizeof(void *) && *pCatchBuffer != 0)
                    *pCatchBuffer = AdjustPointer(*pCatchBuffer, pConv->thisDisplacement);
            } else {
                _inconsistency();
            }
        } else {
            if (pConv->copyFunction == 0) {
                if (_ValidateRead(PER_PEXCEPTOBJ(pExcept)) && _ValidateWrite(pCatchBuffer)) {
                    memmove(pCatchBuffer, AdjustPointer(PER_PEXCEPTOBJ(pExcept), pConv->thisDisplacement),
                            pConv->sizeOrOffset);
                } else {
                    _inconsistency();
                }
            } else {
                if (_ValidateRead(PER_PEXCEPTOBJ(pExcept)) && _ValidateWrite(pCatchBuffer)
                    && _ValidateExecute((int (__stdcall *)())pConv->copyFunction)) {
                    if (pConv->properties & 4)
                        _CallMemberFunction0((char *)pCatchBuffer, pConv->copyFunction,
                                             AdjustPointer(PER_PEXCEPTOBJ(pExcept), pConv->thisDisplacement), 1);
                    else
                        _CallMemberFunction0((char *)pCatchBuffer, pConv->copyFunction,
                                             AdjustPointer(PER_PEXCEPTOBJ(pExcept), pConv->thisDisplacement));
                } else {
                    _inconsistency();
                }
            }
        }
    } __except (1) {
        terminate();
    }
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's frame.obj).
extern "C" int __cdecl __CxxExceptionFilter(void *ppExcept, void *pType, int adjectives, void *pBuildObj) {
    struct _s_HandlerType pCatch;
    CatchableType * const *ppCatchable;
    CatchableType *pCatchable;
    int catchables;
    EHExceptionRecord *pExcept;
    if (!ppExcept)
        return 0;
    pExcept = *(EHExceptionRecord **)ppExcept;
    if (TD_IS_TYPE_ELLIPSIS((TypeDescriptor *)pType)) {
        if (PER_IS_MSVC_EH(pExcept)) {
            if (PER_PTHROW(pExcept) == 0) {
                if (_pCurrentException != 0)
                    *(EHExceptionRecord **)ppExcept = _pCurrentException;
            }
        }
        __ProcessingThrow++;
        return 1;
    }
    if (PER_IS_MSVC_EH(pExcept)) {
        if (PER_PTHROW(pExcept) == 0) {
            if (_pCurrentException == 0)
                return 0;
            pExcept = _pCurrentException;
        }
        pCatch.pType = (TypeDescriptor *)pType;
        pCatch.adjectives = adjectives;
        pCatch.adjectives |= HT_IsComplusEh;
        ppCatchable = PER_PTHROW(pExcept)->pCatchableTypeArray->arrayOfCatchableTypes;
        for (catchables = PER_PTHROW(pExcept)->pCatchableTypeArray->nCatchableTypes;
             catchables > 0; catchables--, ppCatchable++) {
            pCatchable = *ppCatchable;
            if (TypeMatch(&pCatch, pCatchable, PER_PTHROW(pExcept))) {
                __ProcessingThrow++;
                if (pBuildObj != 0)
                    BuildCatchObject(pExcept, pBuildObj, &pCatch, pCatchable);
                if (PER_PTHROW(*(EHExceptionRecord **)ppExcept) == 0)
                    *(EHExceptionRecord **)ppExcept = _pCurrentException;
                return 1;
            }
        }
    }
    return 0;
}

/* Transfer control to the matched catch clause. */
// Address: 0x0017e004
// Status: matching
static void CatchIt(EHExceptionRecord *pExcept, EHRegistrationNode *pRN, _CONTEXT *pContext,
                    DispatcherContext *pDC, FuncInfo *pFuncInfo, HandlerType *pCatch,
                    CatchableType *pConv, TryBlockMapEntry *pEntry, int CatchDepth,
                    EHRegistrationNode *pMarkerRN, unsigned char IsRethrow) {
    void *continuationAddress;
    EHRegistrationNode *pEstablisher = pRN;
    if (pConv != 0) BuildCatchObject(pExcept, pEstablisher, pCatch, pConv);
    if (pMarkerRN == 0)
        _UnwindNestedFrames(pRN, pExcept);
    else
        _UnwindNestedFrames(pMarkerRN, pExcept);
    __FrameUnwindToState(pEstablisher, pDC, pFuncInfo, pEntry->tryLow);
    pRN->state = pEntry->tryHigh + 1;
    continuationAddress = CallCatchBlock(pExcept, pEstablisher, pContext, pFuncInfo,
                                         pCatch->addressOfHandler, CatchDepth, 0x100);
    if (continuationAddress != 0) _JumpToContinuation(continuationAddress, pRN);
}

/* Foreign (non-C++) exception: try the SE translator, then catch(...) clauses. */
// Address: 0x0017e073
// Status: matching
static void FindHandlerForForeignException(EHExceptionRecord *pExcept, EHRegistrationNode *pRN,
                                           _CONTEXT *pContext, DispatcherContext *pDC,
                                           FuncInfo *pFuncInfo, int curState, int CatchDepth,
                                           EHRegistrationNode *pMarkerRN) {
    unsigned curTry;
    unsigned end;
    TryBlockMapEntry *pEntry;
    if (PER_CODE(pExcept) == 0x80000003) return;
    if (_getptd()->_translator != 0) {
        if (_CallSETranslator(pExcept, pRN, pContext, pDC, pFuncInfo, CatchDepth, pMarkerRN))
            return;
    }
    pEntry = _GetRangeOfTrysToCheck(pFuncInfo, CatchDepth, curState, &curTry, &end);
    for (; curTry < end; curTry++, pEntry++) {
        if (curState < pEntry->tryLow || curState > pEntry->tryHigh
            || !HT_IS_TYPE_ELLIPSIS(pEntry->pHandlerArray[pEntry->nCatches - 1]))
            continue;
        CatchIt(pExcept, pRN, pContext, pDC, pFuncInfo, &pEntry->pHandlerArray[pEntry->nCatches - 1],
                0, pEntry, CatchDepth, pMarkerRN, 1);
    }
}

/* Find a handler on this frame for the exception, using every means available. */
// Address: 0x0017e129
// Status: matching
static void FindHandler(EHExceptionRecord *pExcept, EHRegistrationNode *pRN, _CONTEXT *pContext,
                        DispatcherContext *pDC, FuncInfo *pFuncInfo, unsigned char recursive,
                        int CatchDepth, EHRegistrationNode *pMarkerRN) {
    unsigned char IsRethrow = 0;
    int curState = pRN->state;
    if (!(curState >= -1 && curState < pFuncInfo->maxState)) _inconsistency();
    if (PER_IS_MSVC_EH(pExcept) && PER_PTHROW(pExcept) == 0) {
        if (_pCurrentException == 0) return;
        pExcept = _pCurrentException;
        pContext = (_CONTEXT *)_pCurrentExContext;
        IsRethrow = 1;
        if (!_ValidateRead(pExcept)) _inconsistency();
        if (PER_IS_MSVC_EH(pExcept) && PER_PTHROW(pExcept) == 0) _inconsistency();
    }
    if (PER_IS_MSVC_EH(pExcept)) {
        unsigned curTry;
        unsigned end;
        TryBlockMapEntry *pEntry = _GetRangeOfTrysToCheck(pFuncInfo, CatchDepth, curState, &curTry, &end);
        for (; curTry < end; curTry++, pEntry++) {
            HandlerType *pCatch;
            CatchableType * const *ppCatchable;
            CatchableType *pCatchable;
            int catches;
            int catchables;
            if (pEntry->tryLow > curState || curState > pEntry->tryHigh) continue;
            pCatch = pEntry->pHandlerArray;
            for (catches = pEntry->nCatches; catches > 0; catches--, pCatch++) {
                ppCatchable = PER_PTHROW(pExcept)->pCatchableTypeArray->arrayOfCatchableTypes;
                for (catchables = PER_PTHROW(pExcept)->pCatchableTypeArray->nCatchableTypes; catchables > 0;
                     catchables--, ppCatchable++) {
                    pCatchable = *ppCatchable;
                    if (!TypeMatch(pCatch, pCatchable, PER_PTHROW(pExcept))) continue;
                    CatchIt(pExcept, pRN, pContext, pDC, pFuncInfo, pCatch, pCatchable, pEntry,
                            CatchDepth, pMarkerRN, IsRethrow);
                    goto NextTryBlock;
                }
            }
        NextTryBlock:;
        }
        if (recursive) __DestructExceptionObject(pExcept, 1);
    } else {
        if (!recursive)
            FindHandlerForForeignException(pExcept, pRN, pContext, pDC, pFuncInfo, curState,
                                           CatchDepth, pMarkerRN);
        else
            terminate();
    }
}

/* Entry shared by every C++ frame handler: unwind on the second pass, search
   for a handler on the first. */
// Address: 0x0017e2ee
// Status: matching
extern "C" int __cdecl __InternalCxxFrameHandler(
    EHExceptionRecord *pExcept, EHRegistrationNode *pRN, _CONTEXT *pContext,
    DispatcherContext *pDC, FuncInfo *pFuncInfo, int CatchDepth,
    EHRegistrationNode *pMarkerRN, unsigned char recursive) {
    if (pFuncInfo->magicNumber != EH_MAGIC_NUMBER1) _inconsistency();
    if (IS_UNWINDING(PER_FLAGS(pExcept))) {
        if (pFuncInfo->maxState != 0 && CatchDepth == 0)
            __FrameUnwindToState(pRN, pDC, pFuncInfo, -1);
    } else if (pFuncInfo->nTryBlocks != 0) {
        int (__cdecl *pfn)(...);
        if (PER_CODE(pExcept) == EH_EXCEPTION_NUMBER && PER_MAGICNUM(pExcept) > EH_MAGIC_NUMBER1
            && (pfn = PER_PTHROW(pExcept)->pForwardCompat) != 0) {
            return pfn(pExcept, pRN, pContext, pDC, pFuncInfo, CatchDepth, pMarkerRN, recursive);
        } else {
            FindHandler(pExcept, pRN, pContext, pDC, pFuncInfo, recursive, CatchDepth, pMarkerRN);
        }
    }
    return 1;
}
