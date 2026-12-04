// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound MCPX core object: the
   register state helpers and memory mapping helpers, checked against the
   4134 XBE. */
#include "segments.h"
#include "mcpx.h"
#include "autoirql.inl"
#include "epdsp.h"

using namespace DirectSound;

extern "C" __declspec(dllimport) ULONG __stdcall MmGetPhysicalAddress(PVOID BaseAddress);

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define MCPX_REG_READ(reg, value) \
    { *(value) = MCPX_REGISTER(reg); }
#define MCPX_REG_WRITE(reg, value) \
    { MCPX_REGISTER(reg) = (DWORD)(value); }
#define BYTE_OFFSET(va) ((DWORD)(va) & (PAGE_SIZE - 1))
#define PAGE_SIZE 0x1000
#define PHYSALLOC(type, size, align, flags) \
    ((type *)DirectSound::CMemoryManager::PhysicalAlloc(size, align, flags, TRUE))
extern "C" const DSMIXBINS DirectSoundRequiredMixBins_3D;

#define PAGE_READWRITE_ 4
#define MCPX_MEM_COUNT 16
#define MCPX_MEM_GPOUTPUT 0
#define MCPX_MEM_EPOUTPUT 1
#define MCPX_MEM_MAGICWRITE 2
#define MCPX_MEM_INPUTSGE 5
#define MCPX_MEM_INPUTPRD 6
#define MCPX_MEM_HRTFTARGET 7
#define MCPX_MEM_HRTFCURRENT 8
#define MCPX_MEM_GPOUTPUTSGE 9
#define MCPX_MEM_EPOUTPUTSGE 10
#define MCPX_MEM_GPMULTIPASS 11
#define MCPX_MEM_GPSCRATCH 12
#define MCPX_MEM_GPSCRATCHSGE 13
#define MCPX_MEM_EPSCRATCH 14
#define MCPX_MEM_EPSCRATCHSGE 15
#define NV_PSGE_SIZE 8
#define NV_PAHRTFT_SIZE 0x40
#define NV_PAHRTFC_SIZE 0x20
#define MCPX_HW_MULTIPASS_NUM_PAGES 1
#define MCPX_HW_AC3_NUM_INPUT_PAGES 3
#define MCPX_HW_MAX_FX_SCRATCH_PAGES 512
#define MCPX_GLOBAL_PROC_SCRATCH_SIZE 0x8000
#define MCPX_HW_NOTIFICATION_SIZE 16
#define MCPX_HW_MAX_NOTIFIERS 1026
#define MCPX_HW_FRAME_LENGTH_US 667
#define MCPX_HW_EP_STEP_SIZE 0x100
#define MCPX_HW_DEFAULT_TRACKING 0xFFF
#define DSSPEAKER_IS_AC3(c) (((c) & 0x80010000) == 0x00010000)
#define DSAC97_MODE_PCM 0x02000000
#define DSAC97_MODE_ENCODED 0x02000002
#define NV_PAPU_IGSCNT 0x00002008
#define NV_PAPU_XGSCNT 0x0000200C
#define NV_PAPU_DGSCNT 0x00002010
#define NV_PAPU_WGSCNT 0x00002014
#define NV_PAPU_RGSCNT 0x00002018
#define NV_PAPU_PGSCNT 0x0000201C
#define NV_PAPU_EGSCNT 0x00002020
#define NV_PAPU_DEGSCNT 0x00002024
#define NV_PAPU_ECNTSTP 0x00002028
#define NV_PAPU_EPOFCUR0 0x0000402C
#define NV_PAPU_EPOFCUR1 0x0000403C
#define NV_PAPU_VPVADDR 0x0000202C
#define NV_PAPU_VPSGEADDR 0x00002030
#define NV_PAPU_VPSSLADDR 0x00002034
#define NV_PAPU_VPHTADDR 0x00002038
#define NV_PAPU_VPHCADDR 0x0000203C
#define NV_PAPU_FENADDR 0x0000115C

class DirectSound::CMcpxSlopMemoryHeap : public CRefCount
{
public:
    CMcpxSlopMemoryHeap(void);
    BOOL AddRun(LPVOID pvBase, DWORD dwSize, DWORD dwUsed);
    static CMcpxSlopMemoryHeap *m_pSlopMemoryHeap;
private:
    BYTE m_abPad[0x1c - 8];
};

#define PHYSFREE(p) { if(p) { DirectSound::CMemoryManager::PhysicalFree(p); (p) = NULL; } }
#define RELEASE(p) { if(p) { (p)->Release(); (p) = NULL; } }
#define DELETE_OBJECT(p) { if(p) { delete (p); (p) = NULL; } }

#define NV_PAPU_GPFADDR 0x00002044
#define NV_PAPU_GPGET 0x0003FF00
#define NV_PAPU_GPPUT 0x0003FF04
#define NV_PAPU_GPFMAXSGE 0x000020D8
#define NV_PAPU_FEMAXGPSGE 0x00001148
#define NV_PAPU_GPOFBASE0 0x00003024
#define NV_PAPU_GPOFEND0 0x00003028
#define NV_PAPU_GPIDRDY 0x0003FF10
#define NV_PAPU_GPISTS 0x0003FF14

// Global processor control register: bit 0 sets the processor idle, bit 3
// requests a notify interrupt.
union R_GP_CONTROL
{
    struct
    {
        ULONG Idle : 1;
        ULONG Reserved : 2;
        ULONG IntrNotify : 1;
    };
    ULONG uValue;
};


