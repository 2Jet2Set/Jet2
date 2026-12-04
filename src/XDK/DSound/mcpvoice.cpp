// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound MCPX voice object, checked against the 4134 XBE. The 3D helper
   objects are created from the listener bases of CMcpxAPU. */
#include "segments.h"
#include "mcpx.h"
#include "autoirql.inl"

using namespace DirectSound;

namespace DirectSound
{
    class CFpState
    {
    public:
        void Save(void);
        void Restore(void);
    };

    class CAutoFpState : private CFpState
    {
    public:
        CAutoFpState(void) { Save(); }
        ~CAutoFpState(void) { Restore(); }
    };
}

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define MCPX_VOICESTATUS_ALLPAUSEDMASK 0x0404
#define MCPX_VOICE_LOCK_ON_ 1
#define MCPX_VOICE_LOCK_OFF_ 0
#define MCPX_PIO_METHOD_QUEUE_CLEAR 32

// Bit layouts of the cached voice registers touched by the LFO and envelope
// generators (nv_papu.h). 4134 caches them as bit fields, which is why the
// compiled updates are xor/and/xor sequences.
struct MCPX_CFG_MISC_BITS
{
    DWORD EF_RELEASERATE : 12;
    DWORD : 2;
    DWORD LFOA_DELAYMODE : 1;
    DWORD LFOF_DELAYMODE : 1;
    DWORD : 16;
};

struct MCPX_CFG_LFODLY_BITS
{
    DWORD LFOADLY : 15;
    DWORD : 1;
    DWORD LFOFDLY : 15;
    DWORD : 1;
};

struct MCPX_LFO_ENV_BITS
{
    DWORD EA_RELEASERATE : 12;
    DWORD LFOADLT : 10;
    DWORD LFOFDLT : 10;
};

struct MCPX_LFO_MOD_BITS
{
    BYTE LFOAAM;
    BYTE LFOAFM;
    BYTE LFOAFC;
    BYTE LFOFFM;
};

struct MCPX_CFG_ENV0_BITS
{
    DWORD EA_ATTACKRATE : 12;
    DWORD EA_DELAYTIME : 12;
    DWORD EF_PITCHSCALE : 8;
};

struct MCPX_CFG_ENV_BITS
{
    DWORD DECAYRATE_OR_ATTACKRATE : 12;
    DWORD HOLDTIME_OR_DELAYTIME : 12;
    DWORD LEVEL_OR_SCALE : 8;
};

struct MCPX_VOICE_ON_BITS
{
    DWORD : 24;
    DWORD ENVF : 4;
    DWORD ENVA : 4;
};

#define MCPX_BITS(type, reg) (*(type *)&(reg))


// Address: 0x001A35FB
// Status: matching
// DirectSound::CMcpxNotifier::Initialize, inline in mcpx.h: the copy this object keeps.

// Address: 0x001A287F
// Status: matching
// DirectSound::CMcpxNotifier::Reset, inline in mcpx.h: the copy this object keeps.

// Address: 0x001A3619
// Status: matching
// DirectSound::CMcpxVoiceNotifier::Initialize, inline in mcpx.h: the copy this object keeps.

// Address: 0x001A289B
// Status: matching
// DirectSound::CMcpxVoiceClient::SamplesToBytes, inline in mcpx.h: the copy this object keeps.

// Address: 0x001A3CA4
// Status: matching
CMcpxVoiceClient::CMcpxVoiceClient(CMcpxAPU *pMcpxApu, CDirectSoundVoiceSettings *pSettings)
{
    DWORD i;

    m_pMcpxApu = ADDREF(pMcpxApu);
    m_pSettings = ADDREF(pSettings);

    m_dw3dMode = DS3DMODE_NORMAL;

    InitializeListHead(&m_leActiveVoice);
    InitializeListHead(&m_lePendingInactiveVoice);
    InitializeListHead(&m_leSourceVoice);
    InitializeListHead(&m_lstSourceVoices);

    m_bVoiceList = MCPX_VOICELIST_INVALID;

    for(i = 0; i < NUMELMS(m_ahVoices); i++)
    {
        m_ahVoices[i] = MCPX_VOICE_HANDLE_INVALID;
    }
}

// Address: 0x001A3630
// Status: matching
CMcpxVoiceClient::~CMcpxVoiceClient(void)
{
    // Disconnect from any submix.
    DisconnectVoice();

    // Release object references.
    DELETE(m_pHrtfSource);
    DELETE(m_pI3dl2Source);

    RELEASE(m_pSettings);
    RELEASE(m_pMcpxApu);
}

// Address: 0x001A3D0C
// Status: matching
// DirectSound::CMcpxVoiceClient::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x001A28BC
// Status: matching
HRESULT CMcpxVoiceClient::Initialize(BOOL fStream)
{
    HRESULT hr = DS_OK;

    // Setup voice for buffer or stream mode.
    if(fStream)
    {
        m_RegCache.CfgFMT |= MCPX_MAKE_REG_VALUE(NV1BA0_PIO_SET_VOICE_CFG_FMT_DATA_TYPE_STREAM, NV1BA0_PIO_SET_VOICE_CFG_FMT_DATA_TYPE);
    }

    // MIXIN-only values.
    if(m_pSettings->m_dwFlags & DSBCAPS_MIXIN)
    {
        m_RegCache.CfgFMT |= MCPX_MAKE_REG_VALUE(DSMIXBIN_SUBMIX, NV_PAVS_VOICE_CFG_FMT_MULTIPASS_BIN__ALIAS__);
        m_RegCache.CfgFMT |= MCPX_MAKE_REG_VALUE(NV1BA0_PIO_SET_VOICE_CFG_FMT_MULTIPASS_ON, NV1BA0_PIO_SET_VOICE_CFG_FMT_MULTIPASS);
        m_RegCache.CfgFMT |= MCPX_MAKE_REG_VALUE(NV_PAVS_VOICE_CFG_FMT_CLEAR_MIX_TRUE, NV_PAVS_VOICE_CFG_FMT_CLEAR_MIX);
    }

    // Interrupts for streams.
    if(fStream)
    {
        m_RegCache.CfgMISC |= MCPX_MAKE_REG_VALUE(NV1BA0_PIO_SET_VOICE_CFG_MISC_NOTIFY_INTERRUPT_ENABLE, NV1BA0_PIO_SET_VOICE_CFG_MISC_NOTIFY_INTERRUPT);
    }

    // Filter and SRC headroom.
    if(m_pSettings->m_dwFlags & DSBCAPS_SUBMIXMASK)
    {
        m_RegCache.CfgFMT |= MCPX_MAKE_REG_VALUE(NV_PAVS_VOICE_CFG_FMT_HEADROOM_SRC0_FLT0, NV1BA0_PIO_SET_VOICE_CFG_FMT_HEADROOM);
    }
    else
    {
        m_RegCache.CfgFMT |= MCPX_MAKE_REG_VALUE(NV_PAVS_VOICE_CFG_FMT_HEADROOM_SRC1_FLT3, NV1BA0_PIO_SET_VOICE_CFG_FMT_HEADROOM);
    }

    // Voice format; a MIXIN voice just needs a voice count of 1.
    if(m_pSettings->m_dwFlags & DSBCAPS_MIXIN)
    {
        m_bVoiceCount = 1;
    }
    else
    {
        hr = SetFormat();
    }

    // Allocate the 3D helper objects.
    if(SUCCEEDED(hr) && (m_pSettings->m_dwFlags & DSBCAPS_CTRL3D))
    {
        hr = HRFROMP(m_pHrtfSource = NEW(CHrtfSource(*m_pMcpxApu, *m_pSettings->m_p3dParams)));

        if(SUCCEEDED(hr))
        {
            hr = HRFROMP(m_pI3dl2Source = NEW(CI3dl2Source(*m_pMcpxApu, m_pSettings->m_p3dParams->I3dl2Params)));
        }
    }

    return hr;
}

