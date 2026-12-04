// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Device creation and destruction; claims checked against the 4134 XBE. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"
#include "pusher.h"
#include "pixelcont.h"

extern "C" void * __stdcall LocalFree(void *);
extern "C" __declspec(dllimport) void __stdcall MmFreeContiguousMemory(void *);
extern "C" __declspec(dllimport) void * __stdcall AvGetSavedDataAddress();

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define AV_OPTION_BLANK_SCREEN 9
#define TILE_ZBUFFER 1
#define TILE_FRAMEBUFFER 0
#define STATE_RECORDPUSHBUFFER 0x04
#define g_pDevice D3D8::D3D_g_pDevice

#define STATE_COPYSWAP 0x4000
#define D3DSWAPEFFECT_COPY 3
#define ANTIALIAS_NONE 0x11
#define ANTIALIAS_ACTIVE 0x3000
#define ANTIALIAS_MULTISAMPLE 0x1000
#define ANTIALIAS_QUINCUNX 0x100
#define ANTIALIAS_GAUSSIAN 0x200
#define ANTIALIAS_SCALE_MASK 0xff
#define ANTIALIAS_FORMAT_MASK 0xf0000
#define ANTIALIAS_XSCALE(t) (((t) >> 4) & 0xf)
#define ANTIALIAS_YSCALE(t) ((t) & 0xf)
#define D3DMULTISAMPLE_PREFILTER_FORMAT_X1R5G5B5 0x10000
#define D3DMULTISAMPLE_PREFILTER_FORMAT_R5G6B5 0x20000
#define D3DMULTISAMPLE_PREFILTER_FORMAT_X8R8G8B8 0x30000
#define D3DMULTISAMPLE_PREFILTER_FORMAT_A8R8G8B8 0x40000
#define D3DMULTISAMPLEMODE_1X 0
#define D3DMULTISAMPLEMODE_2X 1
#define D3DMULTISAMPLEMODE_4X 2
#define D3DTEXF_LINEAR 2
#define D3DTEXF_QUINCUNX 4
#define D3DTEXF_GAUSSIANCUBIC 5
#define D3DRS_MULTISAMPLEMODE 135
#define D3DRS_SWAPFILTER 116
#define D3DTILE_FLAGS_ZBUFFER 0x00000001
#define D3DTILE_FLAGS_Z32BITS 0x04000000
#define D3D_TILED_SURFACE_ALIGNMENT 0x4000
#define NV097_SET_FLIP_READ 0x0120
#define AGP_APERTURE_BYTES (128 * 1024 * 1024)
#define PAGE_READWRITE 0x00000004
#define PAGE_WRITECOMBINE 0x00000400
#define max(a,b) (((a) > (b)) ? (a) : (b))
extern "C" __declspec(dllimport) void * __stdcall MmAllocateContiguousMemoryEx(
    ULONG NumberOfBytes, ULONG LowestAcceptableAddress, ULONG HighestAcceptableAddress,
    ULONG Alignment, ULONG ProtectionType);
#define INSTANCE_MEM_MAXSIZE 0x5000
#define D3DDIRTYFLAG_REALLY_FILTHY 0x00007f7f
#define D3DFVF_XYZ 0x002
#define D3DCLEAR_ZBUFFER 0x00000001
#define D3DCLEAR_STENCIL 0x00000002
#define NV01_NULL 0x30
#define NV01_CONTEXT_DMA_FROM_MEMORY 0x02
#define NV01_CONTEXT_DMA_TO_MEMORY 0x03
#define NV01_CONTEXT_DMA_IN_MEMORY 0x3d
#define NV01_CONTEXT_BETA 0x12
#define NV01_CONTEXT_CLIP_RECTANGLE 0x19
#define NV03_CONTEXT_ROP 0x43
#define NV03_MEMORY_TO_MEMORY_FORMAT 0x39
#define NV04_CONTEXT_PATTERN 0x44
#define NV04_CONTEXT_COLOR_KEY 0x57
#define NV04_CONTEXT_BETA 0x72
#define NV10_CONTEXT_SURFACES_2D 0x62
#define NV15_IMAGE_BLIT 0x9f
#define NV20_KELVIN_PRIMITIVE 0x97
#define NV20_CHANNEL_DMA 0x206e
// Debug monitor globals the perf framework reads (leading fields only).
struct DMGD
{
    DWORD *FrameCounter;
    DWORD *FlipCounter;
    void *Surface;
    void *RegisterBase;
    DWORD Unknown10;
    DWORD *pdwOpcode;
    BYTE **ppSnapshotBuffer;
};
namespace D3D8 {
extern DWORD D3D__GpuReg;
}
// The processor control block (fs:[0x20]); returned in eax with no return
// statement (C4035), as the kernel's inline asm accessor.
__forceinline BYTE *KeGetCurrentPrcb()
{
    __asm mov eax, fs:[0x20]
}
// The debug monitor's global data hangs off the processor control block
// (+0x250 -> +0x20); null when no debug monitor is attached.
// Layout: stand-in (a made-up accessor that reaches the debug monitor's data through the processor block at the raw offsets 0x250 and 0x20)
__forceinline DMGD *DmGetCurrentDmgd()
{
    BYTE *pDm = *(BYTE **)(KeGetCurrentPrcb() + 0x250);
    return pDm ? *(DMGD **)(pDm + 0x20) : NULL;
}
// Writes back and invalidates the processor caches.
__forceinline void FlushCpuCache()
{
    __asm wbinvd
}
extern "C" void WINAPI D3DDevice_SetVertexShader(DWORD Handle);
extern "C" void WINAPI D3DDevice_SetFlickerFilter(DWORD Filter);
extern "C" void WINAPI D3DDevice_SetSoftDisplayFilter(BOOL Enable);
namespace D3D8 {
extern "C" DWORD D3D__RenderState[];
}
#define D3D__RenderState D3D8::D3D__RenderState