#define NV_PAPU_EPFADDR 0x0000204C
#define NV_PAPU_EPGET 0x0005FF00
#define NV_PAPU_EPPUT 0x0005FF04
#define NV_PAPU_EPFMAXSGE 0x000020E0
#define NV_PAPU_EPOFBASE0 0x00004024
#define NV_PAPU_EPOFEND0 0x00004028
#define NV_PAPU_EPDCFG 0x0005FF5C
#define NV_PAPU_EPIDRDY 0x0005FF10
#define NV_PAPU_EPISTS 0x0005FF14
#define DSSPEAKER_BASIC_(c) ((c) & 0xFFFF)
#define DSSPEAKER_IS_SURROUND_ENCODED_(c) (((c) & 0xFFFF) == 2 || (((c) & 0x80010000) == 0x10000))


// Address: 0x001A5D51
// Status: matching
CMcpxCore::CMcpxCore(CDirectSoundSettings *pSettings)
{
    m_pSettings = ADDREF(pSettings);
}

// The 4134 build keeps slop memory recovery enabled and has no boot library;
// the derived object calls Reset before destruction.
// Address: 0x001A5D74
// Status: matching
CMcpxCore::~CMcpxCore(void)
{
    DWORD i;

    DELETE_OBJECT(m_pGpDspManager);
    DELETE_OBJECT(m_pEpDspManager);

    for(i = 0; i < MCPX_MEM_COUNT; i++)
    {
        if(m_ctxMemory[i].fOwned)
        {
            PHYSFREE(m_ctxMemory[i].VirtualAddress);
        }
        else
        {
            m_ctxMemory[i].VirtualAddress = NULL;
        }

        m_ctxMemory[i].PhysicalAddress = 0;
        m_ctxMemory[i].Size = 0;
    }

    RELEASE(m_pSettings);
    RELEASE(m_pSlopMemoryHeap);
}

// Brings the core hardware to its initial state: reset, memory, front end,
// voice processor, AC97 and DSPs, then starts the AC97 channels.
// Address: 0x001A61E0
// Status: matching
HRESULT CMcpxCore::Initialize(void)
{
    HRESULT hr;

    Reset();

    hr = AllocateApuMemory();

    if(SUCCEEDED(hr))
    {
        SetupFrontEndProcessor();
        SetupVoiceProcessor();
    }

    if(SUCCEEDED(hr))
    {
        hr = SetupAc97();
    }

    if(SUCCEEDED(hr))
    {
        SetupDSPs();
    }

    if(SUCCEEDED(hr))
    {
        SetSetupEngineState(1);
    }

    if(SUCCEEDED(hr))
    {
        m_Ac97.m_apChannels[1]->Run();
        m_Ac97.m_apChannels[0]->Run();
    }

    return hr;
}

// Address: 0x001A6160
// Status: matching
void CMcpxCore::Reset(void)
{
    m_Ac97.Terminate();

    IdleVoiceProcessor(TRUE);
    SetInterruptState(FALSE);
    SetPrivLockState(TRUE);
    SetFrontEndState(0);
    SetSetupEngineState(0);

    MCPX_REG_WRITE(NV_PAPU_TVL2D, 0xFFFF);
    MCPX_REG_WRITE(NV_PAPU_TVL3D, 0xFFFF);
    MCPX_REG_WRITE(NV_PAPU_TVLMP, 0xFFFF);
    MCPX_REG_WRITE(NV_PAPU_CVL2D, 0xFFFF);
    MCPX_REG_WRITE(NV_PAPU_CVL3D, 0xFFFF);
    MCPX_REG_WRITE(NV_PAPU_CVLMP, 0xFFFF);
    MCPX_REG_WRITE(NV_PAPU_NVL2D, 0xFFFF);
    MCPX_REG_WRITE(NV_PAPU_NVL3D, 0xFFFF);
    MCPX_REG_WRITE(NV_PAPU_NVLMP, 0xFFFF);

    MCPX_REG_WRITE(NV_PAPU_GPRST, 0);
    MCPX_REG_WRITE(NV_PAPU_EPRST, 1);
}

