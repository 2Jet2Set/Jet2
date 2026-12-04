// CompileFlags: /O1giy /Gz /Gy
/* XAPI error.c: per-thread last error code.
   error.c.
   The retail build keeps the PCR reads of XapiIsXapiThread (the XDBGERR
   report is compiled out, the inline asm of KeGetCurrentIrql/KeGetCurrentThread
   stays). */
#include "fold_error.h"
#include "xapip.h"

extern ULONG _tls_index;

// Layout: stand-in (the kernel header's PCR readers written here and forced inline, with a padded stand-in for KTHREAD)
/* ntos.h: current IRQL and thread are read through the PCR (fs:[24h], fs:[28h]). */
__forceinline UCHAR KeGetCurrentIrql(void)
{
    __asm movzx eax, byte ptr fs:[24h]
}

typedef struct _KTHREAD_TLS { char pad_0x00[0x28]; PVOID TlsData; } KTHREAD_TLS, *PKTHREAD_TLS;

__forceinline PKTHREAD_TLS KeGetCurrentThread(void)
{
    __asm mov eax, fs:[28h]
}

#define DISPATCH_LEVEL 2

__forceinline BOOL XapiIsXapiThread()
{
    return (KeGetCurrentIrql() < DISPATCH_LEVEL &&
        KeGetCurrentThread()->TlsData != NULL);
}

NTKERNELAPI ULONG NTAPI RtlNtStatusToDosError(NTSTATUS);

__declspec(thread) DWORD XapiLastErrorCode = 0;

// Address: 0x00146401
// Status: matching
DWORD WINAPI GetLastError(VOID)
{
    if (!XapiIsXapiThread())
    {
    }
    return XapiLastErrorCode;
}

// Address: 0x00146429
// Status: matching
VOID WINAPI SetLastError(DWORD dwErrCode)
{
    if (!XapiIsXapiThread())
    {
    }
    XapiLastErrorCode = (ULONG)dwErrCode;
}

// Address: 0x00146457
// Status: matching
ULONG XapiSetLastNTError(IN NTSTATUS Status)
{
    ULONG dwErrorCode;

    dwErrorCode = RtlNtStatusToDosError( Status );
    SetLastError( dwErrorCode );
    return( dwErrorCode );
}

/* The unused completion-port and overlapped APIs below are in xapilib's error.obj
   but not in the image.  The kernel calls they use are xboxkrnl imports. */
// Layout: stand-in (the file's own typedefs, constants and prototypes stand for the SDK headers it included)
typedef struct _FILE_COMPLETION_INFORMATION { HANDLE Port; PVOID Key; } FILE_COMPLETION_INFORMATION;
#define IO_COMPLETION_ALL_ACCESS 0x001F0003
#define FileCompletionInformation 30
#define STATUS_SUCCESS ((NTSTATUS)0x00000000L)
#define STATUS_TIMEOUT ((NTSTATUS)0x00000102L)
#define WAIT_TIMEOUT 258
#define ERROR_IO_INCOMPLETE 996
#define INFINITE 0xFFFFFFFF
typedef ULONG_PTR *PULONG_PTR;
NTKERNELAPI NTSTATUS NTAPI NtCreateIoCompletion(HANDLE *, ACCESS_MASK, POBJECT_ATTRIBUTES, ULONG);
NTKERNELAPI NTSTATUS NTAPI NtSetIoCompletion(HANDLE, PVOID, PVOID, NTSTATUS, ULONG);
NTKERNELAPI NTSTATUS NTAPI NtRemoveIoCompletion(HANDLE, PVOID *, PVOID *, IO_STATUS_BLOCK *, PLARGE_INTEGER);
NTKERNELAPI NTSTATUS NTAPI NtSetInformationFile(HANDLE, IO_STATUS_BLOCK *, PVOID, ULONG, ULONG);
DWORD APIENTRY WaitForSingleObject(HANDLE hHandle, DWORD dwMilliseconds);

