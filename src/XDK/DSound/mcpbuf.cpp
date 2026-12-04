// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound MCPX buffer object, checked
   against the 4134 XBE. Only the small methods recovered so far are
   defined. */
#include "segments.h"
#include "mcpx.h"
#include "autoirql.inl"

using namespace DirectSound;

// 4134 values of the play and stop flags and voice status masks (they differ
// from the later headers).
// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define DSBPLAY_FROMSTART_ 0x00000002
#define DSBSTOPEX_ENVELOPE_ 0x00000001
#define DSBSTOPEX_RELEASEWAVEFORM_ 0x00000002
#define MCPX_VOICESTATUS_LOOPINGMASK (MCPX_VOICESTATUS_ALLOCATED | MCPX_VOICESTATUS_ACTIVE | MCPX_VOICESTATUS_LOOPING)
#define MCPX_DEFERREDCMDF_LOWPRIORITY_ 0x00000001
#define MCPX_DEFERREDCMDF_PERSIST_ 0x00000004
#define MCPX_VOICE_STRUCT_READ(voice_index, reg, value) \
    { *(value) = MCPX_VOICE_STRUCT(voice_index, reg); }
#define MCPX_HW_FRAME_SIZE_SAMPLES 32
#define MCPX_VOICE_LOCK_ON 1
#define MCPX_VOICE_LOCK_OFF 0


// Address: 0x001A4003
// Status: matching
// DirectSound::CMcpxNotifier::GetStatus, inline in mcpx.h: the copy this object keeps.

// Address: 0x001A4021
// Status: matching
// DirectSound::CMcpxVoiceClient::BytesToSamples, inline in mcpx.h: the copy this object keeps.

// Address: 0x001A403A
// Status: matching
BOOL CMcpxBuffer::ScheduleDeferredCommand(DWORD dwCommand, REFERENCE_TIME rtTimeStamp, DWORD dwContext)
{
    LPMCPX_DEFERRED_COMMAND pCmd = &m_aDeferredCommands[dwCommand];

    pCmd->rtTimestamp = rtTimeStamp;
    pCmd->dwContext = dwContext;

    return m_pMcpxApu->ScheduleDeferredCommand(pCmd);
}

// Address: 0x001A4069
// Status: matching
void CMcpxBuffer::RemoveDeferredCommand(DWORD dwCommand)
{
    m_pMcpxApu->RemoveDeferredCommand(&m_aDeferredCommands[dwCommand]);
}

// Address: 0x001A4989
// Status: matching
HRESULT CMcpxBuffer::SetLoopRegion(void)
{
    HRESULT hr = DS_OK;

    if((m_dwStatus & MCPX_VOICESTATUS_ACTIVEMASK) == MCPX_VOICESTATUS_ACTIVEMASK)
    {
        hr = Play((m_dwStatus & MCPX_VOICESTATUS_LOOPING) ? DSBPLAY_LOOPING : 0);
    }

    return hr;
}

// Address: 0x001A49A7
// Status: matching
HRESULT CMcpxBuffer::SetCurrentPosition(DWORD dwPlayCursor)
{
    HRESULT hr = S_OK;
    DWORD dwState;
    CIrql irql;
    DWORD i;

    if((m_dwStatus & MCPX_VOICESTATUS_ACTIVEMASK) == MCPX_VOICESTATUS_ACTIVEMASK)
    {
        do
        {
            MCPX_VOICE_STRUCT_READ(m_ahVoices[m_bVoiceCount - 1], NV_PAVS_VOICE_PAR_STATE, &dwState);
        }
        while(MCPX_GET_REG_VALUE(dwState, NV_PAVS_VOICE_PAR_STATE_NEW_VOICE));

        if((m_dwStatus & MCPX_VOICESTATUS_LOOPINGMASK) == MCPX_VOICESTATUS_LOOPINGMASK)
        {
            if(dwPlayCursor >= m_pBufferSettings->m_dwLoopStart + m_pBufferSettings->m_dwLoopLength)
            {
                hr = Play(0);
            }
        }

        if(SUCCEEDED(hr))
        {
            dwPlayCursor = BytesToSamples(dwPlayCursor);

            irql.Raise();

            MCPX_CHECK_VOICE_FIFO(2 * m_bVoiceCount);

            for(i = 0; i < m_bVoiceCount; i++)
            {
                MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
                MCPX_VOICE_WRITE(VoiceLock, MCPX_VOICE_LOCK_ON);
                MCPX_VOICE_WRITE(SetVoiceBufCBO, dwPlayCursor);
                MCPX_VOICE_WRITE(VoiceLock, MCPX_VOICE_LOCK_OFF);
            }

            irql.Lower();
        }
    }
    else
    {
        m_dwCachedPlayCursor = dwPlayCursor;
    }

    OnPositionDelta();

    return hr;
}