// Programs the front end and setup engine registers to their run-time state.
// Address: 0x001A5E19
// Status: matching
void CMcpxCore::SetupFrontEndProcessor(void)
{
    DWORD dwForce[2] = { 0, 0 };
    DWORD dwIgnore[2] = { 0, 0 };
    R_INTR rInterruptMask;
    R_FE_CONTROL rFeControl;
    R_SE_CONTROL rSeControl;

    // Interrupts: 4134 enables the delta warning and all notify interrupts too.
    rInterruptMask.uValue = 0;
    rInterruptMask.General = NV_PAPU_IEN_GINTEN_DISABLED;
    rInterruptMask.DeltaWarning = NV_PAPU_IEN_DWINTEN_ENABLED;
    rInterruptMask.DeltaPanic = NV_PAPU_IEN_DPINTEN_ENABLED;
    rInterruptMask.FETrap = NV_PAPU_IEN_FETINTEN_ENABLED;
    rInterruptMask.FENotify = NV_PAPU_IEN_FENINTEN_ENABLED;
    rInterruptMask.FEVoice = NV_PAPU_IEN_FEVINTEN_ENABLED;
    rInterruptMask.FEMethodOverFlow = NV_PAPU_IEN_FEOINTEN_ENABLED;
    rInterruptMask.GPMailbox = NV_PAPU_IEN_GPMINTEN_DISABLED;
    rInterruptMask.GPNotify = NV_PAPU_IEN_GPNINTEN_ENABLED;
    rInterruptMask.EPMailbox = NV_PAPU_IEN_EPMINTEN_DISABLED;
    rInterruptMask.EPNotify = NV_PAPU_IEN_EPNINTEN_ENABLED;

    MCPX_REG_WRITE(NV_PAPU_IEN, rInterruptMask.uValue);

    // Front end control.
    rFeControl.uValue = 0;
    rFeControl.TrapOnNotifier = NV_PAPU_FECTL_FENINT_ENABLED;
    rFeControl.Mode = NV_PAPU_FECTL_FEMETHMODE_HALTED;
    rFeControl.EnableLock = NV_PAPU_FECTL_FEMETH_PRIVLOCK_NOT_DISABLED;

    MCPX_REG_WRITE(NV_PAPU_FECTL, rFeControl.uValue);

    // Setup engine control.
    rSeControl.uValue = 0;
    rSeControl.GSCUpdate = NV_PAPU_SECTL_XCNTMODE_OFF;

    MCPX_REG_WRITE(NV_PAPU_SECTL, rSeControl.uValue);

    // Forced and ignored front end traps.
    dwForce[1] |= MCPX_MAKE_REG_VALUE(1, NV_PAPU_FETFORCE1_SE2FE_IDLE_VOICE);

    MCPX_REG_WRITE(NV_PAPU_FETFORCE0, dwForce[0]);
    MCPX_REG_WRITE(NV_PAPU_FETFORCE1, dwForce[1]);

    dwIgnore[0] |= MCPX_MAKE_REG_VALUE(1, NV_PAPU_FETIGNORE0_SET_VOICE_TAR_HRTF);
    dwIgnore[0] |= MCPX_MAKE_REG_VALUE(1, NV_PAPU_FETIGNORE0_VOICE_ON);

    MCPX_REG_WRITE(NV_PAPU_FETIGNORE0, dwIgnore[0]);
    MCPX_REG_WRITE(NV_PAPU_FETIGNORE1, dwIgnore[1]);

    ResetGlobalCounters();

    // Limits and context addresses.
    MCPX_REG_WRITE(NV_PAPU_FEMAXV, MCPX_HW_MAX_VOICES - 1);
    MCPX_REG_WRITE(NV_PAPU_FEMAXTV, MCPX_HW_MAX_3D_VOICES - 1);
    MCPX_REG_WRITE(NV_PAPU_FEMAXHT, MCPX_HW_MAX_3D_VOICES * MCPX_HW_3DFILTERS_PER_VOICE - 1);
    MCPX_REG_WRITE(NV_PAPU_FEMAXSESSL, MCPX_HW_MAX_SSL_PRDS - 1);
    MCPX_REG_WRITE(NV_PAPU_FEMAXSESGE, MCPX_HW_MAX_BUFFER_PRDS - 1);
    MCPX_REG_WRITE(NV_PAPU_FEMAXMB, MCPX_HW_MAX_SUBMIX_BINS);

    MCPX_REG_WRITE(NV_PAPU_FESESSLCTXPA, 0);
    MCPX_REG_WRITE(NV_PAPU_FESESSLMAXOFF, MCPX_MAX_VALID_ADDRESS);
    MCPX_REG_WRITE(NV_PAPU_FESESGECTXPA, 0);
    MCPX_REG_WRITE(NV_PAPU_FESESGEMAXOFF, MCPX_MAX_VALID_ADDRESS);
    MCPX_REG_WRITE(NV_PAPU_FEGPSGECTXPA, 0);
    MCPX_REG_WRITE(NV_PAPU_FEGPSGEMAXOFF, MCPX_MAX_VALID_ADDRESS);

    SetPrivLockState(FALSE);
    SetFrontEndState(MCPX_FE_STATE_FREE_RUNNING);
    SetFrontEndState(MCPX_FE_STATE_ISO);
    SetSetupEngineState(MCPX_SE_STATE_ISO);
}

extern "C" __declspec(dllimport) void __stdcall KeStallExecutionProcessor(DWORD MicroSeconds);

MCPX_ALLOC_CONTEXT CMcpxCore::m_ctxMemory[MCPX_MEM_COUNT];

const DWORD CMcpxCore::m_adwGPOutputBufferSizes[1] =
{
    0x2000
};
const DWORD CMcpxCore::m_adwEPOutputBufferSizes[2] =
{
    0x2000,
    0x4000
};

