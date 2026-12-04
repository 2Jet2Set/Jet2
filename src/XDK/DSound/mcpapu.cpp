// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound MCPX APU object with its
   header helpers (CIrql and the list macros), checked against
   the 4134 XBE. Only the small functions recovered so far are defined; the
   rest of CMcpxAPU is declared where these need it. */
#include "fold_mcpapu.h"
#include "segments.h"
#include "mcpx.h"

// Kernel imports (the XBE calls them through its import thunks).
extern "C" __declspec(dllimport) UCHAR __fastcall KfRaiseIrql(UCHAR NewIrql);
extern "C" __declspec(dllimport) void __fastcall KfLowerIrql(UCHAR NewIrql);

// Hardware registers of the MCPX APU voice processor.
// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define MCPX_REG(offset) (*(volatile DWORD *)(0xFE800000 + (offset)))
#define MCPX_VP_PIOFREE 0x20010
#define MCPX_VP_HRTF_HEADROOM 0x20280
#define MCPX_VP_SUBMIX_HEADROOM 0x20200

// Kernel imports used by the APU object.
extern "C" __declspec(dllimport) void __stdcall KeQuerySystemTime(REFERENCE_TIME *CurrentTime);
extern "C" __declspec(dllimport) BYTE __stdcall KeSetTimer(KTIMER *Timer, __int64 DueTime, KDPC *Dpc);
extern "C" __declspec(dllimport) BYTE __stdcall KeCancelTimer(KTIMER *Timer);
extern "C" __declspec(dllimport) BYTE __stdcall KeRemoveQueueDpc(KDPC *Dpc);
extern "C" __declspec(dllimport) void __stdcall KeStallExecutionProcessor(DWORD MicroSeconds);
extern "C" __declspec(dllimport) BYTE __stdcall KeSynchronizeExecution(KINTERRUPT *Interrupt, BYTE (__stdcall *SynchronizeRoutine)(PVOID SynchronizeContext), PVOID SynchronizeContext);
extern "C" __declspec(dllimport) void __stdcall KeDisconnectInterrupt(KINTERRUPT *Interrupt);
extern "C" __declspec(dllimport) void __stdcall HalRegisterShutdownNotification(HAL_SHUTDOWN_REGISTRATION *Registration, BYTE Register);

#define MCPX_REG_READ(reg, value) \
    { *(value) = MCPX_REGISTER(reg); }
#define MCPX_REG_WRITE(reg, value) \
    { MCPX_REGISTER(reg) = (DWORD)(value); }
#define INTERLOCKED_EXCHANGE(target, value) InterlockedExchange((volatile LONG *)&(target), (LONG)(value))

#define MCPX_MEM_MAGICWRITE 2
#define NV_PAPU_ISTS 0x1000
#define NV_PAPU_FECTL 0x1100
#define NV_PAPU_FEMEMADDR 0x1324
#define NV_PAPU_FEMEMDATA 0x1334
#define NV_PAPU_FEDECMETH 0x1300
#define NV_PAPU_FEDECPARAM 0x1304
#define NV_PAPU_FECTL_TRAPREASON_REQUESTED 0xF
extern "C" __declspec(dllimport) void __stdcall KeInitializeTimerEx(KTIMER *Timer, int Type);
extern "C" __declspec(dllimport) DWORD __stdcall HalGetInterruptVector(DWORD BusInterruptLevel, BYTE *Irql);
extern "C" __declspec(dllimport) BYTE __stdcall KeConnectInterrupt(KINTERRUPT *Interrupt);
extern "C" __declspec(dllimport) void __stdcall KeInitializeDpc(KDPC *Dpc, void (__stdcall *DeferredRoutine)(KDPC *, LPVOID, LPVOID, LPVOID), LPVOID DeferredContext);
extern "C" __declspec(dllimport) void __stdcall KeInitializeInterrupt(KINTERRUPT *Interrupt, BOOLEAN_ (__stdcall *ServiceRoutine)(void *, LPVOID), LPVOID ServiceContext, DWORD Vector, BYTE Irql, int InterruptMode, BYTE ShareVector);
extern int g_fDirectSoundInFinalRelease;

#define XPCICFG_APU_IRQ 5
#define LevelSensitive_ 0
#define NV_PAPU_ISTS_ 0x00001000
#define DpcObject_ 19
#define MCPX_HW_MAX_2D_VOICES_ 192
#define DSSPEAKER_IS_SURROUND_(c) (((c) & 0xFFFF) == 2 || (((c) & 0x80010000) == 0x10000))


