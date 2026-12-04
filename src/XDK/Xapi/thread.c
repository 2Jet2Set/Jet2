// CompileFlags: /O1giy /Gz /Gy
/* XAPI thread.c: thread priority, suspend/resume, exceptions, thread creation and
   thread notification routines.
   thread.c. */
#include "fold_thread.h"
#include "xapip.h"

// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
extern void *__cdecl memset(void *, int, unsigned int);
extern void *__cdecl memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memset, memcpy)
#define RtlZeroMemory(p, n) memset((p), 0, (n))
#define RtlCopyMemory(d, s, n) memcpy((d), (s), (n))

typedef struct _LIST_ENTRY { struct _LIST_ENTRY *Flink; struct _LIST_ENTRY *Blink; } LIST_ENTRY, *PLIST_ENTRY;
#define CONTAINING_RECORD(address, type, field) ((type *)((char *)(address) - (ULONG)(&((type *)0)->field)))
#define InsertTailList(ListHead, Entry) { \
    PLIST_ENTRY _EX_Blink; PLIST_ENTRY _EX_ListHead; \
    _EX_ListHead = (ListHead); _EX_Blink = _EX_ListHead->Blink; \
    (Entry)->Flink = _EX_ListHead; (Entry)->Blink = _EX_Blink; \
    _EX_Blink->Flink = (Entry); _EX_ListHead->Blink = (Entry); }
#define RemoveEntryList(Entry) { \
    PLIST_ENTRY _EX_Blink; PLIST_ENTRY _EX_Flink; \
    _EX_Flink = (Entry)->Flink; _EX_Blink = (Entry)->Blink; \
    _EX_Blink->Flink = _EX_Flink; _EX_Flink->Blink = _EX_Blink; }

typedef unsigned long *PULONG_X;
typedef VOID (NTAPI *PXTHREAD_NOTIFY_ROUTINE)(BOOL fCreate);
typedef struct _XTHREAD_NOTIFICATION {
    LIST_ENTRY ListEntry;
    PXTHREAD_NOTIFY_ROUTINE pfnNotifyRoutine;
} XTHREAD_NOTIFICATION, *PXTHREAD_NOTIFICATION;

typedef struct _RTL_CRITICAL_SECTION {
    union {
        struct {
            UCHAR Type;
            UCHAR Absolute;
            UCHAR Size;
            UCHAR Inserted;
            LONG SignalState;
            LIST_ENTRY WaitListHead;
        } Event;
        ULONG RawEvent[4];
    } Synchronization;
    LONG LockCount;
    LONG RecursionCount;
    HANDLE OwningThread;
} RTL_CRITICAL_SECTION, *PRTL_CRITICAL_SECTION;
#define SynchronizationEvent 1
#define FIELD_OFFSET(type, field) ((LONG)&(((type *)0)->field))
#define INITIALIZED_CRITICAL_SECTION(CriticalSection)                   \
    RTL_CRITICAL_SECTION CriticalSection = {                            \
        SynchronizationEvent,                                           \
        FALSE,                                                          \
        FIELD_OFFSET(RTL_CRITICAL_SECTION, LockCount) / sizeof(LONG),   \
        FALSE,                                                          \
        FALSE,                                                          \
        &CriticalSection.Synchronization.Event.WaitListHead,            \
        &CriticalSection.Synchronization.Event.WaitListHead,            \
        -1,                                                             \
        0,                                                              \
        NULL                                                            \
    }
typedef struct _EXCEPTION_RECORD {
    NTSTATUS ExceptionCode;
    DWORD ExceptionFlags;
    struct _EXCEPTION_RECORD *ExceptionRecord;
    PVOID ExceptionAddress;
    DWORD NumberParameters;
    ULONG_PTR ExceptionInformation[15];
} EXCEPTION_RECORD, *PEXCEPTION_RECORD;
#define EXCEPTION_NONCONTINUABLE 1
#define EXCEPTION_MAXIMUM_PARAMETERS 15
#define HIGH_PRIORITY 31
#define THREAD_PRIORITY_TIME_CRITICAL 15
#define THREAD_PRIORITY_IDLE (-15)
#define THREAD_PRIORITY_ERROR_RETURN 0x7fffffff
#define CREATE_SUSPENDED 4

