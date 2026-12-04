// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Push buffer management; claims checked against the 4134 XBE.
   Fences are kept in a 64 entry ring indexed by time, FindFence is an inlined
   search, and the debug-only checks are gone. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"
#include "pusher.h"

extern "C" void * __stdcall GlobalAlloc(UINT, SIZE_T);
extern "C" void * __stdcall LocalFree(void *);
extern "C" __declspec(dllimport) void * __stdcall MmAllocateContiguousMemoryEx(
    ULONG NumberOfBytes, ULONG LowestAcceptableAddress, ULONG HighestAcceptableAddress,
    ULONG Alignment, ULONG Protect);
extern "C" __declspec(dllimport) void __stdcall MmFreeContiguousMemory(void *);

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define AGP_APERTURE_BYTES 0x08000000
#define PUSHER_THRESHOLD_SIZE 128
#define PUSHER_THRESHOLD_SIZE_PLUS_OVERHEAD (PUSHER_THRESHOLD_SIZE + 1)
#define PUSHER_TIME_SHIFT 1
#define PUSHER_TIME_VALID_FLAG 1
#define NV_PFB_WBC 0x00100410
#define NV_PFB_WBC_FLUSH 0x00010000
#define NV_PFIFO_CACHE1_DMA_SUBROUTINE 0x0000324c
#define NV_USER_PUT 0x40
#define NV_USER_GET 0x44
#define STATE_RECORDPUSHBUFFER 0x04
#define STATE_BEGINENDBRACKET 0x800
#define STATE_SEGMENTFENCEPENDING 0x1000
#define STATE_NULLHARDWARE 0x2000
#define D3DCOMMON_TYPE_MASK 0x00070000
#define D3DCOMMON_TYPE_SURFACE 0x00050000

inline void REG_WR32(void *Ptr, ULONG Addr, ULONG Val)
{
    *((volatile DWORD*)((BYTE*)(Ptr) + (Addr))) = Val;
}

namespace D3D8 {
extern "C" DWORD D3D__NullHardware;
extern "C" BOOL WINAPI D3DDevice_IsBusy();
}
#define g_pDevice D3D8::D3D_g_pDevice