// Address: 0x001A29B4
// Status: matching
HRESULT CMcpxVoiceClient::SetFormat(void)
{
    HRESULT hr = DS_OK;
    BYTE bVoiceCount;
    DWORD i;
    AutoIrql();

    // Update the number of hardware voices used by the object.
    bVoiceCount = ((m_pSettings->m_fmt.nChannels - 1) >> 1) + 1;

    if(bVoiceCount != m_bVoiceCount)
    {
        if(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED)
        {
            hr = DSERR_INVALIDCALL;
        }
        else
        {
            m_bVoiceCount = bVoiceCount;
        }
    }

    // Create the format mask.
    if(SUCCEEDED(hr))
    {
        switch(m_pSettings->m_fmt.wFormatTag)
        {
            case WAVE_FORMAT_PCM:
                switch(m_pSettings->m_fmt.wBitsPerSample)
                {
                    case 8:
                        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE_U8, NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE);
                        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE_B8, NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE);
                        break;

                    case 16:
                        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE_S16, NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE);
                        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE_B16, NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE);
                        break;

                    case 24:
                        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE_S24, NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE);
                        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE_B32, NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE);
                        break;

                    case 32:
                        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE_S32, NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE);
                        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE_B32, NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE);
                        break;

                    default:
                        break;
                }
                break;

            case WAVE_FORMAT_XBOX_ADPCM:
                m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE_ADPCM, NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE);
                m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE_ADPCM, NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE);
                break;

            default:
                break;
        }
    }

    // Samples per block (overlaps the multipass bin alias of mixin buffers).
    if(SUCCEEDED(hr))
    {
        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, m_pSettings->m_fmt.nChannels - 1, NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLES_PER_BLOCK);
    }

    // Stereo for more than one channel.
    if(SUCCEEDED(hr))
    {
        if(1 == m_pSettings->m_fmt.nChannels)
        {
            m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_STEREO_DISABLE, NV1BA0_PIO_SET_VOICE_CFG_FMT_STEREO);
        }
        else
        {
            m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_STEREO_ENABLE, NV1BA0_PIO_SET_VOICE_CFG_FMT_STEREO);
        }
    }

    // Update voice registers.
    if(SUCCEEDED(hr) && (m_dwStatus & MCPX_VOICESTATUS_ALLOCATED))
    {
        MCPX_CHECK_VOICE_FIFO(2 * m_bVoiceCount);

        for(i = 0; i < m_bVoiceCount; i++)
        {
            MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
            MCPX_VOICE_WRITE(SetVoiceCfgFMT, GetVoiceCfgFMT(i));
        }
    }

    return hr;
}

// Allocates the hardware voices and programs their initial state.
// Address: 0x001A368A
// Status: matching
HRESULT CMcpxVoiceClient::AllocateVoiceResources(void)
{
    HRESULT hr = DS_OK;
    DWORD dwVoiceBins;
    DWORD dwPitch;
    MCPX_VOICE_VOLUME Volume;
    DWORD i;
    AutoIrql();

    if(!(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED))
    {
        hr = m_pMcpxApu->AllocateVoices(this);

        if(SUCCEEDED(hr))
        {
            m_Notifier.Initialize(m_ahVoices[0]);

            m_dwStatus |= MCPX_VOICESTATUS_ALLOCATED;

            ConvertMixBinValues(&dwVoiceBins, &m_RegCache.CfgFMT);
            ConvertVolumeValues(&Volume);
            ConvertPitchValue(&dwPitch);

            for(i = 0; i < m_bVoiceCount; i++)
            {
                MCPX_CHECK_VOICE_FIFO(18);

                MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
                MCPX_VOICE_WRITE(SetVoiceCfgFMT, GetVoiceCfgFMT(i));
                MCPX_VOICE_WRITE(SetVoiceCfgMISC, m_RegCache.CfgMISC);
                MCPX_VOICE_WRITE(SetVoiceCfgENV0, m_RegCache.CfgENV0);
                MCPX_VOICE_WRITE(SetVoiceCfgENVA, m_RegCache.CfgENVA);
                MCPX_VOICE_WRITE(SetVoiceCfgENV1, m_RegCache.CfgENV1);
                MCPX_VOICE_WRITE(SetVoiceCfgENVF, m_RegCache.CfgENVF);
                MCPX_VOICE_WRITE(SetVoiceCfgLFODLY, m_RegCache.CfgLFODLY);
                MCPX_VOICE_WRITE(SetVoiceLFOENV, m_RegCache.LFOENV);
                MCPX_VOICE_WRITE(SetVoiceLFOMOD, m_RegCache.LFOMOD);
                MCPX_VOICE_WRITE(SetVoiceTarFCA, m_RegCache.TarFCA);
                MCPX_VOICE_WRITE(SetVoiceTarFCB, m_RegCache.TarFCB);
                MCPX_VOICE_WRITE(SetVoiceCfgVBIN, dwVoiceBins);
                MCPX_VOICE_WRITE(SetVoiceTarVOLA, Volume.TarVOLA[i]);
                MCPX_VOICE_WRITE(SetVoiceTarVOLB, Volume.TarVOLB[i]);
                MCPX_VOICE_WRITE(SetVoiceTarVOLC, Volume.TarVOLC[i]);
                MCPX_VOICE_WRITE(SetVoiceTarPitch, dwPitch);
                MCPX_VOICE_WRITE(SetVoiceTarHRTF, 0xFFFF);
            }

            if(m_pSettings->m_dwFlags & DSBCAPS_CTRL3D)
            {
                m_pHrtfSource->GetHrtfFilterPair();
                LoadHrtfFilter();
            }
        }
    }

    return hr;
}

// Address: 0x001A2AC7
// Status: matching
void CMcpxVoiceClient::ReleaseVoiceResources(void)
{
    AutoIrql();

    if(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED)
    {
        m_Notifier.Free();

        m_pMcpxApu->FreeVoices(this);

        m_dwStatus &= MCPX_VOICESTATUS_PERSIST;
    }
}

// Address: 0x001A3804
// Status: matching
HRESULT CMcpxVoiceClient::SetMixBins(void)
{
    DWORD dwVoiceBins;
    MCPX_VOICE_VOLUME Volume;
    DWORD i;
    AutoIrql();

    if(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED)
    {
        ConvertMixBinValues(&dwVoiceBins, &m_RegCache.CfgFMT);
        ConvertVolumeValues(&Volume);

        MCPX_CHECK_VOICE_FIFO(8 * m_bVoiceCount);

        for(i = 0; i < m_bVoiceCount; i++)
        {
            MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
            MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_ON);
            MCPX_VOICE_WRITE(SetVoiceCfgVBIN, dwVoiceBins);
            MCPX_VOICE_WRITE(SetVoiceCfgFMT, GetVoiceCfgFMT(i));
            MCPX_VOICE_WRITE(SetVoiceTarVOLA, Volume.TarVOLA[i]);
            MCPX_VOICE_WRITE(SetVoiceTarVOLB, Volume.TarVOLB[i]);
            MCPX_VOICE_WRITE(SetVoiceTarVOLC, Volume.TarVOLC[i]);
            MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_OFF);
        }
    }

    return DS_OK;
}

// Packs the voice's mixbin indices into the VBIN and format registers. The mixbin
// bytes are widened to DWORD before the shift: with the byte shifted as an int, VC7 keeps i < 6 as the second loop's
// test instead of replacing it by the shift count (cmp ecx, 0x1f).
// Address: 0x001A2B09
// Status: matching
void CMcpxVoiceClient::ConvertMixBinValues(LPDWORD pdwVoiceBins, LPDWORD pdwVoiceFormat)
{
    DWORD i;

    // The MCP-X stores mixbin indices as 5-bit fields spread over 30 bits of
    // the VBIN register and 10 bits of the format register. Only the mixbins
    // in use are packed.
    *pdwVoiceBins = 0;

    for(i = 0; i < 3 && i < m_pSettings->m_dwMixBinCount; i++)
    {
        *pdwVoiceBins |= (DWORD)m_pSettings->m_abMixBins[i] << (i * 5);
    }

    for(; i < 6 && i < m_pSettings->m_dwMixBinCount; i++)
    {
        *pdwVoiceBins |= (DWORD)m_pSettings->m_abMixBins[i] << ((i * 5) + 1);
    }

    *pdwVoiceFormat &= ~0x3FF;

    for(; i < 8 && i < m_pSettings->m_dwMixBinCount; i++)
    {
        *pdwVoiceFormat |= (DWORD)m_pSettings->m_abMixBins[i] << ((i - 6) * 5);
    }
}

