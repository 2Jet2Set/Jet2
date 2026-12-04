// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Miniport interrupt handling; claims checked against the 4134 XBE.  The 4134 library has no
   field-rendered interrupt handling in Isr and VBlank. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"
// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define offsetof(s, m) ((size_t)&(((s *)0)->m))

#define NV_PMC_INTR_0 0x00000100
#define NV_PMC_INTR_EN_0 0x00000140
#define NV_PMC_INTR_0_PCRTC_PENDING 0x01000000
#define NV_PGRAPH_INCREMENT 0x0040071c
#define NV_PGRAPH_INCREMENT_READ_3D_TRIGGER 0x00000002
#define NV_PCRTC_INTR_0 0x00600100
#define NV_PCRTC_INTR_0_VBLANK_RESET 0x00000001
#define NV_PRMCIO_CRX__COLOR 0x006013d4
#define AV_MODE_OUT_MASK 0xc0000000
#define AV_MODE_OUT_HDTV 0x80000000
#define AV_FLAGS_INTERLACED 0x00200000
#define D3DVBLANK_SWAPDONE 0x00000001
#define D3DVBLANK_SWAPMISSED 0x00000002
#define MAX_QUEUED_FLIPS 2
#define NV_PGRAPH_FIFO 0x00400720
#define NV_PGRAPH_STATUS 0x00400700
#define NV_PGRAPH_INTR 0x00400100
#define NV_PGRAPH_NSOURCE 0x00400108
#define NV_PGRAPH_TRAPPED_ADDR 0x00400704
#define NV_PGRAPH_TRAPPED_DATA_LOW 0x00400708
#define NV_PGRAPH_CTX_SWITCH1 0x0040014c
#define NV_PGRAPH_ZSTENCILCLEARVALUE 0x00401a88
#define NV_PGRAPH_INTR_CONTEXT_SWITCH 0x00001000
#define NV_PGRAPH_INTR_NOTIFY 0x00000001
#define NV_PGRAPH_INTR_ERROR 0x00100000
#define NV_PGRAPH_NSOURCE_ILLEGAL_MTHD 0x00000040
#define NV097_NO_OPERATION 0x00000100
#define NV_PFIFO_INTR_0 0x00002100
#define NV_PFIFO_INTR_0_CACHE_ERROR 0x00000001
#define NV_PFIFO_INTR_0_DMA_PUSHER 0x00001000
#define NV_PFIFO_INTR_0_SEMAPHORE 0x00100000
#define NV_PFIFO_INTR_0_ACQUIRE_TIMEOUT 0x01000000
#define NV_PFIFO_DEBUG_0 0x00002080
#define NV_PFIFO_CACHES 0x00002500
#define NV_PFIFO_CACHES_DMA_SUSPEND_BUSY 0x00000010
#define NV_PFIFO_CACHE1_DMA_PUSH 0x00003220
#define NV_PFIFO_CACHE1_DMA_PUSH_STATUS_SUSPENDED 0x00001000
#define NV_PFIFO_CACHE1_DMA_STATE 0x00003228
#define NV_PFIFO_CACHE1_STATUS 0x00003214
#define NV_PFIFO_CACHE1_STATUS_LOW_MARK_EMPTY 0x00000010
#define NV_PFIFO_CACHE1_DMA_PUT 0x00003240
#define NV_PFIFO_CACHE1_DMA_GET 0x00003244
#define NV_PFIFO_CACHE1_PULL0 0x00003250
#define NV_PFIFO_CACHE1_PULL0_HASH_STATE_BUSY 0x00001000
#define NV_PFIFO_CACHE1_HASH 0x00003258
#define NV_PMC_INTR_0_PGRAPH_PENDING 0x00001000
#define NV_PMC_INTR_0_PTIMER_PENDING 0x00100000
#define NV_PMC_INTR_0_PFIFO_PENDING 0x00000100
#define NV_PMC_INTR_0_PVIDEO_PENDING 0x00010000
#define NV_PTIMER_INTR_0 0x00009100
#define NV_PVIDEO_INTR 0x00008100
#define NVX_FLIP_IMMEDIATE 1
#define NVX_FLIP_SYNCHRONIZED 2
#define NVX_PUSH_BUFFER_RUN 3
#define NVX_PUSH_BUFFER_FIXUP 4
#define NVX_FENCE 5
#define NVX_WRITE_CALLBACK 6
#define NVX_READ_CALLBACK 7
#define NVX_DXT1_NOISE_ENABLE 8
#define NVX_WRITE_REGISTER_VALUE 9
#define NV_PFIFO_CACHE1_DMA_SUBROUTINE 0x0000324c
#define NV_PGRAPH_COLORCLEARVALUE 0x0040186c
#define NV_IGRAPH_TC_TPA_INDEX_SELECT 0x00400750
#define NV_IGRAPH_TC_TPA_INDEX_DATA 0x00400754
#define NV_IGRAPH_TC_TPA_DXTDITH_INDEX_ADDRESS 0x00e00050
#define NV_IGRAPH_TC_DXP_DXTDITH_INDEX_ADDRESS 0x00df0008