// Address: 0x001A5EE4
// Status: matching
HRESULT CMcpxCore::AllocateApuMemory(void)
{
    struct MCPX_ALLOC_CTX
    {
        DWORD Size;
        DWORD Alignment;
    };

    HRESULT hr = S_OK;
    MCPX_ALLOC_CTX Alloc[MCPX_MEM_COUNT];
    DWORD i;

    for(i = 0, Alloc[MCPX_MEM_GPOUTPUT].Size = 0; i < NUMELMS(m_adwGPOutputBufferSizes); i++)
    {
        Alloc[MCPX_MEM_GPOUTPUT].Size += m_adwGPOutputBufferSizes[i];
    }
    Alloc[MCPX_MEM_GPOUTPUT].Alignment = PAGE_SIZE;

    for(i = 0, Alloc[MCPX_MEM_EPOUTPUT].Size = 0; i < NUMELMS(m_adwEPOutputBufferSizes); i++)
    {
        Alloc[MCPX_MEM_EPOUTPUT].Size += m_adwEPOutputBufferSizes[i];
    }
    Alloc[MCPX_MEM_EPOUTPUT].Alignment = PAGE_SIZE;

    Alloc[MCPX_MEM_MAGICWRITE].Size = sizeof(DWORD);
    Alloc[MCPX_MEM_MAGICWRITE].Alignment = PAGE_SIZE;

    Alloc[MCPX_MEM_VOICE].Size = MCPX_HW_MAX_VOICES * NV_PAVS_SIZE;
    Alloc[MCPX_MEM_VOICE].Alignment = 0x8000;

    Alloc[MCPX_MEM_NOTIFIERS].Size = MCPX_HW_NOTIFICATION_SIZE * MCPX_HW_MAX_NOTIFIERS;
    Alloc[MCPX_MEM_NOTIFIERS].Alignment = 0x4000;

    Alloc[MCPX_MEM_INPUTSGE].Size = MCPX_HW_MAX_BUFFER_PRDS * NV_PSGE_SIZE;
    Alloc[MCPX_MEM_INPUTSGE].Alignment = 0x4000;

    Alloc[MCPX_MEM_INPUTPRD].Size = MCPX_HW_MAX_SSL_PRDS * NV_PSGE_SIZE;
    Alloc[MCPX_MEM_INPUTPRD].Alignment = 0x4000;

    Alloc[MCPX_MEM_HRTFTARGET].Size = MCPX_HW_MAX_3D_VOICES * MCPX_HW_3DFILTERS_PER_VOICE * NV_PAHRTFT_SIZE;
    Alloc[MCPX_MEM_HRTFTARGET].Alignment = 0x4000;

    Alloc[MCPX_MEM_HRTFCURRENT].Size = MCPX_HW_MAX_3D_VOICES * NV_PAHRTFC_SIZE * 4;
    Alloc[MCPX_MEM_HRTFCURRENT].Alignment = 0x4000;

    Alloc[MCPX_MEM_GPOUTPUTSGE].Size = Alloc[MCPX_MEM_GPOUTPUT].Size / PAGE_SIZE * NV_PSGE_SIZE;
    Alloc[MCPX_MEM_GPOUTPUTSGE].Alignment = 0x4000;

    Alloc[MCPX_MEM_EPOUTPUTSGE].Size = Alloc[MCPX_MEM_EPOUTPUT].Size / PAGE_SIZE * NV_PSGE_SIZE;
    Alloc[MCPX_MEM_EPOUTPUTSGE].Alignment = 0x4000;

    Alloc[MCPX_MEM_GPMULTIPASS].Size = MCPX_HW_MULTIPASS_NUM_PAGES * PAGE_SIZE;
    Alloc[MCPX_MEM_GPMULTIPASS].Alignment = 0x4000;

    Alloc[MCPX_MEM_GPSCRATCH].Size = ((MCPX_HW_MULTIPASS_NUM_PAGES + MCPX_HW_AC3_NUM_INPUT_PAGES) * PAGE_SIZE) + MCPX_GLOBAL_PROC_SCRATCH_SIZE;
    Alloc[MCPX_MEM_GPSCRATCH].Alignment = 0x4000;

    Alloc[MCPX_MEM_GPSCRATCHSGE].Size = (MCPX_HW_MAX_FX_SCRATCH_PAGES + (Alloc[MCPX_MEM_GPSCRATCH].Size / PAGE_SIZE)) * NV_PSGE_SIZE;
    Alloc[MCPX_MEM_GPSCRATCHSGE].Alignment = 0x4000;

    Alloc[MCPX_MEM_EPSCRATCH].Size = ((CMcpxEPDspManager::AC3GetTotalScratchSize() / PAGE_SIZE) + 1 + MCPX_HW_AC3_NUM_INPUT_PAGES) * PAGE_SIZE;
    Alloc[MCPX_MEM_EPSCRATCH].Alignment = 0x4000;

    Alloc[MCPX_MEM_EPSCRATCHSGE].Size = Alloc[MCPX_MEM_EPSCRATCH].Size / PAGE_SIZE * NV_PSGE_SIZE;
    Alloc[MCPX_MEM_EPSCRATCHSGE].Alignment = 0x4000;

    if(CMcpxSlopMemoryHeap::m_pSlopMemoryHeap)
    {
        m_pSlopMemoryHeap = ADDREF(CMcpxSlopMemoryHeap::m_pSlopMemoryHeap);
    }
    else
    {
        hr = HRFROMP(m_pSlopMemoryHeap = NEW(CMcpxSlopMemoryHeap));
    }

    for(i = 0; (i < NUMELMS(Alloc)) && SUCCEEDED(hr); i++)
    {
        m_ctxMemory[i].Size = Alloc[i].Size;
        hr = AllocateContext(&m_ctxMemory[i], Alloc[i].Alignment, PAGE_READWRITE_);

        if(SUCCEEDED(hr))
        {
            m_ctxMemory[i].fOwned = !m_pSlopMemoryHeap->AddRun(m_ctxMemory[i].VirtualAddress, ((m_ctxMemory[i].Size + PAGE_SIZE - 1) / PAGE_SIZE) * PAGE_SIZE, m_ctxMemory[i].Size);
        }
    }

    return hr;
}

// Address: 0x001A6064
// Status: matching
BOOL CMcpxCore::IdleVoiceProcessor(BOOL fIdle)
{
    DWORD dwTimeout = MCPX_HW_FRAME_LENGTH_US;
    R_FE_CONTROL rFeControl;
    R_SE_CONTROL rSeControl;
    CMcpxNotifier Notifier;
    AutoIrql();

    if(fIdle)
    {
        fIdle = FALSE;

        MCPX_REG_READ(NV_PAPU_FECTL, &rFeControl.uValue);

        if(NV_PAPU_FECTL_FEMETHMODE_FREE_RUNNING == rFeControl.Mode)
        {
            MCPX_REG_READ(NV_PAPU_SECTL, &rSeControl.uValue);

            if(NV_PAPU_SECTL_XCNTMODE_OFF != rSeControl.GSCUpdate)
            {
                fIdle = TRUE;

                MCPX_CHECK_VOICE_FIFO(1);
                MCPX_VOICE_WRITE(SetProcessorMode, 0);

                if(m_ctxMemory[MCPX_MEM_NOTIFIERS].VirtualAddress)
                {
                    Notifier.m_paNotifier = (BYTE *)m_ctxMemory[MCPX_MEM_NOTIFIERS].VirtualAddress;
                    Notifier.m_dwNotifierCount = 1;
                    Notifier.Reset();

                    MCPX_VOICE_WRITE(Synchronize, 2);

                    while(!Notifier.GetStatus(0))
                    {
                        KeStallExecutionProcessor(1);

                        if(!dwTimeout--)
                        {
                            break;
                        }
                    }

                    Notifier.Reset();
                }
                else
                {
                    KeStallExecutionProcessor(dwTimeout);
                }
            }
        }
    }
    else
    {
        MCPX_CHECK_VOICE_FIFO(1);
        MCPX_VOICE_WRITE(SetProcessorMode, 1);
    }

    return fIdle;
}


