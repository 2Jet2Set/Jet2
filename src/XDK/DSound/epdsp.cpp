// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
// Include: xbe
/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound encode processor manager, checked
   against the 4134 XBE. The Dolby Digital encoder firmware is eight tables of words for the
   encode processor, each in a file of its own that the build writes from the XBE. The
   tables are the file's own and its functions stand in the order of the library object's
   line records. */
#include "segments.h"
#include "mcpx.h"
#include "epdsp.h"

using namespace DirectSound;

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define MCPX_HW_AC3_NUM_INPUT_PAGES 3
#define PAGE_SIZE 0x1000
#define AC3_FRAME_SIZE 256
#define AC3_NUM_CHANNELS 6
#define MCPX_MEM_EPSCRATCH 14

#pragma const_seg("DOLBY")
// The encoder's image: the super executive, the loader and the six programs.
// Address: 0x0027E080
const ULONG AC3SuperExec[200] =
{
#include "AC3SuperExec.h"
};

// Address: 0x0027E3A0
const ULONG AC3Loader[352] =
{
#include "AC3Loader.h"
};

// Address: 0x0027E920
const ULONG AC3Dolby1[0x2B3] =
{
#include "AC3Dolby1.h"
};

// Address: 0x0027F3F0
const ULONG AC3Dolby2[0x844] =
{
#include "AC3Dolby2.h"
};

// Address: 0x00281500
const ULONG AC3Dolby3[0x652] =
{
#include "AC3Dolby3.h"
};

// Address: 0x00282E48
const ULONG AC3Dolby4[0x6D3] =
{
#include "AC3Dolby4.h"
};

// Address: 0x00284998
const ULONG AC3Dolby5[0x7D] =
{
#include "AC3Dolby5.h"
};

// Address: 0x00284B90
const ULONG AC3Dolby6[0x8A] =
{
#include "AC3Dolby6.h"
};

// Initial configuration of the Dolby encoder.
// Address: 0x00284DB8
const DOLBY_CONFIG_TABLE AC3ConfigTable =
{
    24,         // table size
    1,          // perform dolby surround encode flag
    1,          // perform dolby game encode flag
    0,          // perform downmix
    0,          // ac3 pcm sampling rate code
    7,          // ac3 dolby input channel config code (acmod)
    1,          // lfe channel present flag
    31,         // ac3 dialnorm value
    9,          // ac3 channel bandwidth code
    0,          // channel lpf enabled flag
    1,          // lfe channel lpf enabled flag
    1,          // dc hpf enabled flag
    0,          // dynrng exists flag
    0,          // ac3 dynrng code
    1,          // compr exists flag
    0xEF,       // ac3 compr code
    0,          // dolby surround gain enabled flag
    0x65AC8C,   // dolby surround encoder gain value
    2,          // dolby surround mode
    0, 0, 0, 0, 0
};
#pragma const_seg("DSOUND_RD")

// Size of the EP scratch memory the encoder takes: the super executive, the loader and the
// loader table below the programs' base, then the programs, the configuration table and the heap.
// Address: 0x001A74A6
// Status: matching
ULONG CMcpxEPDspManager::AC3GetTotalScratchSize()
{
    return (AC3_DOLBYBASE
            + sizeof(AC3Dolby1) / sizeof(DWORD)
            + sizeof(AC3Dolby2) / sizeof(DWORD)
            + sizeof(AC3Dolby3) / sizeof(DWORD)
            + sizeof(AC3Dolby4) / sizeof(DWORD)
            + sizeof(AC3Dolby5) / sizeof(DWORD)
            + sizeof(AC3Dolby6) / sizeof(DWORD)
            + sizeof(AC3ConfigTable) / sizeof(DWORD)
            + AC3_HEAPLENGTH) * sizeof(DWORD);
}

inline void CMcpxEPDspManager::AC3GetSuperExec(PVOID *ppData, ULONG *pSize, ULONG *pBase)
{
    *ppData = (PVOID)AC3SuperExec;
    *pSize = sizeof(AC3SuperExec) / sizeof(DWORD);
    *pBase = AC3_SUPREXECBASE;
}

