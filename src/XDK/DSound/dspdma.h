/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DSP scratch DMA window class. */
#ifndef DSOUND_DSPDMA_H
#define DSOUND_DSPDMA_H
#include "mcpx.h"

// Layout: stand-in (basic pointer types declared by hand, standing for the system headers)
typedef ULONG *PULONG;
typedef unsigned char *PUCHAR;

namespace DirectSound
{
    class CMcpxDspScratchDma
    {
    public:
        CMcpxDspScratchDma(BOOL fGpScratch);
        ~CMcpxDspScratchDma();
        void Initialize(DWORD dwReservedPages);
        void Copy(ULONG uLinOffset, void *pSource, ULONG uSize);
        void Put(ULONG uLinOffset, ULONG dwValue)
        {
            *((PULONG)m_pDmaBufferContext->VirtualAddress + uLinOffset / sizeof(DWORD)) = dwValue;
        }
        void *GetScratchSpaceLinAddr() { return m_pDmaBufferContext->VirtualAddress; }
        ULONG GetScratchSpacePhysAddr() { return m_pDmaBufferContext->PhysicalAddress; }
        void AddPages(PMCPX_ALLOC_CONTEXT pContextArray, DWORD dwCount, PULONG pOffset);
        HRESULT AdjustFxScratch(DWORD dwSize);

    private:
        DWORD m_dwMaxPages;
        DWORD m_dwReservedPages;
        BOOL m_fGpScratch;
        MCPX_ALLOC_CONTEXT *m_pSgeTableContext;
        MCPX_ALLOC_CONTEXT *m_pDmaBufferContext;
        MCPX_ALLOC_CONTEXT m_ctxFxScratch;
        ULONG m_uRegOffsetValidPages;
    };
}


#endif
