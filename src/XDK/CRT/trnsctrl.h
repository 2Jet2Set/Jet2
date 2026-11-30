/* JSRF Decompilation: XDK/CRT/trnsctrl.h
Routines that do special transfer of control, and the chain of catch frames: the x86 part of
trnsctrl.h. They are defined in trnsctrl.cpp.
*/

#ifndef _INC_TRNSCTRL
#define _INC_TRNSCTRL

#include "ehdata.h"

// For calling funclets (including the catch)
extern "C" void * __stdcall _CallSettingFrame(void *, EHRegistrationNode *, unsigned long);
extern void __stdcall _JumpToContinuation(void *, EHRegistrationNode *);

// For calling member functions
extern void __stdcall _CallMemberFunction0(void * pthis, void * pmfn);

// Call RtlUnwind in a returning fashion
extern void __stdcall _UnwindNestedFrames(EHRegistrationNode *, EHExceptionRecord *);

// Do the nitty-gritty of calling the catch block safely
void * _CallCatchBlock2(EHRegistrationNode *, FuncInfo *, void *, int, unsigned long);

// Link together all existing catch objects to determine when they should be destroyed
typedef struct FrameInfo {
	void             * pExceptionObject;
	struct FrameInfo * pNext;
} FRAMEINFO;

extern FRAMEINFO * _CreateFrameInfo(FRAMEINFO *, void *);
extern int IsExceptionObjectToBeDestroyed(void *);
extern void _FindAndUnlinkFrame(FRAMEINFO *);

// Ditto the SE translator
int _CallSETranslator(EHExceptionRecord *, EHRegistrationNode *, void *, DispatcherContext *, FuncInfo *, int, EHRegistrationNode *);

extern TryBlockMapEntry * _GetRangeOfTrysToCheck(FuncInfo *, int, __ehstate_t, unsigned *, unsigned *);

// The exception and context records an exception filter is handed (frame.cpp's filters, trnsctrl.cpp's translator)
struct _EXCEPTION_POINTERS { EHExceptionRecord *ExceptionRecord; void *ContextRecord; };

#endif
