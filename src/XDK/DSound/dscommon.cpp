// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
/* Copyright (C) 1997-2001 Microsoft Corporation. All Rights Reserved.
   DirectSound common code: the memory manager, checked against the 4134 XBE. The 4134
   library counts pool and physical use in the globals g_dwDirectSound*Usage. */
#include "segments.h"
#include "../Win32.h"

// Layout: stand-in (basic macros, the pool tags, the kernel imports and the two classes are declared again in the file, standing for the library's headers)
#define NULL 0
#define TRUE 1
#define FALSE 0
typedef unsigned long ULONG;
typedef ULONG *LPDWORD;
extern "C" void * __cdecl memset(void *, int, unsigned int);
#pragma intrinsic(memset)
#define ZeroMemory(d, n) memset(d, 0, n)

enum DSOUND_POOL_TAG
{
    DSOUND_OBJECT_POOL_TAG = 'boSD',
    DSOUND_DATA_POOL_TAG = 'adSD'
};

enum DSOUND_ALLOCATOR_TAG
{
    DSOUND_ALLOCATOR_POOL = 'loop',
    DSOUND_ALLOCATOR_PHYS = 'syhp',
    DSOUND_ALLOCATOR_SLOP = 'pols'
};

extern DWORD g_dwDirectSoundPoolMemoryUsage;
extern DWORD g_dwDirectSoundPhysicalMemoryUsage;

// Kernel imports used by the memory manager.
extern "C" __declspec(dllimport) PVOID __stdcall ExAllocatePoolWithTag(ULONG NumberOfBytes, ULONG Tag);
extern "C" __declspec(dllimport) ULONG __stdcall ExQueryPoolBlockSize(PVOID PoolBlock);
extern "C" __declspec(dllimport) void __stdcall ExFreePool(PVOID P);
extern "C" __declspec(dllimport) PVOID __stdcall MmAllocateContiguousMemoryEx(ULONG NumberOfBytes, ULONG LowestAcceptableAddress, ULONG HighestAcceptableAddress, ULONG Alignment, ULONG Protect);
extern "C" __declspec(dllimport) ULONG __stdcall MmQueryAllocationSize(PVOID BaseAddress);
extern "C" __declspec(dllimport) void __stdcall MmFreeContiguousMemory(PVOID BaseAddress);

namespace DirectSound
{
    class CMcpxSlopMemoryHeap
    {
    public:
        static CMcpxSlopMemoryHeap *m_pSlopMemoryHeap;

        PVOID Alloc(ULONG cbBuffer);
        void Free(PVOID pvBuffer);
    };

    class CMemoryManager
    {
    public:
        static PVOID PoolAlloc(DSOUND_POOL_TAG nPoolTag, ULONG cbBuffer, BOOL fZeroInit);
        static void PoolFree(PVOID pvBuffer);
        static PVOID PhysicalAlloc(ULONG cbBuffer, ULONG cbAlignment, DWORD dwFlags, BOOL fZeroInit);
        static void PhysicalFree(PVOID pvBuffer);
        static PVOID MemAlloc(DSOUND_POOL_TAG nPoolTag, ULONG cbBuffer, BOOL fZeroInit);
        static void MemFree(PVOID pvBuffer);
    };
}

using namespace DirectSound;

// Address: 0x001A0DE3
// Status: matching
PVOID CMemoryManager::PoolAlloc(DSOUND_POOL_TAG nPoolTag, ULONG cbBuffer, BOOL fZeroInit)
{
    PVOID pvBuffer;

    if(pvBuffer = ExAllocatePoolWithTag(cbBuffer, nPoolTag))
    {
        cbBuffer = ExQueryPoolBlockSize(pvBuffer);
        g_dwDirectSoundPoolMemoryUsage += cbBuffer;

        if(fZeroInit)
        {
            ZeroMemory(pvBuffer, cbBuffer);
        }
    }

    return pvBuffer;
}

// Address: 0x001A0E28
// Status: matching
void CMemoryManager::PoolFree(PVOID pvBuffer)
{
    ULONG cbBuffer;

    cbBuffer = ExQueryPoolBlockSize(pvBuffer);

    g_dwDirectSoundPoolMemoryUsage -= cbBuffer;

    ExFreePool(pvBuffer);
}

// Address: 0x001A0E3E
// Status: matching
PVOID CMemoryManager::PhysicalAlloc(ULONG cbBuffer, ULONG cbAlignment, DWORD dwFlags, BOOL fZeroInit)
{
    PVOID pvBuffer;

    if(pvBuffer = MmAllocateContiguousMemoryEx(cbBuffer, 0, 0xFFFFFFFF, cbAlignment, dwFlags))
    {
        cbBuffer = MmQueryAllocationSize(pvBuffer);
        g_dwDirectSoundPhysicalMemoryUsage += cbBuffer;

        if(fZeroInit)
        {
            ZeroMemory(pvBuffer, cbBuffer);
        }
    }

    return pvBuffer;
}

// Address: 0x001A0E8B
// Status: matching
void CMemoryManager::PhysicalFree(PVOID pvBuffer)
{
    ULONG cbBuffer;

    cbBuffer = MmQueryAllocationSize(pvBuffer);

    g_dwDirectSoundPhysicalMemoryUsage -= cbBuffer;

    MmFreeContiguousMemory(pvBuffer);
}

// Slop memory (unused physical pages) is tried first; pool memory is prefixed
// with an allocator signature so that MemFree can tell the sources apart.
// Address: 0x001A0EA1
// Status: matching
PVOID CMemoryManager::MemAlloc(DSOUND_POOL_TAG nPoolTag, ULONG cbBuffer, BOOL fZeroInit)
{
    PVOID pvBuffer;

    if(CMcpxSlopMemoryHeap::m_pSlopMemoryHeap)
    {
        if(pvBuffer = CMcpxSlopMemoryHeap::m_pSlopMemoryHeap->Alloc(cbBuffer))
        {
            if(fZeroInit)
            {
                ZeroMemory(pvBuffer, cbBuffer);
            }
        }
    }
    else
    {
        pvBuffer = NULL;
    }

    if(!pvBuffer)
    {
        if(pvBuffer = PoolAlloc(nPoolTag, cbBuffer + sizeof(DWORD), fZeroInit))
        {
            *(LPDWORD)pvBuffer = DSOUND_ALLOCATOR_POOL;
            pvBuffer = (LPDWORD)pvBuffer + 1;
        }
    }

    return pvBuffer;
}

// Address: 0x001A0F09
// Status: matching
void CMemoryManager::MemFree(PVOID pvBuffer)
{
    LPDWORD pdwSignature;

    pdwSignature = (LPDWORD)pvBuffer - 1;

    if(DSOUND_ALLOCATOR_POOL == *pdwSignature)
    {
        PoolFree(pdwSignature);
    }
    else if(DSOUND_ALLOCATOR_SLOP == *pdwSignature)
    {
        if(CMcpxSlopMemoryHeap::m_pSlopMemoryHeap)
        {
            CMcpxSlopMemoryHeap::m_pSlopMemoryHeap->Free(pvBuffer);
        }
    }
}