extern "C" __declspec(dllimport) BYTE WINAPI KeInsertQueueDpc(void *Dpc, void *SystemArgument1, void *SystemArgument2);
extern "C" void * __cdecl memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memcpy)
extern "C" ULONG __cdecl DbgPrint(const char *Format, ...);
extern "C" __declspec(dllimport) LONG WINAPI KeSetEvent(void *Event, LONG Increment, BYTE Wait);

inline void REG_WR32(VOID *Ptr, ULONG Addr, ULONG Val)
{
    *((volatile DWORD*)((BYTE*)(Ptr) + (Addr))) = Val;
}
inline BYTE REG_RD08(VOID *Ptr, ULONG Addr)
{
    return *((volatile BYTE*)((BYTE*)(Ptr) + (Addr)));
}
inline void REG_WR08(VOID *Ptr, ULONG Addr, BYTE Val)
{
    *((volatile BYTE*)((BYTE*)(Ptr) + (Addr))) = Val;
}

namespace D3D {

void FlushWCCache();

// Address: 0x0019E334
DWORD g_VideoOffset;

// Address: 0x00193C20
// Status: matching
BOOL
CMiniport::IsFlipPending()
{
    DWORD flipIndex = m_VBlankFlipCount & (MAX_QUEUED_FLIPS - 1);

    return m_VBlankFlips[flipIndex].Pending;
}

// Address: 0x00193C40
// Status: matching
ULONG
CMiniport::GetTime()
{
    __asm rdtsc
}

// Address: 0x00193C50
// Status: matching
BYTE WINAPI
CMiniport::Isr(
    void *InterruptObject,
    void *ServiceContext
    )
{
    CMiniport *miniport = (CMiniport *) ServiceContext;
    BYTE *regbase = (BYTE *)(miniport->m_RegisterBase);
    ULONG intr = 0;
    BOOL is1080i;

    if (miniport->m_InterruptsEnabled && REG_RD32(regbase, NV_PMC_INTR_EN_0))
    {
        is1080i = (miniport->m_DisplayMode & AV_MODE_OUT_MASK) == AV_MODE_OUT_HDTV
                   && (miniport->m_CurrentAvInfo & AV_FLAGS_INTERLACED);

        if (is1080i)
        {
            intr = REG_RD32(regbase, NV_PMC_INTR_0);

            if (intr & NV_PMC_INTR_0_PCRTC_PENDING)
            {
                BOOL expectFlip
                    = (miniport->m_VBlankCount + 1 - miniport->m_VBlankCountAtLastFlip)
                            >= miniport->m_VBlanksBetweenFlips;

                DWORD flipIndex = miniport->m_VBlankFlipCount & (MAX_QUEUED_FLIPS - 1);

                BOOL doFlip
                    = expectFlip && miniport->m_VBlankFlips[flipIndex].Pending;

                if (doFlip)
                {
                    g_VideoOffset = miniport->m_VBlankFlips[flipIndex].Offset;
                }

                miniport->DacProgramVideoStart(g_VideoOffset);
            }
        }

        // Disable the interrupts and defer to the DPC.

        REG_WR32(regbase, NV_PMC_INTR_EN_0, 0);

        KeInsertQueueDpc(&miniport->m_Dpc, NULL, NULL);

        return TRUE;
    }

    return FALSE;
}

// Address: 0x00193D10
// Status: matching
void
CMiniport::VBlankFlip(
    ULONG Offset,
    ULONG FlipTime
    )
{
    BYTE *regbase = (BYTE *)m_RegisterBase;

    DacProgramVideoStart(Offset);

    ULONG RampNo = (m_VBlankFlipCount & 1);

    if (m_GammaUpdated[RampNo] == TRUE)
    {
        DacProgramGammaRamp(&(m_GammaRamp[RampNo]));
        m_GammaUpdated[RampNo] = FALSE;
    }

    REG_WR32(regbase, NV_PGRAPH_INCREMENT,
             REG_RD32(regbase, NV_PGRAPH_INCREMENT) | NV_PGRAPH_INCREMENT_READ_3D_TRIGGER);

    m_VBlankFlipCount++;
    m_VBlankCountAtLastFlip = m_VBlankCount;
    m_TimeOfLastFlip = FlipTime;
}

// Address: 0x00193D90
// Status: matching
ULONG
CMiniport::VBlank()
{
    BYTE *regbase = (BYTE *)m_RegisterBase;
    ULONG intr;

    DWORD currentTime = GetTime();

    if (m_TimeOfLastVBlank != 0)
    {
        m_TimeBetweenVBlanks = currentTime - m_TimeOfLastVBlank;
    }

    m_TimeOfLastVBlank = currentTime;

    BYTE crtcIndex = REG_RD08(regbase, NV_PRMCIO_CRX__COLOR);

    m_VBlankCount++;

    BOOL expectFlip
        = (m_VBlankCount - m_VBlankCountAtLastFlip) >= m_VBlanksBetweenFlips;

    DWORD flipIndex = m_VBlankFlipCount & (MAX_QUEUED_FLIPS - 1);

    BOOL doFlip
        = expectFlip && m_VBlankFlips[flipIndex].Pending;

    if (doFlip)
    {
        VBlankFlip(m_VBlankFlips[flipIndex].Offset, currentTime);

        m_VBlankFlips[flipIndex].Pending = FALSE;
    }

    do
    {
        REG_WR32(regbase, NV_PCRTC_INTR_0, NV_PCRTC_INTR_0_VBLANK_RESET);

        intr = REG_RD32(regbase, NV_PMC_INTR_0);

    } while (intr & NV_PMC_INTR_0_PCRTC_PENDING);

    KeSetEvent(&m_VerticalBlankEvent, 1, FALSE);

    if (m_pVerticalBlankCallback)
    {
        D3DVBLANKDATA data;

        data.VBlank = m_VBlankCount;
        data.Swap = m_VBlankFlipCount;
        data.Flags = 0;

        if (doFlip)
            data.Flags = D3DVBLANK_SWAPDONE;
        else if ((expectFlip) && (m_VBlanksBetweenFlips != 0))
            data.Flags = D3DVBLANK_SWAPMISSED;

        m_pVerticalBlankCallback((D3DVBLANKDATA *)&data);
    }

    REG_WR08(regbase, NV_PRMCIO_CRX__COLOR, crtcIndex);

    return 0;
}

// Address: 0x00193EF0
// Status: matching
// Applies the user fix-up stream and patches the return jump of a run push
// buffer.  The 4134 build has no validity checks on the stream.
void
CMiniport::FixupPushBuffer(
    PUSHBUFFERFIXUPINFO *pPushBufferFixupInfo, // WARNING: This is write-combined!
    ULONG Method
    )
{
    DWORD Size;
    DWORD *pFixupData = pPushBufferFixupInfo->pFixupData;
    BYTE *pPushBuffer = pPushBufferFixupInfo->pStart;

    if (pFixupData != NULL)
    {
        while ((Size = *pFixupData) != 0xffffffff)
        {
            DWORD Offset = *(pFixupData + 1);

            pFixupData += 2;
            memcpy(pPushBuffer + Offset, pFixupData, Size);
            pFixupData = (DWORD *)((BYTE *)pFixupData + Size);
        }
    }

    DWORD ReturnOffset = pPushBufferFixupInfo->ReturnOffset;
    DWORD ReturnAddress = pPushBufferFixupInfo->ReturnAddress & 0x0fffffff;

    *((DWORD *)(pPushBuffer + ReturnOffset)) = ReturnAddress + 1;

    if (Method == NVX_PUSH_BUFFER_RUN)
    {
        REG_WR32(m_RegisterBase, NV_PFIFO_CACHE1_DMA_SUBROUTINE, ReturnAddress);

        m_PusherGetRunTotal += ReturnOffset;
    }
}

// Address: 0x00193F70
// Status: matching
// Decodes the software methods the push buffer sends through NV097_NO_OPERATION.
void
CMiniport::SoftwareMethod(
    ULONG Method,
    ULONG Data
    )
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;
    ULONG RampNo;