// ntos.h reads the current IRQL from the PCR (fs:[24h]).
__inline UCHAR KeGetCurrentIrql(void)
{
    __asm movzx eax, byte ptr fs:[24h]
}

// Moves an entry from wherever it is to the tail of another list.
// Address: 0x001A1B52
// Status: matching
PLIST_ENTRY __stdcall MoveEntryTailList(PLIST_ENTRY ListHead, PLIST_ENTRY Entry)
{
    Entry->Flink->Blink = Entry->Blink;
    Entry->Blink->Flink = Entry->Flink;

    Entry->Flink = ListHead;
    Entry->Blink = ListHead->Blink;

    Entry->Flink->Blink = Entry;
    Entry->Blink->Flink = Entry;

    return Entry;
}

using namespace DirectSound;

// Address: 0x001A1B7C
// Status: matching
void CIrql::Raise(void)
{
    if(m_fRaised = (KeGetCurrentIrql() < DISPATCH_LEVEL))
    {
        m_irql = KfRaiseIrql(DISPATCH_LEVEL);
    }
}

// Address: 0x001A1BAF
// Status: matching
void CIrql::Lower(void)
{
    if(m_fRaised)
    {
        KfLowerIrql(m_irql);
        m_fRaised = FALSE;
    }
}

#include "autoirql.inl"

// Programs the global and encode processors and gives them time to start.
// Address: 0x001A1BC6
// Status: matching
void CMcpxCore::SetupDSPs(void)
{
    SetupGlobalProcessor();
    SetupEncodeProcessor();
    KeStallExecutionProcessor(10 * 1000);
}

// Address: 0x001A1BE2
// Status: matching
CMcpxAPU::CMcpxAPU(CDirectSoundSettings *pSettings)
    : CMcpxCore(pSettings),
      CHrtfListener(pSettings->m_3dParams.HrtfParams),
      CI3dl2Listener(pSettings->m_3dParams.I3dl2Params)
{
    DWORD i;

    for(i = 0; i < NUMELMS(m_alstActiveVoices); i++)
    {
        InitializeListHead(&m_alstActiveVoices[i]);
    }

    InitializeListHead(&m_lstPendingInactiveVoices);
    InitializeListHead(&m_lstDeferredCommandsHigh);
    InitializeListHead(&m_lstDeferredCommandsLow);

    m_wFree2dVoices = MCPX_HW_MAX_2D_VOICES_;
    m_wFree3dVoices = MCPX_HW_MAX_3D_VOICES;
}

// Address: 0x001A2329
// Status: matching
CMcpxAPU::~CMcpxAPU(void)
{
    Terminate();

    if(m_Interrupt.ServiceRoutine)
    {
        KeDisconnectInterrupt(&m_Interrupt);
        m_Interrupt.ServiceRoutine = NULL;
    }

    KeCancelTimer(&m_tmrDeferredCommandsHigh);

    if(DpcObject_ == m_dpcInterrupt.Type)
    {
        KeRemoveQueueDpc(&m_dpcInterrupt);
        m_dpcInterrupt.Type = ~m_dpcInterrupt.Type;
    }

    if(DpcObject_ == m_dpcDeferredCommandsHigh.Type)
    {
        KeRemoveQueueDpc(&m_dpcDeferredCommandsHigh);
        m_dpcDeferredCommandsHigh.Type = ~m_dpcInterrupt.Type;
    }

    if(m_HalShutdownData.NotificationRoutine)
    {
        HalRegisterShutdownNotification(&m_HalShutdownData, FALSE);
        m_HalShutdownData.NotificationRoutine = NULL;
    }
}