// Address: 0x001A38C5
// Status: matching
HRESULT CMcpxVoiceClient::SetVolume(void)
{
    MCPX_VOICE_VOLUME Volume;
    DWORD i;
    AutoIrql();

    if(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED)
    {
        ConvertVolumeValues(&Volume);

        MCPX_CHECK_VOICE_FIFO(6 * m_bVoiceCount);

        for(i = 0; i < m_bVoiceCount; i++)
        {
            MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
            MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_ON);
            MCPX_VOICE_WRITE(SetVoiceTarVOLA, Volume.TarVOLA[i]);
            MCPX_VOICE_WRITE(SetVoiceTarVOLB, Volume.TarVOLB[i]);
            MCPX_VOICE_WRITE(SetVoiceTarVOLC, Volume.TarVOLC[i]);
            MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_OFF);
        }
    }

    return DS_OK;
}

// Address: 0x001A2B85
// Status: matching
void CMcpxVoiceClient::ConvertVolumeValues(LPMCPX_VOICE_VOLUME pVolumeRegisters)
{
    static const DWORD dwMcpxMaxAttenuation = MCPX_GET_REG_VALUE(~0UL, NV_PAVS_VOICE_TAR_VOLA_VOLUME0);
    DWORD adwVolumes[MCPX_HW_MAX_VOICE_MIXBINS];
    BOOL f3dVolume = FALSE;
    LONG l3dVolume;
    LONG l3dFrontDirect;
    LONG l3dRearDirect;
    LONG l3dReverbSend;
    DWORD dwPerVoiceBins;
    DWORD dwVoiceIndex;
    DWORD i;

    // Generic 3D volume, front and rear direct paths and the reverb send are
    // calculated separately: the generic volume goes to every mixbin, front
    // and rear to their speakers, the reverb to the I3DL2 mixbin.
    if(m_pSettings->m_dwFlags & DSBCAPS_CTRL3D)
    {
        if(DS3DMODE_DISABLE != m_pSettings->m_p3dParams->HrtfParams.dwMode)
        {
            l3dVolume = m_pHrtfSource->m_3dVoiceData.lDistanceVolume + m_pHrtfSource->m_3dVoiceData.lConeVolume;

            l3dFrontDirect = l3dVolume + m_pHrtfSource->m_3dVoiceData.lFrontVolume + m_pI3dl2Source->m_I3dl2Data.lDirect;
            l3dFrontDirect = min(l3dFrontDirect, 0);

            l3dRearDirect = l3dVolume + m_pHrtfSource->m_3dVoiceData.lRearVolume + m_pI3dl2Source->m_I3dl2Data.lDirect;
            l3dRearDirect = min(l3dRearDirect, 0);

            l3dReverbSend = l3dVolume + m_pI3dl2Source->m_I3dl2Data.lSource;
            l3dReverbSend = min(l3dReverbSend, 0);

            f3dVolume = TRUE;
        }
    }

    // A multichannel voice mutes the mixbins that belong to its other
    // hardware voices, since they all point at the same mixbins.
    dwPerVoiceBins = m_pSettings->m_dwMixBinCount / m_bVoiceCount;

    for(dwVoiceIndex = 0; dwVoiceIndex < m_bVoiceCount; dwVoiceIndex++)
    {
        for(i = 0; i < NUMELMS(adwVolumes); i++)
        {
            if((i < (dwPerVoiceBins * dwVoiceIndex)) || (i >= (dwPerVoiceBins * (dwVoiceIndex + 1))))
            {
                adwVolumes[i] = dwMcpxMaxAttenuation;
                continue;
            }

            // Global voice volume combined with the mixbin volume.
            adwVolumes[i] = -m_pSettings->m_lVolume;
            adwVolumes[i] -= m_pSettings->m_alMixBinVolumes[m_pSettings->m_abMixBins[i]];

            // 3D attenuation.
            if(f3dVolume)
            {
                switch(m_pSettings->m_abMixBins[i])
                {
                    case DSMIXBIN_3D_FRONT_LEFT:
                    case DSMIXBIN_3D_FRONT_RIGHT:
                        adwVolumes[i] -= l3dFrontDirect;
                        break;

                    case DSMIXBIN_3D_BACK_LEFT:
                    case DSMIXBIN_3D_BACK_RIGHT:
                        adwVolumes[i] -= l3dRearDirect;
                        break;

                    case DSMIXBIN_I3DL2:
                        adwVolumes[i] -= l3dReverbSend;
                        break;

                    default:
                        adwVolumes[i] -= l3dVolume;
                        break;
                }
            }

            // Convert to register format.
            adwVolumes[i] <<= 6;
            adwVolumes[i] /= 100;

            CHECKRANGE(adwVolumes[i], 0, dwMcpxMaxAttenuation);
        }

        pVolumeRegisters->TarVOLA[dwVoiceIndex] = MCPX_MAKE_REG_VALUE(adwVolumes[0], NV1BA0_PIO_SET_VOICE_TAR_VOLA_VOLUME0);
        pVolumeRegisters->TarVOLA[dwVoiceIndex] |= MCPX_MAKE_REG_VALUE(adwVolumes[1], NV1BA0_PIO_SET_VOICE_TAR_VOLA_VOLUME1);
        pVolumeRegisters->TarVOLA[dwVoiceIndex] |= MCPX_MAKE_REG_VALUE(adwVolumes[6], NV1BA0_PIO_SET_VOICE_TAR_VOLA_VOLUME6_B3_0);
        pVolumeRegisters->TarVOLA[dwVoiceIndex] |= MCPX_MAKE_REG_VALUE(adwVolumes[7], NV1BA0_PIO_SET_VOICE_TAR_VOLA_VOLUME7_B3_0);

        pVolumeRegisters->TarVOLB[dwVoiceIndex] = MCPX_MAKE_REG_VALUE(adwVolumes[2], NV1BA0_PIO_SET_VOICE_TAR_VOLB_VOLUME2);
        pVolumeRegisters->TarVOLB[dwVoiceIndex] |= MCPX_MAKE_REG_VALUE(adwVolumes[3], NV1BA0_PIO_SET_VOICE_TAR_VOLB_VOLUME3);
        pVolumeRegisters->TarVOLB[dwVoiceIndex] |= MCPX_MAKE_REG_VALUE(adwVolumes[6] >> 4, NV1BA0_PIO_SET_VOICE_TAR_VOLB_VOLUME6_B7_4);
        pVolumeRegisters->TarVOLB[dwVoiceIndex] |= MCPX_MAKE_REG_VALUE(adwVolumes[7] >> 4, NV1BA0_PIO_SET_VOICE_TAR_VOLB_VOLUME7_B7_4);

        pVolumeRegisters->TarVOLC[dwVoiceIndex] = MCPX_MAKE_REG_VALUE(adwVolumes[4], NV1BA0_PIO_SET_VOICE_TAR_VOLC_VOLUME4);
        pVolumeRegisters->TarVOLC[dwVoiceIndex] |= MCPX_MAKE_REG_VALUE(adwVolumes[5], NV1BA0_PIO_SET_VOICE_TAR_VOLC_VOLUME5);
        pVolumeRegisters->TarVOLC[dwVoiceIndex] |= MCPX_MAKE_REG_VALUE(adwVolumes[6] >> 8, NV1BA0_PIO_SET_VOICE_TAR_VOLC_VOLUME6_B11_8);
        pVolumeRegisters->TarVOLC[dwVoiceIndex] |= MCPX_MAKE_REG_VALUE(adwVolumes[7] >> 8, NV1BA0_PIO_SET_VOICE_TAR_VOLC_VOLUME7_B11_8);
    }
}

