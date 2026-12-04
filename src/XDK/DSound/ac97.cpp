// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound AC'97 device driver, checked against
   the 4134 XBE. The XBE build uses memory-mapped register access (AC97_USE_MIO),
   has no debug output and no AMR support. Not in the XBE: AttachBuffer,
   Discontinuity, GetPosition, the Peek/Verify register helpers. */
#include "segments.h"
#include "mcpx.h"
#include "autoirql.inl"

using namespace DirectSound;

// Layout: stand-in (kernel imports declared by hand in the file, standing for the kernel's headers)
extern "C" __declspec(dllimport) void __stdcall KeStallExecutionProcessor(DWORD MicroSeconds);
extern "C" __declspec(dllimport) void __stdcall KeInitializeDpc(KDPC *Dpc, void (__stdcall *DeferredRoutine)(KDPC *, LPVOID, LPVOID, LPVOID), LPVOID DeferredContext);
extern "C" __declspec(dllimport) DWORD __stdcall HalGetInterruptVector(DWORD BusInterruptLevel, BYTE *Irql);
extern "C" __declspec(dllimport) void __stdcall KeInitializeInterrupt(KINTERRUPT *Interrupt, BYTE (__stdcall *ServiceRoutine)(KINTERRUPT *, LPVOID), LPVOID ServiceContext, DWORD Vector, BYTE Irql, int InterruptMode, BYTE ShareVector);
extern "C" __declspec(dllimport) BYTE __stdcall KeConnectInterrupt(KINTERRUPT *Interrupt);
extern "C" __declspec(dllimport) void __stdcall KeDisconnectInterrupt(KINTERRUPT *Interrupt);
extern "C" __declspec(dllimport) BYTE __stdcall KeRemoveQueueDpc(KDPC *Dpc);
extern "C" __declspec(dllimport) BYTE __stdcall KeSynchronizeExecution(KINTERRUPT *Interrupt, BYTE (__stdcall *SynchronizeRoutine)(PVOID SynchronizeContext), PVOID SynchronizeContext);
extern "C" __declspec(dllimport) void __stdcall HalRegisterShutdownNotification(HAL_SHUTDOWN_REGISTRATION *Registration, BYTE Register);
extern "C" __declspec(dllimport) ULONG __stdcall MmGetPhysicalAddress(PVOID BaseAddress);

// Layout: stand-in (constants and allocation macros written again in the file, standing for the library's headers)
#define PAGE_SIZE 0x1000
#define LevelSensitive 0
#define PHYSALLOC(type, size, align, flags) \
    ((type *)DirectSound::CMemoryManager::PhysicalAlloc(size, align, flags, TRUE))
#define PHYSFREE(p) { if(p) { DirectSound::CMemoryManager::PhysicalFree(p); (p) = NULL; } }

const DWORD CAc97Device::m_dwAc97RegisterBase = AC97_BASE;
const DWORD CAc97Device::m_dwAciRegisterBase = ACI_BASE;
const tWAVEFORMATEX CAc97Device::m_wfxFormat = { WAVE_FORMAT_PCM, 2, 48000, 192000, 4, 16, 0 };

const DWORD CAc97Channel::m_adwRegisterOffsets[2] =
{
    AO_BL_BASE,
    SO_BL_BASE,
};
const DWORD CAc97Channel::m_dwSilenceSize = 0x2000;

CAc97Device *CAc97Device::m_pDevice = NULL;
KINTERRUPT CAc97Device::m_Interrupt = { 0 };

inline void CAc97Device::WaitRegisterRetry(void)
{
    KeStallExecutionProcessor(20);
}

// Address: 0x001A6C5F
// Status: matching
CAc97Device::CAc97Device(void)
{
    m_pDevice = this;
}

// Address: 0x001A6C67
// Status: matching
BOOL __stdcall CAc97Device::AcquireCodecSemaphore(void)
{
    DWORD dwAttempts = 1000;
    BOOL fAcquired = TRUE;

    while(PeekAciRegister8(AC97_SEM4) & AC97_SEM4_OWNED)
    {
        if(!dwAttempts--)
        {
            fAcquired = FALSE;
            break;
        }

        WaitRegisterRetry();
    }

    return fAcquired;
}