// Not in the image: unused, dropped by /OPT:REF (in xapilib's error.obj).
HANDLE
WINAPI
CreateIoCompletionPort(
    HANDLE FileHandle,
    HANDLE ExistingCompletionPort,
    ULONG_PTR CompletionKey,
    DWORD NumberOfConcurrentThreads
    )
{
    NTSTATUS Status;
    HANDLE Port;
    IO_STATUS_BLOCK IoSb;
    FILE_COMPLETION_INFORMATION CompletionInfo;

    Port = ExistingCompletionPort;
    if ( !ARGUMENT_PRESENT(ExistingCompletionPort) ) {
        Status = NtCreateIoCompletion (
                    &Port,
                    IO_COMPLETION_ALL_ACCESS,
                    NULL,
                    NumberOfConcurrentThreads
                    );
        if ( !NT_SUCCESS(Status) ) {
            XapiSetLastNTError(Status);
            return NULL;
            }
        }

    if ( FileHandle != INVALID_HANDLE_VALUE ) {
        CompletionInfo.Port = Port;
        CompletionInfo.Key = (PVOID)CompletionKey;

        Status = NtSetInformationFile(
                    FileHandle,
                    &IoSb,
                    &CompletionInfo,
                    sizeof(CompletionInfo),
                    FileCompletionInformation
                    );
        if ( !NT_SUCCESS(Status) ) {
            XapiSetLastNTError(Status);
            if ( !ARGUMENT_PRESENT(ExistingCompletionPort) ) {
                NtClose(Port);
                }
            return NULL;
            }
        }
    else {

        //
        // file handle is INVALID_HANDLE_VALUE. Usually this is
        // used to create a new unassociated completion port.
        //
        // Special case here to see if existing completion port was
        // specified and fail if it is
        //

        if ( ARGUMENT_PRESENT(ExistingCompletionPort) ) {
            Port = NULL;
            XapiSetLastNTError(STATUS_INVALID_PARAMETER);
            }
        }
    return Port;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's error.obj).
BOOL
WINAPI
PostQueuedCompletionStatus(
    HANDLE CompletionPort,
    DWORD dwNumberOfBytesTransferred,
    ULONG_PTR dwCompletionKey,
    LPOVERLAPPED lpOverlapped
    )
{
    NTSTATUS Status;
    BOOL rv;

    rv = TRUE;
    Status = NtSetIoCompletion(
                CompletionPort,
                (PVOID)dwCompletionKey,
                (PVOID)lpOverlapped,
                STATUS_SUCCESS,
                dwNumberOfBytesTransferred
                );

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        rv = FALSE;
        }
    return rv;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's error.obj).
BOOL
WINAPI
GetQueuedCompletionStatus(
    HANDLE CompletionPort,
    LPDWORD lpNumberOfBytesTransferred,
    PULONG_PTR lpCompletionKey,
    LPOVERLAPPED *lpOverlapped,
    DWORD dwMilliseconds
    )
{
    LARGE_INTEGER TimeOut;
    PLARGE_INTEGER pTimeOut;
    IO_STATUS_BLOCK IoSb;
    NTSTATUS Status;
    LPOVERLAPPED LocalOverlapped;
    BOOL rv;

    pTimeOut = XapiFormatTimeOut(&TimeOut,dwMilliseconds);
    Status = NtRemoveIoCompletion(
                CompletionPort,
                (PVOID *)lpCompletionKey,
                (PVOID *)&LocalOverlapped,
                &IoSb,
                pTimeOut
                );

    if ( !NT_SUCCESS(Status) || Status == STATUS_TIMEOUT ) {
        *lpOverlapped = NULL;
        if ( Status == STATUS_TIMEOUT ) {
            SetLastError(WAIT_TIMEOUT);
            }
        else {
            XapiSetLastNTError(Status);
            }
        rv = FALSE;
        }
    else {
        *lpOverlapped = LocalOverlapped;

        *lpNumberOfBytesTransferred = (DWORD)IoSb.Information;

        if ( !NT_SUCCESS(IoSb.Status) ){
            XapiSetLastNTError( IoSb.Status );
            rv = FALSE;
            }
        else {
            rv = TRUE;
            }
        }
    return rv;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's error.obj).
BOOL
WINAPI
GetOverlappedResult(
    HANDLE hFile,
    LPOVERLAPPED lpOverlapped,
    LPDWORD lpNumberOfBytesTransferred,
    BOOL bWait
    )
{
    DWORD WaitReturn;

    //
    // Did caller specify an event to the original operation or was the
    // default (file handle) used?
    //

    if (lpOverlapped->Internal == (DWORD)STATUS_PENDING ) {
        if ( bWait ) {
            WaitReturn = WaitForSingleObject(
                            ( lpOverlapped->hEvent != NULL ) ?
                                lpOverlapped->hEvent : hFile,
                            INFINITE
                            );
            }
        else {
            WaitReturn = WAIT_TIMEOUT;
            }

        if ( WaitReturn == WAIT_TIMEOUT ) {
            //  !bWait and event in not signalled state
            SetLastError( ERROR_IO_INCOMPLETE );
            return FALSE;
            }

        if ( WaitReturn != 0 ) {
             return FALSE;    // WaitForSingleObject calls XapiSetLastError
             }
        }

    *lpNumberOfBytesTransferred = (DWORD)lpOverlapped->InternalHigh;

    if ( NT_SUCCESS((NTSTATUS)lpOverlapped->Internal) ){
        return TRUE;
        }
    else {
        XapiSetLastNTError( (NTSTATUS)lpOverlapped->Internal );
        return FALSE;
        }
}