// Initializes the core, the buffer heap, the DPCs, the interrupt, the shutdown
// notification and the headroom settings.
// Address: 0x001A268D
// Status: matching
HRESULT CMcpxAPU::Initialize(void)
{
    ULONG ulInterruptVector;
    BYTE irql;
    HRESULT hr;
    DWORD i;

    hr = CMcpxCore::Initialize();

    if(SUCCEEDED(hr))
    {
        hr = m_SgeHeap.Initialize(MCPX_HW_MAX_BUFFER_PRDS - 1);
    }

    if(SUCCEEDED(hr))
    {
        KeInitializeDpc(&m_dpcInterrupt, ApuInterruptDpcRoutine, this);
        KeInitializeTimerEx(&m_tmrDeferredCommandsHigh, 0);
        KeInitializeDpc(&m_dpcDeferredCommandsHigh, DeferredCommandDpcRoutine, this);
    }

    if(SUCCEEDED(hr))
    {
        ulInterruptVector = HalGetInterruptVector(XPCICFG_APU_IRQ, &irql);

        KeInitializeInterrupt(&m_Interrupt, ApuInterruptServiceRoutine, this, ulInterruptVector, irql, LevelSensitive_, TRUE);

        if(!KeConnectInterrupt(&m_Interrupt))
        {
            hr = DSERR_GENERIC;
        }
    }

    if(SUCCEEDED(hr))
    {
        MCPX_REG_WRITE(NV_PAPU_ISTS_, ~0UL);
    }

    if(SUCCEEDED(hr))
    {
        SetInterruptState(TRUE);
    }

    if(SUCCEEDED(hr))
    {
        m_HalShutdownData.NotificationRoutine = ApuShutdownNotifier;
        HalRegisterShutdownNotification(&m_HalShutdownData, TRUE);
    }

    if(SUCCEEDED(hr))
    {
        hr = SetHrtfHeadroom(0);
    }

    for(i = 0; (i < 32) && SUCCEEDED(hr); i++)
    {
        hr = SetMixBinHeadroom(i);
    }

    if(SUCCEEDED(hr))
    {
        // Whether the output is surround (or Dolby Digital) encoded.
        m_fSurround = DSSPEAKER_IS_SURROUND_(m_pSettings->m_dwSpeakerConfig);
    }

    return hr;
}

// Voices were deactivated and the processor is idle: shuts the APU down.
// Address: 0x001A1C8A
// Status: matching
void CMcpxAPU::Terminate(void)
{
    PLIST_ENTRY pleEntry;
    DWORD i;
    AutoIrql();

    m_dwVoiceMapLock += 1;

    for(i = 0; i < 3; i++)
    {
        for(pleEntry = m_alstActiveVoices[i].Flink; pleEntry != &m_alstActiveVoices[i]; pleEntry = pleEntry->Flink)
        {
            CONTAINING_RECORD(pleEntry, CMcpxVoiceClient, m_leActiveVoice)->DeactivateVoice(FALSE);
        }
    }

    m_dwVoiceMapLock -= 1;

    CMcpxCore::Reset();
}

// Takes the hardware voices of a voice client from the 2D and 3D pools.
// The free counts are WORDs and a 2D buffer takes as many
// voices as the 2D pool has left before the remainder comes from the 3D pool.
// Address: 0x001A1CED
// Status: matching
HRESULT CMcpxAPU::AllocateVoices(CMcpxVoiceClient *pVoice)
{
    WORD nVoice;
    BYTE bVoiceIndex = 0;
    BYTE bVoiceCount;
    BYTE b2dCount;
    BYTE b3dCount;
    HRESULT hr;
    AutoIrql();

    // Block the idle handler in order to lock the voice map.
    m_dwVoiceMapLock += 1;

    bVoiceCount = pVoice->m_bVoiceCount;

    if(pVoice->m_pSettings->m_dwFlags & DSBCAPS_CTRL3D)
    {
        b2dCount = 0;
    }
    else if(m_wFree2dVoices >= (WORD)bVoiceCount)
    {
        b2dCount = bVoiceCount;
    }
    else
    {
        b2dCount = (BYTE)m_wFree2dVoices;
    }

    b3dCount = bVoiceCount - b2dCount;

    if(m_wFree3dVoices >= (WORD)b3dCount)
    {
        m_wFree2dVoices -= (WORD)b2dCount;
        m_wFree3dVoices -= (WORD)b3dCount;

        while(b2dCount)
        {
            for(nVoice = 0x40; nVoice < 0x100; nVoice++)
            {
                if(!m_apVoiceMap[nVoice])
                {
                    pVoice->m_ahVoices[bVoiceIndex++] = nVoice;
                    m_apVoiceMap[nVoice] = pVoice;
                    break;
                }
            }

            b2dCount--;
        }

        while(b3dCount)
        {
            for(nVoice = 0; nVoice < 0x40; nVoice++)
            {
                if(!m_apVoiceMap[nVoice])
                {
                    pVoice->m_ahVoices[bVoiceIndex++] = nVoice;
                    m_apVoiceMap[nVoice] = pVoice;
                    break;
                }
            }

            b3dCount--;
        }

        hr = DS_OK;
    }
    else
    {
        hr = DSERR_INVALIDCALL;
    }

    // Unlock the voice map.
    m_dwVoiceMapLock -= 1;

    return hr;
}