// Address: 0x001A6C94
// Status: matching
BOOL CAc97Device::CodecReady(void)
{
    BOOL fReady = TRUE;
    DWORD dwAttempts = 1000;
    DWORD dwValue;

    dwValue = PeekAciRegister32(GLB_CTRL);

    if(!(dwValue & GLB_CTRL_COLD))
    {
        dwValue |= GLB_CTRL_COLD;
        PokeAciRegister32(GLB_CTRL, dwValue);
    }

    if(dwValue & GLB_CTRL_ACSD)
    {
        dwValue &= ~(GLB_CTRL_ACSD | GLB_CTRL_WARM);
        PokeAciRegister32(GLB_CTRL, dwValue);
    }

    while(!(PeekAciRegister32(GLB_STATUS) & GLB_STATUS_PCR))
    {
        if(!dwAttempts--)
        {
            fReady = FALSE;
            break;
        }

        WaitRegisterRetry();
    }

    return fReady;
}

inline DWORD CAc97Device::GetInterruptStatus(void)
{
    static const DWORD dwStatusMask = GLB_STATUS_AOINT | GLB_STATUS_SOINT | GLB_STATUS_GPINT;

    return PeekAciRegister32(GLB_STATUS) & dwStatusMask;
}

// Address: 0x001A6CE4
// Status: matching
// Quality: stand-in (the channel types and their count are bare numbers where the driver's enumeration names them)
void CAc97Device::SynchronizeAciInterrupt(void)
{
    DWORD i;

    for(i = 0; i < 2; i++)
    {
        m_abPendingBufferCompletions[i][1] += m_abPendingBufferCompletions[i][0];
        m_abPendingBufferCompletions[i][0] = 0;
    }
}

// Address: 0x001A6CF8
// Status: matching
BOOL __stdcall CAc97Device::PokeAc97Register(DWORD reg, WORD wValue)
{
    BOOL fSuccess;

    fSuccess = AcquireCodecSemaphore();

    if(fSuccess)
    {
        PokeRegister16(AC97_BASE + (reg * 2), wValue);
    }

    return fSuccess;
}

// Address: 0x001A6D15
// Status: matching
HRESULT CAc97Device::PowerUp(void)
{
    HRESULT hr = S_OK;

    if(!PokeAc97Register(AC97REG_POWERDOWN, AC97REG_PCS_FULL_POWER))
    {
        hr = DSERR_GENERIC_;
    }

    return hr;
}

// Address: 0x001A6D2D
// Status: matching
void CAc97Channel::Pause(void)
{
    AutoIrql();

    PokeAciRegister8(X_CTRL, 0);
}

// Address: 0x001A6D5C
// Status: matching
void CAc97Channel::SetPrdIndeces(BYTE bCurrentPrd, BYTE bPrdCount, BOOL fApplyCurrent, BOOL fApplyLast)
{
    BYTE bLastPrd;
    AutoIrql();

    if(bPrdCount)
    {
        bLastPrd = bCurrentPrd + bPrdCount - 1;

        if(m_dwFlags & AC97CHANNEL_OBJECTF_STREAM)
        {
            bCurrentPrd &= ACIPRDL_ENTRY_MASK;
            bLastPrd &= ACIPRDL_ENTRY_MASK;
        }
        else
        {
            bCurrentPrd %= bPrdCount;
            bLastPrd %= bPrdCount;
        }
    }
    else
    {
        bCurrentPrd = 0;
        bLastPrd = 0;
    }

    if(fApplyCurrent)
    {
        PokeAciRegister8(X_CUR_IDX, bCurrentPrd);
    }

    if(fApplyLast)
    {
        PokeAciRegister8(X_LST_IDX, bLastPrd);
    }

    m_bCurrentPrd = bCurrentPrd;
    m_bPrdCount = bPrdCount;
}

// Address: 0x001A6DEC
// Status: matching
// Quality: stand-in (the channel types and their count are bare numbers where the driver's enumeration names them)
void CAc97Channel::SetMode(DWORD dwMode)
{
    AutoIrql();

    if(1 == m_nChannelType)
    {
        m_dwMode = dwMode;
        PokeAciRegister32(X_STWD, m_dwMode);
    }
}

// Address: 0x001A6E1D
// Status: matching
void CAc97Channel::SetPosition(DWORD dwPosition)
{
    DWORD dwLength;

    dwPosition /= AC97_SAMPLE_BYTES;

    dwLength = m_pPrdl[m_bCurrentPrd].wLength;
    dwPosition = dwLength - dwPosition;

    PokeAciRegister16(X_CUR_POS, (WORD)dwPosition);

    m_dwLastPosition = 0;
}

