// CompileFlags: /O1giy /Gz /Gy
/* XAPI synch.c: events, waits and Sleep over the Nt synchronization services.
   synch.c. */
#include "xapip.h"

// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
extern void *__cdecl memcpy(void *, const void *, unsigned int);

// Address: 0x00145AC5
// Status: matching
HANDLE APIENTRY CreateEventA(
    LPSECURITY_ATTRIBUTES lpEventAttributes,
    BOOL bManualReset,
    BOOL bInitialState,
    PCOSTR lpName)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    POBJECT_ATTRIBUTES pObja;
    HANDLE Handle;
    OBJECT_STRING ObjectName;

    if ( ARGUMENT_PRESENT(lpName) ) {
        pObja = XapiFormatObjectAttributes(&Obja,&ObjectName,lpName);
        }
    else {
        pObja = NULL;
        }

    Status = NtCreateEvent(
                &Handle,
                pObja,
                bManualReset ? NotificationEvent : SynchronizationEvent,
                (BOOLEAN)bInitialState
                );

    if ( NT_SUCCESS(Status) ) {
        if ( Status == STATUS_OBJECT_NAME_EXISTS ) {
            SetLastError(ERROR_ALREADY_EXISTS);
            }
        else {
            SetLastError(0);
            }
        return Handle;
        }
    else {
        XapiSetLastNTError(Status);
        return NULL;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
HANDLE APIENTRY OpenEventA(
    DWORD dwDesiredAccess,
    BOOL bInheritHandle,
    PCOSTR lpName)
{
    OBJECT_ATTRIBUTES Obja;
    OBJECT_STRING ObjectName;
    NTSTATUS Status;
    HANDLE Object;

    if ( !lpName ) {
        XapiSetLastNTError(STATUS_INVALID_PARAMETER);
        return NULL;
        }

    RtlInitObjectString(&ObjectName,lpName);

    InitializeObjectAttributes(
        &Obja,
        &ObjectName,
        0,
        ObWin32NamedObjectsDirectory(),
        NULL
        );

    Status = ObOpenObjectByName(&Obja,
                                ExEventObjectType,
                                NULL,
                                &Object);

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        return NULL;
        }
    return Object;
}

// Address: 0x00145B26
// Status: matching
BOOL WINAPI SetEvent(HANDLE hEvent)
{
    NTSTATUS Status;

    Status = NtSetEvent(hEvent,NULL);
    if ( NT_SUCCESS(Status) ) {
        return TRUE;
        }
    else {
        XapiSetLastNTError(Status);
        return FALSE;
        }
}

