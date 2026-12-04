/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Minimal CDevice / CMiniport layout for the D3D8 library objects.
   Only members that recovered code touches are named; the gaps are padding.
   Every offset was read from the 4134 XBE (see the claims that use it). */
#ifndef D3D_DEVICE_H
#define D3D_DEVICE_H

#include "../Win32.h"

#ifndef NULL
#define NULL 0
#endif
// Layout: stand-in (the SDK's macros and the runtime's memcpy are defined by hand; the debug macros are stubs)
#define WINAPI __stdcall
#define D3DFASTCALL __fastcall
#define COUNT_API(x) ((void)0)
#define DBG_CHECK(x) 0
#define DPF_ERR(msg) {}
#define D3DSCISSORS_MAX 8
#define ASSERT(x) ((void)0)
#define D3DCONST const
#ifndef FAILED
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#endif
#define CONST const
extern "C" void *__cdecl memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memcpy)

// Common resource header (D3DResource.Common).
#define D3DCOMMON_REFCOUNT_MASK 0x0000ffff
#define D3DCOMMON_INTREFCOUNT_MASK 0x00780000
#define D3DCOMMON_INTREFCOUNT_SHIFT 19

#include "d3d8.h"

namespace D3D {
extern "C" ULONG WINAPI D3DResource_AddRef(D3DResource *);
extern "C" ULONG WINAPI D3DResource_Release(D3DResource *);
void WINAPI DestroyResource(D3DResource *);
}
inline ULONG D3DResource::AddRef() { return D3D::D3DResource_AddRef(this); }
inline ULONG D3DResource::Release() { return D3D::D3DResource_Release(this); }

__forceinline void InternalAddRef(D3DResource *pResource)
{
    pResource->Common += (1 << D3DCOMMON_INTREFCOUNT_SHIFT);
}
__forceinline void InternalRelease(D3DResource *pResource)
{
    pResource->Common -= (1 << D3DCOMMON_INTREFCOUNT_SHIFT);
    if ((pResource->Common & (D3DCOMMON_INTREFCOUNT_MASK | D3DCOMMON_REFCOUNT_MASK)) == 0)
        D3D::DestroyResource(pResource);
}

#include "d3dfmt.h"



#define D3DSGR_IMMEDIATE 0x00000002


#include "../D3D.h"
#include "d3d8types.h"
struct Light
{
    D3DLIGHT8 Light8;
    DWORD Flags;
    D3DVECTOR Direction;
    float Falloff_L;
    float Falloff_M;
    float Falloff_N;
    float Scale;
    float W;
    Light *pNext;
};
#define LIGHT_SET 0x1
#define LIGHT_STATEBLOCK_ENABLED 0x4
#define D3DLIGHT_POINT 1
#define D3DLIGHT_SPOT 2
#define D3DLIGHT_DIRECTIONAL 3


struct D3DSWAPDATA
{
    DWORD Swap;
    DWORD SwapVBlank;
    DWORD MissedVBlanks;
    DWORD TimeUntilSwapVBlank;
    DWORD TimeBetweenSwapVBlanks;
};
typedef void (__cdecl *D3DSWAPCALLBACK)(D3DSWAPDATA *pData);
typedef void (__cdecl *D3DCALLBACK)(DWORD Context);
// Fix-up record for a run push buffer (write-combined memory).
struct PUSHBUFFERFIXUPINFO
{
    DWORD *pFixupData;                          // +0x00
    BYTE *pStart;                               // +0x04
    DWORD ReturnOffset;                         // +0x08
    DWORD ReturnAddress;                        // +0x0c
};

// Dirty flags (D3D__DirtyFlags).
#define D3DDIRTYFLAG_TRANSFORM 0x00000200
#define D3DDIRTYFLAG_LIGHTS 0x00001000
#define D3DDIRTYFLAG_TEXTURE_TRANSFORM 0x00000400

// m_StateFlags
#define STATE_PUREDEVICE 0x10
#define STATE_FOGSOURCEZ 0x00000002
#define D3DDIRTYFLAG_SHADER_STAGE_PROGRAM 0x00004000
#define D3DDIRTYFLAG_COMBINERS 0x00000800

#include "../hal.h"

// Layout: stand-in (a hand-made copy of the kernel's event header)
struct KEVENT_HEADER
{
    BYTE Type, Absolute, Size, Inserted;
    LONG SignalState;
    void *WaitListHead[2];
};