// Address: 0x001A6E4B
// Status: matching
BYTE __stdcall CAc97Device::AciSynchronizationRoutine(LPVOID pvContext)
{
    CAc97Device *pThis = (CAc97Device *)pvContext;

    pThis->SynchronizeAciInterrupt();
    return TRUE;
}

// Address: 0x001A6E59
// Status: matching
HRESULT CAc97Device::CreateChannel(AC97CHANNELTYPE nChannelType, CAc97Channel **ppChannel)
{
    HRESULT hr;
    AutoIrql();

    hr = HRFROMP(m_apChannels[nChannelType] = NEW(CAc97Channel(this, nChannelType)));

    if(SUCCEEDED(hr) && ppChannel)
    {
        *ppChannel = m_apChannels[nChannelType];
    }

    return hr;
}

// Address: 0x001A6EC1
// Status: matching
void CAc97Channel::AttachPacket(DWORD dwBufferAddress, DWORD dwBufferSize)
{
    BYTE bPrdIndex;
    AutoIrql();

    if(m_dwFlags & AC97CHANNEL_OBJECTF_DISCONTINUITY)
    {
        m_dwFlags &= ~AC97CHANNEL_OBJECTF_DISCONTINUITY;
        m_bPrdCount--;
    }

    bPrdIndex = (m_bCurrentPrd + m_bPrdCount) & ACIPRDL_ENTRY_MASK;

    m_pPrdl[bPrdIndex].dwPhysicalAddress = dwBufferAddress;
    m_pPrdl[bPrdIndex].wLength = (WORD)(dwBufferSize / AC97_SAMPLE_BYTES);
    m_pPrdl[bPrdIndex].wReserved = 0;
    m_pPrdl[bPrdIndex].fBufferUnderrunPolicy = TRUE;
    m_pPrdl[bPrdIndex].fInterruptOnCompletion = TRUE;

    SetPrdIndeces(m_bCurrentPrd, m_bPrdCount + 1, FALSE, TRUE);
}

// Address: 0x001A6F52
// Status: matching
// Quality: stand-in (the channel types and their count are bare numbers where the driver's enumeration names them)
void CAc97Channel::Reset(void)
{
    AutoIrql();

    PokeAciRegister8(X_CTRL, X_CTRL_RBMR);

    while(PeekAciRegister8(X_CTRL) & X_CTRL_RBMR);

    PokeAciRegister32(X_BL_BASE, m_dwPrdlAddress);

    if(1 == m_nChannelType)
    {
        PokeAciRegister32(X_STWD, m_dwMode);
    }

    SetPrdIndeces(m_bCurrentPrd, m_bPrdCount, TRUE, TRUE);
}

// Address: 0x001A6FC4
// Status: matching
void CAc97Channel::Flush(BOOL fResetPosition)
{
    AutoIrql();

    Pause();
    Reset();

    SetPrdIndeces(0, 0, TRUE, TRUE);

    m_dwFlags &= ~AC97CHANNEL_OBJECTF_DISCONTINUITY;

    if(fResetPosition)
    {
        m_dwPosition = 0;
        m_dwLastPosition = 0;
    }
}

// Address: 0x001A7012
// Status: matching
void CAc97Channel::Run(DWORD dwPosition)
{
    AutoIrql();

    if(PeekAciRegister16(X_STATUS) & X_STATUS_DCH)
    {
        Reset();
    }

    if(-1 != dwPosition)
    {
        SetPosition(dwPosition);
    }

    PokeAciRegister8(X_CTRL, X_CTRL_IOCE | X_CTRL_FEIE | X_CTRL_LVBIE | X_CTRL_RPBM);
}

// Address: 0x001A706C
// Status: matching
HRESULT CAc97Channel::Initialize(DWORD dwFlags, LPFNAC97CHANNELCALLBACK pfnCallback, LPVOID pvContext)
{
    HRESULT hr;
    AutoIrql();

    m_dwFlags = dwFlags;
    m_pfnCallback = pfnCallback;
    m_pvCallbackContext = pvContext;

    hr = HRFROMP(m_pPrdl = PHYSALLOC(ACIPRD, ACIPRDL_ENTRY_COUNT * sizeof(ACIPRD), PAGE_SIZE, PAGE_READWRITE));

    if(SUCCEEDED(hr))
    {
        m_dwPrdlAddress = MmGetPhysicalAddress(m_pPrdl);
    }

    if(SUCCEEDED(hr) && (dwFlags & AC97CHANNEL_OBJECTF_STREAM))
    {
        hr = HRFROMP(m_pvSilence = PHYSALLOC(BYTE, m_dwSilenceSize, PAGE_SIZE, PAGE_READWRITE));
    }

    if(SUCCEEDED(hr))
    {
        Reset();
    }

    return hr;
}