// Address: 0x001A4A9B
// Status: matching
void CMcpxBuffer::ServiceDeferredCommand(DWORD dwCommand, DWORD dwContext)
{
    switch(dwCommand)
    {
        case 0:
            ReleaseBufferResources();
            break;

        case 1:
            OnPositionDelta();
            break;

        case 2:
            Play(dwContext);
            break;

        case 3:
            Stop(dwContext);
            break;
    }
}

// Address: 0x001A4594
// Status: matching
CMcpxBuffer::CMcpxBuffer(CMcpxAPU *pMcpxApu, CDirectSoundBufferSettings *pSettings)
    : CMcpxVoiceClient(pMcpxApu, pSettings)
{
    DWORD i;

    m_pBufferSettings = ADDREF(pSettings);

    for(i = 0; i < NUMELMS(m_aDeferredCommands); i++)
    {
        InitializeListHead(&m_aDeferredCommands[i].leListEntry);
        m_aDeferredCommands[i].pVoice = this;
        m_aDeferredCommands[i].dwCommand = i;
    }

    for(i = 0; i < 2; i++)
    {
        m_aDeferredCommands[i].dwFlags |= MCPX_DEFERREDCMDF_LOWPRIORITY_;
    }

    m_aDeferredCommands[1].dwFlags |= MCPX_DEFERREDCMDF_PERSIST_;
}

// Points an effects-input buffer at its slice of the multipass buffer.
// Address: 0x001A45F4
// Status: matching
void CMcpxBuffer::MapEffectsBuffer(void)
{
    LPVOID pvBufferData;
    DWORD dwBufferSize;

    if(!(m_dwStatus & MCPX_VOICESTATUS_BUFFERMAPPED))
    {
        m_dwStatus |= MCPX_VOICESTATUS_BUFFERMAPPED;

        dwBufferSize = SamplesToBytes(32);
        pvBufferData = (LPBYTE)m_pMcpxApu->m_ctxMemory[11].VirtualAddress + ((m_pBufferSettings->m_dwInputMixBin - 11) * dwBufferSize);

        m_pBufferSettings->SetBufferData(pvBufferData, dwBufferSize);

        MapBuffer(m_pBufferSettings->m_dwPlayStart);
    }
}

// Computes the buffer base address register from the SGE heap entry and a byte
// offset into the buffer.
// Address: 0x001A4083
// Status: matching
void CMcpxBuffer::MapBuffer(DWORD dwOffset)
{
    DWORD dwSgeIndex;
    AutoIrql();

    if(m_pBufferSettings->m_dwFlags & DSBCAPS_FXIN)
    {
        dwOffset = (DWORD)m_pBufferSettings->m_pvBufferData & 0xFFF;
        dwSgeIndex = 0x7FF;
    }
    else
    {
        dwSgeIndex = m_pSgeHeapEntry->nElement;
        dwOffset += (DWORD)m_pBufferSettings->m_pvBufferData & 0xFFF;
        dwSgeIndex += dwOffset >> 12;
        dwOffset &= 0xFFF;
    }

    m_dwBufferBase = (dwSgeIndex << 12) | dwOffset;
}

// Address: 0x001A476C
// Status: matching
void CMcpxBuffer::UnmapBuffer(void)
{
    Stop(0);
    WaitForVoiceOff();

    if(m_dwStatus & MCPX_VOICESTATUS_BUFFERMAPPED)
    {
        m_dwStatus &= ~MCPX_VOICESTATUS_BUFFERMAPPED;

        if(m_pSgeHeapEntry)
        {
            m_pMcpxApu->m_SgeHeap.Free(m_pSgeHeapEntry);
            m_pSgeHeapEntry = NULL;
        }
    }
}