namespace D3D8 {
extern "C" void WINAPI D3DDevice_SetTile(DWORD Index, const D3DTILE *pTile);
}

inline void REG_WR32(void *Ptr, ULONG Addr, ULONG Val)
{
    *((volatile DWORD*)((BYTE*)(Ptr) + (Addr))) = Val;
}

namespace D3D {
void WINAPI InternalReleaseSurface(D3DResource *pResource);
struct VertexShader;
extern VertexShader g_FvfVertexShader;
void WINAPI InitializeD3dState();
void WINAPI InitializeHardware();
void BusyLoop();

inline void MemFree(void *p) { LocalFree(p); }
inline void FreeContiguousMemory(void *p) { MmFreeContiguousMemory(p); }
inline void *AllocateContiguousMemory(DWORD Size, DWORD Alignment)
{
    return MmAllocateContiguousMemoryEx(Size, 0, AGP_APERTURE_BYTES - 1, Alignment,
                                        PAGE_READWRITE | PAGE_WRITECOMBINE);
}
void InitializeSurface(D3DSurface *pSurface, DWORD Format, DWORD Size, void *pvData);
DWORD __stdcall CalcTilePitch(DWORD Width, D3DFORMAT D3DFormat);
D3DFORMAT __stdcall MapToLinearD3DFORMAT(D3DFORMAT Format);
DWORD BitsPerPixelOfD3DFORMAT(DWORD Format);
namespace PixelJar {
DWORD __stdcall EncodeFormat(DWORD Width, DWORD Height, DWORD Depth, DWORD Levels,
                             D3DFORMAT D3DFormat, DWORD Usage, bool isCubeMap,
                             bool isVolumeTexture, DWORD *pFormat, DWORD *pSize);
DWORD __stdcall GetPitch(D3DPixelContainer *pPixels);
}

// Creates the DMA contexts and graphics objects, points the pusher at the
// push buffer, then builds the frame buffers and the default state.  This is
// called only by Direct3D_CreateDevice, not by Reset.  The inline asm keeps
// the compiler from optimizing the body, which is why every member access
// reloads `this` from the stack.  Both asm pieces come in through
// __forceinline helpers (FlushCpuCache, KeGetCurrentPrcb): asm written in the
// body itself forces a biased ebp frame, inlined asm keeps the original's esp
// frame with `this` at [esp+0].
// Address: 0x00192090
// Status: matching
HRESULT CDevice::Init(
    D3DPRESENT_PARAMETERS *pPresentationParams)
{
    HRESULT hr;

    // Calculate the amount of cached contiguous memory we need and allocate
    // it: a 32 byte semaphore and four notifiers (2 kelvin, 2 memcpy).

    DWORD SemaphoreSize = 32;
    DWORD NotifierSize = sizeof(NvNotification) * 4;
    DWORD CachedSize = SemaphoreSize + NotifierSize;

    m_pCachedContiguousMemoryBase =
        (BYTE *)MmAllocateContiguousMemoryEx(CachedSize,
                                             0,
                                             AGP_APERTURE_BYTES - 1,
                                             0,
                                             PAGE_READWRITE);

    if (!m_pCachedContiguousMemoryBase)
    {
        return E_OUTOFMEMORY;
    }

    // Remember the semaphore location.

    m_pGpuTime = (volatile DWORD *)(m_pCachedContiguousMemoryBase);

    // Set up the notification buffers

    m_pKelvinNotifiers = (volatile NvNotification *)
        ((BYTE *)m_pGpuTime + SemaphoreSize);
    m_pMemCopyNotifiers = m_pKelvinNotifiers + 2;

    memset((void *)m_pKelvinNotifiers, 0, NotifierSize);

    // Initialize the push buffer

    InitializePushBuffer();

    // Make sure the very first DrawPrim initializes all the lazy state:

    D3D8::D3D__DirtyFlags |= D3DDIRTYFLAG_REALLY_FILTHY;

    // Initialize miniport

    CMiniport* pMiniport = &m_Miniport;
    void *pControlDma;

    ULONG HostMemoryBase = 0;
    ULONG HostMemoryLimit = AGP_APERTURE_BYTES - INSTANCE_MEM_MAXSIZE - 1;

    CMiniport::OBJECTINFO InMemoryCtxDma;
    CMiniport::OBJECTINFO FromMemoryCtxDma;
    CMiniport::OBJECTINFO ToMemoryCtxDma;
    CMiniport::OBJECTINFO ColorCtxDma;
    CMiniport::OBJECTINFO ZetaCtxDma;
    CMiniport::OBJECTINFO CopyCtxDma;
    CMiniport::OBJECTINFO NotifierCtxDma;
    CMiniport::OBJECTINFO MemCopyNotifierCtxDma;
    CMiniport::OBJECTINFO CachedMemoryCtxDma;
    CMiniport::OBJECTINFO PusherCtxDma;
    CMiniport::OBJECTINFO SemaphoreCtxDma;
    CMiniport::OBJECTINFO KelvinObj;
    CMiniport::OBJECTINFO MemCopyObj;
    CMiniport::OBJECTINFO RectCopyObj;
    CMiniport::OBJECTINFO RectCopySurfacesObj;
    CMiniport::OBJECTINFO RectCopyPatternObj;
    CMiniport::OBJECTINFO RectCopyColorKeyObj;
    CMiniport::OBJECTINFO RectCopyRopObj;
    CMiniport::OBJECTINFO RectCopyBeta1Obj;
    CMiniport::OBJECTINFO RectCopyBeta4Obj;
    CMiniport::OBJECTINFO RectCopyClipRectangleObj;
    CMiniport::OBJECTINFO RectCopyNullObj;

    pMiniport->InitHardware();

    // Create DMA contexts for video memory

    pMiniport->CreateCtxDmaObject(3, NV01_CONTEXT_DMA_IN_MEMORY,
                                  (PVOID)HostMemoryBase, HostMemoryLimit,
                                  &InMemoryCtxDma);
    pMiniport->CreateCtxDmaObject(5, NV01_CONTEXT_DMA_FROM_MEMORY,
                                  (PVOID)HostMemoryBase, HostMemoryLimit,
                                  &FromMemoryCtxDma);
    pMiniport->CreateCtxDmaObject(4, NV01_CONTEXT_DMA_TO_MEMORY,
                                  (PVOID)HostMemoryBase, HostMemoryLimit,
                                  &ToMemoryCtxDma);

    // Create DMA context for renderable buffers

    pMiniport->CreateCtxDmaObject(9, NV01_CONTEXT_DMA_IN_MEMORY,
                                  (PVOID)HostMemoryBase, HostMemoryLimit,
                                  &ColorCtxDma);
    m_ColorContextDmaInstance = ColorCtxDma.Instance;

    pMiniport->CreateCtxDmaObject(10, NV01_CONTEXT_DMA_IN_MEMORY,
                                  (PVOID)HostMemoryBase, HostMemoryLimit,
                                  &ZetaCtxDma);
    m_ZetaContextDmaInstance = ZetaCtxDma.Instance;

    pMiniport->CreateCtxDmaObject(11, NV01_CONTEXT_DMA_IN_MEMORY,
                                  (PVOID)HostMemoryBase, HostMemoryLimit,
                                  &CopyCtxDma);
    m_CopyContextDmaInstance = CopyCtxDma.Instance;

    // Create DMA context for notifications

    pMiniport->CreateCtxDmaObject(2, NV01_CONTEXT_DMA_TO_MEMORY,
                                  (void *)m_pKelvinNotifiers,
                                  (2 * sizeof(NvNotification) - 1),
                                  &NotifierCtxDma);

    pMiniport->CreateCtxDmaObject(7, NV01_CONTEXT_DMA_IN_MEMORY,
                                  (void *)m_pMemCopyNotifiers,
                                  (2 * sizeof(NvNotification) - 1),
                                  &MemCopyNotifierCtxDma);

    // Create DMA context for cached memory.

    pMiniport->CreateCtxDmaObject(12, NV01_CONTEXT_DMA_IN_MEMORY,
                                  (void *)0x80000000,
                                  0x10000000,
                                  &CachedMemoryCtxDma);

    // Allocate context DMA for the semaphore

    pMiniport->CreateCtxDmaObject(8, NV01_CONTEXT_DMA_IN_MEMORY,
                                  (PVOID)((void *)m_pGpuTime),
                                  SemaphoreSize,
                                  &SemaphoreCtxDma);

    // Allocate context DMA for the push buffer

    pMiniport->CreateCtxDmaObject(6, NV01_CONTEXT_DMA_FROM_MEMORY,
                                  (PVOID)HostMemoryBase, HostMemoryLimit,
                                  &PusherCtxDma);

    // Initialize the DMA channel

    pMiniport->InitDMAChannel(NV20_CHANNEL_DMA,
                              NULL,
                              &PusherCtxDma,
                              0,
                              &pControlDma);

    // Bind context DMAs to the channel

    pMiniport->BindToChannel(&PusherCtxDma);
    pMiniport->BindToChannel(&CachedMemoryCtxDma);
    pMiniport->BindToChannel(&NotifierCtxDma);
    pMiniport->BindToChannel(&MemCopyNotifierCtxDma);
    pMiniport->BindToChannel(&ToMemoryCtxDma);
    pMiniport->BindToChannel(&FromMemoryCtxDma);
    pMiniport->BindToChannel(&InMemoryCtxDma);
    pMiniport->BindToChannel(&ColorCtxDma);
    pMiniport->BindToChannel(&ZetaCtxDma);
    pMiniport->BindToChannel(&CopyCtxDma);
    pMiniport->BindToChannel(&SemaphoreCtxDma);

    // Create our various objects

    pMiniport->CreateGrObject(13, NV20_KELVIN_PRIMITIVE, &KelvinObj);
    pMiniport->CreateGrObject(14, NV03_MEMORY_TO_MEMORY_FORMAT, &MemCopyObj);
    pMiniport->CreateGrObject(16, NV15_IMAGE_BLIT, &RectCopyObj);
    pMiniport->CreateGrObject(17, NV10_CONTEXT_SURFACES_2D, &RectCopySurfacesObj);
    pMiniport->CreateGrObject(18, NV04_CONTEXT_PATTERN, &RectCopyPatternObj);
    pMiniport->CreateGrObject(19, NV04_CONTEXT_COLOR_KEY, &RectCopyColorKeyObj);
    pMiniport->CreateGrObject(20, NV03_CONTEXT_ROP, &RectCopyRopObj);
    pMiniport->CreateGrObject(21, NV01_CONTEXT_BETA, &RectCopyBeta1Obj);
    pMiniport->CreateGrObject(22, NV04_CONTEXT_BETA, &RectCopyBeta4Obj);
    pMiniport->CreateGrObject(24, NV01_CONTEXT_CLIP_RECTANGLE, &RectCopyClipRectangleObj);
    pMiniport->CreateGrObject(25, NV01_NULL, &RectCopyNullObj);

    // Remember the base address.

    m_NvBase = (BYTE *)pMiniport->m_RegisterBase;

    // Use the returned control DMA

    m_pControlDma = (volatile BYTE *)pControlDma;

    // This is exported to the DVD player:

    D3D8::D3D__GpuReg = (DWORD)m_NvBase;

    // We need to get the control DMA to point to the beginning of our push
    // buffer instead of offset zero in its context DMA.  Slip a jump into the
    // first 4 bytes of memory and run the pusher past it.  This memory is
    // mapped cached, so flush the processor's cache to make it visible to
    // the GPU.

    *(volatile DWORD *)0x80000000 = GetPhysicalOffset((void *)m_pPushBase) + 1;

    FlushCpuCache();

    KickOff();

    while (GetPhysicalOffset((void *)HwGet())
        != GetPhysicalOffset((void *)m_pPut))
    {
        BusyLoop();
    }

    // Whack the memory back to an invalid value so a stray jump back to zero
    // is caught.

    *(volatile DWORD *)0x80000000 = 0xDEADBEEF;

    // Initialize the hardware, load the classes and set up the push buffer.

    InitializeHardware();

    // Set up the frame buffers

    hr = InitializeFrameBuffers(pPresentationParams);

    if (FAILED(hr))
    {
        return hr;
    }

    pMiniport->SetVideoMode(pPresentationParams->BackBufferWidth,
                            pPresentationParams->BackBufferHeight,
                            pPresentationParams->FullScreen_RefreshRateInHz,
                            pPresentationParams->Flags,
                            pPresentationParams->BackBufferFormat,
                            pPresentationParams->FullScreen_PresentationInterval,
                            PixelJar::GetPitch(m_pFrameBuffer[1]));

    // Initialize the vertex shader:

    m_pVertexShader = &g_FvfVertexShader;

    D3DDevice_SetVertexShader(D3DFVF_XYZ);

    // Set the render target.

    D3DDevice_SetRenderTarget(m_pFrameBuffer[0], m_pAutoDepthBuffer);

    // Initialize the rest of the D3D state to the default.

    InitializeD3dState();

    // Clear the Z and stencil buffers (mainly the stencil bits, so nothing is
    // left to disturb Z compression).

    D3DDevice_Clear(0, NULL, D3DCLEAR_STENCIL | D3DCLEAR_ZBUFFER, 0, 1.0f, 0);

    // Tell the debugger's perf framework about our frame counter.  The
    // VBlankFlipCount is incremented only when the actual flip happens.

    DMGD *pdmgd = DmGetCurrentDmgd();

    if (pdmgd)
    {
        pdmgd->FrameCounter = &m_Miniport.m_VBlankFlipCount;
        pdmgd->FlipCounter = &m_SwapCount;
        pdmgd->Surface = m_pFrameBuffer[1];
        pdmgd->RegisterBase = &m_Miniport.m_RegisterBase;
        pdmgd->pdwOpcode = &m_dwOpcode;
        pdmgd->ppSnapshotBuffer = (BYTE **)&m_pShaderCaptureBuffer;
    }

    // Reset the flicker filter and soft display filter.

    D3DDevice_SetFlickerFilter(5);
    D3DDevice_SetSoftDisplayFilter(FALSE);

    return S_OK;
}

// Address: 0x001925A0
// Status: matching
void CDevice::UnInit()
{
    DWORD i;

    if (m_pPut)
    {
        // Flush everything, then park the GPU on the start of the push buffer.

        D3D8::D3D_KickOffAndWaitForIdle();

        *m_pPut = GetPhysicalOffset((void*) m_pPushBase) + 1;

        m_pPut = m_pPushBase;

        KickOff();

        while (GetPhysicalOffset((void*) HwGet())
            != GetPhysicalOffset((void*) m_pPushBase))
        {
            BusyLoop();
        }
    }

    CMiniport *pMiniport = &m_Miniport;

    while (pMiniport->IsFlipPending())
        ;

    FreeFrameBuffers();

    UninitializePushBuffer();

    if (m_pIndexBuffer)
    {
        InternalRelease(m_pIndexBuffer);
    }

    for (i = 0; i < 4; i++)
    {
        if (m_Textures[i])
        {
            InternalRelease(m_Textures[i]);
        }

        if (m_Palettes[i])
        {
            InternalRelease(m_Palettes[i]);
        }
    }

    for (i = 0; i < 16; i++)
    {
        if (D3D::g_Stream[i].pVertexBuffer)
        {
            InternalRelease(D3D::g_Stream[i].pVertexBuffer);
        }
    }

    void (__stdcall *pFree)(void *) = MmFreeContiguousMemory;

    for (i = 0; i < 16; i++)
    {
        if (m_ReportAllocations[i])
        {
            pFree(m_ReportAllocations[i]);
        }
    }

    if (m_pCachedContiguousMemoryBase)
    {
        pFree(m_pCachedContiguousMemoryBase);
    }

    if (m_pLights)
    {
        MemFree(m_pLights);
    }

    if (pMiniport->m_RegisterBase)
    {
        // DisableInterrupts, then ShutdownEngines.
        REG_WR32(pMiniport->m_RegisterBase, 0x140, 0);
        pMiniport->ShutdownEngines();
    }

    memset(&D3D::g_Stream, 0, sizeof(D3D::g_Stream));
}

// Address: 0x0019A5C0
// Initial render states D3DRS_PS_MAX (57) .. D3DRS_MAX; the MULTISAMPLEMODE and
// SWAPFILTER entries are skipped by InitializeD3dState.
extern const __declspec(selectany) DWORD g_InitialRenderStates[89] =
{
    0x00000203, 0x00000207, 0x00000000, 0x00000000,
    0x00000000, 0x00000001, 0x00000000, 0x00000001,
    0x00000000, 0x00001d01, 0x01010101, 0x00001e00,
    0x00001e00, 0x00000207, 0x00000000, 0xffffffff,
    0xffffffff, 0x00008006, 0x00000000, 0x00000004,
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x3f800000, 0x3f800000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000001,
    0x00000000, 0x00000001, 0x00000001, 0x00000002,
    0x00000001, 0x00000000, 0x00000000, 0x00000002,
    0x00000001, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x3f800000, 0x00000000, 0x00000000,
    0x00000000, 0x3f800000, 0x00000000, 0x00000000,
    0x42800000, 0x00000000, 0x3f800000, 0xdeadbeef,
    0x00000000, 0x00000000, 0x00000000, 0x00001b02,
    0x00001b02, 0x00000000, 0x00000000, 0x00000002,
    0x00000000, 0x00001e00, 0x00000900, 0x00000901,
    0xffffffff, 0x00000000, 0x00000000, 0x00000000,
    0x00000001, 0xffffffff, 0xdeadbeef, 0x00000000,
    0x00000200, 0x3f800000, 0x00000001, 0x00000000,
    0x00000001, 0x00000001, 0x00000000, 0x00000000,
    0x00000000,
};

// Address: 0x0019A5A0
// Initial D3DTSS_* values (D3DTSS_COLOROP.. in table order), one byte per state.
extern const __declspec(selectany) BYTE g_InitialTextureStates[32] =
{
    0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x01, 0x01, 0x02, 0x01,
    0x01, 0x01, 0x02, 0x01, 0x01, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

extern const D3DMATRIX g_IdentityMatrix;
extern "C" void WINAPI D3DDevice_SetRenderStateNotInline(LONG State, DWORD Value);
extern "C" void WINAPI D3DDevice_SetTextureStageStateNotInline(DWORD Stage, DWORD Type, DWORD Value);
extern "C" void WINAPI D3DDevice_SetTransform(DWORD State, const D3DMATRIX *pMatrix);
extern "C" void WINAPI D3DDevice_SetScreenSpaceOffset(float x, float y);
extern "C" void WINAPI D3DDevice_SetShaderConstantMode(DWORD Mode);

// Programs the Kelvin (3D) object context and default engine state. Written with the
// pusher.hpp helpers on the volatile PPUSH as: with the method
// headers stored as plain volatile writes VC7 loads the shared constant 3 into ecx
// before the first header store, through PushCount it loads it after.
// Address: 0x001917F0
// Status: matching
void WINAPI InitializeKelvin()
{
    CDevice *pDevice = g_pDevice;

    PPUSH pPush = pDevice->StartPush();

    PushCount(pPush, 0x180, 3);       // NV097_SET_CONTEXT_DMA_NOTIFIES
    *(pPush + 1) = 2;
    *(pPush + 2) = 3;
    *(pPush + 3) = 3;

    PushCount(pPush + 4, 0x190, 6);   // NV097_SET_CONTEXT_DMA_STATE
    *(pPush + 5) = 4;
    *(pPush + 6) = 9;
    *(pPush + 7) = 10;
    *(pPush + 8) = 3;
    *(pPush + 9) = 3;
    *(pPush + 10) = 8;

    PushCount(pPush + 11, 0x1a8, 1);  // NV097_SET_CONTEXT_DMA_REPORT
    *(pPush + 12) = 12;

    Push1(pPush + 13, 0x1d6c, 0);     // NV097_SET_SEMAPHORE_OFFSET

    pDevice->EndPush((DWORD *)pPush + 15);

    // State the driver never changes.

    pPush = pDevice->StartPush();

    Push1(pPush, 0x9fc, 1);                        // NV097_SET_FLAT_SHADE_OP
    Push4f(pPush + 2, 0xa50, 0.0f, 0.0f, 0.0f, 1.0f); // NV097_SET_EYE_POSITION
    Push1(pPush + 7, 0x16bc, 1);                   // NV097_SET_EDGE_FLAG
    Push1(pPush + 9, 0x1e78, 0x210000);            // NV097_SET_SHADER_OTHER_STAGE_INPUT
    Push1(pPush + 11, 0x1d80, TRUE);               // NV097_SET_COMPRESS_ZBUFFER_EN
    Push1(pPush + 13, 0x1e68, 0x7f800000);         // NV097_SET_SHADOW_ZSLOPE_THRESHOLD

    pDevice->EndPush((DWORD *)pPush + 15);

    D3DDevice_SetShaderConstantMode(0);
}

// Binds the copy and 3D objects to their subchannels and resets the CopyRect state.
// The order (both ZeroMemory calls, then the state fields, then the
// Push2) and the volatile PPUSH place `pPush += 7` after the second rep stosd setup.
// Address: 0x001918E0
// Status: matching
void WINAPI InitializeHardware()
{
    PPUSH pPush;

    CDevice *pDevice = g_pDevice;

    // The stock subchannels: memory copy, rectangle copy, rectangle copy
    // surfaces and Kelvin (NV039/NV05F/NV062/NV097_SET_OBJECT).

    pPush = pDevice->StartPush();

    Push1(pPush, SUBCH_MEMCOPY, 0, 0xe);
    Push1(pPush + 2, SUBCH_RECTCOPY, 0, 0x10);
    Push1(pPush + 4, SUBCH_RECTCOPYSURFACES, 0, 0x11);
    Push1(pPush + 6, SUBCH_3D, 0, 0xd);
    pPush += 8;

    // Memcpy class: NV039_SET_CONTEXT_DMA_NOTIFIES.

    Push1(pPush, SUBCH_MEMCOPY, 0x180, 7);

    // Rectcopy class: NV05F_SET_OPERATION, SRCCOPY.

    Push1(pPush + 2, SUBCH_RECTCOPY, 0x2fc, 3);

    // The CopyRect operation is now SRCCOPY.

    memset(&pDevice->m_CopyRectRopState, 0, sizeof(pDevice->m_CopyRectRopState));

    memset(&pDevice->m_CopyRectState, 0, sizeof(pDevice->m_CopyRectState));

    pDevice->m_CopyRectState[1] = 3;        // Operation: D3DCOPYRECT_SRCCOPY
    pDevice->m_CopyRectState[0] = 0;        // ColorFormat: default

    // NV062_SET_CONTEXT_DMA_IMAGE_SOURCE and _DESTIN.

    Push2(pPush + 4, SUBCH_RECTCOPYSURFACES, 0x184, 3, 0xb);

    pPush += 7;

    // NV05F_SET_CONTEXT_COLOR_KEY .. NV05F_SET_CONTEXT_SURFACES: no color key,
    // clip, pattern, rop or beta objects; the copy-surfaces object.

    PushCount(pPush, SUBCH_RECTCOPY, 0x184, 7);

    pPush[1] = 0x19;
    pPush[2] = 0x19;
    pPush[3] = 0x19;
    pPush[4] = 0x19;
    pPush[5] = 0x19;
    pPush[6] = 0x19;
    pPush[7] = 0x11;

    pDevice->EndPush((DWORD *)pPush + 8);

    InitializeKelvin();
}


// Sets the default transforms, render states and texture stage states.
// Address: 0x001919C0
// Status: matching
void WINAPI InitializeD3dState()
{
    DWORD i;
    DWORD stage;

    CDevice *pDevice = g_pDevice;

    for (i = 0; i < 10; i++)
    {
        D3DDevice_SetTransform(i, &g_IdentityMatrix);
    }

    for (i = 57; i < 57 + 89; i++)
    {
        // D3DRS_MULTISAMPLEMODE and D3DRS_SWAPFILTER keep their reset values.
        if ((i != 57 + 78) && (i != 57 + 59))
        {
            D3DDevice_SetRenderStateNotInline(i, g_InitialRenderStates[i - 57]);
        }
    }

    D3DDevice_SetRenderStateNotInline(124 /* D3DRS_ZENABLE */, pDevice->m_pAutoDepthBuffer != NULL);

    for (stage = 0; stage < 4; stage++)
    {
        for (i = 0; i < 32; i++)
        {
            D3DDevice_SetTextureStageStateNotInline(stage, i, g_InitialTextureStates[i]);
        }

        D3DDevice_SetTextureStageStateNotInline(stage, 28 /* D3DTSS_TEXCOORDINDEX */, stage);
    }

    D3DDevice_SetTextureStageStateNotInline(0, 12 /* D3DTSS_COLOROP */, 4 /* D3DTOP_MODULATE */);
    D3DDevice_SetTextureStageStateNotInline(0, 16 /* D3DTSS_ALPHAOP */, 2 /* D3DTOP_SELECTARG1 */);

    D3DDevice_SetScreenSpaceOffset(0, 0);
}
// Address: 0x00191A80
// Status: matching
void CDevice::FreeFrameBuffers()
{
    DWORD i;

    // Blank the screen unless the boot animation left the video on.

    if (!AvGetSavedDataAddress())
    {
        AvSendTVEncoderOption(m_Miniport.m_RegisterBase,
                              AV_OPTION_BLANK_SCREEN,
                              TRUE,
                              NULL);
    }

    if (m_pRenderTarget)
    {
        RecordSurfaceWritePush(m_pRenderTarget);
        InternalReleaseSurface(m_pRenderTarget);
        m_pRenderTarget = NULL;
    }

    if (m_pZBuffer)
    {
        RecordSurfaceWritePush(m_pZBuffer);
        InternalReleaseSurface(m_pZBuffer);
        m_pZBuffer = NULL;
    }

    for (i = 0; i < m_FrameBufferCount; i++)
    {
        m_pFrameBuffer[i]->Release();
        m_pFrameBuffer[i] = NULL;
    }

    if (m_pAutoDepthBuffer != NULL)
    {
        m_pAutoDepthBuffer->Release();
        m_pAutoDepthBuffer = NULL;
    }

    void (__stdcall *pFree)(void *) = MmFreeContiguousMemory;

    if (m_pAutoDepthBufferBase)
    {
        D3D8::D3DDevice_SetTile(TILE_ZBUFFER, NULL);
        pFree(m_pAutoDepthBufferBase);
        m_pAutoDepthBufferBase = NULL;
    }

    if (m_pFrameBufferBase)
    {
        D3D8::D3DDevice_SetTile(TILE_FRAMEBUFFER, NULL);
        pFree(m_pFrameBufferBase);
        m_pFrameBufferBase = NULL;
    }

    if (m_pAntiAliasBufferBase)
    {
        pFree(m_pAntiAliasBufferBase);
        m_pAntiAliasBufferBase = NULL;
    }
}

// Creates the frame buffers, the optional anti-aliasing post-filter buffers
// and the automatic depth buffer, then initializes the flip counters.
// 4134 notes: the library keeps the surface objects inside the device
// (m_BufferSurfaces, m_DepthStencilSurface) and has no debug validation.
// Address: 0x00191BA0
// Status: matching
HRESULT CDevice::InitializeFrameBuffers(
    D3DPRESENT_PARAMETERS* pPresentationParams)
{
    DWORD format;
    DWORD size;
    D3DTILE tile;
    DWORD i;

    DWORD backBufferCount = max(1, pPresentationParams->BackBufferCount);

    D3DFORMAT postfilterFormat
        = MapToLinearD3DFORMAT(pPresentationParams->BackBufferFormat);
    D3DFORMAT autoDepthStencilFormat
        = MapToLinearD3DFORMAT(pPresentationParams->AutoDepthStencilFormat);

    DWORD backBufferWidth = pPresentationParams->BackBufferWidth;
    DWORD backBufferHeight = pPresentationParams->BackBufferHeight;

    m_PresentationInterval = pPresentationParams->FullScreen_PresentationInterval;
    m_SwapEffect = pPresentationParams->SwapEffect;

    // Number of frame buffers: the back buffers plus the front buffer.

    m_FrameBufferCount = backBufferCount + 1;

    m_StateFlags &= ~STATE_COPYSWAP;

    BOOL doAntiAlias = FALSE;

    if ((pPresentationParams->MultiSampleType & ANTIALIAS_ACTIVE) ||
        (pPresentationParams->SwapEffect == D3DSWAPEFFECT_COPY))
    {
        doAntiAlias = TRUE;
        m_StateFlags |= STATE_COPYSWAP;
    }

    DWORD presentSampleType = pPresentationParams->MultiSampleType;

    if (presentSampleType == 0)
        presentSampleType = ANTIALIAS_NONE;

    m_MultiSampleType = presentSampleType;

    DWORD xScale = ANTIALIAS_XSCALE(presentSampleType);
    DWORD yScale = ANTIALIAS_YSCALE(presentSampleType);

    m_AntiAliasScaleX = (FLOAT) xScale;
    m_AntiAliasScaleY = (FLOAT) yScale;

    DWORD typeRenderState = D3DMULTISAMPLEMODE_1X;

    if (presentSampleType & ANTIALIAS_MULTISAMPLE)
    {
        typeRenderState = D3DMULTISAMPLEMODE_4X;

        if ((presentSampleType & ANTIALIAS_SCALE_MASK) == 0x21)
        {
            typeRenderState = D3DMULTISAMPLEMODE_2X;
        }
    }

    DWORD filterRenderState = D3DTEXF_LINEAR;

    if (presentSampleType & ANTIALIAS_QUINCUNX)
        filterRenderState = D3DTEXF_QUINCUNX;
    else if (presentSampleType & ANTIALIAS_GAUSSIAN)
        filterRenderState = D3DTEXF_GAUSSIANCUBIC;

    D3D__RenderState[D3DRS_MULTISAMPLEMODE] = typeRenderState;
    D3D__RenderState[D3DRS_SWAPFILTER] = filterRenderState;

    if (pPresentationParams->BufferSurfaces[0] != NULL)
    {
        // The title supplied its own surfaces; they are used in place.

        for (i = 0; i < backBufferCount + 1; i++)
        {
            m_pFrameBuffer[i] = (D3DSurface *)pPresentationParams->BufferSurfaces[i];
        }

        if (pPresentationParams->DepthStencilSurface != NULL)
        {
            m_pAutoDepthBuffer = (D3DSurface *)pPresentationParams->DepthStencilSurface;
        }
    }
    else
    {
        D3DFORMAT prefilterFormat = postfilterFormat;

        switch (pPresentationParams->MultiSampleType & ANTIALIAS_FORMAT_MASK)
        {
        case D3DMULTISAMPLE_PREFILTER_FORMAT_X1R5G5B5:
            prefilterFormat = D3DFMT_LIN_X1R5G5B5;
            break;

        case D3DMULTISAMPLE_PREFILTER_FORMAT_R5G6B5:
            prefilterFormat = D3DFMT_LIN_R5G6B5;
            break;

        case D3DMULTISAMPLE_PREFILTER_FORMAT_X8R8G8B8:
            prefilterFormat = D3DFMT_LIN_X8R8G8B8;
            break;

        case D3DMULTISAMPLE_PREFILTER_FORMAT_A8R8G8B8:
            prefilterFormat = D3DFMT_LIN_A8R8G8B8;
            break;
        }

        DWORD width = xScale * backBufferWidth;
        DWORD height = yScale * backBufferHeight;

        DWORD pitch = CalcTilePitch(width, prefilterFormat);

        DWORD frameSize = PixelJar::EncodeFormat(width,
                                                 height,
                                                 1,          // Depth
                                                 1,          // Levels
                                                 prefilterFormat,
                                                 pitch,
                                                 false,      // isCubeMap
                                                 false,      // isVolume
                                                 &format,
                                                 &size);

        DWORD frameCount = (doAntiAlias) ? 1 : (backBufferCount + 1);

        DWORD allocationSize = frameSize * frameCount;

        allocationSize = (allocationSize + D3D_TILED_SURFACE_ALIGNMENT - 1)
                       & ~(D3D_TILED_SURFACE_ALIGNMENT - 1);

        BYTE* pFrame = (BYTE*) AllocateContiguousMemory(allocationSize,
                                                        D3D_TILED_SURFACE_ALIGNMENT);

        if (!pFrame)
        {
            return E_OUTOFMEMORY;
        }

        m_pFrameBufferBase = pFrame;

        for (i = 0; i < frameCount; i++)
        {
            m_pFrameBuffer[i] = &m_BufferSurfaces[i];

            InitializeSurface(m_pFrameBuffer[i], format, size, pFrame);

            pFrame += frameSize;
        }

        if (width != 1920)
        {
            tile.Flags = 0;
            tile.pMemory = m_pFrameBufferBase;
            tile.Size = allocationSize;
            tile.Pitch = PixelJar::GetPitch(m_pFrameBuffer[0]);

            D3D8::D3DDevice_SetTile(TILE_FRAMEBUFFER, &tile);
        }

        if (doAntiAlias)
        {
            // The post-filter buffers are the back buffers that actually get
            // presented; the pre-filter buffer above is the render target.

            frameSize = PixelJar::EncodeFormat(backBufferWidth,
                                               backBufferHeight,
                                               1,          // Depth
                                               1,          // Levels
                                               postfilterFormat,
                                               0,
                                               false,      // isCubeMap
                                               false,      // isVolume
                                               &format,
                                               &size);

            DWORD allocationSize = frameSize * backBufferCount;

            BYTE *pFrame = (BYTE *)AllocateContiguousMemory(allocationSize,
                                                            D3D_TILED_SURFACE_ALIGNMENT);

            if (!pFrame)
            {
                return E_OUTOFMEMORY;
            }

            m_pAntiAliasBufferBase = pFrame;

            for (i = 1; i <= backBufferCount; i++)
            {
                m_pFrameBuffer[i] = &m_BufferSurfaces[i];

                InitializeSurface(m_pFrameBuffer[i], format, size, pFrame);

                pFrame += frameSize;
            }
        }

        if (pPresentationParams->EnableAutoDepthStencil)
        {
            pitch = CalcTilePitch(width, autoDepthStencilFormat);

            DWORD depthSize = PixelJar::EncodeFormat(width,
                                                     height,
                                                     1,
                                                     1,
                                                     autoDepthStencilFormat,
                                                     pitch,
                                                     false,
                                                     false,
                                                     &format,
                                                     &size);

            depthSize = (depthSize + D3D_TILED_SURFACE_ALIGNMENT - 1)
                      & ~(D3D_TILED_SURFACE_ALIGNMENT - 1);

            BYTE *pDepthBuffer
                = (BYTE *)AllocateContiguousMemory(depthSize,
                                                   D3D_TILED_SURFACE_ALIGNMENT);

            if (!pDepthBuffer)
            {
                return E_OUTOFMEMORY;
            }

            m_pAutoDepthBufferBase = pDepthBuffer;
            m_pAutoDepthBuffer = &m_DepthStencilSurface;

            InitializeSurface(m_pAutoDepthBuffer, format, size, pDepthBuffer);

            if (width != 1920)
            {
                tile.Flags = D3DTILE_FLAGS_ZBUFFER | D3DTILE_FLAGS_ZCOMPRESS;
                tile.pMemory = pDepthBuffer;
                tile.Size = depthSize;
                tile.Pitch = PixelJar::GetPitch(m_pAutoDepthBuffer);
                tile.ZOffset = 0;
                tile.ZStartTag = 0;

                if (BitsPerPixelOfD3DFORMAT(autoDepthStencilFormat) == 32)
                {
                    tile.Flags = D3DTILE_FLAGS_ZBUFFER | D3DTILE_FLAGS_ZCOMPRESS
                               | D3DTILE_FLAGS_Z32BITS;
                }

                D3D8::D3DDevice_SetTile(TILE_ZBUFFER, &tile);
            }
        }
    }

    for (i = 0; i < m_FrameBufferCount; i++)
    {
        m_pFrameBuffer[i]->AddRef();
    }

    if (m_pAutoDepthBuffer != NULL)
    {
        m_pAutoDepthBuffer->AddRef();
    }

    // Initialize the flip counters: NV097_SET_FLIP_READ, WRITE and MODULO.

    DWORD *pPush = StartPush();

    Push3(pPush, 0, NV097_SET_FLIP_READ, 0, 1, m_FrameBufferCount);

    EndPush(pPush + 4);

    return S_OK;
}

}

// Address: 0x0019E32C
DWORD D3D::CDevice::m_PushBufferSize;

// Address: 0x0019E328
DWORD D3D::CDevice::m_PushSegmentSize;
