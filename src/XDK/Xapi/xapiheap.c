// CompileFlags: /O1giy /Gz /Gy
/* XAPI xapiheap.c: Win32 heap APIs mapped to the Rtl heap.
   xapiheap.c.
   Only HeapDestroy, HeapFree, GetProcessHeap, GlobalAlloc and LocalFree are in the image;
   the rest of xapilib's xapiheap.obj is defined too, unused and dropped by /OPT:REF. */
#include "fold_xapiheap.h"
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned char BOOLEAN;
typedef unsigned long ULONG, DWORD, UINT, SIZE_T;
typedef int BOOL;
typedef void *HANDLE, *PVOID, *LPVOID, *HLOCAL, *HGLOBAL;
typedef const void *LPCVOID;
#define NULL 0
#define TRUE 1
#define FALSE 0
#define WINAPI __stdcall
#define ERROR_INVALID_HANDLE 6
#define GMEM_ZEROINIT 0x40
#define HEAP_ZERO_MEMORY 8
#define GMEM_MOVEABLE 0x0002
#define LMEM_MOVEABLE 0x0002
#define LMEM_ZEROINIT 0x0040
#define HEAP_NO_SERIALIZE 0x00000001
#define HEAP_GROWABLE 0x00000002
#define HEAP_GENERATE_EXCEPTIONS 0x00000004
#define HEAP_REALLOC_IN_PLACE_ONLY 0x00000010
#define HEAP_CLASS_1 0x00001000
#define PAGE_SIZE 0x1000
#define ERROR_NOT_ENOUGH_MEMORY 8L

PVOID WINAPI RtlAllocateHeap(PVOID HeapHandle, ULONG Flags, ULONG Size);
BOOLEAN WINAPI RtlFreeHeap(PVOID HeapHandle, ULONG Flags, PVOID BaseAddress);
PVOID WINAPI RtlDestroyHeap(PVOID HeapHandle);
PVOID WINAPI RtlCreateHeap(ULONG Flags, PVOID HeapBase, SIZE_T ReserveSize, SIZE_T CommitSize, PVOID Lock, PVOID Parameters);
PVOID WINAPI RtlReAllocateHeap(PVOID HeapHandle, ULONG Flags, PVOID BaseAddress, SIZE_T Size);
ULONG WINAPI RtlSizeHeap(PVOID HeapHandle, ULONG Flags, PVOID BaseAddress);
void WINAPI SetLastError(DWORD dwError);

extern HANDLE XapiProcessHeap;

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xapiheap.obj).
HANDLE WINAPI HeapCreate(DWORD flOptions, SIZE_T dwInitialSize, SIZE_T dwMaximumSize)
{
    HANDLE hHeap;
    ULONG GrowthThreshold;
    ULONG Flags;

    Flags = (flOptions & (HEAP_GENERATE_EXCEPTIONS | HEAP_NO_SERIALIZE)) | HEAP_CLASS_1;

    GrowthThreshold = 0;
    if (dwMaximumSize < PAGE_SIZE) {
        if (dwMaximumSize == 0) {
            GrowthThreshold = PAGE_SIZE * 16;
            Flags |= HEAP_GROWABLE;
            }
        else {
            dwMaximumSize = PAGE_SIZE;
            }
        }

    if (GrowthThreshold == 0 && dwInitialSize > dwMaximumSize) {
        dwMaximumSize = dwInitialSize;
        }

    hHeap = (HANDLE)RtlCreateHeap( Flags,
                                   NULL,
                                   dwMaximumSize,
                                   dwInitialSize,
                                   0,
                                   NULL
                                 );
    if (hHeap == NULL) {
        SetLastError( ERROR_NOT_ENOUGH_MEMORY );
        }

    return( hHeap );
}

// Address: 0x0014A805
// Status: matching
BOOL WINAPI HeapDestroy(HANDLE hHeap)
{
    if (RtlDestroyHeap((PVOID)hHeap) == NULL ) {
        return( TRUE );
        }
    else {
        SetLastError( ERROR_INVALID_HANDLE );
        return( FALSE );
        }
}

// Address: 0x0014A821
// Status: matching
BOOL WINAPI HeapFree(HANDLE hHeap, DWORD dwFlags, LPVOID lpMem)
{
    return (BOOL) RtlFreeHeap( (PVOID)hHeap, dwFlags, lpMem );
}

// Address: 0x0014A838
// Status: matching
HANDLE WINAPI GetProcessHeap(void)
{
    return XapiProcessHeap;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xapiheap.obj).
HLOCAL WINAPI LocalAlloc(UINT uFlags, SIZE_T uBytes)
{
    return (HLOCAL)RtlAllocateHeap(XapiProcessHeap,
        (uFlags & LMEM_ZEROINIT) ? HEAP_ZERO_MEMORY : 0, (DWORD)uBytes);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xapiheap.obj).
HLOCAL WINAPI LocalReAlloc(HLOCAL hMem, SIZE_T uBytes, UINT uFlags)
{
    return (HLOCAL)RtlReAllocateHeap(XapiProcessHeap,
        (uFlags & LMEM_ZEROINIT) ? HEAP_ZERO_MEMORY : 0 +
        (uFlags & LMEM_MOVEABLE) ? 0 : HEAP_REALLOC_IN_PLACE_ONLY,
        (PVOID)hMem, (DWORD)uBytes);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xapiheap.obj).
SIZE_T WINAPI LocalSize(HLOCAL hMem)
{
    return (SIZE_T)RtlSizeHeap(XapiProcessHeap, 0, (LPVOID)hMem);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xapiheap.obj).
HLOCAL WINAPI GlobalFree(HLOCAL hMem)
{
    if (RtlFreeHeap(XapiProcessHeap, 0, (LPVOID)hMem))
        return NULL;
    else
        return hMem;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xapiheap.obj).
LPVOID WINAPI LocalLock(HLOCAL hMem)
{
    return (LPVOID)hMem;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xapiheap.obj).
HLOCAL WINAPI LocalHandle(LPCVOID pMem)
{
    return (HLOCAL)pMem;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xapiheap.obj).
BOOL WINAPI LocalUnlock(HLOCAL hMem)
{
    return TRUE;
}

// Address: 0x0014A83E
// Status: matching
HGLOBAL WINAPI GlobalAlloc(UINT uFlags, SIZE_T dwBytes)
{
    return (HLOCAL)RtlAllocateHeap(XapiProcessHeap,
        (uFlags & GMEM_ZEROINIT) ? HEAP_ZERO_MEMORY : 0, (DWORD)dwBytes);
}

// Address: 0x0014A85B
// Status: matching
HLOCAL WINAPI LocalFree(HLOCAL hMem)
{
    if (RtlFreeHeap(XapiProcessHeap, 0, (LPVOID)hMem))
        return NULL;
    else
        return hMem;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xapiheap.obj).
HGLOBAL WINAPI GlobalReAlloc(HANDLE hMem, SIZE_T uBytes, UINT uFlags)
{
    return (HLOCAL)RtlReAllocateHeap(XapiProcessHeap,
        (uFlags & GMEM_ZEROINIT) ? HEAP_ZERO_MEMORY : 0 +
        (uFlags & GMEM_MOVEABLE) ? 0 : HEAP_REALLOC_IN_PLACE_ONLY,
        (PVOID)hMem, (DWORD)uBytes);
}