// Address: 0x001A6145
// Status: matching
// DirectSound::CMcpxCore::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x001A5671
// Status: matching
void CMcpxCore::SetupVoiceProcessor(void)
{
    DWORD dwHrtfMixBins;
    DWORD i;

    MCPX_CHECK_VOICE_FIFO(8);

    for(i = 0; i < MCPX_HW_MAX_VOICES; i++)
    {
        MCPX_VOICE_STRUCT(i, NV_PAVS_VOICE_TAR_PITCH_LINK) = i & 0xFFFF;
    }

    MCPX_REG_WRITE(NV_PAPU_VPVADDR, m_ctxMemory[MCPX_MEM_VOICE].PhysicalAddress);
    MCPX_REG_WRITE(NV_PAPU_VPHTADDR, m_ctxMemory[MCPX_MEM_HRTFTARGET].PhysicalAddress);
    MCPX_REG_WRITE(NV_PAPU_VPHCADDR, m_ctxMemory[MCPX_MEM_HRTFCURRENT].PhysicalAddress);
    MCPX_REG_WRITE(NV_PAPU_VPSGEADDR, m_ctxMemory[MCPX_MEM_INPUTSGE].PhysicalAddress);
    MCPX_REG_WRITE(NV_PAPU_VPSSLADDR, m_ctxMemory[MCPX_MEM_INPUTPRD].PhysicalAddress);
    MCPX_REG_WRITE(NV_PAPU_FENADDR, m_ctxMemory[MCPX_MEM_NOTIFIERS].PhysicalAddress);

    MCPX_VOICE_WRITE(SetPitchTracking, MCPX_HW_DEFAULT_TRACKING);
    MCPX_VOICE_WRITE(SetFilterTracking, MCPX_HW_DEFAULT_TRACKING);
    MCPX_VOICE_WRITE(SetVolumeTracking, MCPX_HW_DEFAULT_TRACKING);
    MCPX_VOICE_WRITE(SetHRTFTracking, MCPX_HW_DEFAULT_TRACKING);
    MCPX_VOICE_WRITE(SetITDTracking, MCPX_HW_DEFAULT_TRACKING);

    MCPX_VOICE_WRITE(SetCurrentInBufSGE, MCPX_HW_MAX_BUFFER_PRDS - 1);
    MCPX_VOICE_WRITE(SetCurrentInBufSGEOffset, m_ctxMemory[MCPX_MEM_GPMULTIPASS].PhysicalAddress);

    dwHrtfMixBins = (DirectSoundRequiredMixBins_3D.lpMixBinVolumePairs[0].dwMixBin & 0x1F);
    dwHrtfMixBins |= (DirectSoundRequiredMixBins_3D.lpMixBinVolumePairs[1].dwMixBin & 0x1F) << 8;
    dwHrtfMixBins |= (DirectSoundRequiredMixBins_3D.lpMixBinVolumePairs[2].dwMixBin & 0x1F) << 16;
    dwHrtfMixBins |= (DirectSoundRequiredMixBins_3D.lpMixBinVolumePairs[3].dwMixBin & 0x1F) << 24;

    MCPX_VOICE_WRITE(SetHRTFSubmixes, dwHrtfMixBins);
}