// Address: 0x001A395D
// Status: matching
HRESULT CMcpxVoiceClient::SetPitch(void)
{
    PLIST_ENTRY pleSourceVoice;
    CMcpxVoiceClient *pSourceVoice;
    DWORD dwPitch;
    DWORD i;
    AutoIrql();

    // A submix destination cannot change its own pitch; the pitch of all its
    // source voices is updated instead.
    if(m_pSettings->m_dwFlags & DSBCAPS_SUBMIXMASK)
    {
        for(pleSourceVoice = m_lstSourceVoices.Flink; pleSourceVoice != &m_lstSourceVoices; pleSourceVoice = pleSourceVoice->Flink)
        {
            pSourceVoice = CONTAINING_RECORD(pleSourceVoice, CMcpxVoiceClient, m_leSourceVoice);
            pSourceVoice->SetPitch();
        }
    }
    else if(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED)
    {
        ConvertPitchValue(&dwPitch);

        MCPX_CHECK_VOICE_FIFO(2 * m_bVoiceCount);

        for(i = 0; i < m_bVoiceCount; i++)
        {
            MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
            MCPX_VOICE_WRITE(SetVoiceTarPitch, dwPitch);
        }
    }

    return DS_OK;
}

// Address: 0x001A2D49
// Status: matching
void CMcpxVoiceClient::ConvertPitchValue(LPDWORD pdwPitch)
{
    CMcpxBuffer *pSubMixDestination;
    LONG lPitch;

    // A submix destination locks its pitch at 0; its source voices read it.
    if(m_pSettings->m_dwFlags & DSBCAPS_SUBMIXMASK)
    {
        lPitch = 0;
    }
    else
    {
        lPitch = m_pSettings->m_lPitch;

        if(m_pSettings->m_dwFlags & DSBCAPS_CTRL3D)
        {
            if(DS3DMODE_DISABLE != m_pSettings->m_p3dParams->HrtfParams.dwMode)
            {
                lPitch += m_pHrtfSource->m_3dVoiceData.lDopplerPitch;
            }
        }

        if(pSubMixDestination = GetSubMixDestination())
        {
            lPitch += pSubMixDestination->m_pBufferSettings->m_lPitch;

            if(pSubMixDestination->m_pBufferSettings->m_dwFlags & DSBCAPS_CTRL3D)
            {
                if(DS3DMODE_DISABLE != pSubMixDestination->m_pBufferSettings->m_p3dParams->HrtfParams.dwMode)
                {
                    lPitch += pSubMixDestination->m_pHrtfSource->m_3dVoiceData.lDopplerPitch;
                }
            }
        }

        CHECKRANGE(lPitch, DSBPITCH_MIN, DSBPITCH_MAX);
    }

    *pdwPitch = MCPX_MAKE_REG_VALUE(lPitch, NV1BA0_PIO_SET_VOICE_TAR_PITCH_STEP);
}

// Picks the voice list a voice belongs to and the voice it follows in that list.
// Address: 0x001A2DCB
// Status: matching
void CMcpxVoiceClient::GetAntecedentVoice(LPBYTE pbVoiceList, CMcpxVoiceClient **ppAntecedentVoice)
{
    CMcpxVoiceClient *pSubMixDestination;
    PLIST_ENTRY pleAntecedentVoice;

    if(pSubMixDestination = GetSubMixDestination())
    {
        *pbVoiceList = 2;
        pleAntecedentVoice = pSubMixDestination->m_leActiveVoice.Blink;

        if(&m_pMcpxApu->m_alstActiveVoices[2] == pleAntecedentVoice)
        {
            *ppAntecedentVoice = NULL;
        }
        else
        {
            *ppAntecedentVoice = CONTAINING_RECORD(pleAntecedentVoice, CMcpxVoiceClient, m_leActiveVoice);
        }
    }
    else if(m_pSettings->m_dwFlags & DSBCAPS_SUBMIXMASK)
    {
        *pbVoiceList = 2;
        *ppAntecedentVoice = NULL;
    }
    else if(m_pSettings->m_dwFlags & DSBCAPS_CTRL3D)
    {
        *pbVoiceList = 1;
        *ppAntecedentVoice = NULL;
    }
    else
    {
        *pbVoiceList = 0;
        *ppAntecedentVoice = NULL;
    }
}

// Starts the voice (and a submix destination) on its voice list.
// Remaining empty test of m_dwStatus at the end is the original's debug-only
// paused check, which leaves a volatile read behind.
// Address: 0x001A3E58
// Status: matching
void CMcpxVoiceClient::ActivateVoice(void)
{
    BYTE bVoiceList;
    CMcpxBuffer *pSubMixDestination;
    CMcpxVoiceClient *pAntecedentVoice;
    DWORD dwAntecedentVoice;
    DWORD dwVoiceOn;
    DWORD dwVoicePause;
    CIrql irql;
    int i;

    if(!(m_dwStatus & MCPX_VOICESTATUS_ACTIVE))
    {
        WaitForVoiceOff();

        m_dwStatus |= MCPX_VOICESTATUS_ACTIVE;

        if(m_pSettings->m_dwFlags & DSBCAPS_CTRL3D)
        {
            Commit3dSettings();
        }

        irql.Raise();

        if(pSubMixDestination = GetSubMixDestination())
        {
            pSubMixDestination->Play(TRUE);
        }

        MCPX_CHECK_VOICE_FIFO(MCPX_PIO_METHOD_QUEUE_CLEAR);

        m_pMcpxApu->BlockIdleHandler();

        m_Notifier.Reset();

        if(m_dwStatus & MCPX_VOICESTATUS_PERSIST)
        {
            m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, 1, NV1BA0_PIO_SET_VOICE_CFG_FMT_PERSIST);
        }
        else
        {
            m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, 0, NV1BA0_PIO_SET_VOICE_CFG_FMT_PERSIST);
        }

        GetAntecedentVoice(&bVoiceList, &pAntecedentVoice);

        if(pAntecedentVoice)
        {
            dwAntecedentVoice = MCPX_MAKE_REG_VALUE(pAntecedentVoice->m_ahVoices[pAntecedentVoice->m_bVoiceCount - 1], NV1BA0_PIO_SET_ANTECEDENT_VOICE_HANDLE);
            dwAntecedentVoice |= MCPX_MAKE_REG_VALUE(0, NV1BA0_PIO_SET_ANTECEDENT_VOICE_LIST);
        }
        else
        {
            dwAntecedentVoice = MCPX_MAKE_REG_VALUE(0xFFFF, NV1BA0_PIO_SET_ANTECEDENT_VOICE_HANDLE);
            dwAntecedentVoice |= MCPX_MAKE_REG_VALUE(bVoiceList + 1, NV1BA0_PIO_SET_ANTECEDENT_VOICE_LIST);
        }

        MCPX_CHECK_VOICE_FIFO(7 * m_bVoiceCount);

        for(i = m_bVoiceCount - 1; i >= 0; i--)
        {
            dwVoiceOn = MCPX_SET_REG_VALUE(m_RegCache.VoiceOn, m_ahVoices[i], NV1BA0_PIO_VOICE_ON_HANDLE);

            if(m_dwStatus & MCPX_VOICESTATUS_ALLPAUSEDMASK)
            {
                dwVoicePause = MCPX_MAKE_REG_VALUE(1, NV1BA0_PIO_VOICE_PAUSE_ACTION);
            }
            else
            {
                dwVoicePause = MCPX_MAKE_REG_VALUE(0, NV1BA0_PIO_VOICE_PAUSE_ACTION);
            }

            dwVoicePause |= MCPX_MAKE_REG_VALUE(m_ahVoices[i], NV1BA0_PIO_VOICE_PAUSE_HANDLE);

            MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
            MCPX_VOICE_WRITE(VoiceLock, MCPX_VOICE_LOCK_ON_);
            MCPX_VOICE_WRITE(SetVoiceCfgFMT, GetVoiceCfgFMT(i));
            MCPX_VOICE_WRITE(SetAntecedentVoice, dwAntecedentVoice);
            MCPX_VOICE_WRITE(VoiceOn, dwVoiceOn);
            MCPX_VOICE_WRITE(VoicePause, dwVoicePause);
            MCPX_VOICE_WRITE(VoiceLock, MCPX_VOICE_LOCK_OFF_);
        }

        if(pAntecedentVoice)
        {
            InsertHeadList(&pAntecedentVoice->m_leActiveVoice, &m_leActiveVoice);
        }
        else
        {
            InsertHeadList(&m_pMcpxApu->m_alstActiveVoices[bVoiceList], &m_leActiveVoice);
        }

        m_bVoiceList = bVoiceList;

        MCPX_CHECK_VOICE_FIFO(MCPX_PIO_METHOD_QUEUE_CLEAR);

        m_pMcpxApu->UnblockIdleHandler();

        irql.Lower();

        if(m_dwStatus & MCPX_VOICESTATUS_ALLPAUSEDMASK)
        {
        }
    }
}