// Address: 0x001A47AD
// Status: matching
void CMcpxBuffer::ReleaseBufferResources(void)
{
    DWORD i;

    Stop(0);
    WaitForVoiceOff();

    for(i = 0; i < 2; i++)
    {
        RemoveDeferredCommand(i);
    }

    UnmapBuffer();

    m_dwStatus &= MCPX_VOICESTATUS_DEACTIVATEMASK;

    ReleaseVoiceResources();
}

// Address: 0x001A47E4
// Status: matching
HRESULT CMcpxBuffer::MapInputBuffer(void)
{
    HRESULT hr = DS_OK;

    if(!(m_dwStatus & MCPX_VOICESTATUS_BUFFERMAPPED))
    {
        m_dwStatus |= MCPX_VOICESTATUS_BUFFERMAPPED;

        if(!(m_pSgeHeapEntry = m_pMcpxApu->m_SgeHeap.Alloc(m_pBufferSettings->m_pvBufferData, m_pBufferSettings->m_dwBufferSize)))
        {
            hr = E_OUTOFMEMORY;
        }

        if(SUCCEEDED(hr))
        {
            MapBuffer(m_pBufferSettings->m_dwPlayStart);
        }

        if(FAILED(hr))
        {
            UnmapBuffer();
        }
    }

    return hr;
}

// Address: 0x001A464B
// Status: matching
void CMcpxBuffer::OnPositionDelta(void)
{
    DWORD dwStartPosition;
    DWORD dwPlayCursor;
    DWORD dwEndPosition;
    HRESULT hr;

    if(m_pBufferSettings->m_dwNotifyCount)
    {
        if(MCPX_GET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_LOOP))
        {
            dwStartPosition = m_pBufferSettings->m_dwLoopStart;
            dwEndPosition = m_pBufferSettings->m_dwLoopStart + m_pBufferSettings->m_dwLoopLength;
        }
        else
        {
            dwStartPosition = 0;
            dwEndPosition = m_pBufferSettings->m_dwPlayLength;
        }

        hr = GetCurrentPosition(&dwPlayCursor, NULL);

        if((dwPlayCursor > m_dwLastNotifyPosition) || (m_dwLastNotifyPosition > dwEndPosition))
        {
            NotifyToPosition(dwPlayCursor, TRUE);
        }
        else if(dwPlayCursor < m_dwLastNotifyPosition)
        {
            NotifyToPosition(dwEndPosition, TRUE);

            m_dwNextNotifyIndex = 0;

            NotifyToPosition(dwStartPosition, FALSE);
            NotifyToPosition(dwPlayCursor, TRUE);
        }

        if(!(m_dwStatus & (MCPX_VOICESTATUS_ACTIVE | MCPX_VOICESTATUS_VOICEOFF)))
        {
            RemoveDeferredCommand(1);
            NotifyStop();
        }
    }
}

// Address: 0x001A4851
// Status: matching
CMcpxBuffer::~CMcpxBuffer(void)
{
    DWORD i;

    ReleaseBufferResources();

    for(i = 0; i < NUMELMS(m_aDeferredCommands); i++)
    {
        RemoveDeferredCommand(i);
    }

    RELEASE(m_pBufferSettings);
}

// Address: 0x001A488E
// Status: matching
HRESULT CMcpxBuffer::ReleaseBufferData(BOOL fChanging)
{
    if(!fChanging && (m_pBufferSettings->m_dwFlags & DSBCAPS_LOCDEFER))
    {
        ReleaseBufferResources();
    }
    else
    {
        UnmapBuffer();
    }

    m_dwCachedPlayCursor = 0;

    return DS_OK;
}