// One push-buffer fence: the time it signals, where its encoding sits in the
// push buffer, and the run-push-buffer byte total at that point.
struct Fence
{
    DWORD Time;
    DWORD *pEncoding;
    DWORD RunTotal;
};
#define PUSHER_FENCE_COUNT 64

// Per attribute copy description for the inline vertex array paths.
struct InlineAttributeData
{
    DWORD UP_Count;
    DWORD UP_Delta;
};

// One GPU notification record (16 bytes).
struct NvNotification
{
    DWORD TimeStamp[2];
    DWORD Info32;
    WORD Info16;
    WORD Status;
};

namespace D3D {
extern "C" DWORD * WINAPI D3DDevice_MakeSpace();
struct DISPLAYMODE
{
    DWORD AvInfo;
    WORD Width;
    WORD Height;
    DWORD DisplayMode;
};
struct VertexShaderSlot
{
    DWORD StreamIndex, Offset, SizeAndType;
    BYTE Flags, Source;
};
struct VertexShader
{
    DWORD RefCount, Flags, ProgramSize, ProgramAndConstantsDwords, Dimensionality;
    VertexShaderSlot Slot[16];
    DWORD ProgramAndConstants[1];
};
// Layout: stand-in (a partial layout: unknown stretches are char padding and the kernel's interrupt and DPC objects are byte arrays)
class CMiniport
{
public:
    void *m_RegisterBase;                       // +0x000
    ULONG m_SurfacePitch;                       // +0x004
    ULONG m_DisplayMode;                        // +0x008
    D3DFORMAT m_Format;                         // +0x00c
    void *m_InstMem;                            // +0x010
    char m_InterruptObject[0x70];               // +0x014
    char m_Dpc[0x1c];                           // +0x084
    BOOL m_InterruptsEnabled;                   // +0x0a0
    ULONG m_ChipId;                             // +0x0a4
    ULONG m_VideoRamSize;                       // +0x0a8
    ULONG m_VideoRamType;                       // +0x0ac
    ULONG m_ChipIntrEn0;                        // +0x0b0
    char pad0b4[0x0b8 - 0x0b4];
    ULONG m_CrystalFreq;                        // +0x0b8
    ULONG m_MaskRevision;                       // +0x0bc
    ULONG m_MClk;                               // +0x0c0
    ULONG m_VClk;                               // +0x0c4
    ULONG m_NVClk;                              // +0x0c8
    ULONG m_MPllM;                              // +0x0cc
    ULONG m_MPllN;                              // +0x0d0
    ULONG m_MPllO;                              // +0x0d4
    ULONG m_MPllP;                              // +0x0d8
    ULONG m_VPllM;                              // +0x0dc
    ULONG m_VPllN;                              // +0x0e0
    ULONG m_VPllO;                              // +0x0e4
    ULONG m_VPllP;                              // +0x0e8
    ULONG m_NVPllM;                             // +0x0ec
    ULONG m_NVPllN;                             // +0x0f0
    ULONG m_NVPllO;                             // +0x0f4
    ULONG m_NVPllP;                             // +0x0f8
    ULONG m_FifoChID;                           // +0x0fc
    ULONG m_FifoMode;                           // +0x100
    BOOL m_FifoInUse;                           // +0x104
    ULONG m_FifoInstance;                       // +0x108
    ULONG m_FifoAllocCount;                     // +0x10c
    char pad110[0x114 - 0x110];
    ULONG m_FifoObjectCount;                    // +0x114
    ULONG m_FifoIntrEn0;                        // +0x118
    ULONG m_FifoRetryCount;                     // +0x11c
    ULONG m_FifoUserBase;                       // +0x120
    ULONG m_FifoContextAddr1;                   // +0x124
    ULONG m_FifoContextAddr2;                   // +0x128
    ULONG m_HashTableAddr;                      // +0x12c
    ULONG m_GrChID;                             // +0x130
    ULONG m_GrCtxTable[2];                      // +0x134
    ULONG m_GrCtxTableBase;                     // +0x13c
    ULONG m_GrCurrentObjects3d[2];              // +0x140
    ULONG m_FbSave0;                            // +0x148
    ULONG m_FbSave1;                            // +0x14c
    ULONG m_McSave;                             // +0x150
    ULONG m_McSaveIntrEn0;                      // +0x154
    char pad158[0x19c - 0x158];
    ULONG m_FreeInstAddr;                       // +0x19c
    HAL_SHUTDOWN_REGISTRATION m_ShutdownRegistration; // +0x1a0
    struct VBLANKFLIPS
    {
        BOOL Pending;
        ULONG Offset;
    };
    VBLANKFLIPS m_VBlankFlips[2];               // +0x1b0
    D3DSWAPCALLBACK m_pSwapCallback;            // +0x1c0
    D3DVBLANKCALLBACK m_pVerticalBlankCallback; // +0x1c4
    KEVENT_HEADER m_VerticalBlankEvent;         // +0x1c8
    KEVENT_HEADER m_BusyBlockEvent;             // +0x1d8
    ULONG m_CurrentAvInfo;                      // +0x1e8
    BOOL m_FirstFlip;                           // +0x1ec
    ULONG m_VBlankFlipCount;                    // +0x1f0
    ULONG m_VBlankCount;                        // +0x1f4
    ULONG m_VBlankCountAtLastFlip;              // +0x1f8
    ULONG m_VBlanksBetweenFlips;                // +0x1fc
    ULONG m_FlipCount;                          // +0x200
    BOOL m_OrImmediate;                         // +0x204
    ULONG m_TimeBetweenVBlanks;                 // +0x208
    ULONG m_TimeOfLastVBlank;                   // +0x20c
    ULONG m_TimeOfLastFlip;                     // +0x210
    D3DGAMMARAMP m_GammaRamp[2];                // +0x214
    BOOL m_GammaUpdated[2];                     // +0x814
    ULONG m_GammaCurrentIndex;                  // +0x81c
    char pad820[0x824 - 0x820];
    ULONG m_DebugRegister[11];                  // +0x824