namespace D3D {
extern DWORD g_NullHardwareGetPut[2];

inline void *MemAlloc(DWORD Size) { return GlobalAlloc(0x40, Size); }
inline void MemFree(void *p) { LocalFree(p); }
inline void *AllocateContiguousMemory(DWORD Size, DWORD Alignment)
{
    return MmAllocateContiguousMemoryEx(Size, 0, AGP_APERTURE_BYTES - 1, Alignment,
                                        PAGE_READWRITE | PAGE_WRITECOMBINE);
}

DWORD * WINAPI MakeRequestedSpace(DWORD MinimumSpace, DWORD MaximumSpace);
void WINAPI BlockOnTime(DWORD Time, BOOL MakeSpace);
void FlushWCCache();
DWORD WINAPI SetFence(DWORD Flags);
DWORD D3DFASTCALL ComputeGap(CDevice *pDevice, Fence *pFence);
BOOL WINAPI IsResourceSetInDevice(D3DResource *pResource);
#define SETFENCE_SEGMENT 1
#define SETFENCE_NOKICKOFF 2

// Short time-waster, used while spinning on the get pointer. Volatile keeps
// the counter in memory so the loop is not removed.
// Address: 0x00190F90
// Status: matching
void BusyLoop()
{
    volatile DWORD i = 400;

    do {} while (--i != 0);
}

// Address: 0x00190FB0
// Status: matching
void WINAPI DumpMatrixTransposed(
    volatile DWORD *pPush,
    DWORD encodedMethod,
    const D3DMATRIX *pMatrix)
{
    *(pPush) = encodedMethod;

    *(pPush + 1) = *((DWORD*) &pMatrix->_11);
    *(pPush + 2) = *((DWORD*) &pMatrix->_21);
    *(pPush + 3) = *((DWORD*) &pMatrix->_31);
    *(pPush + 4) = *((DWORD*) &pMatrix->_41);
    *(pPush + 5) = *((DWORD*) &pMatrix->_12);
    *(pPush + 6) = *((DWORD*) &pMatrix->_22);
    *(pPush + 7) = *((DWORD*) &pMatrix->_32);
    *(pPush + 8) = *((DWORD*) &pMatrix->_42);
    *(pPush + 9) = *((DWORD*) &pMatrix->_13);
    *(pPush + 10) = *((DWORD*) &pMatrix->_23);
    *(pPush + 11) = *((DWORD*) &pMatrix->_33);
    *(pPush + 12) = *((DWORD*) &pMatrix->_43);
    *(pPush + 13) = *((DWORD*) &pMatrix->_14);
    *(pPush + 14) = *((DWORD*) &pMatrix->_24);
    *(pPush + 15) = *((DWORD*) &pMatrix->_34);
    *(pPush + 16) = *((DWORD*) &pMatrix->_44);
}

// Sets up the push buffer. The 4134 build does not check for allocation
// failure and returns nothing.
// Address: 0x00191020
// Status: matching
void CDevice::InitializePushBuffer()
{
    CDevice *pDevice = this;

    pDevice->m_pPushBase = (DWORD *)AllocateContiguousMemory(CDevice::m_PushBufferSize, 0);

    pDevice->m_pPushLimit = pDevice->m_pPushBase + (CDevice::m_PushBufferSize / sizeof(DWORD));

    pDevice->m_pPut = pDevice->m_pPushBase;
    pDevice->m_pThreshold = pDevice->m_pPushBase
                          + (CDevice::m_PushSegmentSize / sizeof(DWORD))
                          - PUSHER_THRESHOLD_SIZE_PLUS_OVERHEAD;

    // GPU time never equals CPU time, and neither are ever zero.

    pDevice->m_CpuTime = (2 << PUSHER_TIME_SHIFT) | PUSHER_TIME_VALID_FLAG;
    *pDevice->m_pGpuTime = (1 << PUSHER_TIME_SHIFT) | PUSHER_TIME_VALID_FLAG;
    pDevice->m_LastRunPushBufferTime = (1 << PUSHER_TIME_SHIFT) | PUSHER_TIME_VALID_FLAG;

    // Round the segment count up to a power of two.

    DWORD segments = (CDevice::m_PushBufferSize - 1) / CDevice::m_PushSegmentSize;
    DWORD power = 0;

    do {
        power++;
        segments >>= 1;

    } while (segments != 0);

    segments = (1 << power);

    pDevice->m_PusherSegmentMask = (segments - 1);
    pDevice->m_PusherSegment = (Fence *)MemAlloc(segments * sizeof(Fence));
}

// Address: 0x001910C0
// Status: matching
void CDevice::UninitializePushBuffer()
{
    CDevice *pDevice = this;

    if (pDevice->m_pPushBase)
    {
        MmFreeContiguousMemory((void*) pDevice->m_pPushBase);
    }

    if (pDevice->m_PusherSegment)
    {
        MemFree(pDevice->m_PusherSegment);
    }
}


// Distance in bytes the GPU still has to consume before it passes a fence.
// Address: 0x001910E0
// Status: matching
DWORD D3DFASTCALL ComputeGap(
    CDevice *pDevice,
    Fence *pFence)
{
    // GpuGet: the main push-buffer get pointer, even while the GPU runs a
    // static push buffer (then read the subroutine return address).
    DWORD *pGet = (DWORD *)((DWORD)pDevice->HwGet() | 0x80000000);
    if ((pGet < pDevice->m_pPushBase) || (pGet >= pDevice->m_pPushLimit))
    {
        pGet = (DWORD *)((REG_RD32(pDevice->m_NvBase, NV_PFIFO_CACHE1_DMA_SUBROUTINE) & ~1) | 0x80000000);
    }

    DWORD get = (DWORD) pGet;
    if (pGet <= pDevice->m_pPut)
        get += pDevice->m_PusherLastSize;

    DWORD fence = (DWORD) pFence->pEncoding;
    if ((DWORD*) fence <= pDevice->m_pPut)
        fence += pDevice->m_PusherLastSize;

    INT distance = fence - get;
    if (distance < 0)
        return 0;

    INT run = pFence->RunTotal - pDevice->m_Miniport.m_PusherGetRunTotal;
    if (run < 0)
        run = 0;

    return run + distance;
}

// Finds the fence (frame or segment) that bounds a target time.
// Address: 0x00191150
// Status: matching
static Fence * FindFence(
    DWORD TargetTime)
{
    Fence *pFence;
    CDevice *pDevice = g_pDevice;

    DWORD targetAge = pDevice->m_CpuTime - TargetTime;
    DWORD iFence = (DWORD) -1;
    DWORD iSegment;

    if (targetAge <= (PUSHER_FENCE_COUNT << PUSHER_TIME_SHIFT))
    {
        iFence = (TargetTime >> PUSHER_TIME_SHIFT) & (PUSHER_FENCE_COUNT - 1);
    }
    else
    {
        iSegment = pDevice->m_PusherLastSegment;

        if (pDevice->m_CpuTime - pDevice->m_PusherSegment[iSegment].Time > targetAge)
        {
            iFence = (pDevice->m_CpuTime >> PUSHER_TIME_SHIFT)
                   & (PUSHER_FENCE_COUNT - 1);
        }
        else
        {
            do {
                iSegment = (iSegment + 1) & pDevice->m_PusherSegmentMask;
            } while (pDevice->m_CpuTime - pDevice->m_PusherSegment[iSegment].Time
                        > targetAge);
        }
    }

    if (iFence != (DWORD) -1)
    {
        pFence = &pDevice->m_PusherFence[iFence];

        DWORD fence = (DWORD) pFence->pEncoding;
        if ((DWORD*) fence <= pDevice->m_pPut)
            fence += pDevice->m_PusherLastSize;

        DWORD iOldest = (pDevice->m_CpuTime >> PUSHER_TIME_SHIFT)
                      & (PUSHER_FENCE_COUNT - 1);

        while (TRUE)
        {
            iFence = (iFence + 1) & (PUSHER_FENCE_COUNT - 1);

            if (iFence == iOldest)
                break;

            DWORD newerFence = (DWORD) pDevice->m_PusherFence[iFence].pEncoding;
            if ((DWORD*) newerFence <= pDevice->m_pPut)
                newerFence += pDevice->m_PusherLastSize;

            if (newerFence < fence)
                return NULL;
        }
    }
    else
    {
        pFence = &pDevice->m_PusherSegment[iSegment];

        DWORD segment = (DWORD) pFence->pEncoding;
        if ((DWORD*) segment <= pDevice->m_pPut)
            segment += pDevice->m_PusherLastSize;

        DWORD iOldest = (pDevice->m_PusherLastSegment + 1)
                      & pDevice->m_PusherSegmentMask;

        while (TRUE)
        {
            iSegment = (iSegment + 1) & pDevice->m_PusherSegmentMask;

            if (iSegment == iOldest)
                break;

            DWORD newerSegment = (DWORD) pDevice->m_PusherSegment[iSegment].pEncoding;
            if ((DWORD*) newerSegment <= pDevice->m_pPut)
                newerSegment += pDevice->m_PusherLastSize;

            if (newerSegment < segment)
                return NULL;
        }
    }

    return pFence;
}

// True while the GPU has not yet passed Time.
static __forceinline BOOL IsTimePending(CDevice *pDevice, DWORD Time)
{
    DWORD gpuTime = *pDevice->m_pGpuTime;
    DWORD cpuTime = pDevice->m_CpuTime;
    return (cpuTime - Time) < (cpuTime - gpuTime);
}

// Flushes the write-combine cache and waits for the chip to sync.
// Address: 0x00191270
// Status: matching
void FlushWCCache()
{
    BYTE *RegisterBase = (BYTE*)g_pDevice->m_Miniport.m_RegisterBase;

    _asm sfence;

    REG_WR32(RegisterBase, NV_PFB_WBC, REG_RD32(RegisterBase, NV_PFB_WBC) | NV_PFB_WBC_FLUSH);

    while (REG_RD32(RegisterBase, NV_PFB_WBC) & NV_PFB_WBC_FLUSH)
        ;
}

// Address: 0x001912A0
// Status: matching
void CDevice::KickOff()
{
    if (!(m_StateFlags & STATE_NULLHARDWARE))
    {
        DWORD *pPut = (m_StateFlags & STATE_RECORDPUSHBUFFER)
                    ? m_pPushBufferRecordSavedPut
                    : m_pPut;

        // FlushWCCache, expanded in place: flush the write-combine cache and
        // wait for the chip to sync.
        BYTE *RegisterBase = (BYTE*)g_pDevice->m_Miniport.m_RegisterBase;

        _asm sfence;

        REG_WR32(RegisterBase, NV_PFB_WBC, REG_RD32(RegisterBase, NV_PFB_WBC) | NV_PFB_WBC_FLUSH);

        while (REG_RD32(RegisterBase, NV_PFB_WBC) & NV_PFB_WBC_FLUSH)
            ;

        // HwPut
        REG_WR32((void *)m_pControlDma, NV_USER_PUT, GetGPUAddress(pPut));

        m_pKickOff = pPut;

        if (D3D8::D3D__NullHardware)
        {
            while (D3D8::D3DDevice_IsBusy())
                ;

            m_StateFlags |= STATE_NULLHARDWARE;
        }
    }
    else
    {
        // Null hardware: pretend the GPU consumed everything instantly.
        m_pControlDma = (volatile BYTE *)D3D::g_NullHardwareGetPut - NV_USER_PUT;

        DWORD getPut = GetGPUAddress((void*) m_pPut);

        *(volatile DWORD *)(m_pControlDma + NV_USER_PUT) = getPut;
        *(volatile DWORD *)(m_pControlDma + NV_USER_GET) = getPut;

        *m_pGpuTime = m_CpuTime - (1 << PUSHER_TIME_SHIFT);

        m_Miniport.m_VBlankFlipCount = m_SwapCount;

        m_Miniport.m_PusherGetRunTotal = m_PusherPutRunTotal;
    }
}

// Puts a fence in the push buffer and returns its time.
// Address: 0x00191390
// Status: matching
DWORD WINAPI SetFence(
    DWORD Flags)
{
    CDevice *pDevice = g_pDevice;

    DWORD *pPush = pDevice->m_pPut;
    if (pPush >= pDevice->m_pThreshold)
        pPush = MakeRequestedSpace(CDevice::m_PushSegmentSize / 2, CDevice::m_PushSegmentSize);

    DWORD time = pDevice->m_CpuTime;

    pPush[0] = 0x41d70;                     // NV097_BACK_END_WRITE_SEMAPHORE_RELEASE
    pPush[1] = time;
    pPush[2] = 0x41d90;                     // NV097_SET_COLOR_CLEAR_VALUE
    pPush[3] = 0;
    pPush[4] = 0x41d90;
    pPush[5] = 0;

    pDevice->m_pPut = pPush + 6;

    DWORD runTotal = pDevice->m_PusherPutRunTotal;
    DWORD fence = (time >> PUSHER_TIME_SHIFT) & (PUSHER_FENCE_COUNT - 1);

    pDevice->m_PusherFence[fence].Time = time;
    pDevice->m_PusherFence[fence].pEncoding = pPush;
    pDevice->m_PusherFence[fence].RunTotal = runTotal;

    if (Flags & SETFENCE_SEGMENT)
    {
        DWORD segment
            = (pDevice->m_PusherLastSegment + 1) & pDevice->m_PusherSegmentMask;

        pDevice->m_PusherLastSegment = segment;

        pDevice->m_PusherSegment[segment].Time = time;
        pDevice->m_PusherSegment[segment].pEncoding = pPush;
        pDevice->m_PusherSegment[segment].RunTotal = runTotal;
    }

    pDevice->m_CpuTime += (1 << PUSHER_TIME_SHIFT);

    if (!(Flags & SETFENCE_NOKICKOFF))
    {
        pDevice->KickOff();
    }

    return time;
}

// Address: 0x001916B0
// Status: matching
extern "C" DWORD * WINAPI D3DDevice_MakeSpace()
{
    return MakeRequestedSpace(CDevice::m_PushSegmentSize / 2, CDevice::m_PushSegmentSize);
}

// Address: 0x001916C0
// Status: matching
extern "C"
DWORD * WINAPI XMETAL_StartPushCount(
    CDevice *pDevice,
    DWORD count)
{
    if (pDevice->m_pPut + count < pDevice->m_pThreshold + PUSHER_THRESHOLD_SIZE)
    {
        return pDevice->m_pPut;
    }

    DWORD maximumSpace = CDevice::m_PushSegmentSize;
    DWORD minimumSpace = CDevice::m_PushSegmentSize / 2;
    DWORD neededSpace = (count + PUSHER_THRESHOLD_SIZE + 1) * sizeof(DWORD);

    if (neededSpace > minimumSpace)
    {
        minimumSpace = neededSpace;
    }
    if (neededSpace > maximumSpace)
    {
        maximumSpace = neededSpace;
    }

    return MakeRequestedSpace(minimumSpace, maximumSpace);
}

}

