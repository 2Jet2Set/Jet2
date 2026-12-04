// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound MCPX heaps: the buffer SGE heap and the slop memory heap,
   checked against the 4134 XBE. The SGE heap keeps its free element count as
   a plain member. */
#include "segments.h"
#include "dsapi.h"

// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
#define TRUE 1
#define FALSE 0
#define PAGE_SIZE 0x1000
#define PAGE_SHIFT 12
#define COMPUTE_PAGES_SPANNED(Va, Size) \
    ((((DWORD)(Va) & (PAGE_SIZE - 1)) + (Size) + (PAGE_SIZE - 1)) >> PAGE_SHIFT)
#define CONTAINING_RECORD(address, type, field) ((type *)((char *)(address) - (unsigned long)(&((type *)0)->field)))
#define HRFROMP(p) ((p) ? S_OK : E_OUTOFMEMORY)
#define MEMALLOC(type, count) ((type *)DirectSound::CMemoryManager::MemAlloc(DSOUND_DATA_POOL_TAG, sizeof(type) * (count), TRUE))
#define MEMFREE(p) { if(p) { DirectSound::CMemoryManager::MemFree(p); (p) = NULL; } }
#define PHYSFREE(p) { if(p) { DirectSound::CMemoryManager::PhysicalFree(p); (p) = NULL; } }

typedef unsigned char *LPBYTE;
enum { DSOUND_ALLOCATOR_SLOP = 'pols' };

// Kernel imports.
extern "C" __declspec(dllimport) LONG __stdcall MmLockUnlockBufferPages(PVOID BaseAddress, ULONG NumberOfBytes, ULONG Protect);
extern "C" __declspec(dllimport) ULONG __stdcall MmGetPhysicalAddress(PVOID BaseAddress);

#define MCPX_REG(offset) (*(volatile DWORD *)(0xFE800000 + (offset)))
#define NV_PAPU_FETFORCE1 0x20010
#define NV1BA0_PIO_SET_CURRENT_IN_BUF_SGE 0x20804
#define NV1BA0_PIO_SET_CURRENT_IN_BUF_SGE_OFFSET 0x20808

extern DWORD g_dwDirectSoundPhysicalMemorySlop;
extern DWORD g_dwDirectSoundPhysicalMemoryRecovered;

PLIST_ENTRY __stdcall RemoveEntryList(PLIST_ENTRY Entry);
PLIST_ENTRY __stdcall MoveEntryTailList(PLIST_ENTRY ListHead, PLIST_ENTRY Entry);

#define IsListEmpty(ListHead) ((ListHead)->Flink == (ListHead))
__inline PLIST_ENTRY RemoveHeadList(PLIST_ENTRY ListHead)
{
    return RemoveEntryList(ListHead->Flink);
}
__inline void InsertHeadListUninit(PLIST_ENTRY ListHead, PLIST_ENTRY Entry)
{
    Entry->Flink = ListHead->Flink;
    Entry->Blink = ListHead;
    Entry->Flink->Blink = Entry;
    Entry->Blink->Flink = Entry;
}
__inline void InsertTailListUninit(PLIST_ENTRY ListHead, PLIST_ENTRY Entry)
{
    Entry->Flink = ListHead;
    Entry->Blink = ListHead->Blink;
    Entry->Flink->Blink = Entry;
    Entry->Blink->Flink = Entry;
}
#define InitializeListHead(ListHead) \
    ((ListHead)->Flink = (ListHead)->Blink = (ListHead))

struct SLOPMEMENTRY
{
    LIST_ENTRY leListEntry;
    LPVOID pvBaseAddress;
};
typedef SLOPMEMENTRY *LPSLOPMEMENTRY;

struct SLOPRUNMARKER
{
    LIST_ENTRY leListEntry;
    DWORD nLength;
    union
    {
        DWORD dwSignature;
        BOOL fAllocated;
    };
};
typedef SLOPRUNMARKER *LPSLOPRUNMARKER;