    ULONG m_PusherGetRunTotal;                  // +0x850
    // Records one hardware object (DMA context or graphics object).
    struct OBJECTINFO
    {
        DWORD Handle;                           // +0x00
        WORD Unknown4;                          // +0x04
        WORD Engine;                            // +0x06
        DWORD ClassNum;                         // +0x08
        DWORD Instance;                         // +0x0c
    };
    BOOL InitHardware();
    BOOL CreateCtxDmaObject(ULONG Dma, ULONG ClassNum, PVOID Base, ULONG Limit, OBJECTINFO *Object);
    BOOL InitDMAChannel(DWORD Class, OBJECTINFO *ErrorContext, OBJECTINFO *DataContext, DWORD Offset, void **ppChannel);
    BOOL BindToChannel(OBJECTINFO *pInfo);
    BOOL MapRegisters();
    void FixupPushBuffer(PUSHBUFFERFIXUPINFO *pPushBufferFixupInfo, ULONG Method);
    void SoftwareMethod(ULONG Method, ULONG Data);
    ULONG ServiceGrInterrupt();
    ULONG ServiceFifoInterrupt();
    static void WINAPI Dpc(void *Dpc, void *DpcContext, void *Arg1, void *Arg2);
    void HalGrLoadChannelContext(ULONG ChID);
    ULONG ReserveInstMem(ULONG blocks);
    void InitGammaRamp(ULONG RampNo);
    BOOL GetGeneralInfo();
    BOOL InitEngines();
    BOOL LoadEngines();
    void GetAddressInfo(PVOID pLinearAddress, PVOID *ppAddress, ULONG *pAddressSpace, BOOL IsAlias);
    void TilingUpdateIdle(ULONG *dmapush);
    BOOL CreateGrObject(ULONG Handle, ULONG ClassNum, OBJECTINFO *Object);
    static void WINAPI ShutdownNotification(HAL_SHUTDOWN_REGISTRATION *Registration);
    void HalMcControlInit();
    void HalFbControlInit();
    void HalDacControlInit();
    void HalVideoControlInit();
    void HalGrControlInit();
    void HalFifoControlInit();
    void HalGrControlLoad();
    void HalFifoControlLoad();
    void HalDacLoad();
    void HalGrIdle();
    void HalGrUnloadChannelContext(ULONG ChID);
    void HalFifoContextSwitch(ULONG ChID);
    void HalGrInit3d();
    void HalGrInitObjectContext(ULONG Instance, ULONG ClassNum);
    void HalFifoAllocDMA(ULONG FetchTrigger, ULONG FetchSize, ULONG FetchRequests, OBJECTINFO *DataContext);
    void HalFifoHashAdd(ULONG Entry, ULONG Handle, ULONG ChID, ULONG Instance, ULONG Engine);
    void DacProgramVideoStart(ULONG startAddr);
    static DWORD GetPresentFlagsFromAvInfo(DWORD AvInfo);
    static DWORD GetDisplayCapabilities();
    BOOL IsFlipPending();
    ULONG GetTime();
    static BYTE WINAPI Isr(void *InterruptObject, void *ServiceContext);
    void VBlankFlip(ULONG Offset, ULONG FlipTime);
    ULONG VBlank();
    void SetVideoMode(DWORD Width, DWORD Height, DWORD RefreshRate, DWORD Flags, DWORD Format, DWORD PresentationInterval, DWORD Pitch);
    void DacProgramGammaRamp(D3DGAMMARAMP *pRamp);
    BOOL CreateTile(ULONG TileRegion, ULONG Offset, ULONG Size, ULONG Pitch, ULONG MemType, ULONG ZTag, ULONG ZOffset);
    BOOL DestroyTile(ULONG TileRegion, ULONG ZOffset);
    void ShutdownEngines();
};

// Layout: stand-in (a partial layout: unknown stretches are char padding, and HwGet reads the control block at a raw offset)
class CDevice
{
public:
    DWORD *m_pPut;                              // +0x000
    DWORD *m_pThreshold;                        // +0x004
    DWORD m_StateFlags;                         // +0x008
    DWORD m_TextureCubemapAndDimension[4];      // +0x00c

