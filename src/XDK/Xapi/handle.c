// CompileFlags: /O1giy /Gz /Gy
/* XAPI handle.c: CloseHandle.
   handle.c. */
#include "fold_handle.h"
#include "xapip.h"

// Address: 0x00145585
// Status: matching
BOOL WINAPI CloseHandle(HANDLE hObject)
{
    NTSTATUS Status;

    Status = NtClose(hObject);
    if ( NT_SUCCESS(Status) ) {
        return TRUE;
        }
    else {
        XapiSetLastNTError(Status);
        return FALSE;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's handle.obj).
BOOL WINAPI DuplicateHandle(
    HANDLE hSourceProcessHandle,
    HANDLE hSourceHandle,
    HANDLE hTargetProcessHandle,
    LPHANDLE lpTargetHandle,
    DWORD dwDesiredAccess,
    BOOL bInheritHandle,
    DWORD dwOptions)
{
    NTSTATUS Status;

    Status = NtDuplicateObject(hSourceHandle, lpTargetHandle, dwOptions);
    if ( NT_SUCCESS(Status) ) {
        return TRUE;
        }
    else {
        XapiSetLastNTError(Status);
        return FALSE;
        }
}