    switch (Method)
    {
    case NVX_FLIP_IMMEDIATE:
        {
            DacProgramVideoStart(Data);

            RampNo = (m_VBlankFlipCount & 1);
            if (m_GammaUpdated[RampNo] == TRUE)
            {
                DacProgramGammaRamp(&(m_GammaRamp[RampNo]));
                m_GammaUpdated[RampNo] = FALSE;
            }

            m_VBlankFlipCount++;
            m_FlipCount++;

            if (m_pSwapCallback)
            {
                D3DSWAPDATA data;

                memset(&data, 0, sizeof(data));
                data.Swap = m_FlipCount;

                m_pSwapCallback(&data);
            }
        }
        break;

    case NVX_FLIP_SYNCHRONIZED:
        {
            DWORD flipVBlank;
            DWORD timeOfNextFlip;

            DWORD flipIndex = m_FlipCount & (MAX_QUEUED_FLIPS - 1);

            m_FlipCount++;

            INT missedVBlanks = (m_VBlankCount + 1 - m_VBlankCountAtLastFlip) - m_VBlanksBetweenFlips;
            if (missedVBlanks > 0)
            {
                flipVBlank = m_VBlankCount + 1;
                timeOfNextFlip = m_TimeOfLastVBlank + m_TimeBetweenVBlanks;
            }
            else
            {
                DWORD flipQueueLength = m_FlipCount - m_VBlankFlipCount;

                flipVBlank = m_VBlankCountAtLastFlip + flipQueueLength * m_VBlanksBetweenFlips;
                timeOfNextFlip = m_TimeOfLastFlip + m_TimeBetweenVBlanks * flipQueueLength * m_VBlanksBetweenFlips;
                missedVBlanks = 0;
            }

            INT timeUntilFlipVBlank = timeOfNextFlip - GetTime();

            if (timeUntilFlipVBlank < 0)
                timeUntilFlipVBlank = 1;

            if (m_TimeBetweenVBlanks == 0)
                timeUntilFlipVBlank = 0;

            if ((missedVBlanks > 0) && (m_OrImmediate))
            {
                VBlankFlip(Data, m_TimeOfLastVBlank);

                flipVBlank--;
                timeUntilFlipVBlank = 0;
            }
            else
            {
                m_VBlankFlips[flipIndex].Pending = TRUE;
                m_VBlankFlips[flipIndex].Offset = Data;
            }

            if (m_pSwapCallback)
            {
                D3DSWAPDATA data;

                data.Swap = m_FlipCount;
                data.MissedVBlanks = missedVBlanks;
                data.SwapVBlank = flipVBlank;
                data.TimeUntilSwapVBlank = timeUntilFlipVBlank;
                data.TimeBetweenSwapVBlanks = m_TimeBetweenVBlanks * m_VBlanksBetweenFlips;

                m_pSwapCallback(&data);
            }
        }
        break;

    case NVX_PUSH_BUFFER_RUN:
    case NVX_PUSH_BUFFER_FIXUP:
        {
            FixupPushBuffer((PUSHBUFFERFIXUPINFO *)Data, Method);

            FlushWCCache();
        }
        break;

    case NVX_FENCE:
        KeSetEvent(&m_BusyBlockEvent, 1, FALSE);
        break;

    case NVX_WRITE_CALLBACK:
    case NVX_READ_CALLBACK:
        {
            D3DCALLBACK pCallback = (D3DCALLBACK)Data;

            DWORD Context = REG_RD32(RegisterBase, NV_PGRAPH_COLORCLEARVALUE);

            pCallback(Context);
        }
        break;

    case NVX_DXT1_NOISE_ENABLE:
        REG_WR32(RegisterBase, NV_IGRAPH_TC_TPA_INDEX_SELECT, NV_IGRAPH_TC_TPA_DXTDITH_INDEX_ADDRESS);
        REG_WR32(RegisterBase, NV_IGRAPH_TC_TPA_INDEX_DATA, Data);
        REG_WR32(RegisterBase, NV_IGRAPH_TC_TPA_INDEX_SELECT, NV_IGRAPH_TC_DXP_DXTDITH_INDEX_ADDRESS);
        REG_WR32(RegisterBase, NV_IGRAPH_TC_TPA_INDEX_DATA, Data);
        break;

    case NVX_WRITE_REGISTER_VALUE:
        {
            DWORD WriteRegisterOffset = Data;
            DWORD Value = REG_RD32(RegisterBase, NV_PGRAPH_COLORCLEARVALUE);

            REG_WR32(RegisterBase, WriteRegisterOffset, Value);
        }
        break;

    default:
        __assume(0);
    }
}