// Address: 0x001A4AD2
// Status: matching
// DirectSound::CMcpxBuffer::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x001A40F5
// Status: matching
void CMcpxBuffer::PlayFromCurrent(DWORD dwFlags)
{
    DWORD dwLoopBackOffset;
    DWORD dwEndBufferOffset;
    DWORD dwIncrement;
    CIrql irql;
    HRESULT hr;
    DWORD i;
    CDirectSoundBufferSettings *pSettings;
    DWORD dwLoopStart;

    irql.Raise();

    pSettings = m_pBufferSettings;

    if(dwFlags & DSBPLAY_LOOPING)
    {
        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_LOOP_ON, NV1BA0_PIO_SET_VOICE_CFG_FMT_LOOP);
        dwLoopStart = pSettings->m_dwLoopStart;
        dwLoopBackOffset = BytesToSamples(dwLoopStart);
        dwEndBufferOffset = BytesToSamples(dwLoopStart + pSettings->m_dwLoopLength);
        m_dwStatus |= MCPX_VOICESTATUS_LOOPING;
    }
    else
    {
        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_LOOP_OFF, NV1BA0_PIO_SET_VOICE_CFG_FMT_LOOP);
        dwLoopBackOffset = 0;
        dwEndBufferOffset = BytesToSamples(pSettings->m_dwPlayLength);
        m_dwStatus &= ~MCPX_VOICESTATUS_LOOPING;
    }

    dwEndBufferOffset--;

    dwIncrement = pSettings->m_fmt.wBitsPerSample * 2 / 8;

    MCPX_CHECK_VOICE_FIFO(7 * m_bVoiceCount);

    for(i = 0; i < m_bVoiceCount; i++)
    {
        MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
        MCPX_VOICE_WRITE(VoiceLock, MCPX_VOICE_LOCK_ON);
        MCPX_VOICE_WRITE(SetVoiceCfgFMT, GetVoiceCfgFMT(i));
        MCPX_VOICE_WRITE(SetVoiceCfgBufBase, m_dwBufferBase + (dwIncrement * i));
        MCPX_VOICE_WRITE(SetVoiceCfgBufEBO, dwEndBufferOffset);
        MCPX_VOICE_WRITE(SetVoiceCfgBufLBO, dwLoopBackOffset);
        MCPX_VOICE_WRITE(VoiceLock, MCPX_VOICE_LOCK_OFF);
    }

    irql.Lower();

    ActivateVoice();

    RemoveDeferredCommand(0);
}

// Address: 0x001A4212
// Status: matching
void CMcpxBuffer::PlayFromPosition(DWORD dwPosition, DWORD dwFlags)
{
    MCPX_VOICE_VOLUME Volume;
    DWORD dwState;
    CIrql irql;
    DWORD i;

    memset(&Volume, 0xFF, sizeof(Volume));

    irql.Raise();

    m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_LOOP_ON, NV1BA0_PIO_SET_VOICE_CFG_FMT_LOOP);

    MCPX_CHECK_VOICE_FIFO(10 * m_bVoiceCount);

    for(i = 0; i < m_bVoiceCount; i++)
    {
        MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
        MCPX_VOICE_WRITE(VoiceLock, MCPX_VOICE_LOCK_ON);
        MCPX_VOICE_WRITE(SetVoiceCfgFMT, GetVoiceCfgFMT(i));
        MCPX_VOICE_WRITE(SetVoiceTarVOLA, Volume.TarVOLA[i]);
        MCPX_VOICE_WRITE(SetVoiceTarVOLB, Volume.TarVOLB[i]);
        MCPX_VOICE_WRITE(SetVoiceTarVOLC, Volume.TarVOLC[i]);
        MCPX_VOICE_WRITE(SetVoiceCfgBufBase, m_dwBufferBase);
        MCPX_VOICE_WRITE(SetVoiceCfgBufEBO, MCPX_HW_FRAME_SIZE_SAMPLES);
        MCPX_VOICE_WRITE(SetVoiceCfgBufLBO, 0);
        MCPX_VOICE_WRITE(VoiceLock, MCPX_VOICE_LOCK_OFF);
    }

    irql.Lower();

    ActivateVoice();

    do
    {
        MCPX_VOICE_STRUCT_READ(m_ahVoices[m_bVoiceCount - 1], NV_PAVS_VOICE_PAR_STATE, &dwState);
    }
    while(MCPX_GET_REG_VALUE(dwState, NV_PAVS_VOICE_PAR_STATE_NEW_VOICE));

    PlayFromCurrent(dwFlags);

    irql.Raise();

    ConvertVolumeValues(&Volume);

    dwPosition = BytesToSamples(dwPosition);

    MCPX_CHECK_VOICE_FIFO(7 * m_bVoiceCount);

    for(i = 0; i < m_bVoiceCount; i++)
    {
        MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
        MCPX_VOICE_WRITE(VoiceLock, MCPX_VOICE_LOCK_ON);
        MCPX_VOICE_WRITE(SetVoiceTarVOLA, Volume.TarVOLA[i]);
        MCPX_VOICE_WRITE(SetVoiceTarVOLB, Volume.TarVOLB[i]);
        MCPX_VOICE_WRITE(SetVoiceTarVOLC, Volume.TarVOLC[i]);
        MCPX_VOICE_WRITE(SetVoiceBufCBO, dwPosition);
        MCPX_VOICE_WRITE(VoiceLock, MCPX_VOICE_LOCK_OFF);
    }

    irql.Lower();
}