namespace DirectSound
{
    class CMemoryManager
    {
    public:
        static PVOID MemAlloc(DSOUND_POOL_TAG nPoolTag, ULONG cbBuffer, BOOL fZeroInit);
        static void MemFree(PVOID pvBuffer);
        static void PhysicalFree(PVOID pvBuffer);
    };

    class CIrql
    {
    private:
        UCHAR m_irql;
        BOOL m_fRaised;
    public:
        CIrql(void) { m_fRaised = FALSE; }
        void Raise(void);
        void Lower(void);
    };

    class CAutoIrql : public CIrql
    {
    public:
        CAutoIrql(void) { Raise(); }
        ~CAutoIrql(void) { Lower(); }
    };

    class CMcpxBufferSgeHeap
    {
    protected:
        LIST_ENTRY m_lstRuns;
        LIST_ENTRY m_lstMarkers;
        LPSGEHEAPRUNMARKER m_paMarkers;
        DWORD m_nFreeElementCount;
        LPSGEHEAPRUNMARKER m_pLargestFreeRunMarker;
    public:
        CMcpxBufferSgeHeap(void);
        virtual ~CMcpxBufferSgeHeap(void);
        HRESULT Initialize(WORD nElementCount);
        LPSGEHEAPRUNMARKER Alloc(LPVOID pvBuffer, DWORD dwBufferSize);
        void Free(LPSGEHEAPRUNMARKER pMarker);
        DWORD GetFreeElementCount(void);
    protected:
        LPSGEHEAPRUNMARKER AllocRun(LPVOID pvBaseAddress, WORD nElementCount);
        void FreeRun(LPSGEHEAPRUNMARKER pMarker);
        LPSGEHEAPRUNMARKER CoalesceRuns(LPSGEHEAPRUNMARKER pMarker, LPSGEHEAPRUNMARKER pNextMarker);
        LPSGEHEAPRUNMARKER CreateMarker(LPSGEHEAPRUNMARKER pMarker, WORD nElement, WORD nLength, PLIST_ENTRY plePrevEntry);
        static void MapBuffer(DWORD dwSgeIndex, LPVOID pvBaseAddress, DWORD dwLength);
        static void UnmapBuffer(LPVOID pvBaseAddress, DWORD dwLength);
    };

    class CMcpxSlopMemoryHeap : public CRefCount
    {
    public:
        static const DWORD m_dwUsageThreshold;
        static CMcpxSlopMemoryHeap *m_pSlopMemoryHeap;
        static DWORD &m_dwAvailable;
        static DWORD &m_dwUsed;
    protected:
        LIST_ENTRY m_lstEntries;
        LIST_ENTRY m_lstRuns;
        LPSLOPRUNMARKER m_pLargestFreeRunMarker;
    public:
        CMcpxSlopMemoryHeap(void);
        virtual ~CMcpxSlopMemoryHeap(void);
        BOOL AddRun(LPVOID pvBaseAddress, DWORD dwLength, DWORD dwUsed);
        LPVOID Alloc(DWORD dwLength);
        void Free(LPVOID pvBuffer);
    protected:
        LPSLOPRUNMARKER CoalesceRuns(LPSLOPRUNMARKER pMarker, LPSLOPRUNMARKER pNextMarker);
        LPSLOPRUNMARKER CreateMarker(LPVOID pvBaseAddress, DWORD nLength, PLIST_ENTRY plePrevEntry);
    };

    // The compiler emitted both out of line (callers: Initialize, AllocRun, AddRun, Alloc);
    // each is also called, so the object defines them.
    // Address: 0x001A4C07
    // Status: matching
    __inline LPSGEHEAPRUNMARKER CMcpxBufferSgeHeap::CreateMarker(LPSGEHEAPRUNMARKER pMarker, WORD nElement, WORD nLength, PLIST_ENTRY plePrevEntry)
    {
        InsertHeadListUninit(plePrevEntry, &pMarker->leListEntry);
        pMarker->nElement = nElement;
        pMarker->nLength = nLength;
        pMarker->dwRefCount = 0;
        pMarker->pvBaseAddress = NULL;
        return pMarker;
    }