// Address: 0x00145B46
// Status: matching
BOOL WINAPI ResetEvent(HANDLE hEvent)
{
    NTSTATUS Status;

    Status = NtClearEvent(hEvent);
    if ( NT_SUCCESS(Status) ) {
        return TRUE;
        }
    else {
        XapiSetLastNTError(Status);
        return FALSE;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
BOOL WINAPI PulseEvent(HANDLE hEvent)
{
    NTSTATUS Status;

    Status = NtPulseEvent(hEvent,NULL);
    if ( NT_SUCCESS(Status) ) {
        return TRUE;
        }
    else {
        XapiSetLastNTError(Status);
        return FALSE;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
HANDLE APIENTRY CreateSemaphoreA(
    LPSECURITY_ATTRIBUTES lpSemaphoreAttributes,
    LONG lInitialCount,
    LONG lMaximumCount,
    PCOSTR lpName)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    POBJECT_ATTRIBUTES pObja;
    HANDLE Handle;
    OBJECT_STRING ObjectName;

    if ( ARGUMENT_PRESENT(lpName) ) {
        pObja = XapiFormatObjectAttributes(&Obja,&ObjectName,lpName);
        }
    else {
        pObja = NULL;
        }

    Status = NtCreateSemaphore(
                &Handle,
                pObja,
                lInitialCount,
                lMaximumCount
                );

    if ( NT_SUCCESS(Status) ) {
        if ( Status == STATUS_OBJECT_NAME_EXISTS ) {
            SetLastError(ERROR_ALREADY_EXISTS);
            }
        else {
            SetLastError(0);
            }
        return Handle;
        }
    else {
        XapiSetLastNTError(Status);
        return NULL;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
HANDLE APIENTRY OpenSemaphoreA(
    DWORD dwDesiredAccess,
    BOOL bInheritHandle,
    PCOSTR lpName)
{
    OBJECT_ATTRIBUTES Obja;
    OBJECT_STRING ObjectName;
    NTSTATUS Status;
    HANDLE Object;

    if ( !lpName ) {
        XapiSetLastNTError(STATUS_INVALID_PARAMETER);
        return NULL;
        }

    RtlInitObjectString(&ObjectName,lpName);

    InitializeObjectAttributes(
        &Obja,
        &ObjectName,
        0,
        ObWin32NamedObjectsDirectory(),
        NULL
        );

    Status = ObOpenObjectByName(&Obja,
                                ExSemaphoreObjectType,
                                NULL,
                                &Object);

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        return NULL;
        }
    return Object;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
BOOL WINAPI ReleaseSemaphore(
    HANDLE hSemaphore,
    LONG lReleaseCount,
    LPLONG lpPreviousCount)
{
    NTSTATUS Status;

    Status = NtReleaseSemaphore(hSemaphore,lReleaseCount,lpPreviousCount);
    if ( NT_SUCCESS(Status) ) {
        return TRUE;
        }
    else {
        XapiSetLastNTError(Status);
        return FALSE;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
HANDLE APIENTRY CreateMutexA(
    LPSECURITY_ATTRIBUTES lpMutexAttributes,
    BOOL bInitialOwner,
    PCOSTR lpName)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    POBJECT_ATTRIBUTES pObja;
    HANDLE Handle;
    OBJECT_STRING ObjectName;

    if ( ARGUMENT_PRESENT(lpName) ) {
        pObja = XapiFormatObjectAttributes(&Obja,&ObjectName,lpName);
        }
    else {
        pObja = NULL;
        }

    Status = NtCreateMutant(
                &Handle,
                pObja,
                (BOOLEAN)bInitialOwner
                );

    if ( NT_SUCCESS(Status) ) {
        if ( Status == STATUS_OBJECT_NAME_EXISTS ) {
            SetLastError(ERROR_ALREADY_EXISTS);
            }
        else {
            SetLastError(0);
            }
        return Handle;
        }
    else {
        XapiSetLastNTError(Status);
        return NULL;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
HANDLE APIENTRY OpenMutexA(
    DWORD dwDesiredAccess,
    BOOL bInheritHandle,
    PCOSTR lpName)
{
    OBJECT_ATTRIBUTES Obja;
    OBJECT_STRING ObjectName;
    NTSTATUS Status;
    HANDLE Object;

    if ( !lpName ) {
        XapiSetLastNTError(STATUS_INVALID_PARAMETER);
        return NULL;
        }

    RtlInitObjectString(&ObjectName,lpName);

    InitializeObjectAttributes(
        &Obja,
        &ObjectName,
        0,
        ObWin32NamedObjectsDirectory(),
        NULL
        );

    Status = ObOpenObjectByName(&Obja,
                                ExMutantObjectType,
                                NULL,
                                &Object);

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        return NULL;
        }
    return Object;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
BOOL WINAPI ReleaseMutex(HANDLE hMutex)
{
    NTSTATUS Status;

    Status = NtReleaseMutant(hMutex,NULL);
    if ( NT_SUCCESS(Status) ) {
        return TRUE;
        }
    else {
        XapiSetLastNTError(Status);
        return FALSE;
        }
}

// Address: 0x00145B64
// Status: matching
DWORD APIENTRY WaitForSingleObjectEx(
    HANDLE hHandle,
    DWORD dwMilliseconds,
    BOOL bAlertable)
{
    NTSTATUS Status;
    LARGE_INTEGER TimeOut;
    PLARGE_INTEGER pTimeOut;

    pTimeOut = XapiFormatTimeOut(&TimeOut,dwMilliseconds);
rewait:
    Status = NtWaitForSingleObjectEx(hHandle,
                                     UserMode,
                                     (BOOLEAN)bAlertable,
                                     pTimeOut);

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        Status = (NTSTATUS)0xffffffff;
        }
    else {
        if ( bAlertable && Status == STATUS_ALERTED ) {
            goto rewait;
            }
        }
    return (DWORD)Status;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
DWORD WINAPI SignalObjectAndWait(
    HANDLE hObjectToSignal,
    HANDLE hObjectToWaitOn,
    DWORD dwMilliseconds,
    BOOL bAlertable)
{
    NTSTATUS Status;
    LARGE_INTEGER TimeOut;
    PLARGE_INTEGER pTimeOut;

    pTimeOut = XapiFormatTimeOut(&TimeOut,dwMilliseconds);
rewait:
    Status = NtSignalAndWaitForSingleObjectEx(
                hObjectToSignal,
                hObjectToWaitOn,
                UserMode,
                (BOOLEAN)bAlertable,
                pTimeOut
                );

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        Status = (NTSTATUS)0xffffffff;
        }
    else {
        if ( bAlertable && Status == STATUS_ALERTED ) {
            goto rewait;
            }
        }
    return (DWORD)Status;
}

// Address: 0x00145BA8
// Status: matching
// The original sign-extends (CHAR)nCount (movsx esi) before the push, so the 4134
// NtWaitForMultipleObjectsEx takes a 32-bit count (declared ULONG in xapip.h).
DWORD APIENTRY WaitForMultipleObjectsEx(
    DWORD nCount,
    CONST HANDLE *lpHandles,
    BOOL bWaitAll,
    DWORD dwMilliseconds,
    BOOL bAlertable)
{
    NTSTATUS Status;
    LARGE_INTEGER TimeOut;
    PLARGE_INTEGER pTimeOut;
    HANDLE HandleArray[MAXIMUM_WAIT_OBJECTS];
    CHAR Count;
    WAIT_TYPE WaitType;

    if (nCount > MAXIMUM_WAIT_OBJECTS) {
        XapiSetLastNTError(STATUS_INVALID_PARAMETER);
        return (DWORD)0xffffffff;
    }

    memcpy(HandleArray,(LPVOID)lpHandles,nCount*sizeof(HANDLE));

    pTimeOut = XapiFormatTimeOut(&TimeOut,dwMilliseconds);
    Count = (CHAR)nCount;
    WaitType = bWaitAll ? WaitAll : WaitAny;
rewait:
    Status = NtWaitForMultipleObjectsEx(
                 Count,
                 HandleArray,
                 WaitType,
                 UserMode,
                 (BOOLEAN)bAlertable,
                 pTimeOut
                 );

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        Status = (NTSTATUS)0xffffffff;
        }
    else {
        if ( bAlertable && Status == STATUS_ALERTED ) {
            goto rewait;
            }
        }
    return (DWORD)Status;
}

// Address: 0x00145C28
// Status: matching
DWORD APIENTRY SleepEx(
    DWORD dwMilliseconds,
    BOOL bAlertable)
{
    LARGE_INTEGER TimeOut;
    PLARGE_INTEGER pTimeOut;
    NTSTATUS Status;

    pTimeOut = XapiFormatTimeOut(&TimeOut,dwMilliseconds);
    if (pTimeOut == NULL) {
        TimeOut.LowPart = 0x0;
        TimeOut.HighPart = 0x80000000;
        pTimeOut = &TimeOut;
        }

rewait:
    Status = KeDelayExecutionThread(
                UserMode,
                (BOOLEAN)bAlertable,
                pTimeOut
                );
    if ( bAlertable && Status == STATUS_ALERTED ) {
        goto rewait;
        }

    return Status == STATUS_USER_APC ? WAIT_IO_COMPLETION : 0;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
HANDLE WINAPI CreateWaitableTimerA(
    LPSECURITY_ATTRIBUTES lpTimerAttributes,
    BOOL bManualReset,
    PCOSTR lpTimerName)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    POBJECT_ATTRIBUTES pObja;
    HANDLE Handle;
    OBJECT_STRING ObjectName;

    if ( ARGUMENT_PRESENT(lpTimerName) ) {
        pObja = XapiFormatObjectAttributes(&Obja,&ObjectName,lpTimerName);
        }
    else {
        pObja = NULL;
        }

    Status = NtCreateTimer(
                &Handle,
                pObja,
                bManualReset ? NotificationTimer : SynchronizationTimer
                );

    if ( NT_SUCCESS(Status) ) {
        if ( Status == STATUS_OBJECT_NAME_EXISTS ) {
            SetLastError(ERROR_ALREADY_EXISTS);
            }
        else {
            SetLastError(0);
            }
        return Handle;
        }
    else {
        XapiSetLastNTError(Status);
        return NULL;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
HANDLE WINAPI OpenWaitableTimerA(
    DWORD dwDesiredAccess,
    BOOL bInheritHandle,
    PCOSTR lpTimerName)
{
    OBJECT_ATTRIBUTES Obja;
    OBJECT_STRING ObjectName;
    NTSTATUS Status;
    HANDLE Object;

    if ( !lpTimerName ) {
        XapiSetLastNTError(STATUS_INVALID_PARAMETER);
        return NULL;
        }

    RtlInitObjectString(&ObjectName,lpTimerName);

    InitializeObjectAttributes(
        &Obja,
        &ObjectName,
        0,
        ObWin32NamedObjectsDirectory(),
        NULL
        );

    Status = ObOpenObjectByName(&Obja,
                                ExTimerObjectType,
                                NULL,
                                &Object);

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        return NULL;
        }
    return Object;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
BOOL WINAPI SetWaitableTimer(
    HANDLE hTimer,
    const LARGE_INTEGER *lpDueTime,
    LONG lPeriod,
    PTIMERAPCROUTINE pfnCompletionRoutine,
    LPVOID lpArgToCompletionRoutine,
    BOOL fResume)
{
    NTSTATUS Status;

    Status = NtSetTimerEx(
                hTimer,
                (PLARGE_INTEGER)lpDueTime,
                (PTIMER_APC_ROUTINE)pfnCompletionRoutine,
                UserMode,
                lpArgToCompletionRoutine,
                (BOOLEAN) fResume,
                lPeriod,
                NULL
                );

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        return FALSE;
        }
    else {
        if ( Status == STATUS_TIMER_RESUME_IGNORED ) {
            SetLastError(ERROR_NOT_SUPPORTED);
            }
        else {
            SetLastError(0);
            }
        return TRUE;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's synch.obj).
BOOL WINAPI CancelWaitableTimer(HANDLE hTimer)
{
    NTSTATUS Status;

    Status = NtCancelTimer(hTimer,NULL);
    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        return FALSE;
        }
    else {
        return TRUE;
        }
}

// Address: 0x00145C7A
// Symbol: _WaitForSingleObject@8
// Status: matching
DWORD APIENTRY WaitForSingleObject(
    HANDLE hHandle,
    DWORD dwMilliseconds)
{
    return WaitForSingleObjectEx(hHandle,dwMilliseconds,FALSE);
}

// Address: 0x00145C8C
// Symbol: _WaitForMultipleObjects@16
// Status: matching
DWORD APIENTRY WaitForMultipleObjects(
    DWORD nCount,
    CONST HANDLE *lpHandles,
    BOOL bWaitAll,
    DWORD dwMilliseconds)
{
    return WaitForMultipleObjectsEx(nCount,lpHandles,bWaitAll,dwMilliseconds,FALSE);
}

// Address: 0x00145CA6
// Symbol: _Sleep@4
// Status: matching
VOID APIENTRY Sleep(DWORD dwMilliseconds)
{
    SleepEx(dwMilliseconds,FALSE);
}
