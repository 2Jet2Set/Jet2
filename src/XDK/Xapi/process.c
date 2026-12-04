// CompileFlags: /O1giy /Gz /Gy
/* XAPI process.c: the pointer probe functions IsBadReadPtr, IsBadWritePtr,
   IsBadCodePtr and, unused and dropped by /OPT:REF, IsBadStringPtrW and
   IsBadStringPtrA.  process.c
; the whole object of xapilib is defined here. */
#include "xapip.h"

// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned long UINT_PTR;
typedef const WCHAR *LPCWSTR;
typedef int (__stdcall *FARPROC)();
#define PAGE_SIZE 0x1000
#define EXCEPTION_EXECUTE_HANDLER 1
#define WINAPI __stdcall

// Address: 0x00182BBB
// Status: matching
BOOL WINAPI IsBadReadPtr(
    CONST VOID *lp,
    UINT_PTR cb
    )
{
    PSTR EndAddress;
    PSTR StartAddress;

    if (cb != 0) {

        // A NULL pointer is always bad.
        if (lp == NULL) {
            return TRUE;
        }

        StartAddress = (PSTR)lp;

        EndAddress = StartAddress + cb - 1;
        if (EndAddress < StartAddress) {
            return TRUE;
        }
        else {
            __try {
                *(volatile CHAR *)StartAddress;
                StartAddress = (PCHAR)((ULONG_PTR)StartAddress & (~((LONG)PAGE_SIZE - 1)));
                EndAddress = (PCHAR)((ULONG_PTR)EndAddress & (~((LONG)PAGE_SIZE - 1)));
                while (StartAddress != EndAddress) {
                    StartAddress = StartAddress + PAGE_SIZE;
                    *(volatile CHAR *)StartAddress;
                }
            }
            __except (EXCEPTION_EXECUTE_HANDLER) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

// Address: 0x00182C20
// Status: matching
BOOL WINAPI IsBadWritePtr(
    LPVOID lp,
    UINT_PTR cb
    )
{
    PSTR EndAddress;
    PSTR StartAddress;

    if (cb != 0) {

        // A NULL pointer is always bad.
        if (lp == NULL) {
            return TRUE;
        }

        StartAddress = (PCHAR)lp;

        EndAddress = StartAddress + cb - 1;
        if (EndAddress < StartAddress) {
            return TRUE;
        }
        else {
            __try {
                *(volatile CHAR *)StartAddress = *(volatile CHAR *)StartAddress;
                StartAddress = (PCHAR)((ULONG_PTR)StartAddress & (~((LONG)PAGE_SIZE - 1)));
                EndAddress = (PCHAR)((ULONG_PTR)EndAddress & (~((LONG)PAGE_SIZE - 1)));
                while (StartAddress != EndAddress) {
                    StartAddress = StartAddress + PAGE_SIZE;
                    *(volatile CHAR *)StartAddress = *(volatile CHAR *)StartAddress;
                }
            }
            __except (EXCEPTION_EXECUTE_HANDLER) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

// Same as IsBadReadPtr with a length of 1.
// Address: 0x00182C89
// Status: matching
BOOL WINAPI IsBadCodePtr(
    FARPROC lpfn
    )
{
    return IsBadReadPtr((LPVOID)lpfn, 1);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's process.obj).
BOOL WINAPI IsBadStringPtrW(
    LPCWSTR lpsz,
    UINT_PTR cchMax
    )
{
    LPCWSTR EndAddress;
    LPCWSTR StartAddress;
    WCHAR c;

    if (cchMax != 0) {

        if (lpsz == NULL) {
            return TRUE;
        }

        StartAddress = lpsz;

        EndAddress = (LPCWSTR)((PSTR)StartAddress + (cchMax*sizeof(WCHAR)) - sizeof(WCHAR));
        __try {
            c = *(volatile WCHAR *)StartAddress;
            while (c && StartAddress != EndAddress) {
                StartAddress++;
                c = *(volatile WCHAR *)StartAddress;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return TRUE;
        }
    }
    return FALSE;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's process.obj).
BOOL WINAPI IsBadStringPtrA(
    LPCSTR lpsz,
    UINT_PTR cchMax
    )
{
    LPCSTR EndAddress;
    LPCSTR StartAddress;
    CHAR c;

    if (cchMax != 0) {

        if (lpsz == NULL) {
            return TRUE;
        }

        StartAddress = lpsz;

        EndAddress = (LPCSTR)((PSTR)StartAddress + (cchMax*sizeof(CHAR)) - sizeof(CHAR));
        __try {
            c = *(volatile CHAR *)StartAddress;
            while (c && StartAddress != EndAddress) {
                StartAddress++;
                c = *(volatile CHAR *)StartAddress;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return TRUE;
        }
    }
    return FALSE;
}