// Address: 0x001941E0
// Status: matching
// Shutdown notification: stops the chip's interrupts, then shuts the
// engines down.  The registration is a member of the miniport.
void WINAPI
CMiniport::ShutdownNotification(
    HAL_SHUTDOWN_REGISTRATION *Registration
    )
{
    CMiniport *miniport = (CMiniport *)((BYTE *)Registration - offsetof(CMiniport, m_ShutdownRegistration));

    REG_WR32(miniport->m_RegisterBase, NV_PMC_INTR_EN_0, 0);

    miniport->ShutdownEngines();
}

// Address: 0x00194210
// Status: matching
// The 4134 build keeps the hardware-error DbgPrint and breakpoint but none of
// the checked-build reporting.  Methods other than the software-method
// escape are fatal.
ULONG
CMiniport::ServiceGrInterrupt()
{
    BYTE *regbase = (BYTE *)m_RegisterBase;
    ULONG intr;

    // Disable FIFO from writing to the graphics engine.
    REG_WR32(regbase, NV_PGRAPH_FIFO, 0);
    intr = REG_RD32(regbase, NV_PGRAPH_INTR);

    ULONG Offset = REG_RD32(regbase, NV_PGRAPH_TRAPPED_ADDR);
    ULONG NotifySource = REG_RD32(regbase, NV_PGRAPH_NSOURCE);

    Offset &= 0x1ffc;

    if (intr & NV_PGRAPH_INTR_CONTEXT_SWITCH)
    {
        ULONG ChID = (Offset >> 20) & 0x1f;

        REG_WR32(regbase, NV_PGRAPH_INTR, NV_PGRAPH_INTR_CONTEXT_SWITCH);

        // GrDone: wait for the graphics engine to be idle.
        while (REG_RD32(m_RegisterBase, NV_PGRAPH_STATUS))
            ;

        HalGrLoadChannelContext(ChID);

        intr = REG_RD32(regbase, NV_PGRAPH_INTR);
        if (intr == 0)
            goto done;
    }

    REG_WR32(regbase, NV_PGRAPH_INTR, intr);

    if (NotifySource &&
        (intr & (NV_PGRAPH_INTR_NOTIFY | NV_PGRAPH_INTR_ERROR)))
    {
        ULONG Data = REG_RD32(regbase, NV_PGRAPH_TRAPPED_DATA_LOW);

        if (NotifySource & NV_PGRAPH_NSOURCE_ILLEGAL_MTHD)
        {
            // Illegal methods are ignored.
        }
        else if (Offset == NV097_NO_OPERATION)
        {
            ULONG MethodData = REG_RD32(regbase, NV_PGRAPH_ZSTENCILCLEARVALUE);

            SoftwareMethod(Data, MethodData);
        }
        else
        {
            ULONG Class = REG_RD32(regbase, NV_PGRAPH_CTX_SWITCH1) & 0xff;
            ULONG ChID = (Offset >> 20) & 0x1f;

            DbgPrint("MP: GRAPHICS HARDWARE ERROR\n"
                     "MP: Source: %08x\n"
                     "MP:   ChID: %d\n"
                     "MP:  Class: %x\n"
                     "MP: Method: %08x\n"
                     "MP:   Data: %08x\n"
                     "MP:    Get: %08x\n",
                     NotifySource, ChID, Class, Offset, Data,
                     0x80000000 | *((DWORD *)0xfd003244));

            _asm int 3;
        }
    }

done:
    REG_WR32(regbase, NV_PGRAPH_FIFO, 1);
    return REG_RD32(regbase, NV_PGRAPH_INTR);
}