typedef unsigned char *PBYTE;
typedef HANDLE *PHANDLE;
typedef DWORD (WINAPI *LPTHREAD_START_ROUTINE)(LPVOID);
typedef VOID (NTAPI *PKSTART_ROUTINE)(PVOID);
typedef VOID (NTAPI *PKSYSTEM_ROUTINE)(PKSTART_ROUTINE, PVOID);
/* ETHREAD fields read through the PCR: TlsData in the KTHREAD, UniqueThread */
typedef struct _KTHREAD_TLS {
    char pad_0x00[0x28];
    PVOID TlsData;
    char pad_0x2c[0x12c - 0x2c];
    DWORD UniqueThread;
} KTHREAD_TLS;
typedef struct _IMAGE_TLS_DIRECTORY_X {
    ULONG StartAddressOfRawData;
    ULONG EndAddressOfRawData;
    PULONG AddressOfIndex;
    PVOID AddressOfCallBacks;
    ULONG SizeOfZeroFill;
    ULONG Characteristics;
} IMAGE_TLS_DIRECTORY_X;
extern const IMAGE_TLS_DIRECTORY_X _tls_used;
extern void *__cdecl _exception_info(void);
#define GetExceptionInformation() ((PVOID)_exception_info())
__declspec(dllimport) NTSTATUS NTAPI PsCreateSystemThreadEx(PHANDLE, ULONG, ULONG, ULONG, PHANDLE, PKSTART_ROUTINE, PVOID, BOOLEAN, BOOLEAN, PKSYSTEM_ROUTINE);
typedef struct _XBE_HDR_STACK {
    char pad_0x00[0x130];
    DWORD SizeOfStackCommit;
} XBE_HDR_STACK;
#define XeImageHeader() ((XBE_HDR_STACK *)0x10000)
typedef LONG (WINAPI *LPTOP_LEVEL_EXCEPTION_FILTER)(PVOID);

extern DWORD XapiTlsSize;
extern LPTOP_LEVEL_EXCEPTION_FILTER XapiCurrentTopLevelFilter;