namespace D3D8 {

// Address: 0x00191710
// Status: matching
void WINAPI D3D_KickOffAndWaitForIdle()
{
    D3D::BlockOnTime(D3D8::D3D_g_pDevice->m_CpuTime, FALSE);
}

}

namespace D3D {

// Address: 0x00191730
// Status: matching
void WINAPI BlockOnResource(
    D3DResource *pResource)
{
    if (g_pDevice == NULL)
        return;

    D3DResource *pParent = NULL;
    if ((pResource->Common & D3DCOMMON_TYPE_MASK) == D3DCOMMON_TYPE_SURFACE)
        pParent = ((D3DSurface *)pResource)->Parent;

    if (pParent)
    {
        if (IsResourceSetInDevice(pResource))
        {
            BlockOnTime(g_pDevice->m_CpuTime, FALSE);
            return;
        }

        pResource = pParent;
    }

    DWORD ResourceTime = pResource->Lock;

    if (IsResourceSetInDevice(pResource))
    {
        BlockOnTime(g_pDevice->m_CpuTime, FALSE);
    }
    else
    {
        if (ResourceTime != 0)
        {
            BlockOnTime(ResourceTime, FALSE);
        }
    }
}

// Waits for the GPU to finish with a vertex buffer or other non-surface
// resource.  A resource with a set bit in the type field (palette, index
// data in use) is waited on at the current CPU time.
// Address: 0x001917B0
// Status: matching
void WINAPI BlockOnNonSurfaceResource(
    D3DResource *pResource)
{
    if (g_pDevice == NULL)
        return;

    DWORD ResourceTime = pResource->Lock;

    if (pResource->Common & 0x00780000)
    {
        BlockOnTime(g_pDevice->m_CpuTime, FALSE);
    }
    else if (ResourceTime != 0)
    {
        BlockOnTime(ResourceTime, FALSE);
    }
}

// Blocks until the GPU has passed Time, spinning when the wait is short and
// sleeping on the busy-block event otherwise.
// Address: 0x00191440
// Status: matching
void WINAPI BlockOnTime(
    DWORD Time,
    BOOL MakeSpace)
{
    CDevice *pDevice = g_pDevice;

    if (!IsTimePending(pDevice, Time))
        return;

    if (Time == pDevice->m_CpuTime)
        SetFence(0);

    DWORD spinTime = Time;

    Fence *targetFence = FindFence(Time);
    if (targetFence == NULL)
        return;

    DWORD gap = ComputeGap(pDevice, targetFence);

    if (gap >= 0x8000)
    {
        DWORD *pEncoding = targetFence->pEncoding;

        pDevice->m_Miniport.m_BusyBlockEvent.SignalState = 0;

        if (!MakeSpace)
        {
            pEncoding[2] = 0x40110;     // NV097_WAIT_FOR_IDLE
            pEncoding[3] = 0;
        }

        pEncoding[4] = 0x40100;         // NV097_NO_OPERATION
        pEncoding[5] = 5;               // NVX_FENCE

        FlushWCCache();

        DWORD newGap = ComputeGap(pDevice, targetFence);

        if (newGap < 0x8000)
        {
            pEncoding[2] = 0x40100;
            pEncoding[3] = 0;
            pEncoding[4] = 0x40100;
            pEncoding[5] = 0;

            FlushWCCache();

            spinTime = targetFence->Time;
            goto Spin;
        }

        LONG (WINAPI *pWait)(void *, int, int, BOOL, void *) = KeWaitForSingleObject;
        void *pEvent = &pDevice->m_Miniport.m_BusyBlockEvent;

        while (pWait(pEvent, UserRequest, UserMode, FALSE, NULL))
            ;
    }
    else
    {
Spin:
        // IsTimePending(spinTime)
        while (IsTimePending(pDevice, spinTime))
            ;
    }
}

// The GPU's current location in the main push buffer (device.hpp): when the GPU
// is running a push buffer called with RunPushBuffer, the return address of the
// call. Plain inline, as in the platform header.
inline DWORD *CDevice::GpuGet()
{
    DWORD *pGet = (DWORD *)((DWORD)HwGet() | 0x80000000);

    if ((pGet < m_pPushBase) || (pGet >= m_pPushLimit))
    {
        pGet = (DWORD *)((REG_RD32(m_NvBase, NV_PFIFO_CACHE1_DMA_SUBROUTINE) & ~1) | 0x80000000);
    }

    return pGet;
}

// Makes room for the next push buffer segment, wrapping to the beginning of
// the buffer or waiting for the GPU to drain a segment as needed. The get
// pointer comes from the inline CDevice::GpuGet as; its
// local takes the second stack slot of the original frame.
// Address: 0x00191530
// Status: matching
DWORD * WINAPI MakeRequestedSpace(
    DWORD MinimumSpace,
    DWORD RequestedSpace)
{
    CDevice *pDevice = g_pDevice;

    if (pDevice->m_StateFlags & STATE_RECORDPUSHBUFFER)
    {
        pDevice->m_PushBufferRecordOffset
            += (DWORD) pDevice->m_pPut
             - ((D3DResource *)pDevice->m_pPushBufferRecordResource)->Data;
        pDevice->m_pPut
            = (DWORD *) ((D3DResource *)pDevice->m_pPushBufferRecordResource)->Data;
        return pDevice->m_pPut;
    }

    DWORD *pStart = pDevice->m_pPut;
    DWORD *pEnd = (DWORD *) ((DWORD) pStart + RequestedSpace);

    DWORD gpuTime = *pDevice->m_pGpuTime;

    DWORD *pGet = pDevice->GpuGet();

    if ((DWORD) pEnd + 0x4000 >= (DWORD) pDevice->m_pPushLimit)
    {
        if ((DWORD) pStart + MinimumSpace <= (DWORD) pDevice->m_pPushLimit)
        {
            pEnd = pDevice->m_pPushLimit;
        }
        else
        {
            // Jump back to the beginning of the push buffer.
            pDevice->m_PusherLastSize = (DWORD) pDevice->m_pPut
                                      - (DWORD) pDevice->m_pPushBase;

            *pDevice->m_pPut = GetPhysicalOffset((void*) pDevice->m_pPushBase) + 1;

            if (pGet > pDevice->m_pPut)
            {
                pGet = pDevice->m_pPushBase + 1;
            }

            if (pGet == pDevice->m_pPushBase)
            {
                pGet = pDevice->m_pPushBase + 1;
            }

            pStart = pDevice->m_pPushBase;
            pEnd = (DWORD *) ((DWORD) pStart + RequestedSpace);
            pDevice->m_pPut = pStart;
        }
    }

    // Wait if the GPU is still inside the region we want to fill.

    if ((pStart < pGet) && (pGet <= pEnd))
    {
        DWORD *pSegment;
        DWORD blockTime;

        DWORD *pTarget
            = (DWORD *) ((DWORD) pStart + (CDevice::m_PushBufferSize / 2));

        DWORD i = pDevice->m_PusherLastSegment;

        do {
            blockTime = pDevice->m_PusherSegment[i].Time;

            i = (i - 1) & pDevice->m_PusherSegmentMask;

            pSegment = (DWORD *) pDevice->m_PusherSegment[i].pEncoding;

            if (pSegment < pStart)
            {
                pSegment = (DWORD *) ((DWORD) pSegment + pDevice->m_PusherLastSize);
            }

        } while ((pSegment > pTarget) && (i != pDevice->m_PusherLastSegment)
                 && pDevice->m_PusherSegment[i].Time > gpuTime);

        BlockOnTime(blockTime, TRUE);
    }

    pDevice->m_pThreshold = pEnd - PUSHER_THRESHOLD_SIZE_PLUS_OVERHEAD;

    if (pDevice->m_StateFlags & STATE_BEGINENDBRACKET)
    {
        pDevice->m_StateFlags |= STATE_SEGMENTFENCEPENDING;
    }
    else
    {
        SetFence(SETFENCE_SEGMENT);
    }

    pDevice->KickOff();

    return pDevice->m_pPut;
}

}