// Address: 0x001A710E
// Status: matching
void CAc97Channel::Terminate(void)
{
    AutoIrql();

    Flush();

    PHYSFREE(m_pPrdl);
    PHYSFREE(m_pvSilence);
    m_dwPrdlAddress = 0;
}

// Address: 0x001A715C
// Status: matching
void CAc97Channel::ServiceInterrupt(void)
{
    if(m_bPrdCount)
    {
        m_dwPosition += m_pPrdl[m_bCurrentPrd].wLength;

        if(m_dwFlags & AC97CHANNEL_OBJECTF_STREAM)
        {
            if(m_bPrdCount > 2)
            {
                SetPrdIndeces(m_bCurrentPrd + 1, m_bPrdCount - 1, FALSE, FALSE);
            }
            else
            {
                Flush(FALSE);
            }
        }
        else
        {
            SetPrdIndeces(m_bCurrentPrd + 1, m_bPrdCount, FALSE, FALSE);
        }

        if(m_pfnCallback)
        {
            m_pfnCallback(m_pvCallbackContext);
        }
    }
}

// Address: 0x001A71B3
// Status: matching
// Quality: stand-in (the channel types and their count are bare numbers where the driver's enumeration names them)
DWORD CAc97Device::ServiceAciInterrupt(void)
{
    static const DWORD adwChannelStatusMasks[2] =
    {
        GLB_STATUS_AOINT,
        GLB_STATUS_SOINT,
    };

    DWORD dwInterruptMask;
    DWORD dwStatus;
    WORD wChannelStatus;
    DWORD i;

    if(dwStatus = GetInterruptStatus())
    {
        dwInterruptMask = 0x80000000;

        for(i = 0; i < 2; i++)
        {
            if(dwStatus & adwChannelStatusMasks[i])
            {
                if(m_apChannels[i])
                {
                    wChannelStatus = m_apChannels[i]->PeekAciRegister16(X_STATUS);

                    if(wChannelStatus & X_STATUS_BCI)
                    {
                        dwInterruptMask |= (1UL << i);

                        if(m_dwFlags & AC97_OBJECTF_DIRECTISR)
                        {
                            m_apChannels[i]->ServiceInterrupt();
                        }
                        else
                        {
                            m_abPendingBufferCompletions[i][0]++;
                        }
                    }

                    m_apChannels[i]->PokeAciRegister16(X_STATUS, wChannelStatus);
                }
            }
        }

        if(!(m_dwFlags & AC97_OBJECTF_DIRECTISR) && (dwInterruptMask & 3))
        {
            KeInsertQueueDpc(&m_dpc, NULL, NULL);
        }

        PokeAciRegister32(GLB_STATUS, dwStatus & ~GLB_STATUS_GPINT);
    }
    else
    {
        dwInterruptMask = 0;
    }

    return dwInterruptMask;
}

// Address: 0x001A7287
// Status: matching
// Quality: stand-in (the channel types and their count are bare numbers where the driver's enumeration names them)
void CAc97Device::ServiceAciInterruptDpc(void)
{
    BOOL fContinue;
    DWORD i;

    do
    {
        KeSynchronizeExecution(&m_Interrupt, AciSynchronizationRoutine, this);

        for(i = 0, fContinue = FALSE; i < 2; i++)
        {
            if(m_abPendingBufferCompletions[i][1])
            {
                fContinue = TRUE;

                if(m_apChannels[i])
                {
                    do
                    {
                        m_apChannels[i]->ServiceInterrupt();
                    }
                    while(--m_abPendingBufferCompletions[i][1]);
                }
                else
                {
                    m_abPendingBufferCompletions[i][1] = 0;
                }
            }
        }
    }
    while(fContinue);
}

// Address: 0x001A72E0
// Status: matching
BYTE __stdcall CAc97Device::AciInterruptServiceRoutine(KINTERRUPT *pInterrupt, LPVOID pvContext)
{
    CAc97Device *pThis = (CAc97Device *)pvContext;

    return (BYTE)(pThis->ServiceAciInterrupt() != 0);
}