// Stops a voice and tells the hardware to turn it off. 4134 neither timestamps the
// request nor schedules a stuck-voice check.
// Address: 0x001A39EF
// Status: matching
void CMcpxVoiceClient::DeactivateVoice(BOOL fBlock)
{
    CMcpxBuffer *pSubMixDestination;
    CMcpxVoiceClient *pSourceVoice;
    PLIST_ENTRY pleListEntry;
    BOOL fSourceValid;
    CIrql irql;
    DWORD i;

    if((m_dwStatus & MCPX_VOICESTATUS_ALLOCATED) && (m_dwStatus & (MCPX_VOICESTATUS_ACTIVE | MCPX_VOICESTATUS_VOICEOFF)))
    {
        irql.Raise();
        m_pMcpxApu->BlockIdleHandler();

        m_dwStatus &= MCPX_VOICESTATUS_DEACTIVATEMASK;

        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_PERSIST_OFF, NV1BA0_PIO_SET_VOICE_CFG_FMT_PERSIST);
        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_LOOP_OFF, NV1BA0_PIO_SET_VOICE_CFG_FMT_LOOP);

        if(m_bVoiceList < 3)
        {
            m_dwStatus |= MCPX_VOICESTATUS_VOICEOFF;

            MCPX_CHECK_VOICE_FIFO(3 * m_bVoiceCount);

            for(i = 0; i < m_bVoiceCount; i++)
            {
                MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
                MCPX_VOICE_WRITE(SetVoiceCfgFMT, GetVoiceCfgFMT(i));
                MCPX_VOICE_WRITE(VoiceOff, m_ahVoices[i]);
            }
        }

        m_pMcpxApu->UnblockIdleHandler();

        if(pSubMixDestination = GetSubMixDestination())
        {
            fSourceValid = FALSE;

            for(pleListEntry = pSubMixDestination->m_lstSourceVoices.Flink; pleListEntry != &pSubMixDestination->m_lstSourceVoices; pleListEntry = pleListEntry->Flink)
            {
                pSourceVoice = CONTAINING_RECORD(pleListEntry, CMcpxVoiceClient, m_leSourceVoice);

                if((pSourceVoice->m_dwStatus & MCPX_VOICESTATUS_ACTIVEMASK) == MCPX_VOICESTATUS_ACTIVEMASK)
                {
                    fSourceValid = TRUE;
                    break;
                }
            }

            if(!fSourceValid)
            {
                pSubMixDestination->Stop(0);
            }
        }

        irql.Lower();

        if(fBlock)
        {
            WaitForVoiceOff();
        }
    }
}

// Takes an idle voice out of the hardware voice list it is linked into, repairing
// the list head/current/next voice registers. Called from the interrupt handler.
// 4134 has no fScheduleDpc argument: it always queues the interrupt DPC.
// Address: 0x001A2E2E
// Status: matching
void CMcpxVoiceClient::RemoveIdleVoice(void)
{
    static const struct
    {
        DWORD TVL;
        DWORD CVL;
        DWORD NVL;
    } ListRegisters[] =
    {
        { NV_PAPU_TVL2D, NV_PAPU_CVL2D, NV_PAPU_NVL2D },
        { NV_PAPU_TVL3D, NV_PAPU_CVL3D, NV_PAPU_NVL3D },
        { NV_PAPU_TVLMP, NV_PAPU_CVLMP, NV_PAPU_NVLMP },
    };

    CMcpxVoiceClient *pPrev;
    CMcpxVoiceClient *pNext;
    DWORD dwPrevVoice;
    DWORD dwNextVoice;
    DWORD dwRegister;
    DWORD dwTVL;
    DWORD dwCVL;
    DWORD dwNVL;
    BOOL fFixCVL;
    BOOL fFixNVL;
    DWORD i;

    dwTVL = MCPX_REGISTER(ListRegisters[m_bVoiceList].TVL);
    dwCVL = MCPX_REGISTER(ListRegisters[m_bVoiceList].CVL);
    dwNVL = MCPX_REGISTER(ListRegisters[m_bVoiceList].NVL);

    if(&m_pMcpxApu->m_alstActiveVoices[m_bVoiceList] == m_leActiveVoice.Blink)
    {
        pPrev = NULL;
        dwPrevVoice = NV_PAPU_FECV_VALUE_NULL;
    }
    else
    {
        pPrev = CONTAINING_RECORD(m_leActiveVoice.Blink, CMcpxVoiceClient, m_leActiveVoice);
        dwPrevVoice = (DWORD)pPrev->m_ahVoices[pPrev->m_bVoiceCount - 1];
    }

    if(&m_pMcpxApu->m_alstActiveVoices[m_bVoiceList] == m_leActiveVoice.Flink)
    {
        pNext = NULL;
        dwNextVoice = NV_PAPU_FECV_VALUE_NULL;
    }
    else
    {
        pNext = CONTAINING_RECORD(m_leActiveVoice.Flink, CMcpxVoiceClient, m_leActiveVoice);
        dwNextVoice = (DWORD)pNext->m_ahVoices[0];
    }

    // Link the previous voice (or the list head) to the next voice.
    if(pPrev)
    {
        dwRegister = MCPX_VOICE_STRUCT(dwPrevVoice, NV_PAVS_VOICE_TAR_PITCH_LINK);
        dwRegister &= 0xFFFF0000;
        dwRegister |= dwNextVoice;
        MCPX_VOICE_STRUCT(dwPrevVoice, NV_PAVS_VOICE_TAR_PITCH_LINK) = dwRegister;
    }
    else
    {
        dwTVL = dwNextVoice;
        MCPX_REGISTER(ListRegisters[m_bVoiceList].TVL) = dwTVL;
    }

    // Make each of our voices link to itself, and see whether the list's current
    // or next voice register points at one of them.
    for(i = 0, fFixCVL = FALSE, fFixNVL = FALSE; i < m_bVoiceCount; i++)
    {
        if(dwCVL == (DWORD)m_ahVoices[i])
        {
            fFixCVL = TRUE;
        }

        if(dwNVL == (DWORD)m_ahVoices[i])
        {
            fFixNVL = TRUE;
        }

        dwRegister = MCPX_VOICE_STRUCT(m_ahVoices[i], NV_PAVS_VOICE_TAR_PITCH_LINK);
        dwRegister &= 0xFFFF0000;
        dwRegister |= (WORD)m_ahVoices[i];
        MCPX_VOICE_STRUCT(m_ahVoices[i], NV_PAVS_VOICE_TAR_PITCH_LINK) = dwRegister;
    }

    if(fFixCVL)
    {
        if(pNext)
        {
            dwCVL = dwNextVoice;

            dwRegister = MCPX_VOICE_STRUCT(dwNextVoice, NV_PAVS_VOICE_TAR_PITCH_LINK);
            dwRegister &= 0xFFFF;

            if(NV_PAPU_FECV_VALUE_NULL == dwRegister)
            {
                dwRegister = dwTVL;
            }

            dwNVL = dwRegister;
        }
        else
        {
            dwCVL = NV_PAPU_FECV_VALUE_NULL;
            dwNVL = dwTVL;
        }

        MCPX_REGISTER(ListRegisters[m_bVoiceList].CVL) = dwCVL;
        MCPX_REGISTER(ListRegisters[m_bVoiceList].NVL) = dwNVL;
    }
    else if(fFixNVL)
    {
        if(pNext)
        {
            dwNVL = dwNextVoice;
        }
        else
        {
            dwNVL = dwTVL;
        }

        MCPX_REGISTER(ListRegisters[m_bVoiceList].NVL) = dwNVL;
    }

    RemoveEntryList(&m_leActiveVoice);
    m_bVoiceList = MCPX_VOICELIST_INVALID;

    if(m_dwStatus & MCPX_VOICESTATUS_VOICEOFF)
    {
        m_dwStatus &= ~MCPX_VOICESTATUS_VOICEOFF;
    }
    else
    {
        m_Notifier.SetStatus(3, TRUE);

        InsertTailList(&m_pMcpxApu->m_lstPendingInactiveVoices, &m_lePendingInactiveVoice);
        m_pMcpxApu->m_arInterruptStatus[0].FEVoice = TRUE;
        KeInsertQueueDpc(&m_pMcpxApu->m_dpcInterrupt, NULL, NULL);
    }
}