// Returns the hardware voices of a voice client to their pools.
// Address: 0x001A1E01
// Status: matching
void CMcpxAPU::FreeVoices(CMcpxVoiceClient *pVoice)
{
    DWORD dwVoiceIndex;
    WORD i;
    AutoIrql();

    m_dwVoiceMapLock += 1;

    for(i = 0; i < pVoice->m_bVoiceCount; i++)
    {
        dwVoiceIndex = (DWORD)pVoice->m_ahVoices[i];
        pVoice->m_ahVoices[i] = MCPX_VOICE_HANDLE_INVALID;

        m_apVoiceMap[dwVoiceIndex] = NULL;

        if(dwVoiceIndex < 0x40)
        {
            m_wFree3dVoices++;
        }
        else
        {
            m_wFree2dVoices++;
        }
    }

    m_dwVoiceMapLock -= 1;
}

// Atomically exchanges a value (ntos.h InterlockedExchange).
__inline LONG InterlockedExchange(volatile LONG *Target, LONG Value)
{
    __asm
    {
        mov edx, Value
        mov ecx, Target
        mov eax, [ecx]
    retry:
        cmpxchg [ecx], edx
        jne retry
    }
}

DWORD CMcpxAPU::m_dwDeltaPanicCount = 0;
KINTERRUPT CMcpxAPU::m_Interrupt;

// Address: 0x001A2638
// Status: matching
BOOL CMcpxAPU::ServiceApuInterrupt(void)
{
    R_INTR rInterruptStatus;
    BOOL fServiced;

    MCPX_REG_READ(NV_PAPU_ISTS, &rInterruptStatus.uValue);

    if(fServiced = (rInterruptStatus.uValue & 1))
    {
        MCPX_REG_WRITE(NV_PAPU_ISTS, rInterruptStatus.uValue);

        m_arInterruptStatus[0].uValue |= rInterruptStatus.uValue;

        if(rInterruptStatus.FETrap)
        {
            HandleFETrap();
        }

        if(rInterruptStatus.DeltaPanic || rInterruptStatus.FEVoice)
        {
            KeInsertQueueDpc(&m_dpcInterrupt, NULL, NULL);
        }

        MCPX_REG_READ(NV_PAPU_ISTS, &rInterruptStatus.uValue);
    }

    return fServiced;
}

// Address: 0x001A2681
// Status: matching
BOOLEAN_ __stdcall CMcpxAPU::ApuInterruptServiceRoutine(void *pInterrupt, LPVOID pvContext)
{
    return (BOOLEAN_)((CMcpxAPU *)pvContext)->ServiceApuInterrupt();
}

// Writes a changing value through the front end and waits for it to arrive in
// memory, which proves that the voice processor has caught up.
// Address: 0x001A1E74
// Status: matching
void CMcpxAPU::WaitForMagicWrite(void)
{
    static DWORD dwMagicWriteValue = 0;
    DWORD dwTimeout = 100;
    volatile DWORD *pdwMagicWrite;

    dwMagicWriteValue++;

    pdwMagicWrite = (volatile DWORD *)m_ctxMemory[MCPX_MEM_MAGICWRITE].VirtualAddress;
    *pdwMagicWrite = ~dwMagicWriteValue;

    SetPrivLockState(TRUE);

    MCPX_REG_WRITE(NV_PAPU_FEMEMADDR, m_ctxMemory[MCPX_MEM_MAGICWRITE].PhysicalAddress);
    MCPX_REG_WRITE(NV_PAPU_FEMEMDATA, dwMagicWriteValue);

    SetPrivLockState(FALSE);

    while(*pdwMagicWrite != dwMagicWriteValue)
    {
        if(!dwTimeout--)
        {
            break;
        }

        KeStallExecutionProcessor(1);
    }
}

// Address: 0x001A23CD
// Status: matching
void CMcpxAPU::ServiceApuInterruptDpc(void)
{
    while(TRUE)
    {
        KeSynchronizeExecution(&m_Interrupt, (BYTE (__stdcall *)(PVOID))GetInterruptStatusCallback, this);

        if(!m_arInterruptStatus[1].General)
        {
            break;
        }

        if(m_arInterruptStatus[1].DeltaPanic)
        {
            HandleDeltaPanic();
        }

        if(m_arInterruptStatus[1].FEVoice)
        {
            ServiceVoiceInterrupt();
        }

        m_arInterruptStatus[1].uValue = 0;
    }
}