// Address: 0x001A4391
// Status: matching
HRESULT CMcpxBuffer::GetStatus(LPDWORD pdwStatus)
{
    AutoIrql();

    *pdwStatus = 0;

    if(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED)
    {
        if(m_dwStatus & (MCPX_VOICESTATUS_ACTIVE | MCPX_VOICESTATUS_VOICEOFF))
        {
            *pdwStatus |= DSBSTATUS_PLAYING;

            if(m_dwStatus & MCPX_VOICESTATUS_LOOPING)
            {
                *pdwStatus |= DSBSTATUS_LOOPING;
            }
        }
    }

    return DS_OK;
}

// Address: 0x001A43DA
// Status: matching
HRESULT CMcpxBuffer::GetCurrentPosition(LPDWORD pdwPlayCursor, LPDWORD pdwWriteCursor)
{
    DWORD dwPlayCursor;
    DWORD dwFrameSize;
    AutoIrql();

    if((m_dwStatus & MCPX_VOICESTATUS_ACTIVEMASK) == MCPX_VOICESTATUS_ACTIVEMASK)
    {
        dwPlayCursor = GetSslPosition();

        if(pdwPlayCursor)
        {
            *pdwPlayCursor = dwPlayCursor;
        }

        if(pdwWriteCursor)
        {
            dwFrameSize = SamplesToBytes(MCPX_HW_FRAME_SIZE_SAMPLES);

            if(dwFrameSize < m_pBufferSettings->m_fmt.nBlockAlign)
            {
                dwFrameSize = m_pBufferSettings->m_fmt.nBlockAlign;
            }

            *pdwWriteCursor = dwPlayCursor + dwFrameSize;

            if((m_dwStatus & MCPX_VOICESTATUS_LOOPING) && (dwPlayCursor >= m_pBufferSettings->m_dwLoopStart) && (dwPlayCursor < m_pBufferSettings->m_dwLoopStart + m_pBufferSettings->m_dwLoopLength))
            {
                *pdwWriteCursor %= m_pBufferSettings->m_dwLoopLength;
                *pdwWriteCursor += m_pBufferSettings->m_dwLoopStart;
            }
            else
            {
                *pdwWriteCursor %= m_pBufferSettings->m_dwBufferSize;
            }
        }
    }
    else
    {
        if(pdwPlayCursor)
        {
            *pdwPlayCursor = m_dwCachedPlayCursor;
        }

        if(pdwWriteCursor)
        {
            *pdwWriteCursor = m_dwCachedPlayCursor;
        }
    }

    return S_OK;
}

// Address: 0x001A44B3
// Status: matching
BOOL CMcpxBuffer::ServiceVoiceInterrupt(void)
{
    BOOL fHandled;

    if(fHandled = m_Notifier.GetStatus(3))
    {
        m_Notifier.SetStatus(3, FALSE);

        DeactivateVoice(FALSE);

        if(m_pBufferSettings->m_dwFlags & DSBCAPS_LOCDEFER)
        {
            ScheduleDeferredCommand(0, 0, 0);
        }
    }

    return fHandled;
}

// Signals the notification events that lie before the given position.
// Address: 0x001A44F9
// Status: matching
void CMcpxBuffer::NotifyToPosition(DWORD dwPlayCursor, BOOL fSignal)
{
    while(m_dwNextNotifyIndex < m_pBufferSettings->m_dwNotifyCount)
    {
        if(DSBPN_OFFSETSTOP == m_pBufferSettings->m_paNotifies[m_dwNextNotifyIndex].dwOffset)
        {
            break;
        }
        else if(m_pBufferSettings->m_paNotifies[m_dwNextNotifyIndex].dwOffset >= dwPlayCursor)
        {
            break;
        }

        if(fSignal)
        {
            NtSetEvent(m_pBufferSettings->m_paNotifies[m_dwNextNotifyIndex].hEventNotify, NULL);
        }

        m_dwNextNotifyIndex++;
    }

    m_dwLastNotifyPosition = dwPlayCursor;
}