// Address: 0x001A3009
// Status: matching
void CMcpxVoiceClient::ReleaseVoice(void)
{
    DWORD i;
    AutoIrql();

    if((m_dwStatus & (MCPX_VOICESTATUS_ACTIVEMASK | MCPX_VOICESTATUS_NOTEOFF)) == MCPX_VOICESTATUS_ACTIVEMASK)
    {
        m_dwStatus |= MCPX_VOICESTATUS_NOTEOFF;

        m_RegCache.CfgFMT = MCPX_SET_REG_VALUE(m_RegCache.CfgFMT, NV1BA0_PIO_SET_VOICE_CFG_FMT_PERSIST_OFF, NV1BA0_PIO_SET_VOICE_CFG_FMT_PERSIST);

        MCPX_CHECK_VOICE_FIFO(3 * m_bVoiceCount);

        for(i = 0; i < m_bVoiceCount; i++)
        {
            MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
            MCPX_VOICE_WRITE(SetVoiceCfgFMT, GetVoiceCfgFMT(i));
            MCPX_VOICE_WRITE(VoiceRelease, m_ahVoices[i]);
        }
    }
}

// Spins until the hardware has turned the voice off. 4134 has no stuck-voice
// check in the loop.
// Address: 0x001A308E
// Status: matching
void CMcpxVoiceClient::WaitForVoiceOff(void)
{
    if(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED)
    {
        while(m_dwStatus & MCPX_VOICESTATUS_VOICEOFF)
        {
        }
    }
}

// Recalculates the 3D and I3DL2 state of an active voice and applies what changed
// (4134 compares snapshots of the calculated values instead of tracking change masks).
// Returns the parameter mask that was recalculated.
// Address: 0x001A3D27
// Status: matching
DWORD CMcpxVoiceClient::Commit3dSettings(void)
{
    DWORD dwParameterMask = 0;
    DWORD dwChangeMask;
    CAutoFpState AutoFpState;

    if((m_dwStatus & MCPX_VOICESTATUS_ACTIVEMASK) == MCPX_VOICESTATUS_ACTIVEMASK)
    {
        dwChangeMask = 0;

        if(m_dw3dMode != m_pSettings->m_p3dParams->HrtfParams.dwMode)
        {
            if((DS3DMODE_DISABLE == m_pSettings->m_p3dParams->HrtfParams.dwMode) != (DS3DMODE_DISABLE == m_dw3dMode))
            {
                dwChangeMask = 0xF;
            }

            m_dw3dMode = m_pSettings->m_p3dParams->HrtfParams.dwMode;
            m_pSettings->m_p3dParams->dwParameterMask |= 0xFF;
        }

        dwParameterMask = m_pSettings->m_p3dParams->dwParameterMask;

        if(DS3DMODE_DISABLE != m_pSettings->m_p3dParams->HrtfParams.dwMode)
        {
            HRTFVOICEDATA Previous3d = m_pHrtfSource->m_3dVoiceData;

            m_pHrtfSource->Calculate3d(dwParameterMask);

            if((Previous3d.lDistanceVolume != m_pHrtfSource->m_3dVoiceData.lDistanceVolume) || (Previous3d.lConeVolume != m_pHrtfSource->m_3dVoiceData.lConeVolume) || (Previous3d.lFrontVolume != m_pHrtfSource->m_3dVoiceData.lFrontVolume) || (Previous3d.lRearVolume != m_pHrtfSource->m_3dVoiceData.lRearVolume))
            {
                dwChangeMask |= 1;
            }

            if(Previous3d.lDopplerPitch != m_pHrtfSource->m_3dVoiceData.lDopplerPitch)
            {
                dwChangeMask |= 2;
            }

            if((Previous3d.FilterPair.pLeftFilter != m_pHrtfSource->m_3dVoiceData.FilterPair.pLeftFilter) || (Previous3d.FilterPair.pRightFilter != m_pHrtfSource->m_3dVoiceData.FilterPair.pRightFilter))
            {
                dwChangeMask |= 4;
            }

            if(dwParameterMask & 0x80)
            {
                I3DL2SOURCE PreviousI3dl2 = m_pI3dl2Source->m_I3dl2Data;

                m_pI3dl2Source->CalculateI3dl2(m_pHrtfSource->m_3dData.dMagPos);

                if((PreviousI3dl2.nDirectIir != m_pI3dl2Source->m_I3dl2Data.nDirectIir) || (PreviousI3dl2.nReverbIir != m_pI3dl2Source->m_I3dl2Data.nReverbIir))
                {
                    dwChangeMask |= 8;
                }
            }
        }

        if(dwChangeMask)
        {
            Apply3dSettings(dwChangeMask);
        }
    }

    return dwParameterMask;
}


// Applies the changes a 3D recalculation found. The mask is 1 volume, 2 pitch,
// 4 HRTF filter, 8 I3DL2 filter.
// Address: 0x001A3AE9
// Status: matching
void CMcpxVoiceClient::Apply3dSettings(DWORD dwChangeMask)
{
    if(dwChangeMask & 1)
    {
        SetVolume();
    }

    if(dwChangeMask & 2)
    {
        SetPitch();
    }

    if(dwChangeMask & 4)
    {
        LoadHrtfFilter();
    }

    if(dwChangeMask & 8)
    {
        SetFilter(NULL);
    }
}


// Loads the voice's HRTF coefficients into the alternate hardware filter. There is
// no null check on the source's filter pair.
// Address: 0x001A309D
// Status: matching
void CMcpxVoiceClient::LoadHrtfFilter(void)
{
    // Filter used while 3D is disabled: the coefficients for 0,0 azimuth/elevation.
    static const FIRFILTER8 DisabledFilterData =
    {
        { 0x00, 0x55, 0x55, 0x9F, 0x22, 0x41, 0x06, 0xA4, 0x11, 0x27, 0xAA, 0xB2, 0x2d, 0x2d, 0x09, 0x0D, 0x92, 0x96, 0x13, 0x0B, 0x9B, 0x81, 0x0D, 0x91, 0x07, 0x16, 0x05, 0x05, 0x06, 0x06, 0x02 }, 0
    };

    static const HRTFFILTERPAIR DisabledFilterPair =
    {
        &DisabledFilterData,
        &DisabledFilterData
    };

    const HRTFFILTERPAIR *pFilterPair;
    DWORD dwFilterIndex;
    DWORD hrir;
    DWORD hrirx;
    LONG itd;
    DWORD i;
    AutoIrql();

    if(DS3DMODE_DISABLE == m_pSettings->m_p3dParams->HrtfParams.dwMode)
    {
        pFilterPair = &DisabledFilterPair;
    }
    else
    {
        pFilterPair = &m_pHrtfSource->m_3dVoiceData.FilterPair;
    }

    // Each 3D voice has two hardware filters, alternated so that one can be
    // updated while the other is still in use.
    dwFilterIndex = ((DWORD)m_ahVoices[0] * 2) + m_bAvailable3dFilter;
    m_bAvailable3dFilter = !m_bAvailable3dFilter;

    while((MCPX_VOICE_REGISTER(PIOFree) & 0xFFFFFFFC) < 4 * (1 + 15 + 1 + 2))
    {
    }

    MCPX_VOICE_WRITE(SetCurrentHRTFEntry, dwFilterIndex & 0xFFFF);

    for(i = 0; i < 15; i++)
    {
        hrir = pFilterPair->pLeftFilter->Coeff[i * 2];
        hrir |= pFilterPair->pRightFilter->Coeff[i * 2] << 8;
        hrir |= pFilterPair->pLeftFilter->Coeff[(i * 2) + 1] << 16;
        hrir |= pFilterPair->pRightFilter->Coeff[(i * 2) + 1] << 24;
        MCPX_VOICE_WRITE(SetHRIR[i], hrir);
    }

    hrirx = pFilterPair->pLeftFilter->Coeff[i * 2];
    hrirx |= pFilterPair->pRightFilter->Coeff[i * 2] << 8;

    if(m_pHrtfSource->m_3dData.flAzimuth >= 0.0f)
    {
        itd = (LONG)pFilterPair->pLeftFilter->Delay;
    }
    else
    {
        itd = -(LONG)pFilterPair->pRightFilter->Delay;
    }

    MCPX_VOICE_WRITE(SetHRIRX, hrirx | (itd << 25));

    MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[0]);
    MCPX_VOICE_WRITE(SetVoiceTarHRTF, dwFilterIndex & 0xFFFF);
}