// Address: 0x00194300
// Status: matching
ULONG
CMiniport::ServiceFifoInterrupt()
{
    BYTE *regbase = (BYTE *)m_RegisterBase;

    ULONG intr = REG_RD32(regbase, NV_PFIFO_INTR_0);

    if (intr & NV_PFIFO_INTR_0_SEMAPHORE)
        REG_WR32(regbase, NV_PFIFO_INTR_0, NV_PFIFO_INTR_0_SEMAPHORE);
    if (intr & NV_PFIFO_INTR_0_ACQUIRE_TIMEOUT)
        REG_WR32(regbase, NV_PFIFO_INTR_0, NV_PFIFO_INTR_0_ACQUIRE_TIMEOUT);

    intr = REG_RD32(regbase, NV_PFIFO_INTR_0);

    if (intr & NV_PFIFO_INTR_0_CACHE_ERROR)
    {
        ULONG Reason = REG_RD32(regbase, NV_PFIFO_CACHE1_PULL0);

        REG_WR32(regbase, NV_PFIFO_CACHES, 0);
        REG_WR32(regbase, NV_PFIFO_CACHE1_PULL0, 0);

        REG_WR32(regbase, NV_PFIFO_INTR_0, NV_PFIFO_INTR_0_CACHE_ERROR);

        UINT i = 0xFFFF;
        while (i && (Reason & NV_PFIFO_CACHE1_PULL0_HASH_STATE_BUSY))
        {
            i--;
            Reason = REG_RD32(regbase, NV_PFIFO_CACHE1_PULL0);
        }

        REG_WR32(regbase, NV_PFIFO_CACHE1_HASH, 0);

        REG_WR32(regbase, NV_PFIFO_CACHE1_PULL0, 1);
        REG_WR32(regbase, NV_PFIFO_CACHES, 1);
    }

    if (intr & NV_PFIFO_INTR_0_DMA_PUSHER)
    {
        DbgPrint("MP: GRAPHICS PARSE ERROR\n");
        DbgPrint("MP: Get: %x\n", 0x80000000 | *((DWORD *)0xfd003244));

        _asm int 3;

        REG_WR32(regbase, NV_PFIFO_INTR_0, NV_PFIFO_INTR_0_DMA_PUSHER);
        REG_WR32(regbase, NV_PFIFO_CACHE1_DMA_STATE, 0);

        if (REG_RD32(regbase, NV_PFIFO_CACHE1_DMA_PUT)
                != REG_RD32(regbase, NV_PFIFO_CACHE1_DMA_GET))
        {
            ULONG getptr = REG_RD32(regbase, NV_PFIFO_CACHE1_DMA_GET);
            REG_WR32(regbase, NV_PFIFO_CACHE1_DMA_GET, getptr + 4);
        }
    }

    if (REG_RD32(regbase, NV_PFIFO_CACHE1_DMA_PUSH) & NV_PFIFO_CACHE1_DMA_PUSH_STATUS_SUSPENDED)
    {
        while (!(REG_RD32(regbase, NV_PFIFO_CACHE1_STATUS) & NV_PFIFO_CACHE1_STATUS_LOW_MARK_EMPTY))
        {
            if (REG_RD32(regbase, NV_PFIFO_INTR_0))
                break;

            if (REG_RD32(regbase, NV_PGRAPH_INTR))
                ServiceGrInterrupt();

            if (REG_RD32(regbase, NV_PMC_INTR_0) & NV_PMC_INTR_0_PCRTC_PENDING)
                VBlank();
        }

        if (REG_RD32(regbase, NV_PFIFO_CACHE1_STATUS) & NV_PFIFO_CACHE1_STATUS_LOW_MARK_EMPTY)
        {
            while (REG_RD32(regbase, NV_PFIFO_CACHES) & NV_PFIFO_CACHES_DMA_SUSPEND_BUSY)
                ;

            REG_WR32(regbase, NV_PFIFO_CACHE1_DMA_PUSH,
                     REG_RD32(regbase, NV_PFIFO_CACHE1_DMA_PUSH) & ~NV_PFIFO_CACHE1_DMA_PUSH_STATUS_SUSPENDED);
        }
    }

    if (REG_RD32(regbase, NV_PFIFO_INTR_0) == 0)
    {
        REG_WR32(regbase, NV_PFIFO_CACHE1_PULL0, 1);
        REG_WR32(regbase, NV_PFIFO_CACHES, 1);
    }

    intr = REG_RD32(regbase, NV_PFIFO_INTR_0);
    intr |= REG_RD32(regbase, NV_PFIFO_DEBUG_0) & 1;
    return intr;
}