// Signals the notifications set at the end of the buffer.
// Address: 0x001A455A
// Status: matching
void CMcpxBuffer::NotifyStop(void)
{
    DWORD i;

    for(i = m_pBufferSettings->m_dwNotifyCount; i > 0; i--)
    {
        if(DSBPN_OFFSETSTOP != m_pBufferSettings->m_paNotifies[i - 1].dwOffset)
        {
            break;
        }

        NtSetEvent(m_pBufferSettings->m_paNotifies[i - 1].hEventNotify, NULL);
    }
}

// Address: 0x001A46F0
// Status: matching
HRESULT CMcpxBuffer::Stop(DWORD dwFlags)
{
    HRESULT hr = S_OK;

    if((m_dwStatus & MCPX_VOICESTATUS_ACTIVEMASK) == MCPX_VOICESTATUS_ACTIVEMASK)
    {
        if(dwFlags & DSBSTOPEX_ENVELOPE_)
        {
            if(!(m_dwStatus & MCPX_VOICESTATUS_NOTEOFF))
            {
                if(dwFlags & DSBSTOPEX_RELEASEWAVEFORM_)
                {
                    if((m_dwStatus & MCPX_VOICESTATUS_LOOPINGMASK) == MCPX_VOICESTATUS_LOOPINGMASK)
                    {
                        hr = Play(0);
                    }
                }

                if(SUCCEEDED(hr))
                {
                    ReleaseVoice();
                }
            }
        }
        else
        {
            if(!(m_pBufferSettings->m_dwFlags & DSBCAPS_SUBMIXMASK))
            {
                GetCurrentPosition(&m_dwCachedPlayCursor, NULL);
            }

            DeactivateVoice(FALSE);
            OnPositionDelta();
        }
    }

    return hr;
}

// Address: 0x001A4AED
// Status: matching
HRESULT CMcpxBuffer::Initialize(void)
{
    HRESULT hr;

    hr = CMcpxVoiceClient::Initialize(FALSE);

    if(SUCCEEDED(hr) && !(m_pBufferSettings->m_dwFlags & DSBCAPS_LOCDEFER))
    {
        hr = AllocateBufferResources();
    }

    return hr;
}

// Address: 0x001A4B11
// Status: matching
HRESULT CMcpxBuffer::SetBufferData(void)
{
    HRESULT hr = DS_OK;

    m_dwCachedPlayCursor = 0;

    if(!(m_pBufferSettings->m_dwFlags & DSBCAPS_LOCDEFER))
    {
        hr = AllocateBufferResources();
    }

    return hr;
}

// Address: 0x001A48BF
// Status: matching
HRESULT CMcpxBuffer::AllocateBufferResources(void)
{
    HRESULT hr;

    hr = AllocateVoiceResources();

    if(SUCCEEDED(hr) && !(m_pBufferSettings->m_dwFlags & DSBCAPS_MIXIN))
    {
        if(m_pBufferSettings->m_dwFlags & DSBCAPS_FXIN)
        {
            MapEffectsBuffer();
        }
        else if(m_pBufferSettings->m_pvBufferData && m_pBufferSettings->m_dwBufferSize)
        {
            hr = MapInputBuffer();
        }
    }

    return hr;
}

// Address: 0x001A490D
// Status: matching
HRESULT CMcpxBuffer::Play(DWORD dwFlags)
{
    DWORD dwCurrentBufferOffset;
    HRESULT hr;

    hr = AllocateBufferResources();

    if(SUCCEEDED(hr))
    {
        if(m_pBufferSettings->m_dwFlags & DSBCAPS_MIXIN)
        {
            ActivateVoice();
        }
        else
        {
            if(!(dwFlags & DSBPLAY_FROMSTART_) && !(m_dwStatus & MCPX_VOICESTATUS_ACTIVE))
            {
                dwCurrentBufferOffset = m_dwCachedPlayCursor;
            }
            else
            {
                dwCurrentBufferOffset = 0;
            }

            m_dwCachedPlayCursor = 0;

            if(dwCurrentBufferOffset)
            {
                PlayFromPosition(dwCurrentBufferOffset, dwFlags);
            }
            else
            {
                PlayFromCurrent(dwFlags);
            }

            if(m_pBufferSettings->m_dwNotifyCount)
            {
                ScheduleDeferredCommand(1, 0, 0);
            }
        }
    }

    return hr;
}
