// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound DSP scratch DMA window, checked
   against the 4134 XBE. The scratch queue class (CMcpxDspScratchQ) is not in
   the XBE. */
#include "segments.h"
#include "mcpx.h"
#include "dspdma.h"

using namespace DirectSound;

// Layout: stand-in (kernel imports declared by hand in the file, standing for the kernel's headers)
extern "C" __declspec(dllimport) void __stdcall MmLockUnlockBufferPages(PVOID BaseAddress, ULONG NumberOfBytes, BYTE UnlockPages);
extern "C" __declspec(dllimport) ULONG __stdcall MmGetPhysicalAddress(PVOID BaseAddress);

// Layout: stand-in (register numbers, memory indices, a pool tag as a hex number and an error code under a changed name written in the file, standing for the library's headers)
#define PAGE_SIZE 0x1000
#define MCPX_REG_WRITE(reg, value) \
    { MCPX_REGISTER(reg) = (DWORD)(value); }
#define POOLALLOC(type, size) \
    ((type *)DirectSound::CMemoryManager::PoolAlloc(DSOUND_DMA_POOL_TAG, size, TRUE))
#define POOLFREE(p) \
    { if(p) { DirectSound::CMemoryManager::PoolFree(p); (p) = NULL; } }
#define DSOUND_DMA_POOL_TAG ((DSOUND_POOL_TAG)0x61645344)
#define MCPX_MEM_GPSCRATCH 12
#define MCPX_MEM_EPSCRATCH 14
#define MCPX_MEM_GPSCRATCHSGE 13
#define NV_PSGE_SIZE 8
#define NV_PAPU_GPSADDR 0x00002040
#define NV_PAPU_GPSMAXSGE 0x000020D4
#define NV_PAPU_EPSADDR 0x00002048
#define NV_PAPU_EPSMAXSGE 0x000020DC
#define MCPX_HW_MAX_FX_SCRATCH_PAGES 512
#define E_OUTOFMEMORY_ ((HRESULT)0x8007000E)


// Address: 0x001A52AF
// Status: matching
CMcpxDspScratchDma::CMcpxDspScratchDma(BOOL fGpScratch)
{
    m_dwMaxPages = 0;
    m_fGpScratch = fGpScratch;

    memset(&m_ctxFxScratch, 0, sizeof(m_ctxFxScratch));
}

// Address: 0x001A52C9
// Status: matching
CMcpxDspScratchDma::~CMcpxDspScratchDma()
{
    if(m_ctxFxScratch.VirtualAddress && m_ctxFxScratch.Size)
    {
        MmLockUnlockBufferPages(m_ctxFxScratch.VirtualAddress, m_ctxFxScratch.Size, TRUE);
        POOLFREE(m_ctxFxScratch.VirtualAddress);
    }
}

// Address: 0x001A52F7
// Status: matching
void CMcpxDspScratchDma::Initialize(DWORD dwReservedPages)
{
    ULONG index = (m_fGpScratch == TRUE) ? (index = MCPX_MEM_GPSCRATCH) : (MCPX_MEM_EPSCRATCH);

    m_pDmaBufferContext = &CMcpxCore::m_ctxMemory[index];
    m_pSgeTableContext = &CMcpxCore::m_ctxMemory[index + 1];

    m_dwMaxPages = (USHORT)(m_pSgeTableContext->Size / NV_PSGE_SIZE);
    m_dwReservedPages = dwReservedPages;

    MCP1_PRD *pPrd = (MCP1_PRD *)m_pSgeTableContext->VirtualAddress;
    ULONG bytesRemaining = m_pDmaBufferContext->Size;
    ULONG bytesMapped = 0;
    PVOID currentVa = m_pDmaBufferContext->VirtualAddress;

    for(ULONG i = 0; i < m_dwMaxPages - dwReservedPages; i++)
    {
        pPrd[i].uAddr = CMcpxCore::MapTransfer(&currentVa, &bytesRemaining, &bytesMapped);
        pPrd[i].uControl = 0;
    }

    if(m_fGpScratch)
    {
        MCPX_REG_WRITE(NV_PAPU_GPSADDR, m_pSgeTableContext->PhysicalAddress);
        MCPX_REG_WRITE(NV_PAPU_GPSMAXSGE, m_dwMaxPages - m_dwReservedPages);
    }
    else
    {
        MCPX_REG_WRITE(NV_PAPU_EPSADDR, m_pSgeTableContext->PhysicalAddress);
        MCPX_REG_WRITE(NV_PAPU_EPSMAXSGE, m_dwMaxPages);
    }
}