inline void CMcpxEPDspManager::AC3GetLoader(PVOID *ppData, ULONG *pSize, ULONG *pBase)
{
    *ppData = (PVOID)AC3Loader;
    *pSize = sizeof(AC3Loader) / sizeof(DWORD);
    *pBase = AC3_LOADERBASE;
}

inline PVOID CMcpxEPDspManager::AC3GetInitialConfigTable()
{
    return (PVOID)&AC3ConfigTable;
}

// The encoder's programs by index.
// Address: 0x001A74AC
// Status: matching
void CMcpxEPDspManager::AC3GetProgram(ULONG uIndex, PVOID *ppData, ULONG *pSize)
{
    switch(uIndex)
    {
    case 0:
        *ppData = (PVOID)AC3Dolby1;
        *pSize = sizeof(AC3Dolby1) / sizeof(DWORD);
        break;
    case 1:
        *ppData = (PVOID)AC3Dolby2;
        *pSize = sizeof(AC3Dolby2) / sizeof(DWORD);
        break;
    case 2:
        *ppData = (PVOID)AC3Dolby3;
        *pSize = sizeof(AC3Dolby3) / sizeof(DWORD);
        break;
    case 3:
        *ppData = (PVOID)AC3Dolby4;
        *pSize = sizeof(AC3Dolby4) / sizeof(DWORD);
        break;
    case 4:
        *ppData = (PVOID)AC3Dolby5;
        *pSize = sizeof(AC3Dolby5) / sizeof(DWORD);
        break;
    case 5:
        *ppData = (PVOID)AC3Dolby6;
        *pSize = sizeof(AC3Dolby6) / sizeof(DWORD);
        break;
    default:
        *ppData = NULL;
        *pSize = 0;
        break;
    }
}

// Address: 0x001A754A
// Status: matching
CMcpxEPDspManager::CMcpxEPDspManager()
{
    m_pGlobalProc = NULL;
    m_pScratchDma = NULL;
    m_pConfigTable = NULL;
}

// Address: 0x001A763F
// Status: matching
CMcpxEPDspManager::~CMcpxEPDspManager()
{
    if(m_pScratchDma)
    {
        delete m_pScratchDma;
        m_pScratchDma = NULL;
    }
}

// Copies the Dolby encoder image into the EP scratch memory: super executive, loader,
// the six programs, the configuration table and the loader table that describes them
// (the title's build has no debug override of the image).
// Address: 0x001A765C
// Status: matching
void CMcpxEPDspManager::Initialize(CMcpxGPDspManager *pGlobalProc)
{
    m_pGlobalProc = pGlobalProc;

    m_pScratchDma = NEW(CMcpxDspScratchDma(FALSE));
    m_pScratchDma->Initialize(0);

    {
        PVOID pCode;
        ULONG uSize;
        ULONG uBase;

        AC3GetSuperExec(&pCode, &uSize, &uBase);
        m_pScratchDma->Copy(uBase * sizeof(ULONG), (VOID *)pCode, uSize * sizeof(ULONG));

        AC3GetLoader(&pCode, &uSize, &uBase);
        m_pScratchDma->Copy(uBase * sizeof(ULONG), (VOID *)pCode, uSize * sizeof(ULONG));

        DOLBY_LOADER_TABLE LoaderTable;

        LoaderTable.tableSize = sizeof(DOLBY_LOADER_TABLE) / sizeof(ULONG);
        LoaderTable.maxProgs = AC3GetMaxPrograms();

        ULONG uCurrentOffset = AC3GetProgramBase();

        ULONG uCnt;
        for(uCnt = 0; uCnt < AC3GetMaxPrograms(); uCnt++)
        {
            AC3GetProgram(uCnt, &pCode, &uSize);
            m_pScratchDma->Copy(uCurrentOffset * sizeof(ULONG), (VOID *)pCode, uSize * sizeof(ULONG));

            LoaderTable.prog[uCnt].ptr = uCurrentOffset;
            LoaderTable.prog[uCnt].size = uSize;
            uCurrentOffset += uSize;
        }

        ULONG *pConfig = (ULONG *)AC3GetInitialConfigTable();

        // The first word of the configuration table is its size.
        uSize = pConfig[0];

        LoaderTable.config_ptr = uCurrentOffset;
        LoaderTable.config_size = uSize;

        m_pScratchDma->Copy(uCurrentOffset * sizeof(ULONG), (VOID *)pConfig, uSize * sizeof(ULONG));

        m_pConfigTable = uCurrentOffset * sizeof(ULONG) + (PUCHAR)m_pScratchDma->GetScratchSpaceLinAddr();

        uCurrentOffset += uSize;

        LoaderTable.pingpong_offset = 0;
        LoaderTable.reserved1 = 0;
        LoaderTable.reserved2 = 0;
        LoaderTable.reserved3 = 0;

        LoaderTable.heap_ptr = uCurrentOffset;
        LoaderTable.heap_size = AC3GetHeapSize();

        m_pScratchDma->Copy(AC3GetLoaderTableBase() * sizeof(ULONG), (VOID *)&LoaderTable, sizeof(DOLBY_LOADER_TABLE));
    }

    // The GP writes the Dolby input into the last pages of the EP scratch memory.
    AC3StartGpInput(CMcpxCore::m_ctxMemory[MCPX_MEM_EPSCRATCH].Size - (MCPX_HW_AC3_NUM_INPUT_PAGES * PAGE_SIZE));
}