    DWORD m_IndexBase;                          // +0x01c
    DWORD m_CachedIndexBase;                    // +0x020
    DWORD *m_pPushBase;                         // +0x024
    DWORD *m_pPushLimit;                        // +0x028
    DWORD *m_pKickOff;                          // +0x02c
    DWORD m_CpuTime;                            // +0x030
    volatile DWORD *m_pGpuTime;                 // +0x034
    DWORD m_PusherLastSegment;                  // +0x038
    DWORD m_PusherSegmentMask;                  // +0x03c
    DWORD m_PusherPutRunTotal;                  // +0x040
    DWORD m_PusherLastSize;                     // +0x044
    DWORD m_LastRunPushBufferTime;              // +0x048
    Fence *m_PusherSegment;                     // +0x04c
    Fence m_PusherFence[64];                    // +0x050
    void *m_pPushBufferRecordResource;          // +0x350
    DWORD m_PushBufferRecordOffset;             // +0x354
    char pad358[0x35c - 0x358];
    DWORD *m_pPushBufferRecordSavedPut;         // +0x35c
    DWORD m_TextureControl0Enabled[4];          // +0x360
    void *m_pPixelShader;                       // +0x370
    DWORD m_ShaderUsesSpecFog;                  // +0x374
    DWORD m_ShaderAdjustsTexMode;               // +0x378
    DWORD m_PSShaderStageProgram;               // +0x37c
    struct VertexShader *m_pVertexShader;       // +0x380
    DWORD m_VertexShaderHandle;                 // +0x384
    DWORD m_VertexShaderStart;                  // +0x388
    D3DIndexBuffer *m_pIndexBuffer;             // +0x38c
    Light *m_pLights;                    // +0x390
    DWORD m_LightCount;                         // +0x394
    Light *m_pActiveLights;              // +0x398
    void *m_ReportAllocations[16];              // +0x39c
    DWORD m_dwOpcode;                           // +0x3dc
    char pad3e0[0x3e4 - 0x3e0];
    void *m_pShaderCaptureBuffer;               // +0x3e4
    char pad3e8[0x3ec - 0x3e8];
    DWORD m_pPixelShaderConstants[16];          // +0x3ec
    char pad42c[0x438 - 0x42c];
    BYTE *m_NvBase;                             // +0x438
    DWORD m_cRefs;                              // +0x43c
    float m_WNear;                              // +0x440
    float m_WFar;                               // +0x444
    float m_InverseWFar;                        // +0x448
    float m_ZScale;                             // +0x44c
    DWORD m_TexGenInverseNeeded;                // +0x450
    float m_SuperSampleScaleX;                  // +0x454
    float m_SuperSampleScaleY;                  // +0x458
    float m_SuperSampleScale;                   // +0x45c
    float m_SuperSampleLODBias;                 // +0x460
    float m_AntiAliasScaleX;                    // +0x464
    float m_AntiAliasScaleY;                    // +0x468
    char pad46c[0x470 - 0x46c];
    D3DMATRIX m_ProjectionViewportTransform;    // +0x470
    char pad4b0[0x6b8 - 0x4b0];
    DWORD m_InlineVertexDwords;                 // +0x6b8
    DWORD m_InlineStartOffset;                  // +0x6bc
    DWORD m_InlineDelta;                        // +0x6c0
    InlineAttributeData m_InlineAttributeData[16]; // +0x6c4
    DWORD m_InlineAttributeCount;               // +0x744
    char pad748[0x750 - 0x748];
    D3DMATRIX m_Transform[10];                  // +0x750
    D3DVIEWPORT8 m_Viewport;                    // +0x9d0
    float m_ScreenSpaceOffsetX;                 // +0x9e8
    float m_ScreenSpaceOffsetY;                 // +0x9ec
    D3DMATERIAL8 m_Material;                    // +0x9f0
    D3DMATERIAL8 m_BackMaterial;                // +0xa34
    D3DBaseTexture *m_Textures[4];              // +0xa78
    D3DBaseTexture *m_Palettes[4];              // +0xa88
    char pada98[0xb98 - 0xa98];
    DWORD m_VertexShaderConstants[192][4];      // +0xb98
    DWORD m_VertexShaderProgramSlots[136][4];   // +0x1798
    DWORD m_ConstantMode;                       // +0x2018
    DWORD m_CopyRectState[8];                   // +0x201c (ColorFormat, Operation, ...)
    DWORD m_CopyRectRopState[8];                // +0x203c
    DWORD m_MultiSampleType;                    // +0x205c
    DWORD m_SwapEffect;                         // +0x2060
    DWORD m_PresentationInterval;               // +0x2064
    DWORD m_SwapTime[2];                        // +0x2068
    D3DSurface *m_pRenderTarget;                // +0x2070
    D3DSurface *m_pZBuffer;                     // +0x2074
    DWORD m_FrameBufferCount;                  // +0x2078
    D3DSurface *m_pFrameBuffer[3];              // +0x207c
    D3DSurface *m_pAutoDepthBuffer;             // +0x2088
    D3DSurface m_BufferSurfaces[3];             // +0x208c
    D3DSurface m_DepthStencilSurface;           // +0x20d4
    void *m_pFrameBufferBase;                   // +0x20ec
    void *m_pAntiAliasBufferBase;               // +0x20f0
    void *m_pAutoDepthBufferBase;               // +0x20f4
    D3DSurface *m_pSaveRenderTarget;            // +0x20f8
    D3DSurface *m_pSaveZBuffer;                 // +0x20fc
    D3DBaseTexture *m_pSaveTexture;             // +0x2100
    D3DVIEWPORT8 m_SaveViewport;                // +0x2104
    D3DTILE m_Tiles[8];                         // +0x211c
    D3DRECT m_ScissorsRects[8];                 // +0x21dc
    DWORD m_ScissorsCount;                      // +0x225c
    DWORD m_ScissorsExclusive;                  // +0x2260
    volatile BYTE *m_pControlDma;               // +0x2264
    CMiniport m_Miniport;                       // +0x2268
    ULONG m_SwapCount;                          // +0x2abc
    DWORD m_ColorContextDmaInstance;            // +0x2ac0
    DWORD m_ZetaContextDmaInstance;             // +0x2ac4
    DWORD m_CopyContextDmaInstance;             // +0x2ac8
    void *m_pCachedContiguousMemoryBase;        // +0x2acc
    volatile NvNotification *m_pMemCopyNotifiers; // +0x2ad0
    volatile NvNotification *m_pKelvinNotifiers;  // +0x2ad4
    char pad2ad8[0x2ae0 - 0x2ad8];