// Programs the global processor output FIFO and starts it. The original never
// initializes rControl, so the idle request is merged into whatever the stack held
// (the this pointer); the 4134 build keeps that defect.
// Address: 0x001A5742
// Status: matching
void CMcpxCore::SetupGlobalProcessor(void)
{
    DWORD dwTotalSgeCount;
    DWORD dwSgeOffset;
    DWORD dwAddress;
    R_GP_CONTROL rControl;
    DWORD dwPos;
    DWORD i, z;
    MCP1_PRD *pPrd;

    MCPX_REG_WRITE(NV_PAPU_GPFADDR, m_ctxMemory[MCPX_MEM_GPOUTPUTSGE].PhysicalAddress);
    MCPX_REG_WRITE(NV_PAPU_GPGET, 0);
    MCPX_REG_WRITE(NV_PAPU_GPPUT, 0);

    dwTotalSgeCount = m_ctxMemory[MCPX_MEM_GPOUTPUT].Size / PAGE_SIZE;

    MCPX_REG_WRITE(NV_PAPU_GPFMAXSGE, dwTotalSgeCount - 1);
    MCPX_REG_WRITE(NV_PAPU_FEMAXGPSGE, dwTotalSgeCount - 1);

    MCPX_REG_WRITE(NV_PAPU_GPOFBASE0, 0);
    MCPX_REG_WRITE(NV_PAPU_GPOFEND0, m_adwGPOutputBufferSizes[0]);

    pPrd = (MCP1_PRD *)m_ctxMemory[MCPX_MEM_GPOUTPUTSGE].VirtualAddress;

    for(i = 0, dwSgeOffset = 0; i < 1; i++)
    {
        for(z = 0; z < m_adwGPOutputBufferSizes[i] / PAGE_SIZE; z++)
        {
            dwAddress = m_ctxMemory[MCPX_MEM_GPOUTPUT].PhysicalAddress + ((dwSgeOffset + z) * PAGE_SIZE);

            MCPX_CHECK_VOICE_FIFO(2);
            MCPX_VOICE_WRITE(SetCurrentOutBufSGE, dwSgeOffset + z);
            MCPX_VOICE_WRITE(SetOutBufSGEOffset, dwAddress);

            pPrd[dwSgeOffset + z].uAddr = dwAddress;
            pPrd[dwSgeOffset + z].uControl = 0;
        }

        MCPX_CHECK_VOICE_FIFO(2);
        MCPX_VOICE_WRITE(SetOutBuf[i].BA, dwSgeOffset * PAGE_SIZE);
        MCPX_VOICE_WRITE(SetOutBuf[i].Len, m_adwGPOutputBufferSizes[i]);

        dwSgeOffset += z;
    }

    if(!m_pGpDspManager)
    {
        m_pGpDspManager = NEW(CMcpxGPDspManager);
        m_pGpDspManager->Initialize();
    }

    MCPX_REG_WRITE(NV_PAPU_GPRST, 1);

    rControl.Idle = 1;
    rControl.IntrNotify = 0;
    MCPX_REG_WRITE(NV_PAPU_GPIDRDY, rControl.uValue);
    MCPX_REG_WRITE(NV_PAPU_GPISTS, 0xFF);

    MCPX_REG_READ(NV_PAPU_GPOFBASE0, &dwPos);
    MCPX_REG_WRITE(NV_PAPU_GPOFBASE0 + 8, dwPos);
    MCPX_REG_READ(NV_PAPU_GPOFBASE0 + 0x10, &dwPos);
    MCPX_REG_WRITE(NV_PAPU_GPOFBASE0 + 0x18, dwPos);
    MCPX_REG_READ(NV_PAPU_GPOFBASE0 + 0x20, &dwPos);
    MCPX_REG_WRITE(NV_PAPU_GPOFBASE0 + 0x28, dwPos);
    MCPX_REG_READ(NV_PAPU_GPOFBASE0 + 0x30, &dwPos);
    MCPX_REG_WRITE(NV_PAPU_GPOFBASE0 + 0x38, dwPos);

    MCPX_REG_WRITE(NV_PAPU_GPRST, 3);
}

// Programs the encode processor output FIFOs and starts it. The first call also
// creates the encode DSP manager and selects the Dolby encoding mode from the
// speaker configuration.
// Address: 0x001A586B
// Status: matching
void CMcpxCore::SetupEncodeProcessor(void)
{
    DWORD dwTotalSgeCount;
    DWORD dwSgeOffset;
    DWORD dwAddress;
    R_GP_CONTROL rControl;
    MCP1_PRD *pPrd;
    DOLBY_CONFIG_TABLE *pTable;
    BOOL fInitial;
    DWORD i, z;

    MCPX_REG_WRITE(NV_PAPU_EPRST, 1);

    if(fInitial = !m_pEpDspManager)
    {
        m_pEpDspManager = NEW(CMcpxEPDspManager);
        m_pEpDspManager->Initialize(m_pGpDspManager);
    }

    MCPX_REG_WRITE(NV_PAPU_EPFADDR, m_ctxMemory[MCPX_MEM_EPOUTPUTSGE].PhysicalAddress);
    MCPX_REG_WRITE(NV_PAPU_EPGET, 0);
    MCPX_REG_WRITE(NV_PAPU_EPPUT, 0);

    dwTotalSgeCount = m_ctxMemory[MCPX_MEM_EPOUTPUT].Size / PAGE_SIZE;

    MCPX_REG_WRITE(NV_PAPU_EPFMAXSGE, dwTotalSgeCount - 1);

    pPrd = (MCP1_PRD *)m_ctxMemory[MCPX_MEM_EPOUTPUTSGE].VirtualAddress;

    for(i = 0, dwSgeOffset = 0; i < 2; i++)
    {
        for(z = 0; z < m_adwEPOutputBufferSizes[i] / PAGE_SIZE; z++)
        {
            dwAddress = m_ctxMemory[MCPX_MEM_EPOUTPUT].PhysicalAddress + ((dwSgeOffset + z) * PAGE_SIZE);

            pPrd[dwSgeOffset + z].uAddr = dwAddress;
            pPrd[dwSgeOffset + z].uControl = 0;
        }

        MCPX_REG_WRITE(NV_PAPU_EPOFBASE0 + (0x10 * i), dwSgeOffset * PAGE_SIZE);
        MCPX_REG_WRITE(NV_PAPU_EPOFEND0 + (0x10 * i), dwSgeOffset * PAGE_SIZE + m_adwEPOutputBufferSizes[i]);

        dwSgeOffset += z;
    }

    if(fInitial)
    {
        m_pEpDspManager->AC3SetAnalogOutput(0, m_adwEPOutputBufferSizes[0]);
        m_pEpDspManager->AC3SetDigitalOutput(1, m_adwEPOutputBufferSizes[1]);

        m_pGpDspManager->SetMultipassBuffer(&m_ctxMemory[MCPX_MEM_GPMULTIPASS], MCPX_HW_MULTIPASS_NUM_PAGES);

        if(!DSSPEAKER_IS_SURROUND_ENCODED_(m_pSettings->m_dwSpeakerConfig))
        {
            pTable = m_pEpDspManager->GetDolbyConfigTable();
            pTable->do_surround_encode = FALSE;
            pTable->do_game_encode = FALSE;

            if(DSSPEAKER_BASIC_(m_pSettings->m_dwSpeakerConfig) == 1)
            {
                pTable->do_downmix_encode = 1;
            }
            else
            {
                pTable->do_downmix_encode = 2;
            }
        }
    }

    MCPX_REG_WRITE(NV_PAPU_EPDCFG, 0);

    rControl.uValue = 0;
    rControl.Idle = 1;
    rControl.IntrNotify = 0;
    MCPX_REG_WRITE(NV_PAPU_EPIDRDY, rControl.uValue);
    MCPX_REG_WRITE(NV_PAPU_EPISTS, 0xFFFFFFFF);

    MCPX_REG_WRITE(NV_PAPU_EPRST, 3);
}