    // Address: 0x001A4C3D
    // Status: matching
    __inline LPSLOPRUNMARKER CMcpxSlopMemoryHeap::CreateMarker(LPVOID pvBaseAddress, DWORD nLength, PLIST_ENTRY plePrevEntry)
    {
        LPSLOPRUNMARKER pRunMarker = (LPSLOPRUNMARKER)pvBaseAddress;
        InsertHeadListUninit(plePrevEntry, &pRunMarker->leListEntry);
        pRunMarker->nLength = nLength;
        pRunMarker->dwSignature = 0;
        return pRunMarker;
    }
}

using namespace DirectSound;

static __inline void __cdecl operator delete(void *p)
{
    DirectSound::CMemoryManager::MemFree(p);
}

const DWORD CMcpxSlopMemoryHeap::m_dwUsageThreshold = 64;
CMcpxSlopMemoryHeap *CMcpxSlopMemoryHeap::m_pSlopMemoryHeap = NULL;
// The 4134 library binds these references at run time (initUnknownStatic49/50);
// the conditional keeps the optimizer from folding them into static data.
// Layout: stand-in (a made-up macro whose conditional picks the same address either way, only to keep the references from folding into static data)
#define BIND_REFERENCE(g) (*((g) ? &(g) : &(g)))
// Address: 0x001A4C64
// Status: matching
CMcpxBufferSgeHeap::CMcpxBufferSgeHeap(void)
{
    InitializeListHead(&m_lstRuns);
    InitializeListHead(&m_lstMarkers);
}

// Address: 0x001A5096
// Status: matching
// DirectSound::CMcpxBufferSgeHeap::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x001A50B1
// Status: matching
LPSGEHEAPRUNMARKER CMcpxBufferSgeHeap::Alloc(LPVOID pvBaseAddress, DWORD dwBufferSize)
{
    LPSGEHEAPRUNMARKER pRunMarker = NULL;
    PLIST_ENTRY pleEntry;
    LPSGEHEAPRUNMARKER pMarkerNode;
    WORD nLength;
    CIrql irql;

    // Page-align the buffer address and size.
    nLength = (WORD)COMPUTE_PAGES_SPANNED(pvBaseAddress, dwBufferSize);
    pvBaseAddress = (LPVOID)((DWORD)pvBaseAddress & ~(PAGE_SIZE - 1));

    irql.Raise();

    // Share the SGEs of a buffer that maps the same pages.
    for(pleEntry = m_lstRuns.Flink; pleEntry != &m_lstRuns; pleEntry = pleEntry->Flink)
    {
        pMarkerNode = CONTAINING_RECORD(pleEntry, SGEHEAPRUNMARKER, leListEntry);

        if(pMarkerNode->dwRefCount)
        {
            if((DWORD)pvBaseAddress == (DWORD)pMarkerNode->pvBaseAddress)
            {
                if(nLength == pMarkerNode->nLength)
                {
                    pRunMarker = pMarkerNode;
                    break;
                }
            }
        }
    }

    if(pRunMarker)
    {
        pRunMarker->dwRefCount++;
    }
    else
    {
        // The base address is stored by AllocRun before mapping, as in 4134.
        if(pRunMarker = AllocRun(pvBaseAddress, nLength))
        {
            irql.Lower();
            MapBuffer(pRunMarker->nElement, pvBaseAddress, nLength);
        }
    }

    irql.Lower();

    return pRunMarker;
}

