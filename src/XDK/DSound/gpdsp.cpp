// CompileFlags: /O1giy /GF /Gz /Gy
/* Copyright (C) 2001 Microsoft Corporation. All Rights Reserved.
   DirectSound global processor manager.
   The DSP program data and these claims match the 4134 XBE. The size flags
   and /Gz reproduce its code; /GX adds exception handling absent in the XBE. */
#include "segments.h"
#include "dsapi.h"
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef const void *LPCVOID;
typedef unsigned char *PUCHAR;
typedef ULONG *PULONG;
#define KEY_SIZE 8
#define DSP_FX_DELAY_DATA_SCRATCHOFFSET 0xc000
#define MCPX_HW_GPYMEM_REG_OFFSET 0xfe836000
#define MCPX_HW_GPPMEM_REG_OFFSET 0xfe83a000
#define BIT_H2DCB_COMMAND_LOAD_CODE 1
#define HRESULT_FROM_WIN32(x) ((HRESULT)(x) <= 0 ? (HRESULT)(x) : (HRESULT)(((x) & 0xffff) | 0x80070000))
void __stdcall XAudiopUtility_GenerateKey(PUCHAR);
int __stdcall XAudiopUtility_Decode(PUCHAR, PUCHAR, DWORD, PUCHAR, BOOL);
namespace DirectSound { class CMemoryManager { public: static void *MemAlloc(DSOUND_POOL_TAG, ULONG, BOOL); static void MemFree(void *); }; }
static void * __cdecl operator new(unsigned int n) { return DirectSound::CMemoryManager::MemAlloc(DSOUND_OBJECT_POOL_TAG, n, TRUE); }
static void * __cdecl operator new[](unsigned int n) { return DirectSound::CMemoryManager::MemAlloc(DSOUND_OBJECT_POOL_TAG, n, TRUE); }
static void __cdecl operator delete(void *p) { DirectSound::CMemoryManager::MemFree(p); }
static void __cdecl operator delete[](void *p) { DirectSound::CMemoryManager::MemFree(p); }
#define NEW(type) new type
#define DELETE(p) { if (p) { delete (p); (p) = 0; } }