// Services every active voice, then the voices that went idle. 4134 takes the
// idle handler lock once for the whole pass.
// Address: 0x001A1ED7
// Status: matching
void CMcpxAPU::ServiceVoiceInterrupt(void)
{
    PLIST_ENTRY pleEntry;
    CMcpxVoiceClient *pClient;
    DWORD dwVoiceList;

    WaitForMagicWrite();

    BlockIdleHandler();

    for(dwVoiceList = 0; dwVoiceList < 3; dwVoiceList++)
    {
        for(pleEntry = m_alstActiveVoices[dwVoiceList].Flink; pleEntry != &m_alstActiveVoices[dwVoiceList]; pleEntry = pleEntry->Flink)
        {
            pClient = CONTAINING_RECORD(pleEntry, CMcpxVoiceClient, m_leActiveVoice);
            pClient->ServiceVoiceInterrupt();
        }
    }

    while((pleEntry = RemoveEntryList(m_lstPendingInactiveVoices.Flink)) != &m_lstPendingInactiveVoices)
    {
        pClient = CONTAINING_RECORD(pleEntry, CMcpxVoiceClient, m_lePendingInactiveVoice);
        pClient->ServiceVoiceInterrupt();
    }

    UnblockIdleHandler();
}

// Moves the interrupt status accumulated by the ISR into the second status word;
// runs synchronized with the interrupt.
// Address: 0x001A1F31
// Status: matching
BYTE __stdcall CMcpxAPU::GetInterruptStatusCallback(LPVOID pvContext)
{
    CMcpxAPU *pThis = (CMcpxAPU *)pvContext;

    pThis->m_arInterruptStatus[1].uValue |= INTERLOCKED_EXCHANGE(pThis->m_arInterruptStatus[0].uValue, 0);

    return TRUE;
}

// Address: 0x001A25AA
// Status: matching
void CMcpxAPU::HandleFETrap(void)
{
    R_FE_CONTROL rFeControl;
    DWORD dwParam;
    DWORD dwMethod;

    MCPX_REG_READ(NV_PAPU_FECTL, &rFeControl.uValue);
    MCPX_REG_READ(NV_PAPU_FEDECMETH, &dwMethod);
    MCPX_REG_READ(NV_PAPU_FEDECPARAM, &dwParam);

    if(NV_PAPU_FECTL_TRAPREASON_REQUESTED == rFeControl.TrapReason)
    {
        HandleSoftwareMethod(dwMethod & 0xFFFF, dwParam);
    }

    SetFrontEndState(MCPX_FE_STATE_HALTED);
    SetFrontEndState(MCPX_FE_STATE_FREE_RUNNING);
}

// Resets the audio processors after a delta panic and restores their state.
// The encode processor reset is a pair of stores into the
// scratch memory and the EP/GP register banks (their meaning is not yet identified).
// These stores are plain, not through the volatile MCPX_REG_WRITE: the original
// schedules the SetupDSPs this-pointer move between the two register stores, which
// VC7 does only when the second store is not volatile (plain scratch stores give the
// same code as volatile ones here).
// Address: 0x001A1F5D
// Status: matching
// Quality: stand-in (the register stores are written as plain stores, not through the library's volatile register macro, only for where the this-pointer move is scheduled)
void CMcpxAPU::HandleDeltaPanic(void)
{
    BOOL fIdle;
    DWORD *pdwScratch;

    m_dwDeltaPanicCount++;

    fIdle = IdleVoiceProcessor(TRUE);

    SetInterruptState(FALSE);

    m_Ac97.m_apChannels[0]->Reset();
    m_Ac97.m_apChannels[1]->Reset();

    ResetGlobalCounters();

    pdwScratch = (DWORD *)((LPBYTE)m_ctxMemory[12].VirtualAddress + 0x800);
    pdwScratch[4] = 0;
    pdwScratch[0] = 0;
    *(DWORD *)MCPX_REGISTER_ADDRESS(NV_PAPU_GPRST) = 0;
    *(DWORD *)MCPX_REGISTER_ADDRESS(NV_PAPU_EPRST) = 0;

    SetupDSPs();

    m_pGpDspManager->RestoreCommandBlock();

    pdwScratch[4] = 3;

    m_arInterruptStatus[0].uValue &= ~8;
    m_arInterruptStatus[1].uValue &= ~8;

    SetInterruptState(TRUE);

    m_Ac97.m_apChannels[0]->Run(-1);
    m_Ac97.m_apChannels[1]->Run(-1);

    if(fIdle)
    {
        IdleVoiceProcessor(FALSE);
    }
}