// Address: 0x001A53AA
// Status: matching
void CMcpxDspScratchDma::AddPages(PMCPX_ALLOC_CONTEXT pContextArray, DWORD dwCount, PULONG pOffset)
{
    DWORD dwPageIndex = m_dwMaxPages - m_dwReservedPages;
    ULONG i;

    m_dwReservedPages -= dwCount;

    MCP1_PRD *pPrd = (MCP1_PRD *)CMcpxCore::m_ctxMemory[MCPX_MEM_GPSCRATCHSGE].VirtualAddress;

    for(i = 0; i < dwCount; i++)
    {
        pPrd[dwPageIndex + i].uAddr = pContextArray[i].PhysicalAddress;
        pPrd[dwPageIndex + i].uControl = 0;
    }

    MCPX_REG_WRITE(NV_PAPU_GPSMAXSGE, m_dwMaxPages - m_dwReservedPages);

    *pOffset = dwPageIndex * PAGE_SIZE;
}

// Address: 0x001A53FC
// Status: matching
void CMcpxDspScratchDma::Copy(ULONG uLinOffset, void *pSource, ULONG uSize)
{
    PUCHAR pDest = (PUCHAR)m_pDmaBufferContext->VirtualAddress + uLinOffset;

    memcpy(pDest, pSource, uSize);
}

// Address: 0x001A5424
// Status: matching
HRESULT CMcpxDspScratchDma::AdjustFxScratch(DWORD dwSize)
{
    MCPX_ALLOC_CONTEXT ctx;
    ULONG offset, i;
    DWORD dwPageIndex = m_dwMaxPages - m_dwReservedPages;
    MCP1_PRD *pPrd = (MCP1_PRD *)CMcpxCore::m_ctxMemory[MCPX_MEM_GPSCRATCHSGE].VirtualAddress;
    DWORD dwCount = dwSize / PAGE_SIZE;

    if(dwCount > m_dwReservedPages)
    {
        return E_OUTOFMEMORY_;
    }

    ctx.Size = 0;

    if(m_ctxFxScratch.Size < dwSize)
    {
        memcpy(&ctx, &m_ctxFxScratch, sizeof(m_ctxFxScratch));

        m_ctxFxScratch.Size = dwSize;
        m_ctxFxScratch.VirtualAddress = POOLALLOC(BYTE, m_ctxFxScratch.Size);

        if(m_ctxFxScratch.VirtualAddress == NULL)
        {
            return E_OUTOFMEMORY_;
        }

        MmLockUnlockBufferPages(m_ctxFxScratch.VirtualAddress, dwSize, FALSE);
    }
    else
    {
        return S_OK;
    }

    for(i = 0; i < dwCount; i++)
    {
        pPrd[dwPageIndex + i].uAddr = MmGetPhysicalAddress(i * PAGE_SIZE + (PUCHAR)m_ctxFxScratch.VirtualAddress);
        pPrd[dwPageIndex + i].uControl = 0;
    }

    MCPX_REG_WRITE(NV_PAPU_GPSMAXSGE, m_dwMaxPages - m_dwReservedPages + dwCount);

    if(ctx.Size)
    {
        MmLockUnlockBufferPages(ctx.VirtualAddress, ctx.Size, TRUE);
        POOLFREE(ctx.VirtualAddress);
    }

    return S_OK;
}