__declspec(dllimport) void __stdcall RtlEnterCriticalSection(PRTL_CRITICAL_SECTION);
__declspec(dllimport) void __stdcall RtlLeaveCriticalSection(PRTL_CRITICAL_SECTION);
#define XapiAcquireProcessLock() RtlEnterCriticalSection(&XapiProcessLock)
#define XapiReleaseProcessLock() RtlLeaveCriticalSection(&XapiProcessLock)
extern PVOID PsThreadObjectType;
__declspec(dllimport) NTSTATUS NTAPI ObReferenceObjectByHandle(HANDLE, PVOID, PVOID *);
__declspec(dllimport) VOID __fastcall ObfDereferenceObject(PVOID);
#define ObDereferenceObject ObfDereferenceObject
__declspec(dllimport) LONG NTAPI KeSetBasePriorityThread(PVOID, LONG);
__declspec(dllimport) LONG NTAPI KeQueryBasePriorityThread(PVOID);
__declspec(dllimport) ULONG NTAPI KeSetDisableBoostThread(PVOID, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtSuspendThread(HANDLE, PULONG);
__declspec(dllimport) NTSTATUS NTAPI NtResumeThread(HANDLE, PULONG);
__declspec(dllimport) VOID NTAPI RtlRaiseException(PEXCEPTION_RECORD);
__declspec(dllimport) __declspec(noreturn) VOID NTAPI PsTerminateSystemThread(NTSTATUS);

/* For the functions of thread.obj that are not in the image: the ETHREAD fields they read
   (KTHREAD and ETHREAD) and more kernel imports. */
typedef struct _KPROCESS_X {
    char pad_0x00[0x14];
    LONG ThreadQuantum;
} KPROCESS_X;
typedef struct _ETHREAD_X {
    char pad_0x00[0x04];
    LONG SignalState;                       /* Tcb.Header.SignalState */
    char pad_0x08[0x18 - 0x08];
    ULONG KernelTime;                       /* Tcb.KernelTime */
    char pad_0x1c[0x44 - 0x1c];
    KPROCESS_X *Process;                    /* Tcb.ApcState.Process */
    char pad_0x48[0x73 - 0x48];
    UCHAR DisableBoost;                     /* Tcb.DisableBoost */
    char pad_0x74[0x110 - 0x74];
    LARGE_INTEGER CreateTime;
    LARGE_INTEGER ExitTime;
    NTSTATUS ExitStatus;
} ETHREAD_X, *PETHREAD_X;
typedef VOID (APIENTRY *PAPCFUNC)(ULONG_PTR);
typedef VOID (NTAPI *PPS_APC_ROUTINE)(PVOID, PVOID, PVOID);
#define KeReadStateThread(Thread) ((BOOLEAN)(Thread)->SignalState)
#define UInt32x32To64(a, b) ((ULONGLONG)((ULONG)(a)) * (ULONGLONG)((ULONG)(b)))
#define STATUS_NO_YIELD_PERFORMED ((NTSTATUS)0x40000024L)
#define STATUS_PENDING ((NTSTATUS)0x00000103L)
#define CLOCK_QUANTUM_DECREMENT 3
extern const ULONG *KeTimeIncrement;
__declspec(dllimport) NTSTATUS NTAPI NtQueueApcThread(HANDLE, PPS_APC_ROUTINE, PVOID, PVOID, PVOID);
__declspec(dllimport) NTSTATUS NTAPI NtYieldExecution(VOID);

// Address: 0x0022DFB0
// Symbol: _XapiProcessLock
INITIALIZED_CRITICAL_SECTION(XapiProcessLock);

LIST_ENTRY XapiThreadNotifyRoutineList = { &XapiThreadNotifyRoutineList, &XapiThreadNotifyRoutineList };

// Address: 0x00147C6B
// Status: matching
VOID XapiCallThreadNotifyRoutines(BOOL Create)
{
    PLIST_ENTRY NextListEntry;
    PXTHREAD_NOTIFICATION ThreadNotification;

    XapiAcquireProcessLock();

    NextListEntry = XapiThreadNotifyRoutineList.Flink;

    while (NextListEntry != &XapiThreadNotifyRoutineList) {
        ThreadNotification = CONTAINING_RECORD(NextListEntry,
            XTHREAD_NOTIFICATION, ListEntry);

        NextListEntry = ThreadNotification->ListEntry.Flink;

        ThreadNotification->pfnNotifyRoutine(Create);
    }

    XapiReleaseProcessLock();
}

// Address: 0x00147CA3
// Status: matching
LONG WINAPI UnhandledExceptionFilter(IN PVOID ExceptionPointers)
{
    if ( XapiCurrentTopLevelFilter )
    {
        LONG FilterReturn = (XapiCurrentTopLevelFilter)(ExceptionPointers);

        if ( FilterReturn == -1 )
        {
            return -1;
        }
    }

    return 0;
}

// Address: 0x00147CC0
// Symbol: _SetThreadPriority@8
// Status: matching
BOOL APIENTRY SetThreadPriority(
    HANDLE hThread,
    int nPriority)
{
    NTSTATUS Status;
    LONG BasePriority;
    PVOID Thread;

    Status = ObReferenceObjectByHandle(hThread,
                                       PsThreadObjectType,
                                       (PVOID *)&Thread);

    if (NT_SUCCESS(Status)) {
        BasePriority = (LONG)nPriority;

        if (BasePriority == THREAD_PRIORITY_TIME_CRITICAL) {
            BasePriority = ((HIGH_PRIORITY + 1) / 2);
        } else if (BasePriority == THREAD_PRIORITY_IDLE) {
            BasePriority = -((HIGH_PRIORITY + 1) / 2);
        }

        KeSetBasePriorityThread(Thread, BasePriority);

        ObDereferenceObject(Thread);

        return TRUE;
    } else {
        XapiSetLastNTError(Status);
        return FALSE;
    }
}

// Address: 0x00147D12
// Symbol: _GetThreadPriority@4
// Status: matching
int APIENTRY GetThreadPriority(HANDLE hThread)
{
    NTSTATUS Status;
    PVOID Thread;
    int returnvalue;

    Status = ObReferenceObjectByHandle(hThread,
                                       PsThreadObjectType,
                                       (PVOID *)&Thread);

    if (NT_SUCCESS(Status)) {
        returnvalue = (int)KeQueryBasePriorityThread(Thread);

        if (returnvalue == ((HIGH_PRIORITY + 1) / 2)) {
            returnvalue = THREAD_PRIORITY_TIME_CRITICAL;
        } else if (returnvalue == -((HIGH_PRIORITY + 1) / 2)) {
            returnvalue = THREAD_PRIORITY_IDLE;
        }

        ObDereferenceObject(Thread);

        return returnvalue;
    } else {
        XapiSetLastNTError(Status);
        return (int)THREAD_PRIORITY_ERROR_RETURN;
    }
}

// Address: 0x00147D66
// Status: matching
// The original materializes the normalized flag as a full dword before the
// push (xor eax,eax / setne al). The import is modelled with ULONG above to
// retain that caller width; the value passed is always 0 or 1.
BOOL WINAPI SetThreadPriorityBoost(
    HANDLE hThread,
    BOOL bDisablePriorityBoost)
{
    NTSTATUS Status;
    PVOID Thread;

    Status = ObReferenceObjectByHandle(hThread,
                                       PsThreadObjectType,
                                       (PVOID *)&Thread);

    if (NT_SUCCESS(Status)) {
        KeSetDisableBoostThread(Thread, bDisablePriorityBoost ? TRUE : FALSE);

        ObDereferenceObject(Thread);

        return TRUE;
    } else {
        XapiSetLastNTError(Status);
        return FALSE;
    }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's thread.obj).
BOOL WINAPI GetThreadPriorityBoost(
    HANDLE hThread,
    LPBOOL pDisablePriorityBoost)
{
    NTSTATUS Status;
    PETHREAD_X Thread;

    Status = ObReferenceObjectByHandle(hThread,
                                       PsThreadObjectType,
                                       (PVOID *)&Thread);

    if (NT_SUCCESS(Status)) {
        *pDisablePriorityBoost = Thread->DisableBoost ? TRUE : FALSE;
        ObDereferenceObject(Thread);
        return TRUE;
    } else {
        XapiSetLastNTError(Status);
        return FALSE;
    }
}

// Address: 0x00147DAC
// Status: matching
DWORD APIENTRY SuspendThread(HANDLE hThread)
{
    NTSTATUS Status;
    DWORD PreviousSuspendCount;

    Status = NtSuspendThread(hThread,&PreviousSuspendCount);

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        return (DWORD)-1;
        }
    else {
        return PreviousSuspendCount;
        }
}

// Address: 0x00147DD2
// Status: matching
DWORD APIENTRY ResumeThread(IN HANDLE hThread)
{
    NTSTATUS Status;
    DWORD PreviousSuspendCount;

    Status = NtResumeThread(hThread,&PreviousSuspendCount);

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        return (DWORD)-1;
        }
    else {
        return PreviousSuspendCount;
        }
}