#define DSFX_DEFERRED 1
#define DSP_COMMANDBLOCK_SCRATCHOFFSET 2048
#define DSP_FX_STATE_XMEMORY_BASE_OFFSET 512
#define MCPX_GLOBAL_PROC_SCRATCH_SIZE 0x8000
#define MCPX_HW_GPXMEM_REG_OFFSET 0xfe830000
#define BIT_H2DCB_COMMAND_LOAD_XRAM_STATE 2
#define NV_PAPU_GPPMEM__SIZE_1 0x1000
#define MCPX_HW_AC3_NUM_INPUT_PAGES 3
#define MCPX_HW_MULTIPASS_NUM_PAGES 1
#define MCPX_HW_MAX_FX_SCRATCH_PAGES 512
extern "C" void * __cdecl memcpy(void *, const void *, unsigned int);
extern "C" void * __cdecl memset(void *, int, unsigned int);
#pragma intrinsic(memcpy, memset)
typedef const DSEFFECTMAP *LPCDSEFFECTMAP;
struct HOST_TO_DSP_COMMANDBLOCK {
    DWORD dwOffset;
    DWORD dwCodeLength;
    DWORD dwStateOffset;
    DWORD dwStateLength;
    DWORD dwCommandFlags;
    DWORD dwDspStatus;
};
typedef HOST_TO_DSP_COMMANDBLOCK *PHOST_TO_DSP_COMMANDBLOCK;
// The 371 program words of the XBE.
// Address: 0x001BA0A0
static ULONG DefaultExec[] = {
0x0BF080,
0x000155,
0x300600,
0x310000,
0x62F400,
0x000800,
0x330600,
0x0BF080,
0x0000DB,
0x301800,
0x310000,
0x62F400,
0x000800,
0x330600,
0x0BF080,
0x0000EB,
0x0BF080,
0x00009E,
0x301E00,
0x61F400,
0x001560,
0x62F400,
0x00B000,
0x63F400,
0x000280,
0x0BF080,
0x0000EB,
0x44F400,
0x0049E2,
0x0200C4,
0x240000,
0x447000,
0x00007F,
0x447000,
0x00007E,
0x07F432,
0xFFFFFF,
0x07F430,
0x000001,
0x07F431,
0x000001,

0x08F484,
0x000001,

0x0BF080,
0x000160,
0x44F000,
0xFFFFB3,
0x447000,
0x00007F,
0x0BF080,
0x00005C,
0x44F000,
0xFFFFB3,
0x447000,
0x00007D,
0x0BF080,
0x000171,
0x200013,
0x54F000,
0xFFFFB3,
0x44F000,
0x00007D,
0x0C1FF8,
0x059405,
0x218E00,
0x200044,
0x547000,
0x00007C,
0x56F400,
0x000025,
0x0BF080,
0x000126,
0x56F400,
0x00001E,
0x0BF080,
0x000126,
0x200013,
0x54F000,
0xFFFFB3,
0x44F000,
0x00007F,
0x0C1FF8,
0x059797,
0x218E00,
0x200044,
0x547000,
0x00007E,
0x44F400,
0x019E10,
0x0C1FF8,
0x05978F,
0x050F8E,
0x56F400,
0x000006,
0x0BF080,
0x000126,
0x448400,
0x56F400,
0x000000,
0x200045,
0x0D104A,
0x000039,
0x0A0480,
0x000084,
0x60F400,
0x000080,
0x44F400,
0x000F80,
0x0BF080,
0x000165,
0x0BF080,
0x000169,
0x05F420,
0xFFFFFF,
0x0461A0,
0x0462A0,
0x0463A0,
0x0464A0,
0x0465A0,
0x60F400,
0x000012,
0x61F400,
0x002971,
0x62F400,
0x000818,
0x638100,
0x0BF080,
0x0000DB,
0x56F400,
0x000012,
0x0BF080,
0x000126,
0x0A0481,
0x00009D,
0x60F400,
0x00000C,
0x56F400,
0x000080,
0x448000,
0x200040,
0x21D100,
0x448200,
0x209200,
0x638300,
0x0BF080,
0x0000DB,
0x56F400,
0x00000C,
0x0BF080,
0x000126,
0x44F400,
0x000000,
0x440400,
0x56F400,
0x000018,
0x0BF080,
0x000126,
0x00000C,
0x64F400,
0x000025,
0x44F400,
0x008000,
0x61F400,
0x000024,
0x446100,
0x56F400,
0x00002C,
0x62F400,
0x0000CC,
0x060690,
0x000017,
0x565C00,
0x0140C0,
0x000007,
0x44F400,
0x0059D2,
0x445C00,
0x44F400,
0x000020,
0x445C00,
0x07DA84,
0x445C00,
0x44F400,
0x000000,
0x445C00,
0x57E100,
0x575C00,
0x0140C8,
0x000800,
0x576100,
0x44F400,
0x0007FF,
0x445C00,
0x56F400,
0x000025,
0x0BF080,
0x0000D2,
0x0140C0,
0x000023,
0x21D400,
0x44F400,
0x004000,
0x445C00,
0x00000C,
0x001400,
0x001440,
0x001420,
0x001480,
0x0014A0,
0x001460,

0x0D1080,
0x000038,

0x08F497,
0x000000,

0x0140C6,
0x003FFF,
0x08CE15,
0x08CE14,
0x00000C,
0x220E00,
0x0140C6,
0x003FFF,
0x0140C2,
0x004000,
0x02008E,
0x56F400,
0x0059E0,
0x0200CE,
0x0A7093,
0x000002,
0x0A7091,
0x000003,
0x0A7092,
0x000004,
0x00000C,
0x220E00,
0x0140C6,
0x003FFF,
0x0140C2,
0x004000,
0x02008E,
0x56F400,
0x0059E2,
0x0200CE,
0x0A7093,
0x000002,
0x0A7091,
0x000003,
0x0A7092,
0x000004,
0x00000C,

0x08F496,
0x000001,
0x0CD604,
0x000000,
0x00000C,
0x08F496,
0x000002,
0x0CD624,
0x000000,
0x00000C,
0x08F496,
0x000003,
0x0CD603,
0x000000,
0x00000C,
0x08F496,
0x000002,
0x0CD624,
0x000000,
0x08F496,
0x000003,
0x0CD603,
0x000000,
0x00000C,
0x08F496,
0x000004,
0x0CD623,
0x000000,
0x00000C,
0x08F496,
0x000004,
0x0CD623,
0x000000,
0x08F496,
0x000001,
0x0CD604,
0x000000,
0x00000C,
0x0CC507,
0x000000,
0x08F485,
0x000080,
0x00000C,
0x050BC4,
0x0140C6,
0xFFDFFF,
0x08CE14,
0x050BCE,
0x050BD6,
0x00000C,
0x050B9D,
0x0140C6,
0xFFDFFF,
0x08CE14,
0x050BC7,
0x00000C,
0x220E00,
0x0140C6,
0x003FFF,
0x0140C2,
0x004000,
0x02008E,
0x56F400,
0x005BE2,
0x0200CE,
0x56F400,
0x000020,
0x02088E,
0x0A7091,
0x000003,
0x0A7092,
0x000004,
0x00000C,
0x220E00,
0x0140C6,
0x003FFF,
0x0140C2,
0x004000,
0x02008E,
0x56F400,
0x005BE0,
0x0200CE,
0x56F400,
0x000020,
0x02088E,
0x0A7091,
0x000003,
0x0A7092,
0x000004,
0x00000C,

0x08F485,
0x000FFF,

0x60F400,
0x000000,
0x44F400,
0x001000,
0x0BF080,
0x000165,
0x0BF080,
0x000169,
0x00000C,
0x0A8581,
0x000160,
0x08F485,
0x000002,
0x00000C,
0x200013,
0x06C420,
0x565800,
0x00000C,
0x60F400,
0x000000,
0x44F400,
0x000800,
0x200013,
0x06C420,
0x5E5800,
0x00000C,

0x000000,
0x00000C,


};
namespace DirectSound {
class CMcpxDspImage {
public:
    CMcpxDspImage() : m_pLoader(0), m_uLoaderSize(0) {}
    void Initialize() { m_pLoader = DefaultExec; m_uLoaderSize = sizeof(DefaultExec); }
    PVOID GetLoader() { return m_pLoader; }
    ULONG GetLoaderSize() { return m_uLoaderSize; }
protected:
    PVOID m_pLoader;
    ULONG m_uLoaderSize;
};
class CMcpxDspScratchDma {
public:
 CMcpxDspScratchDma(BOOL);
 ~CMcpxDspScratchDma();
 void Initialize(DWORD);
 HRESULT AdjustFxScratch(DWORD);
 VOID *GetFxScratchSpaceLinAddr() { return m_ctxFxScratch.VirtualAddress; }
 void AddPages(PMCPX_ALLOC_CONTEXT, DWORD, PULONG);
 void Copy(ULONG, VOID *, ULONG);
 VOID *GetScratchSpaceLinAddr() { return m_pDmaBufferContext->VirtualAddress; }
 DWORD m_dwMaxPages, m_dwReservedPages; BOOL m_fGpScratch;
 MCPX_ALLOC_CONTEXT *m_pSgeTableContext, *m_pDmaBufferContext;
 MCPX_ALLOC_CONTEXT m_ctxFxScratch; ULONG m_uRegOffsetValidPages;
};
class CMcpxGPDspManager {
public:
 CMcpxGPDspManager();
 void Initialize();
 ~CMcpxGPDspManager();
 VOID RestoreCommandBlock();
 HRESULT GetEffectMap(DWORD, LPCDSEFFECTMAP *);
 VOID CommitChanges(DWORD, DWORD);
 VOID AC3SetOutputBuffer(PMCPX_ALLOC_CONTEXT, ULONG);
 VOID SetMultipassBuffer(PMCPX_ALLOC_CONTEXT, ULONG);
 HRESULT SetEffectData(DWORD, DWORD, LPCVOID, DWORD, DWORD);
 HRESULT GetEffectData(DWORD, DWORD, LPVOID, DWORD);
 HRESULT DownloadEffectsImage(LPCVOID, DWORD, LPDSEFFECTIMAGEDESC *);
protected:
 HRESULT ParseEffectImageInfo(LPCVOID);
private:
 ULONG m_uAC3BufferOffset, m_uMultipassBufferOffset;
 CMcpxDspScratchDma *m_pScratchDma; CMcpxDspImage *m_pDspImage;
 ULONG m_uPMemOffset, m_uPMemMaxSize;
 DWORD m_dwCurrentLowestScratchOffset, m_dwStateSizeToCommit;
 LPDSEFFECTIMAGEDESC m_pFxDescriptor;
 HOST_TO_DSP_COMMANDBLOCK m_InitialCmdBlock;
};

// Address: 0x001A16B3
// Status: matching
CMcpxGPDspManager::CMcpxGPDspManager()
{
    m_pScratchDma = NULL;
    m_pDspImage = NULL;
    m_uPMemMaxSize = NV_PAPU_GPPMEM__SIZE_1;
    m_uPMemOffset = 0;

    m_dwCurrentLowestScratchOffset = MCPX_GLOBAL_PROC_SCRATCH_SIZE;
    m_dwStateSizeToCommit = 0;

}

// Address: 0x001A1995
// Status: matching
CMcpxGPDspManager::~CMcpxGPDspManager()
{
    DELETE(m_pScratchDma);
    DELETE(m_pDspImage);
#ifndef MCPX_BOOT_LIB
    DELETE(m_pFxDescriptor);
#endif
}

// The original dereferences both allocations before checking scratch DMA.
// Address: 0x001A16D2
// Status: matching
VOID
CMcpxGPDspManager::Initialize()
{
    //
    // create the dsp table class that holds the code for all effects + loader
    //

    m_pDspImage = NEW(CMcpxDspImage());
    ASSERT(m_pDspImage);

    m_pDspImage->Initialize();

    //
    // allocate the scratch Dma, telling it we are the GP
    //

    m_pScratchDma = NEW(CMcpxDspScratchDma(TRUE));
    ASSERT(m_pScratchDma);

    //
    // initialize scratch space handler
    //

    m_pScratchDma->Initialize(MCPX_HW_AC3_NUM_INPUT_PAGES+MCPX_HW_MULTIPASS_NUM_PAGES+MCPX_HW_MAX_FX_SCRATCH_PAGES);

    if (!m_pScratchDma)
    {
        ASSERT(FALSE && "CMcpxDspManager::Initialize - one of the objects could not be constructed\n");
        return;
    }

    ULONG uOffset = 0;

    ASSERT(m_pDspImage->GetLoaderSize() < DSP_COMMANDBLOCK_SCRATCHOFFSET);

    //
    // load a default exec program to get the GP pumping data to system memory
    //

    m_pScratchDma->Copy(uOffset,
                        (VOID *)m_pDspImage->GetLoader(),
                        m_pDspImage->GetLoaderSize());

    return ;

}

// Address: 0x001A19D6
// Status: matching

HRESULT CMcpxGPDspManager::DownloadEffectsImage
(
    LPCVOID                 pvImageBuffer,
    DWORD                   dwImageSize,
    LPDSEFFECTIMAGEDESC *   ppImageDesc
)
{

    HRESULT hr = DS_OK;
#ifndef MCPX_BOOT_LIB

    PHOST_TO_DSP_COMMANDBLOCK pCmdBlock;

    //
    // do some basic validation of the image
    // this should be the image generated by our XPS2 tool..
    //

    ASSERT(dwImageSize > (DSP_COMMANDBLOCK_SCRATCHOFFSET + sizeof(HOST_TO_DSP_COMMANDBLOCK)));

    //
    // verify that command block is preset for instructing the DSP to download new
    // code and state
    //

    pCmdBlock = (PHOST_TO_DSP_COMMANDBLOCK) ((PUCHAR)pvImageBuffer + DSP_COMMANDBLOCK_SCRATCHOFFSET);

    ASSERT(pCmdBlock->dwCommandFlags & BIT_H2DCB_COMMAND_LOAD_CODE);
    ASSERT(pCmdBlock->dwCommandFlags & BIT_H2DCB_COMMAND_LOAD_XRAM_STATE);

    ASSERT(dwImageSize <= MCPX_GLOBAL_PROC_SCRATCH_SIZE);

    //
    // proceed to copy the buffer they passed us into offset 0 of scratch memory
    // first zero out the flags in the command block so the dsp does not attempt
    // to download yet
    //

    PHOST_TO_DSP_COMMANDBLOCK pPrivateCmdBlock = (PHOST_TO_DSP_COMMANDBLOCK) ((PUCHAR)m_pScratchDma->GetScratchSpaceLinAddr() + DSP_COMMANDBLOCK_SCRATCHOFFSET);
    memset(pPrivateCmdBlock,0,sizeof(HOST_TO_DSP_COMMANDBLOCK));

    //
    // copy their image into two parts: 1st part is the command block, second is the rest
    // we dont copy the flags since we want them 0 in the scratch image
    //

    pPrivateCmdBlock->dwOffset = pCmdBlock->dwOffset;
    pPrivateCmdBlock->dwCodeLength = pCmdBlock->dwCodeLength;
    pPrivateCmdBlock->dwStateOffset = pCmdBlock->dwStateOffset;
    pPrivateCmdBlock->dwStateLength = pCmdBlock->dwStateLength;
    pPrivateCmdBlock->dwDspStatus = pCmdBlock->dwDspStatus;

    m_pScratchDma->Copy(DSP_COMMANDBLOCK_SCRATCHOFFSET+sizeof(HOST_TO_DSP_COMMANDBLOCK),
                        (PUCHAR)pCmdBlock+sizeof(HOST_TO_DSP_COMMANDBLOCK),
                        dwImageSize - DSP_COMMANDBLOCK_SCRATCHOFFSET - sizeof(HOST_TO_DSP_COMMANDBLOCK));

    //
    // parse FX description array, to be used by the SetEffectData api
    //

    hr = ParseEffectImageInfo(pvImageBuffer);
    if (FAILED(hr)){
        return hr;
    }

    if(ppImageDesc) {
        *ppImageDesc = m_pFxDescriptor;
    }

    //
    // we need to keep a cached version of the command block associated with this image
    // We do this so if the user calls SetEffectData and then a delta panic occurs,
    // we can restore the command block and re-download the original code from the
    // correct offset
    //

    memcpy(&m_InitialCmdBlock,pPrivateCmdBlock,sizeof(m_InitialCmdBlock));

#endif //MCPX_BOOT_LIB

    return hr;


}

// Address: 0x001A1747
// Status: matching

VOID CMcpxGPDspManager::RestoreCommandBlock()
{

    PHOST_TO_DSP_COMMANDBLOCK pPrivateCmdBlock = (PHOST_TO_DSP_COMMANDBLOCK) ((PUCHAR)m_pScratchDma->GetScratchSpaceLinAddr() + DSP_COMMANDBLOCK_SCRATCHOFFSET);

    pPrivateCmdBlock->dwCommandFlags = 0;
    memcpy(pPrivateCmdBlock,&m_InitialCmdBlock,sizeof(m_InitialCmdBlock));

}

// Address: 0x001A1769
// Status: matching
HRESULT CMcpxGPDspManager::ParseEffectImageInfo(LPCVOID pScratchImage)
{
    DWORD dwValue;
    HRESULT hr = S_OK;

#ifndef MCPX_BOOT_LIB

    //
    // retrieve and cache the FX description array
    // We will use it later when the game calls the UpdateEffectParameters API
    //

    LPDSEFFECTIMAGEDESC pDescriptor;
    UCHAR szKey[8];
    int err;
    DWORD dwFxScratchSize = 0;

    PUCHAR pCodeBlock;
    PUCHAR pKeyBlock;

    PHOST_TO_DSP_COMMANDBLOCK pCmdBlock = (PHOST_TO_DSP_COMMANDBLOCK) ((PUCHAR)m_pScratchDma->GetScratchSpaceLinAddr() + DSP_COMMANDBLOCK_SCRATCHOFFSET);

    pDescriptor = (LPDSEFFECTIMAGEDESC) ((PUCHAR)m_pScratchDma->GetScratchSpaceLinAddr() +
        DSP_COMMANDBLOCK_SCRATCHOFFSET +\
        sizeof(HOST_TO_DSP_COMMANDBLOCK) +\
        (pCmdBlock->dwCodeLength*sizeof(DWORD)) +\
        (pCmdBlock->dwStateLength*sizeof(DWORD)) );


	//
	// initialize descriptor
	//

	DWORD dwDescriptorSize = sizeof(DSEFFECTIMAGEDESC) +
		sizeof(DSEFFECTMAP)*(pDescriptor->dwEffectCount-1);


    if (m_pFxDescriptor != NULL) {

        DELETE(m_pFxDescriptor);

    }

    m_pFxDescriptor = (LPDSEFFECTIMAGEDESC) NEW(BYTE[dwDescriptorSize]);

    if (m_pFxDescriptor == NULL) {
        return E_OUTOFMEMORY;
    }

    //
    // check the scratch space usage for the FX chain
    // adjust our ram allocation if required
    //

    if (FAILED(hr = m_pScratchDma->AdjustFxScratch(pDescriptor->dwTotalScratchSize))){
        return hr;
    }

    //
    // we will have to decode the dsp code words since each one
    // is encrypted, using a different dsp dev supplied key.
    // we do in-place decryption
    //

    pCodeBlock = (PUCHAR)pCmdBlock + sizeof(HOST_TO_DSP_COMMANDBLOCK);
    pKeyBlock = (PUCHAR)pDescriptor + dwDescriptorSize;

    //
    // decode keys used to encrypt block
    //

	XAudiopUtility_GenerateKey(szKey);

	err = XAudiopUtility_Decode(szKey,
		pKeyBlock,
		KEY_SIZE*pDescriptor->dwEffectCount,
		pKeyBlock,
		FALSE);

    hr = HRESULT_FROM_WIN32(err);
    if (FAILED(hr)) {
        ((void)0);
        return hr;
    }

    //
    // we need to convert all offsets in FX description elements
    // from relative (the tool creates relative offsets) to absolute
    // This way the caller can treat the LPVOIDs into State, Ymem, Code
    // as normal virtual memory pointers.
    //

    for (ULONG i=0;i<pDescriptor->dwEffectCount;i++) {

        //
        // decode key block in place using appropriate key
        //

        err = XAudiopUtility_Decode((pKeyBlock+i*KEY_SIZE),
            pCodeBlock,
            pDescriptor->aEffectMaps[i].dwCodeSize,
            pCodeBlock,
            FALSE);

        hr = HRESULT_FROM_WIN32(err);
        if (FAILED(hr)) {
            ((void)0);
            return hr;
        }

        pCodeBlock += pDescriptor->aEffectMaps[i].dwCodeSize;

        //
        // convert code first
        //

        dwValue = (DWORD) pDescriptor->aEffectMaps[i].lpvCodeSegment;

        //
        // create a P-memory absolute address in bytes
        //

        dwValue -= (DSP_COMMANDBLOCK_SCRATCHOFFSET+sizeof(HOST_TO_DSP_COMMANDBLOCK));

        //
        // the fx start after the default engine P-words
        //

        dwValue += m_pDspImage->GetLoaderSize();

        //
        // convert P-memory address to a MCPX base register space address
        //

        dwValue += MCPX_HW_GPPMEM_REG_OFFSET;

        pDescriptor->aEffectMaps[i].lpvCodeSegment = (LPVOID)dwValue;

        //
        // do the same for Y memory. The tool creates absolute Ymem addresses
        // so all we need to do is add the register space offset
        //

        dwValue = (DWORD) pDescriptor->aEffectMaps[i].lpvYMemorySegment;

        //
        // convert Y-memory address to a MCPX base register space address
        //

        dwValue += MCPX_HW_GPYMEM_REG_OFFSET;
        pDescriptor->aEffectMaps[i].lpvYMemorySegment = (LPVOID)dwValue;

        //
        // now convert X-memory relative address
        //

        dwValue = (DWORD) pDescriptor->aEffectMaps[i].lpvStateSegment;

        //
        // create a X-memory absolute address in bytes
        //

        dwValue -= (DSP_COMMANDBLOCK_SCRATCHOFFSET+sizeof(HOST_TO_DSP_COMMANDBLOCK));
        dwValue -= pCmdBlock->dwCodeLength*sizeof(DWORD);
        dwValue += DSP_FX_STATE_XMEMORY_BASE_OFFSET;

        //
        // convert X-memory address to a MCPX base register space address
        //

        dwValue += MCPX_HW_GPXMEM_REG_OFFSET;
        pDescriptor->aEffectMaps[i].lpvStateSegment = (LPVOID)dwValue;

        //
        // finally fixup scratch space offset to point to a real VA, not
        // just a relative scratch offset
        //

        dwValue = (DWORD)pDescriptor->aEffectMaps[i].lpvScratchSegment;
        dwValue += (DWORD) m_pScratchDma->GetFxScratchSpaceLinAddr();

        //
        // subtract the fx delay line base offset
        //

        dwValue -= DSP_FX_DELAY_DATA_SCRATCHOFFSET;

        pDescriptor->aEffectMaps[i].lpvScratchSegment = (LPVOID) dwValue;

    }

    memcpy(m_pFxDescriptor,pDescriptor,dwDescriptorSize);

    //
    // the dsp will automagically DMA in the new FX dsp code and state when its done with the
    // current 32 sample block processing...
    //

    pCmdBlock->dwCommandFlags = BIT_H2DCB_COMMAND_LOAD_CODE | BIT_H2DCB_COMMAND_LOAD_XRAM_STATE;

    volatile DWORD *pdwflags = &pCmdBlock->dwCommandFlags;
    while(*pdwflags != 0);

#endif // MCPX_BOOT_LIB

    return S_OK;

}

// Address: 0x001A1A6F
// Status: matching
HRESULT
CMcpxGPDspManager::SetEffectData
(
    DWORD                   dwEffectIndex,
    DWORD                   dwOffset,
    LPCVOID                 pvData,
    DWORD                   dwDataSize,
    DWORD                   dwFlags
)
{
    LPCDSEFFECTMAP pFxDesc;
    PHOST_TO_DSP_COMMANDBLOCK pCmdBlock;
    DWORD dwScratchOffset;
    LPVOID pvXramBuffer;
    HRESULT hr;

    ASSERT(dwDataSize >= sizeof(DWORD));

    //
    // FX offset and size must be dword aligned
    //

    ASSERT(!(dwDataSize & 0x00000003));
    ASSERT(!(dwOffset & 0x00000003));

    //
    // get effect map
    //

    hr = GetEffectMap(dwEffectIndex, &pFxDesc);
    if (FAILED(hr)) {
        return hr;
    }

    //
    // validate fx specific parameters
    //

    ASSERT(pFxDesc->dwStateSize >= (dwOffset+dwDataSize));

    //
    // copy in the data they want to update
    // figure a scratch offset, from the mcpx base register space offset
    //

    pCmdBlock = (PHOST_TO_DSP_COMMANDBLOCK) ((PUCHAR)m_pScratchDma->GetScratchSpaceLinAddr() + DSP_COMMANDBLOCK_SCRATCHOFFSET);

    //
    // we reverse-engineer the scratch offset we stomped on in SetFxDescriptor..
    // needless to say this is magic so if you plan to change make sure you change
    // xgpimage AND SetFxDescriptor correctly as well
    //

    dwScratchOffset = (DWORD)pFxDesc->lpvStateSegment;
    dwScratchOffset -= MCPX_HW_GPXMEM_REG_OFFSET;
    dwScratchOffset -= DSP_FX_STATE_XMEMORY_BASE_OFFSET;
    dwScratchOffset += (DSP_COMMANDBLOCK_SCRATCHOFFSET+sizeof(HOST_TO_DSP_COMMANDBLOCK));
    dwScratchOffset += pCmdBlock->dwCodeLength*sizeof(DWORD);

    dwScratchOffset += dwOffset;

    //
    // copy in the data they want to update
    //

    m_pScratchDma->Copy(dwScratchOffset,
                        (PVOID)pvData,
                        dwDataSize);

    if (dwFlags & DSFX_DEFERRED) {

        //
        // based on where the offset they are updating is, we might have to update
        // our scratch image to deal with sparse memory pokes. If somebody calls
        // SetEffectData(FALSE) twice but the two memory blocks they are updating are
        // non-contigious, we need to fill in the in between memory with latest state
        // from the dsp. Then at commit time, we can commit one big block all at once
        //

        if (m_dwCurrentLowestScratchOffset != MCPX_GLOBAL_PROC_SCRATCH_SIZE) {

            //
            // this is not the first deferred SetEffectData command
            // so we can go ahead and do the sparse checks
            //

            if ((m_dwCurrentLowestScratchOffset+m_dwStateSizeToCommit) < dwScratchOffset) {

                //
                // sparse update, on the high end...
                //

                dwDataSize += dwScratchOffset - (m_dwCurrentLowestScratchOffset+m_dwStateSizeToCommit);

            } else if (m_dwCurrentLowestScratchOffset > (dwScratchOffset+dwDataSize)){

                //
                // sparse update below the last block updated
                //

                dwDataSize += m_dwCurrentLowestScratchOffset-(dwScratchOffset+dwDataSize);

            }

        }

        m_dwCurrentLowestScratchOffset = min(m_dwCurrentLowestScratchOffset,dwScratchOffset);
        m_dwStateSizeToCommit += dwDataSize;

    } else {

        //
        // if they want to commit now, poke directly the XRAM offset
        //

        pvXramBuffer = (LPVOID) ((DWORD)pFxDesc->lpvStateSegment + dwOffset);
        memcpy(pvXramBuffer,pvData,dwDataSize);
    }

    return DS_OK;

}

// Address: 0x001A1B18
// Status: matching
HRESULT
CMcpxGPDspManager::GetEffectData
(
    DWORD                   dwEffectIndex,
    DWORD                   dwOffset,
    LPVOID                  pvData,
    DWORD                   dwDataSize
)
{
    LPCDSEFFECTMAP pFxDesc;
    LPVOID pvXramBuffer;
    HRESULT hr;

    ASSERT(dwDataSize >= sizeof(DWORD));

    //
    // FX offset and size must be dword aligned
    //

    ASSERT(!(dwDataSize & 0x00000003));
    ASSERT(!(dwOffset & 0x00000003));

    //
    // get effect map
    //

    hr = GetEffectMap(dwEffectIndex, &pFxDesc);
    if (FAILED(hr)) {
        return hr;
    }

    //
    // validate fx specific parameters
    //

    ASSERT(pFxDesc->dwStateSize >= (dwOffset+dwDataSize));

    //
    // copy fx data
    //

    pvXramBuffer = (LPVOID) ((DWORD)pFxDesc->lpvStateSegment + dwOffset);
    memcpy(pvData,pvXramBuffer,dwDataSize);

    return DS_OK;

}

// Address: 0x001A18DE
// Status: matching
HRESULT
CMcpxGPDspManager::GetEffectMap
(
    DWORD                   dwEffectIndex,
    LPCDSEFFECTMAP *        ppEffectMap
)
{
    DSEFFECTIMAGEDESC* pDescriptor = m_pFxDescriptor;

    ASSERT(pDescriptor);
    ASSERT(ppEffectMap);

    //
    // validate params
    //

    if (dwEffectIndex > pDescriptor->dwEffectCount-1) {

        ((void)0);

        return DSERR_INVALIDCALL;

    }

    //
    // retrieve the effect they want to modify
    //

    *ppEffectMap = &pDescriptor->aEffectMaps[dwEffectIndex];

    return DS_OK;
}

// Address: 0x001A1905
// Status: matching
VOID
CMcpxGPDspManager::CommitChanges(DWORD dwScratchOffset,DWORD dwDataSize)
{

    PHOST_TO_DSP_COMMANDBLOCK pCmdBlock;

    if (dwDataSize == 0) {

        //
        // use internal members for deferred state update
        //

        dwDataSize = m_dwStateSizeToCommit;
        dwScratchOffset = m_dwCurrentLowestScratchOffset;

        if ((dwScratchOffset == MCPX_GLOBAL_PROC_SCRATCH_SIZE) ||
            (dwDataSize == 0)) {

            //
            // no changes to commit
            //

            ((void)0);
            return;

        }
    }


    //
    // the caller wants to update internal DSP state with this call
    // set up the command block, to signal the DSP to DMA in the new state
    //

    pCmdBlock = (PHOST_TO_DSP_COMMANDBLOCK) ((PUCHAR)m_pScratchDma->GetScratchSpaceLinAddr() + DSP_COMMANDBLOCK_SCRATCHOFFSET);

    //
    // before we go stomping on the existing command block
    // make sure there is no other pending command
    //

    volatile DWORD *pdwflags = &pCmdBlock->dwCommandFlags;
    while(*pdwflags != 0);

    //
    // create xram offset
    // the original base offset can be calculated from the code size
    // the DSP default engine will add this offset to the base offset where the concatenated state blocks live
    //


    pCmdBlock->dwOffset = dwScratchOffset/sizeof(DWORD) -
        (pCmdBlock->dwCodeLength+sizeof(HOST_TO_DSP_COMMANDBLOCK)/sizeof(DWORD)) -
        (DSP_COMMANDBLOCK_SCRATCHOFFSET/sizeof(DWORD));

    pCmdBlock->dwStateOffset = dwScratchOffset;
    pCmdBlock->dwStateLength = dwDataSize/sizeof(DWORD);

    pCmdBlock->dwCommandFlags = BIT_H2DCB_COMMAND_LOAD_XRAM_STATE;

    //
    // set internal member to signal deferred state updates have been flushed
    //

    m_dwCurrentLowestScratchOffset = MCPX_GLOBAL_PROC_SCRATCH_SIZE;
    m_dwStateSizeToCommit = 0;

}

// Address: 0x001A196A
// Status: matching
VOID
CMcpxGPDspManager::AC3SetOutputBuffer(PMCPX_ALLOC_CONTEXT pMem, ULONG uNumOfPages)
{
    //
    // we need to add these pages to the GP dma table
    //

    m_pScratchDma->AddPages(pMem, uNumOfPages, &m_uAC3BufferOffset);

    return;
}

// Address: 0x001A197E
// Status: matching
VOID
CMcpxGPDspManager::SetMultipassBuffer(PMCPX_ALLOC_CONTEXT pMem, ULONG uNumOfPages)
{
    //
    // we need to add these pages to the GP dma table
    //

    m_pScratchDma->AddPages(pMem, uNumOfPages, &m_uMultipassBufferOffset);

    return;
}

}