// Address: 0x001A59F3
// Status: matching
HRESULT CMcpxCore::SetupAc97(void)
{
    HRESULT hr = S_OK;
    DWORD dwBufferAddress;
    const DWORD *adwBufferSizes;

    dwBufferAddress = m_ctxMemory[MCPX_MEM_EPOUTPUT].PhysicalAddress;
    adwBufferSizes = m_adwEPOutputBufferSizes;

    hr = m_Ac97.Initialize(AC97_OBJECTF_DIRECTISR);

    if(SUCCEEDED(hr))
    {
        hr = m_Ac97.CreateChannel(0);
    }

    if(SUCCEEDED(hr))
    {
        hr = m_Ac97.m_apChannels[0]->Initialize();
    }

    if(SUCCEEDED(hr))
    {
        m_Ac97.m_apChannels[0]->AttachPacket(dwBufferAddress, adwBufferSizes[0]);
    }

    if(SUCCEEDED(hr))
    {
        hr = m_Ac97.CreateChannel(1);
    }

    if(SUCCEEDED(hr))
    {
        hr = m_Ac97.m_apChannels[1]->Initialize();
    }

    if(SUCCEEDED(hr))
    {
        if(DSSPEAKER_IS_AC3(m_pSettings->m_dwSpeakerConfig))
        {
            m_Ac97.m_apChannels[1]->AttachPacket(dwBufferAddress + adwBufferSizes[0], adwBufferSizes[1]);
            m_Ac97.m_apChannels[1]->SetMode(DSAC97_MODE_ENCODED);
        }
        else
        {
            m_Ac97.m_apChannels[1]->AttachPacket(dwBufferAddress, adwBufferSizes[0]);
            m_Ac97.m_apChannels[1]->SetMode(DSAC97_MODE_PCM);
        }
    }

    return hr;
}

// Address: 0x001A5AB9
// Status: matching
void CMcpxCore::SetInterruptState(BOOL fEnabled)
{
    R_INTR rInterruptMask;
    AutoIrql();

    MCPX_REG_READ(NV_PAPU_IEN, &rInterruptMask.uValue);

    rInterruptMask.General = fEnabled ? NV_PAPU_IEN_GINTEN_ENABLED : NV_PAPU_IEN_GINTEN_DISABLED;

    MCPX_REG_WRITE(NV_PAPU_IEN, rInterruptMask.uValue);
}

// Address: 0x001A5AF0
// Status: matching
void CMcpxCore::SetPrivLockState(BOOL fLocked)
{
    DWORD dwPrivLock;
    AutoIrql();

    MCPX_REG_READ(NV_PAPU_FEPRIVLOCK, &dwPrivLock);

    dwPrivLock = MCPX_SET_REG_VALUE(dwPrivLock, fLocked ? NV_PAPU_FEPRIVLOCK_VALUE_LOCKED : NV_PAPU_FEPRIVLOCK_VALUE_UNLOCKED, NV_PAPU_FEPRIVLOCK_VALUE);

    MCPX_REG_WRITE(NV_PAPU_FEPRIVLOCK, dwPrivLock);
}

// Address: 0x001A5B27
// Status: matching
void CMcpxCore::SetFrontEndState(MCPX_FE_STATE nState)
{
    R_FE_CONTROL rFeControl;
    AutoIrql();

    MCPX_REG_READ(NV_PAPU_FECTL, &rFeControl.uValue);

    switch(nState)
    {
        case MCPX_FE_STATE_HALTED:
            rFeControl.Mode = NV_PAPU_FECTL_FEMETHMODE_HALTED;
            break;

        case MCPX_FE_STATE_FREE_RUNNING:
            rFeControl.Mode = NV_PAPU_FECTL_FEMETHMODE_FREE_RUNNING;
            break;

        case MCPX_FE_STATE_ISO:
            rFeControl.WriteISO = NV_PAPU_FECTL_FEMWTYP_ISO;
            rFeControl.ReadISO = NV_PAPU_FECTL_FEMRTYP_ISO;
            rFeControl.NotifyISO = NV_PAPU_FECTL_FENTYP_ISO;
            rFeControl.PIOClass = NV_PAPU_FECTL_FEPIOCLASS_ISO;
            break;

        case MCPX_FE_STATE_NON_ISO:
            rFeControl.WriteISO = NV_PAPU_FECTL_FEMWTYP_NON_ISO;
            rFeControl.ReadISO = NV_PAPU_FECTL_FEMRTYP_NON_ISO;
            rFeControl.NotifyISO = NV_PAPU_FECTL_FENTYP_NON_ISO;
            rFeControl.PIOClass = NV_PAPU_FECTL_FEPIOCLASS_NON_ISO;
            break;

        default:
            break;
    }

    MCPX_REG_WRITE(NV_PAPU_FECTL, rFeControl.uValue);
}