// Address: 0x00147DF8
// Status: matching
VOID APIENTRY RaiseException(
    DWORD dwExceptionCode,
    DWORD dwExceptionFlags,
    DWORD nNumberOfArguments,
    CONST ULONG_PTR *lpArguments)
{
    EXCEPTION_RECORD ExceptionRecord;
    ULONG n;
    ULONG_PTR *s,*d;

    ExceptionRecord.ExceptionCode = (DWORD)dwExceptionCode;
    ExceptionRecord.ExceptionFlags = dwExceptionFlags & EXCEPTION_NONCONTINUABLE;
    ExceptionRecord.ExceptionRecord = NULL;
    ExceptionRecord.ExceptionAddress = (PVOID)RaiseException;
    if ( ARGUMENT_PRESENT(lpArguments) ) {
        n =  nNumberOfArguments;
        if ( n > EXCEPTION_MAXIMUM_PARAMETERS ) {
            n = EXCEPTION_MAXIMUM_PARAMETERS;
            }
        ExceptionRecord.NumberParameters = n;
        s = (ULONG_PTR *)lpArguments;
        d = ExceptionRecord.ExceptionInformation;
        while(n--){
            *d++ = *s++;
            }
        }
    else {
        ExceptionRecord.NumberParameters = 0;
        }
    RtlRaiseException(&ExceptionRecord);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's thread.obj).
VOID XapiDispatchAPC(
    LPVOID lpApcArgument1,
    LPVOID lpApcArgument2,
    LPVOID lpApcArgument3
    )
{
    PAPCFUNC pfnAPC;
    ULONG_PTR dwData;

    pfnAPC = (PAPCFUNC)lpApcArgument1;
    dwData = (ULONG_PTR)lpApcArgument2;

    (pfnAPC)(dwData);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's thread.obj).
DWORD WINAPI QueueUserAPC(
    PAPCFUNC pfnAPC,
    HANDLE hThread,
    ULONG_PTR dwData
    )
{
    NTSTATUS Status;

    Status = NtQueueApcThread(
                hThread,
                (PPS_APC_ROUTINE)XapiDispatchAPC,
                (PVOID)pfnAPC,
                (PVOID)dwData,
                NULL
                );

    if ( !NT_SUCCESS(Status) ) {
        return 0;
        }

    return 1;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's thread.obj).
BOOL WINAPI SwitchToThread(VOID)
{
    if ( NtYieldExecution() == STATUS_NO_YIELD_PERFORMED ) {
        return FALSE;
        }
    else {
        return TRUE;
        }
}

// Address: 0x00147E4E
// Status: matching
VOID APIENTRY ExitThread(DWORD dwExitCode)
{
    XapiCallThreadNotifyRoutines(FALSE);
    PsTerminateSystemThread(dwExitCode);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's thread.obj).
BOOL APIENTRY GetExitCodeThread(
    HANDLE hThread,
    LPDWORD lpExitCode
    )
{
    NTSTATUS Status;
    PETHREAD_X Thread;

    Status = ObReferenceObjectByHandle(hThread,
                                       PsThreadObjectType,
                                       (PVOID *)&Thread);

    if (NT_SUCCESS(Status)) {
        *lpExitCode = KeReadStateThread(Thread) ? Thread->ExitStatus : STATUS_PENDING;
        ObDereferenceObject(Thread);
        return TRUE;
    } else {
        XapiSetLastNTError(Status);
        return FALSE;
    }
}

// Address: 0x00147E60
// Symbol: _SetUnhandledExceptionFilter@4
// Status: matching
LPTOP_LEVEL_EXCEPTION_FILTER WINAPI SetUnhandledExceptionFilter(
    LPTOP_LEVEL_EXCEPTION_FILTER lpTopLevelExceptionFilter)
{
    LPTOP_LEVEL_EXCEPTION_FILTER PreviousTopLevelFilter;

    PreviousTopLevelFilter = XapiCurrentTopLevelFilter;
    XapiCurrentTopLevelFilter = lpTopLevelExceptionFilter;

    return PreviousTopLevelFilter;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's thread.obj).
BOOL WINAPI GetThreadTimes(
    HANDLE hThread,
    LPFILETIME lpCreationTime,
    LPFILETIME lpExitTime,
    LPFILETIME lpKernelTime,
    LPFILETIME lpUserTime
    )
{
    NTSTATUS Status;
    PETHREAD_X Thread;

    Status = ObReferenceObjectByHandle(hThread,
                                       PsThreadObjectType,
                                       (PVOID *)&Thread);

    if (NT_SUCCESS(Status)) {
        *((PLARGE_INTEGER)lpCreationTime) = Thread->CreateTime;

        if (KeReadStateThread(Thread)) {
            *((PLARGE_INTEGER)lpExitTime) = Thread->ExitTime;
        } else {
            ((PLARGE_INTEGER)lpExitTime)->QuadPart = 0;
        }

        ((PLARGE_INTEGER)lpKernelTime)->QuadPart = UInt32x32To64(Thread->KernelTime,
            *KeTimeIncrement);
        ((PLARGE_INTEGER)lpUserTime)->QuadPart = 0;

        ObDereferenceObject(Thread);
        return TRUE;
    } else {
        XapiSetLastNTError(Status);
        return FALSE;
    }

    return TRUE;
}

// Address: 0x00147E72
// Status: matching
VOID WINAPI XRegisterThreadNotifyRoutine(
    PXTHREAD_NOTIFICATION pThreadNotification,
    BOOL fRegister)
{
    XapiAcquireProcessLock();

    if (fRegister) {
        InsertTailList(&XapiThreadNotifyRoutineList,
            &pThreadNotification->ListEntry);
    } else {
        RemoveEntryList(&pThreadNotification->ListEntry);
    }

    XapiReleaseProcessLock();
}

/* The kernel's inline accessors (ntos.h) and xapip.h's XapiIsXapiThread read the PCR (fs:[24h]
   IRQL, fs:[28h] current thread). They are statics of the object; their out-of-line copies sit
   here, ahead of XapiThreadStartup, in xapilib's thread.obj. */
#define DISPATCH_LEVEL 2

// Layout: stand-in (the kernel header's PCR readers written here and forced inline, over padded views of KTHREAD, KPROCESS and ETHREAD)
static __forceinline UCHAR __stdcall KeGetCurrentIrql(void)
{
    __asm movzx eax, byte ptr fs:[24h]
}

static __forceinline KTHREAD_TLS * __stdcall KeGetCurrentThread(void)
{
    __asm mov eax, fs:[28h]
}

static __forceinline BOOL __stdcall XapiIsXapiThread(void)
{
    return (KeGetCurrentIrql() < DISPATCH_LEVEL &&
        KeGetCurrentThread()->TlsData != NULL);
}

// Address: 0x00147EBB
// Status: matching
// Thread entry stub: sets up the TLS data block of the new thread, calls the notify
// routines around the user start routine and terminates the thread. Wrapped in
// __try/__except(UnhandledExceptionFilter(...)).
VOID WINAPI XapiThreadStartup(
    IN PVOID StartRoutine,
    IN PVOID StartContext)
{
    DWORD dwExitCode;

    __try
    {
        PULONG TlsData;
        DWORD RawDataSize;

        TlsData = (PULONG)KeGetCurrentThread()->TlsData + 1;
        TlsData[-1] = (ULONG_PTR)TlsData;

        RawDataSize = _tls_used.EndAddressOfRawData - _tls_used.StartAddressOfRawData;
        RtlCopyMemory(TlsData, (PVOID)_tls_used.StartAddressOfRawData,
            RawDataSize);

        if (_tls_used.SizeOfZeroFill != 0) {
            RtlZeroMemory((PBYTE)TlsData + RawDataSize, _tls_used.SizeOfZeroFill);
        }

        XapiCallThreadNotifyRoutines(TRUE);

        dwExitCode = (*(LPTHREAD_START_ROUTINE)StartRoutine)(StartContext);

        XapiCallThreadNotifyRoutines(FALSE);
    }
    __except (UnhandledExceptionFilter(GetExceptionInformation()))
    {
    }

    PsTerminateSystemThread(dwExitCode);
}

// Address: 0x00147F53
// Status: matching
HANDLE APIENTRY CreateThread(
    LPSECURITY_ATTRIBUTES lpThreadAttributes,
    DWORD dwStackSize,
    LPTHREAD_START_ROUTINE lpStartAddress,
    LPVOID lpParameter,
    DWORD dwCreationFlags,
    LPDWORD lpThreadId)
{
    NTSTATUS Status;
    HANDLE Handle;

    if (dwStackSize == 0) {
        dwStackSize = XeImageHeader()->SizeOfStackCommit;
    }

    Status = PsCreateSystemThreadEx(
                &Handle,
                0,
                dwStackSize,
                XapiTlsSize,
                (PHANDLE)lpThreadId,
                (PKSTART_ROUTINE)lpStartAddress,
                lpParameter,
                (BOOLEAN)((dwCreationFlags & CREATE_SUSPENDED) ? TRUE : FALSE),
                FALSE,
                (PKSYSTEM_ROUTINE)XapiThreadStartup
                );

    if (!NT_SUCCESS(Status)) {
        XapiSetLastNTError(Status);
        return NULL;
    }

    return Handle;
}

// Address: 0x00147FA7
// Status: matching
DWORD APIENTRY GetCurrentThreadId(VOID)
{
    return KeGetCurrentThread()->UniqueThread;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's thread.obj).
// Retail: the RIP on an invalid dwMilliseconds compiles to nothing.
VOID WINAPI XSetProcessQuantumLength(
    IN DWORD dwMilliseconds
    )
{
    LONG ThreadQuantum;

    ThreadQuantum = dwMilliseconds * CLOCK_QUANTUM_DECREMENT;

    ((PETHREAD_X)KeGetCurrentThread())->Process->ThreadQuantum = ThreadQuantum;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's thread.obj).
DWORD WINAPI XGetProcessQuantumLength(VOID)
{
    LONG ThreadQuantum;

    ThreadQuantum = ((PETHREAD_X)KeGetCurrentThread())->Process->ThreadQuantum;

    return ThreadQuantum / CLOCK_QUANTUM_DECREMENT;
}

extern LPTOP_LEVEL_EXCEPTION_FILTER XapiCurrentTopLevelFilter;

extern DWORD XapiTlsSize;