// Address: 0x00194480
// Status: matching
void WINAPI
CMiniport::Dpc(
    void *Dpc,
    void *DpcContext,
    void *Arg1,
    void *Arg2
    )
{
    CMiniport *miniport = (CMiniport *)DpcContext;
    BYTE *regbase = (BYTE *)(miniport->m_RegisterBase);
    ULONG pending;

    do
    {
        ULONG intr = REG_RD32(regbase, NV_PMC_INTR_0);

        pending = 0;

        if (intr & NV_PMC_INTR_0_PGRAPH_PENDING)
            pending = miniport->ServiceGrInterrupt();

        if (intr & ~NV_PMC_INTR_0_PGRAPH_PENDING)
        {
            if (intr & NV_PMC_INTR_0_PTIMER_PENDING)
            {
                REG_WR32(regbase, NV_PTIMER_INTR_0, 1);
                pending |= REG_RD32(regbase, NV_PTIMER_INTR_0);
            }

            if (intr & NV_PMC_INTR_0_PCRTC_PENDING)
                pending |= miniport->VBlank();

            if (intr & NV_PMC_INTR_0_PFIFO_PENDING)
                pending |= miniport->ServiceFifoInterrupt();

            if (intr & NV_PMC_INTR_0_PVIDEO_PENDING)
            {
                BYTE *reg = (BYTE *)miniport->m_RegisterBase;

                if (REG_RD32(reg, NV_PVIDEO_INTR) & 1)
                    REG_WR32(reg, NV_PVIDEO_INTR, 1);
            }
        }
    } while (pending);

    REG_WR32(regbase, NV_PMC_INTR_EN_0, miniport->m_ChipIntrEn0);
}

} // namespace D3D