// Address: 0x001A5140
// Status: matching
void CMcpxBufferSgeHeap::FreeRun(LPSGEHEAPRUNMARKER pRunMarker)
{
    PLIST_ENTRY pleEntry;
    LPSGEHEAPRUNMARKER pMarkerNode;

    m_nFreeElementCount += pRunMarker->nLength;

    // Coalesce with the free runs on both sides.
    while(TRUE)
    {
        if((pleEntry = pRunMarker->leListEntry.Flink) == &m_lstRuns)
        {
            break;
        }

        pMarkerNode = CONTAINING_RECORD(pleEntry, SGEHEAPRUNMARKER, leListEntry);

        if(pMarkerNode->fAllocated)
        {
            break;
        }

        pRunMarker = CoalesceRuns(pRunMarker, pMarkerNode);
    }

    while(TRUE)
    {
        if((pleEntry = pRunMarker->leListEntry.Blink) == &m_lstRuns)
        {
            break;
        }

        pMarkerNode = CONTAINING_RECORD(pleEntry, SGEHEAPRUNMARKER, leListEntry);

        if(pMarkerNode->fAllocated)
        {
            break;
        }

        pRunMarker = CoalesceRuns(pMarkerNode, pRunMarker);
    }

    if(m_pLargestFreeRunMarker)
    {
        if(pRunMarker->nLength > m_pLargestFreeRunMarker->nLength)
        {
            m_pLargestFreeRunMarker = pRunMarker;
        }
    }
    else
    {
        m_pLargestFreeRunMarker = pRunMarker;
    }
}

// Address: 0x001A4C7D
// Status: matching
CMcpxBufferSgeHeap::~CMcpxBufferSgeHeap(void)
{
    MEMFREE(m_paMarkers);
}

// Address: 0x001A4C99
// Status: matching
HRESULT CMcpxBufferSgeHeap::Initialize(WORD nLength)
{
    HRESULT hr;
    DWORD i;

    m_nFreeElementCount = nLength;

    // One extra marker for slop.
    hr = HRFROMP(m_paMarkers = MEMALLOC(SGEHEAPRUNMARKER, nLength + 1));

    // All elements are initially free: one run covers them.
    if(SUCCEEDED(hr))
    {
        m_pLargestFreeRunMarker = CreateMarker(&m_paMarkers[0], 0, nLength, &m_lstRuns);
    }

    // The remaining markers are unused.
    if(SUCCEEDED(hr))
    {
        for(i = 1; i < (DWORD)nLength + 1; i++)
        {
            InsertTailListUninit(&m_lstMarkers, &m_paMarkers[i].leListEntry);
        }
    }

    return hr;
}

// Address: 0x001A4D22
// Status: matching
LPSGEHEAPRUNMARKER CMcpxBufferSgeHeap::AllocRun(LPVOID pvBaseAddress, WORD nLength)
{
    LPSGEHEAPRUNMARKER pRunMarker = NULL;
    LPSGEHEAPRUNMARKER pMarkerNode;
    PLIST_ENTRY pleEntry;

    if(m_pLargestFreeRunMarker)
    {
        if(m_pLargestFreeRunMarker->nLength >= nLength)
        {
            // Best fit keeps fragmentation down.
            for(pleEntry = m_lstRuns.Flink; pleEntry != &m_lstRuns; pleEntry = pleEntry->Flink)
            {
                pMarkerNode = CONTAINING_RECORD(pleEntry, SGEHEAPRUNMARKER, leListEntry);

                if(!pMarkerNode->fAllocated)
                {
                    if(pMarkerNode->nLength >= nLength)
                    {
                        if(!pRunMarker)
                        {
                            pRunMarker = pMarkerNode;
                        }
                        else if(pMarkerNode->nLength < pRunMarker->nLength)
                        {
                            pRunMarker = pMarkerNode;
                        }
                    }
                }
            }

            if(pRunMarker)
            {
                if(nLength < pRunMarker->nLength)
                {
                    pleEntry = RemoveHeadList(&m_lstMarkers);
                    pMarkerNode = CONTAINING_RECORD(pleEntry, SGEHEAPRUNMARKER, leListEntry);

                    CreateMarker(pMarkerNode, pRunMarker->nElement + nLength, pRunMarker->nLength - nLength, &pRunMarker->leListEntry);

                    pRunMarker->nLength = nLength;
                }

                pRunMarker->fAllocated = TRUE;
                pRunMarker->pvBaseAddress = pvBaseAddress;
            }

            if(pRunMarker)
            {
                m_nFreeElementCount -= pRunMarker->nLength;

                if(pRunMarker == m_pLargestFreeRunMarker)
                {
                    m_pLargestFreeRunMarker = NULL;

                    for(pleEntry = m_lstRuns.Flink; pleEntry != &m_lstRuns; pleEntry = pleEntry->Flink)
                    {
                        pMarkerNode = CONTAINING_RECORD(pleEntry, SGEHEAPRUNMARKER, leListEntry);

                        if(!pMarkerNode->fAllocated)
                        {
                            if(!m_pLargestFreeRunMarker)
                            {
                                m_pLargestFreeRunMarker = pMarkerNode;
                            }
                            else if(pMarkerNode->nLength > m_pLargestFreeRunMarker->nLength)
                            {
                                m_pLargestFreeRunMarker = pMarkerNode;
                            }
                        }
                    }
                }
            }
        }
    }

    return pRunMarker;
}