// Address: 0x001A24BE
// Status: matching
void CMcpxAPU::HandleSoftwareMethod(DWORD dwMethod, DWORD dwParam)
{
    switch(dwMethod)
    {
        case 0x8000:
            HandleIdleVoice(dwParam);
            break;

        default:
            break;
    }
}

// Address: 0x001A241F
// Status: matching
void CMcpxAPU::HandleIdleVoice(DWORD dwIdleVoice)
{
    DWORD dwVoiceFormat;

    if(dwIdleVoice < 0x100)
    {
        if(!m_dwVoiceMapLock)
        {
            dwVoiceFormat = MCPX_VOICE_STRUCT(dwIdleVoice, 4);

            if(!MCPX_GET_REG_VALUE(dwVoiceFormat, NV1BA0_PIO_SET_VOICE_CFG_FMT_PERSIST))
            {
                RemoveIdleVoice(dwIdleVoice);
            }
        }
    }
}

// Removes the voice a software method reported as idle from its voice list.
// Address: 0x001A200D
// Status: matching
void CMcpxAPU::RemoveIdleVoice(DWORD dwIdleVoice)
{
    CMcpxVoiceClient *pClient = m_apVoiceMap[dwIdleVoice];

    if(dwIdleVoice == (DWORD)pClient->m_ahVoices[pClient->m_bVoiceCount - 1])
    {
        if(pClient->m_leActiveVoice.Flink != &pClient->m_leActiveVoice)
        {
            pClient->RemoveIdleVoice();
        }
    }
}

// Pushes the 3D listener's changes into the listener state and the I3DL2 reverb.
// Address: 0x001A2034
// Status: matching
DWORD CMcpxAPU::Commit3dSettings(void)
{
    static const DWORD dwStateOffset = 0x10;
    static const DWORD dwParamOffset = 0x118;
    DWORD dwParameterMask;

    dwParameterMask = m_pSettings->m_3dParams.dwParameterMask;

    CHrtfListener::Calculate3d(dwParameterMask);

    if((dwParameterMask & 0x100) && (0xFFFFFFFF != m_pSettings->m_EffectLocations.dwI3DL2ReverbIndex))
    {
        if(SUCCEEDED(m_pGpDspManager->GetEffectData(m_pSettings->m_EffectLocations.dwI3DL2ReverbIndex, 0, m_abI3dl2Data, dwParamOffset)))
        {
            CI3dl2Listener::Initialize();
            CI3dl2Listener::CalculateI3dl2();

            m_dwStateFlags |= 4;

            m_pGpDspManager->SetEffectData(m_pSettings->m_EffectLocations.dwI3DL2ReverbIndex, dwStateOffset, &m_dwStateFlags, sizeof(m_dwStateFlags), 1);
            m_pGpDspManager->SetEffectData(m_pSettings->m_EffectLocations.dwI3DL2ReverbIndex, dwParamOffset, m_abI3dl2Data + dwParamOffset, 0x220 - dwParamOffset, 1);
            m_pGpDspManager->CommitChanges(0, 0);
        }
    }

    return dwParameterMask;
}

// Address: 0x001A25F1
// Status: matching
BOOL CMcpxAPU::ScheduleDeferredCommand(LPMCPX_DEFERRED_COMMAND pCmd)
{
    BOOL fScheduled;
    AutoIrql();

    if(pCmd->dwFlags & MCPX_DEFERREDCMDF_LOWPRIORITY)
    {
        fScheduled = ScheduleDeferredCommandLow(pCmd);
    }
    else
    {
        fScheduled = ScheduleDeferredCommandHigh(pCmd);
    }

    if(fScheduled)
    {
        pCmd->dwFlags |= MCPX_DEFERREDCMDF_SCHEDULED;
    }

    return fScheduled;
}