    void UnInit();
    void InitializePushBuffer();
    void UninitializePushBuffer();
    // Record where a surface is pushed so we know when it can be locked.
    __forceinline void RecordSurfaceWritePush(D3DResource *pResource)
    {
        D3DResource *pParent = ((D3DSurface *)pResource)->Parent;
        if (pParent)
            pResource = pParent;
        pResource->Lock = m_CpuTime;
    }
    // Record where a resource is read so we know when it can be locked.
    __forceinline void RecordResourceReadPush(D3DResource *pResource)
    {
        pResource->Lock = m_CpuTime;
    }
    void KickOff();
    void SetStateUP();
    void SetStateVB(DWORD BaseVertex);
    HRESULT Init(D3DPRESENT_PARAMETERS *pPresentationParameters);
    HRESULT InitializeFrameBuffers(D3DPRESENT_PARAMETERS *pPresentationParameters);
    void FreeFrameBuffers();
    static DWORD m_PushBufferSize;
    static DWORD m_PushSegmentSize;
    DWORD *HwGet() { return (DWORD *)(*(volatile DWORD *)(m_pControlDma + 0x44)); }
    DWORD *GpuGet();
    __forceinline DWORD *StartPush()
    {
        // We won't normally need to call 'MakeSpace'.
        DWORD *pStart = m_pPut;
        if (pStart >= m_pThreshold)
            pStart = D3DDevice_MakeSpace();
        return pStart;
    }
    __forceinline void EndPush(DWORD *pPush)
    {
        m_pPut = pPush;
    }
};

extern CDevice g_Device;
extern "C" DWORD * WINAPI XMETAL_StartPushCount(CDevice *pDevice, DWORD Count);
void D3DFASTCALL CommonSetPassthroughProgram(CDevice *pDevice);
DWORD * D3DFASTCALL CommonSetViewport(CDevice *pDevice, DWORD *pPush);
extern D3DCONST DWORD g_TransformDirtyTable[];
extern BOOL g_FlickerFilterSet;
extern DWORD g_FlickerFilterValue;
extern BOOL g_SoftDisplayFilterSet;
extern BOOL g_SoftDisplayFilterValue;
inline DWORD GetGPUAddress(void *p) { return (DWORD)p & 0x03ffffff; }
inline DWORD GetPhysicalOffset(void *p) { return (DWORD)p & 0x0fffffff; }
}
namespace D3D {
// One entry per stream: the stride and offset given to SetStreamSource and SetStreamOffset, and the vertex buffer.
struct Stream
{
    DWORD Stride;
    DWORD Offset;
    D3DResource *pVertexBuffer;
};
extern Stream g_Stream[16];
}
namespace D3D8 {
extern DWORD *D3D_g_pPushBuffer;
extern "C" WORD *D3D__IndexData;
extern "C" void D3D_UpdateProjectionViewportTransform();
extern "C" void WINAPI D3D_KickOffAndWaitForIdle();
extern D3D::CDevice *D3D_g_pDevice;
extern "C" DWORD D3D__DirtyFlags;
}