// Address: 0x001A4DF1
// Status: matching
LPSGEHEAPRUNMARKER CMcpxBufferSgeHeap::CoalesceRuns(LPSGEHEAPRUNMARKER pRunMarker, LPSGEHEAPRUNMARKER pNextRunMarker)
{
    pRunMarker->nLength += pNextRunMarker->nLength;

    MoveEntryTailList(&m_lstMarkers, &pNextRunMarker->leListEntry);

    return pRunMarker;
}

// Pins the buffer pages and writes one SGE per page.
// Address: 0x001A4E12
// Status: matching
void CMcpxBufferSgeHeap::MapBuffer(DWORD dwSgeIndex, LPVOID pvBaseAddress, DWORD dnLength)
{
    CIrql irql;

    MmLockUnlockBufferPages(pvBaseAddress, dnLength << PAGE_SHIFT, FALSE);

    while(dnLength--)
    {
        DWORD dwAddress;

        dwAddress = MmGetPhysicalAddress(pvBaseAddress);

        irql.Raise();

        while((MCPX_REG(NV_PAPU_FETFORCE1) & 0xFFFFFFFC) < 8)
        {
        }

        MCPX_REG(NV1BA0_PIO_SET_CURRENT_IN_BUF_SGE) = dwSgeIndex;
        MCPX_REG(NV1BA0_PIO_SET_CURRENT_IN_BUF_SGE_OFFSET) = dwAddress;

        irql.Lower();

        pvBaseAddress = (LPBYTE)pvBaseAddress + PAGE_SIZE;
        dwSgeIndex++;
    }
}

// Address: 0x001A4E7F
// Status: matching
void CMcpxBufferSgeHeap::UnmapBuffer(LPVOID pvBaseAddress, DWORD dnLength)
{
    MmLockUnlockBufferPages(pvBaseAddress, dnLength << PAGE_SHIFT, TRUE);
}

// Address: 0x001A4E96
// Status: matching
CMcpxSlopMemoryHeap::CMcpxSlopMemoryHeap(void)
{
    m_pSlopMemoryHeap = this;

    InitializeListHead(&m_lstEntries);
    InitializeListHead(&m_lstRuns);
}