// Address: 0x001A24D4
// Status: matching
BOOL CMcpxAPU::ScheduleDeferredCommandHigh(LPMCPX_DEFERRED_COMMAND pCmd)
{
    REFERENCE_TIME rtCurrentTime;
    PLIST_ENTRY pleNextEntry;
    BOOL fScheduled;

    if(pCmd->rtTimestamp)
    {
        KeQuerySystemTime(&rtCurrentTime);

        if(pCmd->rtTimestamp <= 0)
        {
            pCmd->rtTimestamp = rtCurrentTime - pCmd->rtTimestamp;
        }

        if(fScheduled = (pCmd->rtTimestamp > rtCurrentTime))
        {
            if(pCmd->dwFlags & MCPX_DEFERREDCMDF_SCHEDULED)
            {
                RemoveDeferredCommand(pCmd);
            }

            for(pleNextEntry = m_lstDeferredCommandsHigh.Flink; pleNextEntry != &m_lstDeferredCommandsHigh; pleNextEntry = pleNextEntry->Flink)
            {
                if(CONTAINING_RECORD(pleNextEntry, MCPX_DEFERRED_COMMAND, leListEntry)->rtTimestamp > pCmd->rtTimestamp)
                {
                    break;
                }
            }

            InsertTailList(pleNextEntry, &pCmd->leListEntry);

            if(&pCmd->leListEntry == m_lstDeferredCommandsHigh.Flink)
            {
                KeSetTimer(&m_tmrDeferredCommandsHigh, pCmd->rtTimestamp, &m_dpcDeferredCommandsHigh);
            }
        }
    }
    else
    {
        fScheduled = FALSE;
    }

    return fScheduled;
}

// Address: 0x001A20E4
// Status: matching
BOOL CMcpxAPU::ScheduleDeferredCommandLow(LPMCPX_DEFERRED_COMMAND pCmd)
{
    if(!(pCmd->dwFlags & 2))
    {
        InsertTailList(&m_lstDeferredCommandsLow, &pCmd->leListEntry);
    }

    return TRUE;
}

// Address: 0x001A2453
// Status: matching
void CMcpxAPU::RemoveDeferredCommand(LPMCPX_DEFERRED_COMMAND pCmd)
{
    AutoIrql();

    if(pCmd->dwFlags & MCPX_DEFERREDCMDF_SCHEDULED)
    {
        if(pCmd->dwFlags & MCPX_DEFERREDCMDF_LOWPRIORITY)
        {
            RemoveEntryList(&pCmd->leListEntry);
        }
        else
        {
            RemoveDeferredCommandHigh(pCmd);
        }
    }

    pCmd->dwFlags &= ~MCPX_DEFERREDCMDF_SCHEDULED;
}


// Address: 0x001A24A3
// Status: matching
// CMcpxAPU's scalar deleting destructor, generated with the vtable from the virtual
// destructor below.

// Address: 0x0014B774
// Symbol: ??_ECMcpxAPU@DirectSound@@W7AEPAXI@Z
// Status: matching
// Deleting-destructor adjustor thunk of the secondary vtable at 0x001E0E18 (this - 8),
// generated with the vtable; the linker places thunks apart from the object's code.

// Address: 0x001A2497
// Status: matching
void __stdcall CMcpxAPU::ApuInterruptDpcRoutine(KDPC *pDpc, LPVOID pvDeferredContext, LPVOID pvSystemContext1, LPVOID pvSystemContext2)
{
    ((CMcpxAPU *)pvDeferredContext)->ServiceApuInterruptDpc();
}

// Address: 0x001A2109
// Status: matching
void CMcpxAPU::RemoveDeferredCommandHigh(LPMCPX_DEFERRED_COMMAND pCmd)
{
    BOOL fListHead;

    fListHead = (&pCmd->leListEntry == m_lstDeferredCommandsHigh.Flink);

    RemoveEntryList(&pCmd->leListEntry);

    if(m_lstDeferredCommandsHigh.Flink == &m_lstDeferredCommandsHigh)
    {
        KeCancelTimer(&m_tmrDeferredCommandsHigh);
        KeRemoveQueueDpc(&m_dpcDeferredCommandsHigh);
    }
    else if(fListHead)
    {
        KeSetTimer(&m_tmrDeferredCommandsHigh, CONTAINING_RECORD(m_lstDeferredCommandsHigh.Flink, MCPX_DEFERRED_COMMAND, leListEntry)->rtTimestamp, &m_dpcDeferredCommandsHigh);
    }
}