#define D3DTS_PROJECTION 1
#define D3DTILE_FLAGS_ZCOMPRESS 0x80000000
#define D3DERR_NOTFOUND ((HRESULT)0x88760866L)
extern const float KELVIN_BORDER;
#define AV_OPTION_FLICKER_FILTER 11
#define AV_OPTION_ENABLE_LUMA_FILTER 14
#define UserRequest 6
#define UserMode 1
// Layout: stand-in (kernel imports and their constants declared by hand; the library's source has them from the kernel headers)
extern "C" __declspec(dllimport) LONG WINAPI KeWaitForSingleObject(void *Object, int WaitReason, int WaitMode, BOOL Alertable, void *Timeout);
extern "C" __declspec(dllimport) LONG WINAPI AvSendTVEncoderOption(void *RegisterBase, ULONG Option, ULONG Value, ULONG *Result);
extern "C" void * __cdecl memset(void *, int, unsigned int);
#pragma intrinsic(memset)

inline ULONG REG_RD32(VOID *Ptr, ULONG Addr)
{
    return *((volatile DWORD*)((BYTE*)(Ptr) + (Addr)));
}

/* d3d8.h declares the API at global scope and the library defines it inside namespace D3D. A call to
   a function defined further down in the same file binds to the global declaration, which has no
   body, so the caller is compiled ahead of it (docs/layout.md). */
extern "C" void WINAPI D3DDevice_SetRenderTarget(D3DSurface *pRenderTarget, D3DSurface *pZBuffer);
extern "C" void WINAPI D3DDevice_SetViewport(CONST D3DVIEWPORT8 *pViewport);
extern "C" void WINAPI D3DDevice_SetScissors(DWORD Count, BOOL Exclusive, CONST D3DRECT *pRects);
extern "C" void WINAPI D3DDevice_Clear(DWORD Count, const D3DRECT *pRects, DWORD Flags, DWORD Color, float Z, DWORD Stencil);


#endif