// Address: 0x001A7557
// Status: matching
DOLBY_CONFIG_TABLE *CMcpxEPDspManager::GetDolbyConfigTable()
{
    return (DOLBY_CONFIG_TABLE *)m_pConfigTable;
}

// Address: 0x001A755B
// Status: matching
void CMcpxEPDspManager::AC3StartGpInput(ULONG uLinOffset)
{
    MCPX_ALLOC_CONTEXT mem[MCPX_HW_AC3_NUM_INPUT_PAGES];
    ULONG uNumOfPagesForInput = MCPX_HW_AC3_NUM_INPUT_PAGES;
    ULONG uOffset = AC3_LOADERTABLEBASE * sizeof(ULONG);
    ULONG uCnt;

    m_pScratchDma->Put(uOffset + DOLBY_LOADER_TABLE_OFFSET(pcm_ptr), uLinOffset / sizeof(ULONG));
    m_pScratchDma->Put(uOffset + DOLBY_LOADER_TABLE_OFFSET(pcm_size), AC3_FRAME_SIZE * AC3_NUM_CHANNELS);

    for(uCnt = 0; uCnt < uNumOfPagesForInput; uCnt++)
    {
        mem[uCnt].VirtualAddress = (PUCHAR)m_pScratchDma->GetScratchSpaceLinAddr() + uLinOffset;
        mem[uCnt].PhysicalAddress = m_pScratchDma->GetScratchSpacePhysAddr() + uLinOffset;
        mem[uCnt].Size = PAGE_SIZE;
        uLinOffset += mem[uCnt].Size;
    }

    m_pGlobalProc->AC3SetOutputBuffer(mem, uNumOfPagesForInput);
}

// Address: 0x001A75D2
// Status: matching
void CMcpxEPDspManager::AC3SetAnalogOutput(ULONG uAnalogFifoIndex, ULONG uSize)
{
    ULONG uOffset = AC3_LOADERTABLEBASE * sizeof(ULONG);

    m_pScratchDma->Put(uOffset + DOLBY_LOADER_TABLE_OFFSET(ltrt_ptr), uAnalogFifoIndex);
    m_pScratchDma->Put(uOffset + DOLBY_LOADER_TABLE_OFFSET(ltrt_size), uSize / sizeof(ULONG));
}

// Address: 0x001A75FA
// Status: matching
void CMcpxEPDspManager::AC3SetDigitalOutput(ULONG uDigitalFifoIndex, ULONG uSize)
{
    ULONG uOffset = AC3_LOADERTABLEBASE * sizeof(ULONG);

    m_pScratchDma->Put(uOffset + DOLBY_LOADER_TABLE_OFFSET(ac3_ptr), uDigitalFifoIndex);
    m_pScratchDma->Put(uOffset + DOLBY_LOADER_TABLE_OFFSET(ac3_zero_fill), 1);
    m_pScratchDma->Put(uOffset + DOLBY_LOADER_TABLE_OFFSET(ac3_preamble), 1);
    m_pScratchDma->Put(uOffset + DOLBY_LOADER_TABLE_OFFSET(ac3_size), uSize / sizeof(ULONG));
}