// Address: 0x001A519A
// Status: matching
// DirectSound::CMcpxSlopMemoryHeap::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x001A51B5
// Status: matching
void CMcpxSlopMemoryHeap::Free(LPVOID pvBaseAddress)
{
    LPSLOPRUNMARKER pRunMarker = (LPSLOPRUNMARKER)pvBaseAddress - 1;
    PLIST_ENTRY pleEntry;
    LPSLOPRUNMARKER pMarkerNode;
    CAutoIrql __AutoIrql;

    m_dwUsed -= pRunMarker->nLength;

    // Flag the run free.
    pRunMarker->dwSignature = 0;

    // Coalesce with the free runs that touch it.
    while(TRUE)
    {
        if((pleEntry = pRunMarker->leListEntry.Flink) == &m_lstRuns)
        {
            break;
        }

        pMarkerNode = CONTAINING_RECORD(pleEntry, SLOPRUNMARKER, leListEntry);

        if(pMarkerNode->fAllocated)
        {
            break;
        }

        if((LPBYTE)pRunMarker + pRunMarker->nLength != (LPBYTE)pMarkerNode)
        {
            break;
        }

        pRunMarker = CoalesceRuns(pRunMarker, pMarkerNode);
    }

    while(TRUE)
    {
        if((pleEntry = pRunMarker->leListEntry.Blink) == &m_lstRuns)
        {
            break;
        }

        pMarkerNode = CONTAINING_RECORD(pleEntry, SLOPRUNMARKER, leListEntry);

        if(pMarkerNode->fAllocated)
        {
            break;
        }

        if((LPBYTE)pMarkerNode + pMarkerNode->nLength != (LPBYTE)pRunMarker)
        {
            break;
        }

        pRunMarker = CoalesceRuns(pMarkerNode, pRunMarker);
    }

    if(m_pLargestFreeRunMarker)
    {
        if(pRunMarker->nLength > m_pLargestFreeRunMarker->nLength)
        {
            m_pLargestFreeRunMarker = pRunMarker;
        }
    }
    else
    {
        m_pLargestFreeRunMarker = pRunMarker;
    }

    // Release the reference taken in Alloc.
    Release();
}

// Address: 0x001A524E
// Status: matching
void CMcpxBufferSgeHeap::Free(LPSGEHEAPRUNMARKER pRunMarker)
{
    LPVOID pvBaseAddress;
    DWORD dnLength;
    CIrql irql;

    irql.Raise();

    if(!--pRunMarker->dwRefCount)
    {
        pvBaseAddress = pRunMarker->pvBaseAddress;
        dnLength = pRunMarker->nLength;

        FreeRun(pRunMarker);

        irql.Lower();

        UnmapBuffer(pvBaseAddress, dnLength);
    }

    irql.Lower();
}

// Address: 0x001A5299
// Status: matching
// Symbol: _$E1
DWORD &CMcpxSlopMemoryHeap::m_dwAvailable = BIND_REFERENCE(g_dwDirectSoundPhysicalMemorySlop);
// Address: 0x001A52A4
// Status: matching
// Symbol: _$E3
DWORD &CMcpxSlopMemoryHeap::m_dwUsed = BIND_REFERENCE(g_dwDirectSoundPhysicalMemoryRecovered);

// Address: 0x001A4EBB
// Status: matching
CMcpxSlopMemoryHeap::~CMcpxSlopMemoryHeap(void)
{
    PLIST_ENTRY pleEntry;
    LPSLOPMEMENTRY pEntryNode;
    LPVOID pvBaseAddress;
    CAutoIrql __AutoIrql;

    m_pSlopMemoryHeap = NULL;

    // Free memory owned by the heap.
    while((pleEntry = RemoveHeadList(&m_lstEntries)) != &m_lstEntries)
    {
        pEntryNode = CONTAINING_RECORD(pleEntry, SLOPMEMENTRY, leListEntry);
        pvBaseAddress = pEntryNode->pvBaseAddress;

        PHYSFREE(pvBaseAddress);
    }

    m_dwAvailable = 0;
    m_dwUsed = 0;
}