// Runs the timed commands that have come due and rearms the timer for the next.
// Address: 0x001A216B
// Status: matching
void CMcpxAPU::ServiceDeferredCommandsHigh(void)
{
    LPMCPX_DEFERRED_COMMAND pCmd;
    REFERENCE_TIME rtCurrentTime;
    AutoIrql();

    while(m_lstDeferredCommandsHigh.Flink != &m_lstDeferredCommandsHigh)
    {
        pCmd = CONTAINING_RECORD(m_lstDeferredCommandsHigh.Flink, MCPX_DEFERRED_COMMAND, leListEntry);

        KeQuerySystemTime(&rtCurrentTime);

        if(pCmd->rtTimestamp <= rtCurrentTime)
        {
            pCmd->dwFlags &= ~MCPX_DEFERREDCMDF_SCHEDULED;
            RemoveEntryList(&pCmd->leListEntry);
            pCmd->pVoice->ServiceDeferredCommand(pCmd->dwCommand, pCmd->dwContext);
        }
        else
        {
            KeSetTimer(&m_tmrDeferredCommandsHigh, pCmd->rtTimestamp, &m_dpcDeferredCommandsHigh);
            break;
        }
    }
}

// Address: 0x001A21ED
// Status: matching
void CMcpxAPU::ServiceDeferredCommandsLow(void)
{
    LIST_ENTRY lstCommands;
    PLIST_ENTRY pleEntry;
    LPMCPX_DEFERRED_COMMAND pCmd;
    CIrql irql;

    InitializeListHead(&lstCommands);

    irql.Raise();

    while(m_lstDeferredCommandsLow.Flink != &m_lstDeferredCommandsLow)
    {
        MoveEntryTailList(&lstCommands, m_lstDeferredCommandsLow.Flink);
    }

    while((pleEntry = RemoveEntryList(lstCommands.Flink)) != &lstCommands)
    {
        pCmd = CONTAINING_RECORD(pleEntry, MCPX_DEFERRED_COMMAND, leListEntry);

        // 4134 runs the command before it looks at the persist flag.
        irql.Lower();
        pCmd->pVoice->ServiceDeferredCommand(pCmd->dwCommand, pCmd->dwContext);
        irql.Raise();

        if((pCmd->dwFlags & 6) == 6)
        {
            InsertTailList(&m_lstDeferredCommandsLow, pleEntry);
        }
        else
        {
            pCmd->dwFlags &= ~MCPX_DEFERREDCMDF_SCHEDULED;
        }
    }

    irql.Lower();
}

// Waits for room in the voice FIFO, then programs the HRTF headroom.
// Address: 0x001A2285
// Status: matching
HRESULT CMcpxAPU::SetHrtfHeadroom(DWORD dwHeadroom)
{
    CAutoIrql __AutoIrql;

    while((MCPX_REG(MCPX_VP_PIOFREE) & 0xFFFFFFFC) < 4)
    {
    }

    MCPX_REG(MCPX_VP_HRTF_HEADROOM) = dwHeadroom & 7;

    return DS_OK;
}

// Address: 0x001A22BC
// Status: matching
HRESULT CMcpxAPU::SetMixBinHeadroom(DWORD dwMixBin)
{
    CAutoIrql __AutoIrql;

    while((MCPX_REG(MCPX_VP_PIOFREE) & 0xFFFFFFFC) < 4)
    {
    }

    *(volatile DWORD *)(0xFE800000 + MCPX_VP_SUBMIX_HEADROOM + dwMixBin * 4) = m_pSettings->m_abMixBinHeadroom[dwMixBin] & 7;

    return DS_OK;
}

// Address: 0x001A2301
// Status: matching
void __stdcall CMcpxAPU::DeferredCommandDpcRoutine(KDPC *pDpc, LPVOID pvDeferredContext, LPVOID pvSystemContext1, LPVOID pvSystemContext2)
{
    ((CMcpxAPU *)pvDeferredContext)->ServiceDeferredCommandsHigh();
}

// Address: 0x001A230D
// Status: matching
void __stdcall CMcpxAPU::ApuShutdownNotifier(HAL_SHUTDOWN_REGISTRATION *pHalShutdownData)
{
    CMcpxAPU *pThis = CONTAINING_RECORD(pHalShutdownData, CMcpxAPU, m_HalShutdownData);

    g_fDirectSoundInFinalRelease = TRUE;

    pThis->Terminate();
}