// Address: 0x001A72F1
// Status: matching
void __stdcall CAc97Device::AciInterruptDpcHandler(KDPC *pdpc, LPVOID pvDeferredContext, LPVOID pvSystemArgument1, LPVOID pvSystemArgument2)
{
    CAc97Device *pThis = (CAc97Device *)pvDeferredContext;

    pThis->ServiceAciInterruptDpc();
}

// Address: 0x001A72FD
// Status: matching
void CAc97Device::ReleaseChannel(AC97CHANNELTYPE Channel)
{
    AutoIrql();

    if(m_apChannels[Channel])
    {
        delete m_apChannels[Channel];
        m_apChannels[Channel] = NULL;
    }
}

// Address: 0x001A733C
// Status: matching
// Quality: stand-in (the channel types and their count are bare numbers where the driver's enumeration names them)
void CAc97Device::Terminate(void)
{
    DWORD i;
    AutoIrql();

    if(m_Interrupt.ServiceRoutine)
    {
        KeDisconnectInterrupt(&m_Interrupt);
        m_Interrupt.ServiceRoutine = NULL;
    }

    if(DpcObject == m_dpc.Type)
    {
        KeRemoveQueueDpc(&m_dpc);
        m_dpc.Type = ~m_dpc.Type;
    }

    if(m_HalShutdownData.NotificationRoutine)
    {
        HalRegisterShutdownNotification(&m_HalShutdownData, FALSE);
        m_HalShutdownData.NotificationRoutine = NULL;
    }

    for(i = 0; i < 2; i++)
    {
        ReleaseChannel((AC97CHANNELTYPE)i);
    }
}

// Address: 0x001A73AB
// Status: matching
void __stdcall CAc97Device::AciShutdownNotifier(HAL_SHUTDOWN_REGISTRATION *pHalShutdownData)
{
    CAc97Device *pThis = CONTAINING_RECORD(pHalShutdownData, CAc97Device, m_HalShutdownData);

    pThis->Terminate();
}

// Address: 0x001A73BA
// Status: matching
CAc97Device::~CAc97Device(void)
{
    Terminate();
    m_pDevice = NULL;
}

// Address: 0x001A73C7
// Status: matching
HRESULT CAc97Device::Initialize(DWORD dwFlags)
{
    HRESULT hr = S_OK;
    BYTE Irql;
    ULONG ulInterruptVector;
    DWORD i;

    m_dwFlags = dwFlags;

    if(!CodecReady())
    {
        hr = DSERR_NODRIVER_;
    }

    if(SUCCEEDED(hr))
    {
        hr = PowerUp();
    }

    if(SUCCEEDED(hr))
    {
        for(i = 0; i < NUMELMS(CAc97Channel::m_adwRegisterOffsets); i++)
        {
            PokeAciRegister8(CAc97Channel::m_adwRegisterOffsets[i] + X_CTRL, X_CTRL_RBMR);
        }
    }

    if(SUCCEEDED(hr) && !(m_dwFlags & AC97_OBJECTF_DIRECTISR))
    {
        KeInitializeDpc(&m_dpc, AciInterruptDpcHandler, this);
    }

    if(SUCCEEDED(hr))
    {
        ulInterruptVector = HalGetInterruptVector(XPCICFG_ACI_IRQ, &Irql);

        KeInitializeInterrupt(&m_Interrupt, AciInterruptServiceRoutine, this, ulInterruptVector, Irql, LevelSensitive, TRUE);

        if(!KeConnectInterrupt(&m_Interrupt))
        {
            hr = DSERR_GENERIC_;
        }
    }

    if(SUCCEEDED(hr))
    {
        if(!PokeAc97Register(AC97REG_FRONT_VOLUME, 0))
        {
            hr = DSERR_GENERIC_;
        }
    }

    if(SUCCEEDED(hr))
    {
        if(!PokeAc97Register(AC97REG_PCM_OUT_VOLUME, 0x0808))
        {
            hr = DSERR_GENERIC_;
        }
    }

    if(SUCCEEDED(hr))
    {
        m_HalShutdownData.NotificationRoutine = AciShutdownNotifier;
        HalRegisterShutdownNotification(&m_HalShutdownData, TRUE);
    }

    return hr;
}