// Address: 0x001A4F1C
// Status: matching
BOOL CMcpxSlopMemoryHeap::AddRun(LPVOID pvBaseAddress, DWORD nLength, DWORD nUsed)
{
    DWORD nSlopLength;
    LPSLOPRUNMARKER pRunMarker;
    LPSLOPMEMENTRY pEntry;
    BOOL fOwned;
    CAutoIrql __AutoIrql;

    nSlopLength = nLength - nUsed;

    if(fOwned = (nSlopLength > sizeof(*pEntry) + sizeof(*pRunMarker) + m_dwUsageThreshold))
    {
        // The tracking entry lives in the first unused bytes.
        pEntry = (LPSLOPMEMENTRY)((LPBYTE)pvBaseAddress + nUsed);
        pEntry->pvBaseAddress = pvBaseAddress;

        InsertTailListUninit(&m_lstEntries, &pEntry->leListEntry);

        pRunMarker = CreateMarker(pEntry + 1, nSlopLength - sizeof(*pEntry), &m_lstRuns);

        if(m_pLargestFreeRunMarker)
        {
            if(pRunMarker->nLength > m_pLargestFreeRunMarker->nLength)
            {
                m_pLargestFreeRunMarker = pRunMarker;
            }
        }
        else
        {
            m_pLargestFreeRunMarker = pRunMarker;
        }

        m_dwAvailable += nLength;
    }

    return fOwned;
}

// Address: 0x001A4FA0
// Status: matching
LPVOID CMcpxSlopMemoryHeap::Alloc(DWORD nLength)
{
    LPSLOPRUNMARKER pRunMarker = NULL;
    LPSLOPRUNMARKER pMarkerNode;
    PLIST_ENTRY pleEntry;
    CAutoIrql __AutoIrql;

    nLength += sizeof(SLOPRUNMARKER);

    if(m_pLargestFreeRunMarker)
    {
        if(m_pLargestFreeRunMarker->nLength >= nLength)
        {
            for(pleEntry = m_lstRuns.Flink; pleEntry != &m_lstRuns; pleEntry = pleEntry->Flink)
            {
                pMarkerNode = CONTAINING_RECORD(pleEntry, SLOPRUNMARKER, leListEntry);

                if(!pMarkerNode->fAllocated)
                {
                    if(pMarkerNode->nLength >= nLength)
                    {
                        if(!pRunMarker)
                        {
                            pRunMarker = pMarkerNode;
                        }
                        else if(pMarkerNode->nLength < pRunMarker->nLength)
                        {
                            pRunMarker = pMarkerNode;
                        }
                    }
                }
            }

            if(pRunMarker)
            {
                if(nLength + sizeof(*pRunMarker) + m_dwUsageThreshold < pRunMarker->nLength)
                {
                    pMarkerNode = CreateMarker((LPBYTE)pRunMarker + nLength, pRunMarker->nLength - nLength, &pRunMarker->leListEntry);

                    pRunMarker->nLength = nLength;
                }

                pRunMarker->dwSignature = DSOUND_ALLOCATOR_SLOP;
            }

            if(pRunMarker)
            {
                if(pRunMarker == m_pLargestFreeRunMarker)
                {
                    m_pLargestFreeRunMarker = NULL;

                    for(pleEntry = m_lstRuns.Flink; pleEntry != &m_lstRuns; pleEntry = pleEntry->Flink)
                    {
                        pMarkerNode = CONTAINING_RECORD(pleEntry, SLOPRUNMARKER, leListEntry);

                        if(!pMarkerNode->fAllocated)
                        {
                            if(!m_pLargestFreeRunMarker)
                            {
                                m_pLargestFreeRunMarker = pMarkerNode;
                            }
                            else if(pMarkerNode->nLength > m_pLargestFreeRunMarker->nLength)
                            {
                                m_pLargestFreeRunMarker = pMarkerNode;
                            }
                        }
                    }
                }
            }

            if(pRunMarker)
            {
                m_dwUsed += pRunMarker->nLength;
            }

            // Stay alive as long as allocated memory does.
            if(pRunMarker)
            {
                AddRef();
            }
        }
    }

    return pRunMarker ? pRunMarker + 1 : NULL;
}

// Address: 0x001A507B
// Status: matching
LPSLOPRUNMARKER CMcpxSlopMemoryHeap::CoalesceRuns(LPSLOPRUNMARKER pRunMarker, LPSLOPRUNMARKER pNextRunMarker)
{
    pRunMarker->nLength += pNextRunMarker->nLength;

    RemoveEntryList(&pNextRunMarker->leListEntry);

    return pRunMarker;
}