// 4134 writes the MISC and LFODLY registers only while the voice is not active.
// Address: 0x001A3B26
// Status: matching
HRESULT CMcpxVoiceClient::SetLFO(LPCDSLFODESC pLfo)
{
    DWORD i;
    AutoIrql();

    if(DSLFO_MULTI == pLfo->dwLFO)
    {
        CacheMultiLfo(pLfo);
    }
    else if(DSLFO_PITCH == pLfo->dwLFO)
    {
        CachePitchLfo(pLfo);
    }

    if(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED)
    {
        MCPX_CHECK_VOICE_FIFO(7 * m_bVoiceCount);

        for(i = 0; i < m_bVoiceCount; i++)
        {
            MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
            MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_ON);

            if(!(m_dwStatus & MCPX_VOICESTATUS_ACTIVE))
            {
                MCPX_VOICE_WRITE(SetVoiceCfgMISC, m_RegCache.CfgMISC);
                MCPX_VOICE_WRITE(SetVoiceCfgLFODLY, m_RegCache.CfgLFODLY);
            }

            MCPX_VOICE_WRITE(SetVoiceLFOENV, m_RegCache.LFOENV);
            MCPX_VOICE_WRITE(SetVoiceLFOMOD, m_RegCache.LFOMOD);
            MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_OFF);
        }
    }

    return DS_OK;
}

// Address: 0x001A3BE0
// Status: matching
HRESULT CMcpxVoiceClient::SetEG(LPCDSENVELOPEDESC pEnv)
{
    DWORD i;
    AutoIrql();

    if(DSEG_MULTI == pEnv->dwEG)
    {
        CacheMultiEg(pEnv);
    }
    else if(DSEG_AMPLITUDE == pEnv->dwEG)
    {
        CacheAmplitudeEg(pEnv);
    }

    if(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED)
    {
        MCPX_CHECK_VOICE_FIFO(9 * m_bVoiceCount);

        for(i = 0; i < m_bVoiceCount; i++)
        {
            MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
            MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_ON);
            MCPX_VOICE_WRITE(SetVoiceCfgMISC, m_RegCache.CfgMISC);
            MCPX_VOICE_WRITE(SetVoiceCfgENV0, m_RegCache.CfgENV0);
            MCPX_VOICE_WRITE(SetVoiceCfgENVA, m_RegCache.CfgENVA);
            MCPX_VOICE_WRITE(SetVoiceCfgENV1, m_RegCache.CfgENV1);
            MCPX_VOICE_WRITE(SetVoiceCfgENVF, m_RegCache.CfgENVF);
            MCPX_VOICE_WRITE(SetVoiceLFOENV, m_RegCache.LFOENV);
            MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_OFF);
        }
    }

    return DS_OK;
}

// Caches the multi-function LFO; the delay modes are set when a delay is given.
// 4134 only: the register updates are split from SetLFO.
// Address: 0x001A319A
// Status: matching
void CMcpxVoiceClient::CacheMultiLfo(LPCDSLFODESC pLfo)
{
    MCPX_BITS(MCPX_CFG_MISC_BITS, m_RegCache.CfgMISC).LFOA_DELAYMODE = (pLfo->dwDelay != 0);
    MCPX_BITS(MCPX_CFG_LFODLY_BITS, m_RegCache.CfgLFODLY).LFOADLY = pLfo->dwDelay;
    MCPX_BITS(MCPX_LFO_ENV_BITS, m_RegCache.LFOENV).LFOADLT = pLfo->dwDelta;
    MCPX_BITS(MCPX_LFO_MOD_BITS, m_RegCache.LFOMOD).LFOAAM = (BYTE)pLfo->lAmplitudeModulation;
    MCPX_BITS(MCPX_LFO_MOD_BITS, m_RegCache.LFOMOD).LFOAFM = (BYTE)pLfo->lPitchModulation;
    MCPX_BITS(MCPX_LFO_MOD_BITS, m_RegCache.LFOMOD).LFOAFC = (BYTE)pLfo->lFilterCutOffRange;
}

// Caches the pitch-only LFO.
// Address: 0x001A31EB
// Status: matching
void CMcpxVoiceClient::CachePitchLfo(LPCDSLFODESC pLfo)
{
    MCPX_BITS(MCPX_CFG_MISC_BITS, m_RegCache.CfgMISC).LFOF_DELAYMODE = (pLfo->dwDelay != 0);
    MCPX_BITS(MCPX_CFG_LFODLY_BITS, m_RegCache.CfgLFODLY).LFOFDLY = pLfo->dwDelay;
    MCPX_BITS(MCPX_LFO_ENV_BITS, m_RegCache.LFOENV).LFOFDLT = pLfo->dwDelta;
    MCPX_BITS(MCPX_LFO_MOD_BITS, m_RegCache.LFOMOD).LFOFFM = (BYTE)pLfo->lPitchModulation;
}

// Caches the multi-function envelope generator.
// Address: 0x001A3237
// Status: matching
void CMcpxVoiceClient::CacheMultiEg(LPCDSENVELOPEDESC pEnv)
{
    MCPX_BITS(MCPX_VOICE_ON_BITS, m_RegCache.VoiceOn).ENVF = pEnv->dwMode;
    MCPX_BITS(MCPX_CFG_MISC_BITS, m_RegCache.CfgMISC).EF_RELEASERATE = pEnv->dwRelease;
    MCPX_BITS(MCPX_CFG_ENV0_BITS, m_RegCache.CfgENV0).EF_PITCHSCALE = (BYTE)pEnv->lPitchScale;
    MCPX_BITS(MCPX_CFG_ENV_BITS, m_RegCache.CfgENV1).DECAYRATE_OR_ATTACKRATE = pEnv->dwAttack;
    MCPX_BITS(MCPX_CFG_ENV_BITS, m_RegCache.CfgENV1).HOLDTIME_OR_DELAYTIME = pEnv->dwDelay;
    MCPX_BITS(MCPX_CFG_ENV_BITS, m_RegCache.CfgENV1).LEVEL_OR_SCALE = (BYTE)pEnv->lFilterCutOff;
    MCPX_BITS(MCPX_CFG_ENV_BITS, m_RegCache.CfgENVF).DECAYRATE_OR_ATTACKRATE = pEnv->dwDecay;
    MCPX_BITS(MCPX_CFG_ENV_BITS, m_RegCache.CfgENVF).HOLDTIME_OR_DELAYTIME = pEnv->dwHold;
    MCPX_BITS(MCPX_CFG_ENV_BITS, m_RegCache.CfgENVF).LEVEL_OR_SCALE = (BYTE)pEnv->dwSustain;
}