// Address: 0x001A5B82
// Status: matching
void CMcpxCore::SetSetupEngineState(MCPX_SE_STATE nState)
{
    R_SE_CONTROL rSeControl;
    AutoIrql();

    MCPX_REG_READ(NV_PAPU_SECTL, &rSeControl.uValue);

    switch(nState)
    {
        case MCPX_SE_STATE_OFF:
            rSeControl.GSCUpdate = NV_PAPU_SECTL_XCNTMODE_OFF;
            break;

        case MCPX_SE_STATE_AC_SYNC:
            rSeControl.GSCUpdate = NV_PAPU_SECTL_XCNTMODE_AC_SYNC;
            break;

        case MCPX_SE_STATE_SW:
            rSeControl.GSCUpdate = NV_PAPU_SECTL_XCNTMODE_SW;
            break;

        case MCPX_SE_STATE_FREE_RUNNING:
            rSeControl.GSCUpdate = NV_PAPU_SECTL_XCNTMODE_FREE_RUNNING;
            break;

        case MCPX_SE_STATE_ISO:
            rSeControl.SampleReadISO = NV_PAPU_SECTL_SESRTYP_ISO;
            rSeControl.WriteISO = NV_PAPU_SECTL_SEPWTYP_ISO;
            rSeControl.ReadISO = NV_PAPU_SECTL_SEPRTYP_ISO;
            break;

        case MCPX_SE_STATE_NON_ISO:
            rSeControl.SampleReadISO = NV_PAPU_SECTL_SESRTYP_NON_ISO;
            rSeControl.WriteISO = NV_PAPU_SECTL_SEPWTYP_NON_ISO;
            rSeControl.ReadISO = NV_PAPU_SECTL_SEPRTYP_NON_ISO;
            break;

        default:
            break;
    }

    MCPX_REG_WRITE(NV_PAPU_SECTL, rSeControl.uValue);
}

// Address: 0x001A5BE4
// Status: matching
DWORD CMcpxCore::GetPhysicalMemoryProperties(LPVOID pvBuffer, DWORD dwBufferSize, LPDWORD pdwPageOffset, LPDWORD pdwContiguousLength)
{
    DWORD dwBasePhysicalAddress;
    DWORD dwBasePageOffset;
    DWORD dwContiguousLength;
    DWORD dwPhysicalAddress;

    dwBasePhysicalAddress = MmGetPhysicalAddress(pvBuffer);

    dwBasePageOffset = BYTE_OFFSET(pvBuffer);

    if(pdwPageOffset)
    {
        *pdwPageOffset = dwBasePageOffset;
    }

    // Count the contiguous bytes in the remaining pages.
    if(pdwContiguousLength)
    {
        dwContiguousLength = PAGE_SIZE - dwBasePageOffset;

        while(dwContiguousLength < dwBufferSize)
        {
            dwPhysicalAddress = MmGetPhysicalAddress((LPBYTE)pvBuffer + dwContiguousLength);

            if(dwBasePhysicalAddress + dwContiguousLength != dwPhysicalAddress)
            {
                break;
            }

            dwContiguousLength += PAGE_SIZE;
        }

        *pdwContiguousLength = min(dwContiguousLength, dwBufferSize);
    }

    return dwBasePhysicalAddress;
}

// Address: 0x001A5C5B
// Status: matching
DWORD CMcpxCore::MapTransfer(LPVOID *ppvBuffer, LPDWORD pdwBufferSize, LPDWORD pdwBytesMapped)
{
    DWORD dwPhysicalAddress;
    DWORD dwPageOffset;
    DWORD dwBytesMapped;

    dwPhysicalAddress = GetPhysicalMemoryProperties(*ppvBuffer, *pdwBufferSize, &dwPageOffset, NULL);

    dwBytesMapped = min(PAGE_SIZE - dwPageOffset, *pdwBufferSize);

    *ppvBuffer = (LPBYTE)*ppvBuffer + dwBytesMapped;
    *pdwBufferSize -= dwBytesMapped;

    if(pdwBytesMapped)
    {
        *pdwBytesMapped = dwBytesMapped;
    }

    return dwPhysicalAddress;
}

// Address: 0x001A5C98
// Status: matching
HRESULT CMcpxCore::AllocateContext(PMCPX_ALLOC_CONTEXT pContext, DWORD dwAlignment, DWORD dwFlags)
{
    HRESULT hr;

    if(SUCCEEDED(hr = HRFROMP(pContext->VirtualAddress = PHYSALLOC(BYTE, pContext->Size, dwAlignment, dwFlags))))
    {
        pContext->PhysicalAddress = MmGetPhysicalAddress(pContext->VirtualAddress);
    }

    return hr;
}

// Address: 0x001A5CD7
// Status: matching
void CMcpxCore::ResetGlobalCounters(void)
{
    static const DWORD dwDelta = m_adwEPOutputBufferSizes[0] / 4;

    MCPX_REG_WRITE(NV_PAPU_IGSCNT, dwDelta);
    MCPX_REG_WRITE(NV_PAPU_XGSCNT, 0);
    MCPX_REG_WRITE(NV_PAPU_DGSCNT, dwDelta);
    MCPX_REG_WRITE(NV_PAPU_WGSCNT, dwDelta / 2);
    MCPX_REG_WRITE(NV_PAPU_RGSCNT, dwDelta - 1);
    MCPX_REG_WRITE(NV_PAPU_PGSCNT, 0);
    MCPX_REG_WRITE(NV_PAPU_EGSCNT, 6 * MCPX_HW_EP_STEP_SIZE);
    MCPX_REG_WRITE(NV_PAPU_DEGSCNT, MCPX_HW_EP_STEP_SIZE);
    MCPX_REG_WRITE(NV_PAPU_ECNTSTP, MCPX_HW_EP_STEP_SIZE);
    MCPX_REG_WRITE(NV_PAPU_EPOFCUR0, 1536);
    MCPX_REG_WRITE(NV_PAPU_EPOFCUR1, m_adwEPOutputBufferSizes[0] + 6144);
}