// Caches the amplitude envelope generator.
// Address: 0x001A32B7
// Status: matching
void CMcpxVoiceClient::CacheAmplitudeEg(LPCDSENVELOPEDESC pEnv)
{
    MCPX_BITS(MCPX_VOICE_ON_BITS, m_RegCache.VoiceOn).ENVA = pEnv->dwMode;
    MCPX_BITS(MCPX_LFO_ENV_BITS, m_RegCache.LFOENV).EA_RELEASERATE = pEnv->dwRelease;
    MCPX_BITS(MCPX_CFG_ENV0_BITS, m_RegCache.CfgENV0).EA_ATTACKRATE = pEnv->dwAttack;
    MCPX_BITS(MCPX_CFG_ENV0_BITS, m_RegCache.CfgENV0).EA_DELAYTIME = pEnv->dwDelay;
    MCPX_BITS(MCPX_CFG_ENV_BITS, m_RegCache.CfgENVA).DECAYRATE_OR_ATTACKRATE = pEnv->dwDecay;
    MCPX_BITS(MCPX_CFG_ENV_BITS, m_RegCache.CfgENVA).HOLDTIME_OR_DELAYTIME = pEnv->dwHold;
    MCPX_BITS(MCPX_CFG_ENV_BITS, m_RegCache.CfgENVA).LEVEL_OR_SCALE = (BYTE)pEnv->dwSustain;
}

// Address: 0x001A332D
// Status: matching
HRESULT CMcpxVoiceClient::SetFilter(LPCDSFILTERDESC pFilter)
{
    DSFILTERDESC Filter;
    DWORD i;
    AutoIrql();

    if(pFilter)
    {
        CopyMemory(&Filter, pFilter, sizeof(*pFilter));
    }
    else
    {
        Filter.dwMode = MCPX_GET_REG_VALUE(m_RegCache.CfgMISC, NV1BA0_PIO_SET_VOICE_CFG_MISC_FMODE);
        Filter.dwQCoefficient = MCPX_GET_REG_VALUE(m_RegCache.CfgMISC, NV1BA0_PIO_SET_VOICE_CFG_MISC_BPQ);
        Filter.adwCoefficients[0] = MCPX_GET_REG_VALUE(m_RegCache.TarFCA, NV1BA0_PIO_SET_VOICE_TAR_FCA_FC0);
        Filter.adwCoefficients[1] = MCPX_GET_REG_VALUE(m_RegCache.TarFCA, NV1BA0_PIO_SET_VOICE_TAR_FCA_FC1);
        Filter.adwCoefficients[2] = MCPX_GET_REG_VALUE(m_RegCache.TarFCB, NV1BA0_PIO_SET_VOICE_TAR_FCB_FC2);
        Filter.adwCoefficients[3] = MCPX_GET_REG_VALUE(m_RegCache.TarFCB, NV1BA0_PIO_SET_VOICE_TAR_FCB_FC3);
    }

    // 3D voices cannot bypass the filter.
    if(m_pSettings->m_dwFlags & DSBCAPS_CTRL3D)
    {
        if(DSFILTER_MODE_BYPASS == Filter.dwMode)
        {
            Filter.dwMode = DSFILTER_MODE_MULTI;
        }
    }

    m_RegCache.CfgMISC = MCPX_SET_REG_VALUE(m_RegCache.CfgMISC, Filter.dwMode, NV1BA0_PIO_SET_VOICE_CFG_MISC_FMODE);
    m_RegCache.CfgMISC = MCPX_SET_REG_VALUE(m_RegCache.CfgMISC, Filter.dwQCoefficient, NV1BA0_PIO_SET_VOICE_CFG_MISC_BPQ);

    m_RegCache.TarFCA = MCPX_MAKE_REG_VALUE(Filter.adwCoefficients[0], NV1BA0_PIO_SET_VOICE_TAR_FCA_FC0);
    m_RegCache.TarFCA |= MCPX_MAKE_REG_VALUE(Filter.adwCoefficients[1], NV1BA0_PIO_SET_VOICE_TAR_FCA_FC1);

    if(m_pSettings->m_dwFlags & DSBCAPS_CTRL3D)
    {
        if(DS3DMODE_DISABLE == m_pSettings->m_p3dParams->HrtfParams.dwMode)
        {
            m_RegCache.TarFCB = 0;
        }
        else
        {
            m_RegCache.TarFCB = MCPX_MAKE_REG_VALUE(m_pI3dl2Source->m_I3dl2Data.nDirectIir, NV_PAVS_VOICE_CUR_FCB_FC2);
            m_RegCache.TarFCB |= MCPX_MAKE_REG_VALUE(m_pI3dl2Source->m_I3dl2Data.nReverbIir, NV_PAVS_VOICE_CUR_FCB_FC3);
        }
    }
    else
    {
        m_RegCache.TarFCB = MCPX_MAKE_REG_VALUE(Filter.adwCoefficients[2], NV_PAVS_VOICE_CUR_FCB_FC2);
        m_RegCache.TarFCB |= MCPX_MAKE_REG_VALUE(Filter.adwCoefficients[3], NV_PAVS_VOICE_CUR_FCB_FC3);
    }

    if(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED)
    {
        MCPX_CHECK_VOICE_FIFO(6 * m_bVoiceCount);

        for(i = 0; i < m_bVoiceCount; i++)
        {
            MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
            MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_ON);
            MCPX_VOICE_WRITE(SetVoiceCfgMISC, m_RegCache.CfgMISC);
            MCPX_VOICE_WRITE(SetVoiceTarFCA, m_RegCache.TarFCA);
            MCPX_VOICE_WRITE(SetVoiceTarFCB, m_RegCache.TarFCB);
            MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_OFF);
        }
    }

    return DS_OK;
}

// Address: 0x001A347A
// Status: matching
HRESULT CMcpxVoiceClient::DisconnectVoice(void)
{
    CMcpxBuffer *pSubMixDestination;
    DWORD dwVoiceBins;
    MCPX_VOICE_VOLUME Volume;
    DWORD dwPitch;
    DWORD i;
    AutoIrql();

    if(pSubMixDestination = GetSubMixDestination())
    {
        RemoveEntryList(&m_leSourceVoice);

        if(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED)
        {
            ConvertMixBinValues(&dwVoiceBins, &m_RegCache.CfgFMT);
            ConvertVolumeValues(&Volume);
            ConvertPitchValue(&dwPitch);

            MCPX_CHECK_VOICE_FIFO(9 * m_bVoiceCount);

            for(i = 0; i < m_bVoiceCount; i++)
            {
                MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[i]);
                MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_ON);
                MCPX_VOICE_WRITE(SetVoiceCfgVBIN, dwVoiceBins);
                MCPX_VOICE_WRITE(SetVoiceCfgFMT, GetVoiceCfgFMT(i));
                MCPX_VOICE_WRITE(SetVoiceTarVOLA, Volume.TarVOLA[i]);
                MCPX_VOICE_WRITE(SetVoiceTarVOLB, Volume.TarVOLB[i]);
                MCPX_VOICE_WRITE(SetVoiceTarVOLC, Volume.TarVOLC[i]);
                MCPX_VOICE_WRITE(SetVoiceTarPitch, dwPitch);
                MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_OFF);
            }
        }
    }

    return DS_OK;
}

// Address: 0x001A3570
// Status: matching
DWORD CMcpxVoiceClient::GetSslPosition(void)
{
    DWORD dwPlayCursor = 0;
    DWORD dwState;
    AutoIrql();

    if(m_dwStatus & MCPX_VOICESTATUS_ALLOCATED)
    {
        dwState = MCPX_VOICE_STRUCT(m_ahVoices[m_bVoiceCount - 1], NV_PAVS_VOICE_PAR_STATE);

        if(!MCPX_GET_REG_VALUE(dwState, NV_PAVS_VOICE_PAR_STATE_NEW_VOICE))
        {
            MCPX_CHECK_VOICE_FIFO(3);
            MCPX_VOICE_WRITE(SetCurrentVoice, m_ahVoices[0]);
            MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_ON);

            dwPlayCursor = MCPX_VOICE_STRUCT(m_ahVoices[0], NV_PAVS_VOICE_PAR_OFFSET);

            MCPX_VOICE_WRITE(VoiceLock, NV1BA0_PIO_VOICE_LOCK_PARAMETER_OFF);

            dwPlayCursor = MCPX_GET_REG_VALUE(dwPlayCursor, NV_PAVS_VOICE_PAR_OFFSET_CBO);
            dwPlayCursor = SamplesToBytes(dwPlayCursor);
        }
    }

    return dwPlayCursor;
}
