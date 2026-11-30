/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   Minimal declarations of the MCPX voice objects for the DirectSound units
   (mcpvoice.cpp, mcpbuf.cpp, ...), taken from mcpvoice.h, mcpbuf.h, mcpxcore.h,
   mcpapu.h and dsapi.cpp and adjusted to
   the layout of the 4134 XBE (retail: no debug members, no m_rtVoiceOff). Object
   offsets were checked against the XBE. */
#ifndef DSOUND_MCPX_H
#define DSOUND_MCPX_H
#include "dsapi.h"
#include "mcpxdefs.h"

// Hardware scatter/gather entry
struct MCP1_PRD
{
    ULONG uAddr;
    ULONG uControl;
};

typedef unsigned char BYTE_;
typedef unsigned short *LPWORD;
typedef unsigned char *LPBYTE;
typedef BOOL BOOLEAN_;
typedef __int64 REFERENCE_TIME;
#define TRUE 1
#define FALSE 0
#define NUMELMS(a) (sizeof(a) / sizeof((a)[0]))
#define CONTAINING_RECORD(address, type, field) ((type *)((char *)(address) - (unsigned long)(&((type *)0)->field)))
#define HRFROMP(p) ((p) ? S_OK : E_OUTOFMEMORY)
#define CHECKRANGE(value, min, max) \
    { if((value) < (min)) { (value) = (min); } else if((value) > (max)) { (value) = (max); } }
#define ZeroMemory(d, n) memset(d, 0, n)
#define DISPATCH_LEVEL 2
extern "C" void * __cdecl memset(void *, int, unsigned int);
#pragma intrinsic(memset)
extern "C" void * __cdecl memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memcpy)
PLIST_ENTRY __stdcall RemoveEntryList(PLIST_ENTRY Entry);


#define NEW(type) new type
#define DELETE(p) { if(p) { DirectSound::CMemoryManager::MemFree(p); (p) = NULL; } }
#define MCPX_MEM_VOICE 3
#define MCPX_MEM_NOTIFIERS 4
#define InitializeListHead(ListHead) \
    ((ListHead)->Flink = (ListHead)->Blink = (ListHead))
#define CopyMemory(d, s, n) memcpy(d, s, n)
__inline void InsertHeadList(PLIST_ENTRY ListHead, PLIST_ENTRY Entry)
{
    Entry->Flink = ListHead->Flink;
    Entry->Blink = ListHead;
    Entry->Flink->Blink = Entry;
    Entry->Blink->Flink = Entry;
}
__inline void InsertTailList(PLIST_ENTRY ListHead, PLIST_ENTRY Entry)
{
    Entry->Flink = ListHead;
    Entry->Blink = ListHead->Blink;
    Entry->Blink->Flink = Entry;
    Entry->Flink->Blink = Entry;
}
#define DSLFO_MULTI 0
#define DSLFO_PITCH 1
#define DSEG_MULTI 0
#define DSEG_AMPLITUDE 1
#define DSFILTER_MODE_BYPASS 0
#define DSFILTER_MODE_MULTI 3
#define MCPX_VOICE_STRUCT(voice_index, reg) \
    (*(volatile DWORD *)((DWORD)CMcpxCore::m_ctxMemory[MCPX_MEM_VOICE].VirtualAddress + ((DWORD)(voice_index) * NV_PAVS_SIZE) + (reg)))
#define DSBCAPS_CTRL3D 0x00000010
#define DSBCAPS_MIXIN 0x00002000
#define DSBCAPS_LOCDEFER 0x00040000
#define DSBCAPS_FXIN 0x00080000
#define DSBPLAY_LOOPING 0x00000001
#define DSBPN_OFFSETSTOP 0xFFFFFFFF
extern "C" __declspec(dllimport) LONG __stdcall NtSetEvent(HANDLE EventHandle, LONG *PreviousState);
#define DSBCAPS_SUBMIXMASK 0x00082000
#define DSMIXBIN_FIRST 0
#define DSMIXBIN_LAST 31
#define DSMIXBIN_3D_FRONT_LEFT 6
#define DSMIXBIN_3D_FRONT_RIGHT 7
#define DSMIXBIN_3D_BACK_LEFT 8
#define DSMIXBIN_3D_BACK_RIGHT 9
#define DSMIXBIN_I3DL2 10
#define DSMIXBIN_SUBMIX 31
#define DS3DMODE_NORMAL 0
#define DS3DMODE_DISABLE 2
#define DSBPITCH_MIN (-0x7FFF)
#define DSBPITCH_MAX 0x1FFF
#define WAVE_FORMAT_PCM 1
#define WAVE_FORMAT_XBOX_ADPCM 0x69
#define MCPX_BASEFREQ 48000

// Hardware registers: the voice processor lives at the APU base plus 0x20000.
#define MCPX_REGISTER_ADDRESS(reg) (0xFE800000 + (reg))
#define MCPX_VOICE_PROCESSOR_BASE MCPX_REGISTER_ADDRESS(0x20000)
#define MCPX_VOICE_REGISTER(reg) (((MCPXVPREGSET *)MCPX_VOICE_PROCESSOR_BASE)->reg)
#define MCPX_CHECK_VOICE_FIFO(method_count) \
    { while(MCPX_VOICE_REGISTER(PIOFree) / 4 < (DWORD)(method_count)) { } }
#define MCPX_VOICE_WRITE(reg, value) \
    { MCPX_VOICE_REGISTER(reg) = (DWORD)(value); }
#define MCPX_REF_SHIFT(drf) (0 ? drf)
#define MCPX_REF_MASK(drf) ((1 << ((1 ? drf) - (0 ? drf) + 1)) - 1)
#define MCPX_CLEAR_REG_VALUE(arg, drf) ((arg) & ~(MCPX_REF_MASK(drf) << MCPX_REF_SHIFT(drf)))
#define MCPX_MAKE_REG_VALUE(val, drf) ((((DWORD)(val)) & MCPX_REF_MASK(drf)) << MCPX_REF_SHIFT(drf))
#define MCPX_GET_REG_VALUE(arg, drf) (((arg) >> MCPX_REF_SHIFT(drf)) & MCPX_REF_MASK(drf))
#define MCPX_SET_REG_VALUE(arg, val, drf) (MCPX_CLEAR_REG_VALUE(arg, drf) | MCPX_MAKE_REG_VALUE(val, drf))

#pragma pack(push, 1)
// Interrupt, front end and setup engine control registers (mcpxhw.h).
union R_INTR
{
    struct
    {
        ULONG General : 1;
        ULONG DeltaWarning : 1;
        ULONG RetriggerEvent : 1;
        ULONG DeltaPanic : 1;
        ULONG FETrap : 1;
        ULONG FENotify : 1;
        ULONG FEVoice : 1;
        ULONG FEMethodOverFlow : 1;
        ULONG GPMailbox : 1;
        ULONG GPNotify : 1;
        ULONG EPMailbox : 1;
        ULONG EPNotify : 1;
        ULONG : 21;
    };
    ULONG uValue;
};

union R_FE_CONTROL
{
    struct
    {
        ULONG NotifyISO : 1;
        ULONG ReadISO : 1;
        ULONG WriteISO : 1;
        ULONG TrapOnNotifier : 1;
        ULONG Lock : 1;
        ULONG Mode : 3;
        ULONG TrapReason : 4;
        ULONG PIOClass : 1;
        ULONG EnableLock : 1;
        ULONG MethodOrigin : 1;
        ULONG ValidSESSL : 1;
        ULONG ValidSESGE : 1;
        ULONG ValidGPSGE : 1;
        ULONG : 14;
    };
    ULONG uValue;
};

union R_SE_CONTROL
{
    struct
    {
        ULONG ReadISO : 1;
        ULONG WriteISO : 1;
        ULONG SampleReadISO : 1;
        ULONG GSCUpdate : 2;
        ULONG DeltaWarn : 1;
        ULONG Retriggered : 1;
        ULONG DeltaPanic : 1;
        ULONG : 24;
    };
    ULONG uValue;
};
#pragma pack(pop)
#define MCPX_REGISTER(reg) (*(volatile DWORD *)MCPX_REGISTER_ADDRESS(reg))
#define MCPX_FE_STATE_HALTED 0
#define MCPX_FE_STATE_FREE_RUNNING 1
#define MCPX_FE_STATE_ISO 2
#define MCPX_FE_STATE_NON_ISO 3
#define MCPX_SE_STATE_OFF 0
#define MCPX_SE_STATE_AC_SYNC 1
#define MCPX_SE_STATE_SW 2
#define MCPX_SE_STATE_FREE_RUNNING 3
#define MCPX_SE_STATE_ISO 4
#define MCPX_SE_STATE_NON_ISO 5

typedef WORD MCPX_VOICE_HANDLE;
#define MCPX_VOICE_HANDLE_INVALID ((MCPX_VOICE_HANDLE)~0UL)
#define MCPX_VOICELIST_INVALID 0xFF
#define MCPX_NOTIFIER_BASE_OFFSET 2
#define MCPX_NOTIFIER_COUNT 4

#define MCPX_VOICESTATUS_ALLOCATED 0x0001
#define MCPX_VOICESTATUS_ACTIVE 0x0002
#define MCPX_VOICESTATUS_PAUSED 0x0004
#define MCPX_VOICESTATUS_NOTEOFF 0x0008
#define MCPX_VOICESTATUS_PERSIST 0x0010
#define MCPX_VOICESTATUS_BUFFERMAPPED 0x0100
#define MCPX_VOICESTATUS_DEACTIVATEMASK (MCPX_VOICESTATUS_ALLOCATED | MCPX_VOICESTATUS_BUFFERMAPPED | MCPX_VOICESTATUS_PERSIST)
#define MCPX_VOICESTATUS_VOICEOFF 0x8000
#define MCPX_VOICESTATUS_LOOPING 0x0200
#define DSBSTATUS_PLAYING 0x00000001
#define DSBSTATUS_LOOPING 0x00000004
#define MCPX_VOICESTATUS_ACTIVEMASK (MCPX_VOICESTATUS_ALLOCATED | MCPX_VOICESTATUS_ACTIVE)


struct MCPX_VOICE_REGCACHE
{
    DWORD CfgFMT;
    DWORD CfgMISC;
    DWORD CfgENV0;
    DWORD CfgENVA;
    DWORD CfgENV1;
    DWORD CfgENVF;
    DWORD CfgLFODLY;
    DWORD LFOENV;
    DWORD LFOMOD;
    DWORD TarFCA;
    DWORD TarFCB;
    DWORD VoiceOn;
};

struct MCPX_VOICE_VOLUME
{
    DWORD TarVOLA[3];
    DWORD TarVOLB[3];
    DWORD TarVOLC[3];
};
typedef MCPX_VOICE_VOLUME *LPMCPX_VOICE_VOLUME;

// Kernel objects embedded in CMcpxAPU (ntos.h); of the DPC and the timer only the sizes matter here.
struct KDPC { WORD Type; BYTE m_abPad[0x1c - 2]; };
typedef struct _KINTERRUPT {
    BYTE (__stdcall *ServiceRoutine)(struct _KINTERRUPT *Interrupt, PVOID ServiceContext);
    PVOID ServiceContext;
    ULONG BusInterruptLevel;
    ULONG Irql;
    BYTE Connected;
    BYTE ShareVector;
    BYTE Mode;
    ULONG ServiceCount;
    ULONG DispatchCode[22];
} KINTERRUPT;
#include "../hal.h"
struct KTIMER { BYTE m_abPad[0x28]; };
extern "C" __declspec(dllimport) BYTE __stdcall KeInsertQueueDpc(KDPC *Dpc, PVOID SystemArgument1, PVOID SystemArgument2);

#include "ac97.h"

namespace DirectSound
{
    class CMemoryManager
    {
    public:
        static void *MemAlloc(DSOUND_POOL_TAG nPoolTag, DWORD cbBuffer, BOOL fZeroInit);
        static void MemFree(void *pvBuffer);
        static void *PhysicalAlloc(DWORD cbBuffer, DWORD cbAlignment, DWORD dwFlags, BOOL fZeroInit);
        static void PhysicalFree(PVOID pvBuffer);
        static PVOID PoolAlloc(DSOUND_POOL_TAG nPoolTag, ULONG cbBuffer, BOOL fZeroInit);
        static void PoolFree(PVOID pvBuffer);
    };

    class CIrql
    {
    private:
        UCHAR m_irql;
        BOOL m_fRaised;
    public:
        CIrql(void) { m_fRaised = FALSE; }
        void Raise(void);
        void Lower(void);
    };

    class CAutoIrql : public CIrql
    {
    public:
        CAutoIrql(void);
        ~CAutoIrql(void);
    };
#define AutoIrql() DirectSound::CAutoIrql __AutoIrql

    // Listener bases of CMcpxAPU: CRefCount (0), CMcpxCore (8), CHrtfListener (0x58),
    // CI3dl2Listener (0x6c).
    struct DS3DLISTENERPARAMS
    {
        DS3DLISTENER HrtfParams;
        DSI3DL2LISTENER I3dl2Params;
        DWORD dwParameterMask;
    };

    class CDirectSoundSettings : public CRefCount
    {
    public:
        DWORD m_dwSpeakerConfig;
        DSEFFECTIMAGELOC m_EffectLocations;
        BYTE m_abMixBinHeadroom[DSMIXBIN_COUNT];
        DS3DLISTENERPARAMS m_3dParams;
        virtual ~CDirectSoundSettings(void) {}
    };

}


namespace DirectSound
{
    typedef int MCPX_FE_STATE;
    typedef int MCPX_SE_STATE;

    class CMcpxCore
    {
    public:
        static const DWORD m_adwGPOutputBufferSizes[1];
        static const DWORD m_adwEPOutputBufferSizes[2];
        static MCPX_ALLOC_CONTEXT m_ctxMemory[16];
        CMcpxCore(CDirectSoundSettings *pSettings);
        virtual ~CMcpxCore(void);
        HRESULT Initialize(void);
        HRESULT AllocateApuMemory(void);
        void SetupVoiceProcessor(void);
        HRESULT SetupAc97(void);
        void SetupFrontEndProcessor(void);
        void ResetGlobalCounters(void);
        void SetInterruptState(BOOL fEnabled);
        void SetPrivLockState(BOOL fLocked);
        void SetFrontEndState(MCPX_FE_STATE nState);
        void SetSetupEngineState(MCPX_SE_STATE nState);
        static DWORD __stdcall GetPhysicalMemoryProperties(LPVOID pvBuffer, DWORD dwBufferSize, LPDWORD pdwPageOffset, LPDWORD pdwContiguousLength);
        static DWORD __stdcall MapTransfer(LPVOID *ppvBuffer, LPDWORD pdwBufferSize, LPDWORD pdwBytesMapped);
        static HRESULT __stdcall AllocateContext(PMCPX_ALLOC_CONTEXT pContext, DWORD dwAlignment, DWORD dwFlags);
        BOOL IdleVoiceProcessor(BOOL fIdle);
        void SetupGlobalProcessor(void);
        void SetupEncodeProcessor(void);
        void SetupDSPs(void);
        void Reset(void);
        CDirectSoundSettings *m_pSettings;
        class CMcpxSlopMemoryHeap *m_pSlopMemoryHeap;
        class CMcpxGPDspManager *m_pGpDspManager;
        class CMcpxEPDspManager *m_pEpDspManager;
        CAc97Device m_Ac97;
    };

    class CMcpxGPDspManager
    {
    public:
        CMcpxGPDspManager(void);
        void Initialize(void);
        void SetMultipassBuffer(PMCPX_ALLOC_CONTEXT pMem, ULONG uNumOfPages);
        ~CMcpxGPDspManager(void);
        void AC3SetOutputBuffer(PMCPX_ALLOC_CONTEXT pMem, ULONG uNumOfPages);
        void RestoreCommandBlock(void);
        void CommitChanges(DWORD dwScratchOffset, DWORD dwDataSize);
        HRESULT SetEffectData(DWORD dwEffectIndex, DWORD dwOffset, LPCVOID pvData, DWORD dwDataSize, DWORD dwFlags);
        HRESULT GetEffectData(DWORD dwEffectIndex, DWORD dwOffset, LPVOID pvData, DWORD dwDataSize);
        BYTE m_abPad[0x3c];
    };

    class CHrtfListener
    {
    public:
        CHrtfListener(DS3DLISTENER &Params);
        void Calculate3d(DWORD dwParameterMask);
        DS3DLISTENER *m_pParams;
        D3DVECTOR m_vNormOrient;
        BYTE m_fSurround;
        BYTE m_abPad[3];
    };
    class CI3dl2Listener
    {
    public:
        CI3dl2Listener(const DSI3DL2LISTENER &Params);
        void Initialize(void);
        void CalculateI3dl2(void);
        BYTE m_abPad0[4];
        // The I3DL2 reverb effect data (DSFX_I3DL2REVERB_PARAMS): State.dwFlags is at 0x10.
        BYTE m_abI3dl2Data[0x10];
        DWORD m_dwStateFlags;
        BYTE m_abI3dl2DataEnd[0x220 - 0x14];
    };

    // 31-tap, 8-bit FIR filter data of the HRTF (hrtf.h).
    struct FIRFILTER8
    {
        BYTE Coeff[31];
        BYTE Delay;
    };
    typedef const FIRFILTER8 *LPCFIRFILTER8;

    struct HRTFFILTERPAIR
    {
        LPCFIRFILTER8 pLeftFilter;
        LPCFIRFILTER8 pRightFilter;
    };

    // A run of scatter-gather elements of the buffer heap (heap.h).
}


namespace DirectSound
{

    class CMcpxBufferSgeHeap
    {
    public:
        CMcpxBufferSgeHeap(void);
        virtual ~CMcpxBufferSgeHeap(void);
        HRESULT Initialize(WORD nLength);
        LPSGEHEAPRUNMARKER Alloc(LPVOID pvBuffer, DWORD dwBufferSize);
        void Free(LPSGEHEAPRUNMARKER pMarker);
        BYTE m_abPad[0x20];
    };

    // The part of the 3D calculation that is applied to the voice.
    struct HRTFVOICEDATA
    {
        LONG lDistanceVolume;
        LONG lConeVolume;
        LONG lFrontVolume;
        LONG lRearVolume;
        LONG lDopplerPitch;
        HRTFFILTERPAIR FilterPair;
    };

    // The calculated part of the 3D state of one source.
    struct HRTFSOURCE
    {
        D3DVECTOR vNormPos;
        D3DVECTOR vPDot;
        double dMagPos;
        float flAzimuth;
        float flElevation;
        float flThetaS;
        float unused_0x2C;
    };

    // Per-voice 3D state.
    class CHrtfSource
    {
    public:
        CHrtfSource(CHrtfListener &Listener, DS3DSOURCEPARAMS &Params);
        void GetHrtfFilterPair(void);
        void Calculate3d(DWORD dwParameterMask);
        HRTFSOURCE m_3dData;
        HRTFVOICEDATA m_3dVoiceData;
        CHrtfListener *m_pListener;
        DS3DSOURCEPARAMS *m_pParams;
        BYTE m_abPad1[0x58 - 0x54];
    private:
        static const HRTFSOURCE m_Default3dData;
        static const HRTFVOICEDATA m_Default3dVoiceData;
    };

    // The calculated I3DL2 values of one source: volumes and the two IIR filter words.
    struct I3DL2SOURCE
    {
        LONG lDirect;
        LONG lDirectHF;
        LONG lSource;
        LONG lSourceHF;
        DWORD nDirectIir;
        DWORD nReverbIir;
    };

    class CI3dl2Source
    {
    public:
        CI3dl2Source(const CI3dl2Listener &Listener, const DSI3DL2BUFFER &Params);
        void CalculateI3dl2(float flDistance);
        I3DL2SOURCE m_I3dl2Data;
        BYTE m_abPad2[0x20 - 0x18];
    };

    class CMcpxNotifier
    {
        friend class CMcpxCore;
    private:
        BYTE *m_paNotifier;
        DWORD m_dwNotifierCount;
    public:
        CMcpxNotifier(void) { Free(); }
        BOOL GetStatus(DWORD dwNotifierIndex);
        __inline void SetStatus(DWORD dwNotifierIndex, BOOL fSignaled)
        {
            m_paNotifier[dwNotifierIndex * 16 + 0xF] = fSignaled ? 1 : 0x80;
        }
        void Reset(void);
        void Initialize(DWORD dwBaseNotifierIndex, DWORD dwNotifierCount);
        __inline void Free(void)
        {
            m_paNotifier = NULL;
            m_dwNotifierCount = 0;
        }
    };

    __inline void CMcpxNotifier::Initialize(DWORD dwBaseNotifierIndex, DWORD dwNotifierCount)
    {
        m_paNotifier = (BYTE *)CMcpxCore::m_ctxMemory[MCPX_MEM_NOTIFIERS].VirtualAddress + dwBaseNotifierIndex * 16;
        m_dwNotifierCount = dwNotifierCount;

        Reset();
    }

    __inline BOOL CMcpxNotifier::GetStatus(DWORD dwNotifierIndex)
    {
        switch(m_paNotifier[dwNotifierIndex * 16 + 0xF])
        {
            case 1:
                return TRUE;

            case 0x80:
                return FALSE;

            default:
                return FALSE;
        }
    }

    // Resets every notifier to the idle status.
    __inline void CMcpxNotifier::Reset(void)
    {
        DWORD dwNotifierIndex;

        for(dwNotifierIndex = 0; dwNotifierIndex < m_dwNotifierCount; dwNotifierIndex++)
        {
            m_paNotifier[dwNotifierIndex * 16 + 0xF] = 0x80;
        }
    }

    class CMcpxVoiceNotifier : public CMcpxNotifier
    {
    public:
        void Initialize(MCPX_VOICE_HANDLE hVoice);
    };

    __inline void CMcpxVoiceNotifier::Initialize(MCPX_VOICE_HANDLE hVoice)
    {
        CMcpxNotifier::Initialize(MCPX_NOTIFIER_BASE_OFFSET + ((DWORD)hVoice * MCPX_NOTIFIER_COUNT), MCPX_NOTIFIER_COUNT);
    }

    class CDirectSoundVoiceSettings : public CRefCount
    {
    public:
        DWORD m_dwFlags;
        DSWAVEFORMAT m_fmt;
        LONG m_lPitch;
        LONG m_lVolume;
        DWORD m_dwHeadroom;
        DWORD m_dwMixBinCount;
        BYTE m_abMixBins[8];
        LONG m_alMixBinVolumes[DSMIXBIN_COUNT];
        class CDirectSoundBuffer *m_pMixinBuffer;
        DS3DSOURCEPARAMS *m_p3dParams;
    };

    class CMcpxVoiceClient;

    // A deferred command of a voice (mcpapu.h).
    struct MCPX_DEFERRED_COMMAND
    {
        LIST_ENTRY leListEntry;
        DWORD dwFlags;
        CMcpxVoiceClient *pVoice;
        DWORD dwCommand;
        DWORD dwContext;
        REFERENCE_TIME rtTimestamp;
    };
    typedef MCPX_DEFERRED_COMMAND *LPMCPX_DEFERRED_COMMAND;
#define MCPX_DEFERREDCMDF_LOWPRIORITY 0x00000001
#define MCPX_DEFERREDCMDF_SCHEDULED 0x00000002

    class CMcpxAPU : public CRefCount, public CMcpxCore, protected CHrtfListener, protected CI3dl2Listener
    {
        friend class CMcpxVoiceClient;
    public:
        WORD m_wFree2dVoices;
        WORD m_wFree3dVoices;
        BYTE m_abPad1[0x29c - 0x294];
        CMcpxBufferSgeHeap m_SgeHeap;
        volatile DWORD m_dwVoiceMapLock;
        CMcpxVoiceClient *m_apVoiceMap[256];
        LIST_ENTRY m_alstActiveVoices[3];
        LIST_ENTRY m_lstPendingInactiveVoices;
        LIST_ENTRY m_lstDeferredCommandsHigh;
        LIST_ENTRY m_lstDeferredCommandsLow;
        R_INTR m_arInterruptStatus[2];
        KDPC m_dpcInterrupt;
        KTIMER m_tmrDeferredCommandsHigh;
        KDPC m_dpcDeferredCommandsHigh;
        HAL_SHUTDOWN_REGISTRATION m_HalShutdownData;

        CMcpxAPU(CDirectSoundSettings *pSettings);
        virtual ~CMcpxAPU(void);
        HRESULT Initialize(void);
        static void __stdcall ApuShutdownNotifier(HAL_SHUTDOWN_REGISTRATION *pHalShutdownData);
        void BlockIdleHandler(void) { m_dwVoiceMapLock += 1; }
        void UnblockIdleHandler(void) { m_dwVoiceMapLock -= 1; }

        HRESULT AllocateVoices(CMcpxVoiceClient *pVoice);
        void FreeVoices(CMcpxVoiceClient *pVoice);
        HRESULT SetHrtfHeadroom(DWORD dwHeadroom);
        HRESULT SetMixBinHeadroom(DWORD dwMixBin);

        void Terminate(void);
        void WaitForMagicWrite(void);
        void ServiceVoiceInterrupt(void);
        static BYTE __stdcall GetInterruptStatusCallback(LPVOID pvContext);
        static DWORD m_dwDeltaPanicCount;
        static KINTERRUPT m_Interrupt;
        void HandleDeltaPanic(void);
        void HandleIdleVoice(DWORD dwIdleVoice);
        void RemoveIdleVoice(DWORD dwVoice);
        DWORD Commit3dSettings(void);
        BOOL ScheduleDeferredCommandLow(LPMCPX_DEFERRED_COMMAND pCmd);
        BOOL ScheduleDeferredCommandHigh(LPMCPX_DEFERRED_COMMAND pCmd);
        BOOL ScheduleDeferredCommand(LPMCPX_DEFERRED_COMMAND pCmd);
        void RemoveDeferredCommandHigh(LPMCPX_DEFERRED_COMMAND pCmd);
        void RemoveDeferredCommand(LPMCPX_DEFERRED_COMMAND pCmd);
        void ServiceDeferredCommandsHigh(void);
        void ServiceDeferredCommandsLow(void);
        static void __stdcall DeferredCommandDpcRoutine(KDPC *pDpc, LPVOID pvDeferredContext, LPVOID pvSystemContext1, LPVOID pvSystemContext2);
        void ServiceApuInterruptDpc(void);
        static void __stdcall ApuInterruptDpcRoutine(KDPC *pDpc, LPVOID pvDeferredContext, LPVOID pvSystemContext1, LPVOID pvSystemContext2);
        void HandleSoftwareMethod(DWORD dwMethod, DWORD dwParam);
        void HandleFETrap(void);
        BOOL ServiceApuInterrupt(void);
        static BOOLEAN_ __stdcall ApuInterruptServiceRoutine(void *pInterrupt, LPVOID pvContext);
    };

    class CMcpxVoiceClient : public CRefCount
    {
    public:
        CMcpxAPU *m_pMcpxApu;
        MCPX_VOICE_HANDLE m_ahVoices[3];
        volatile WORD m_dwStatus;
        MCPX_VOICE_REGCACHE m_RegCache;
        LIST_ENTRY m_lstSourceVoices;
        LIST_ENTRY m_leActiveVoice;
        LIST_ENTRY m_lePendingInactiveVoice;
        LIST_ENTRY m_leSourceVoice;
        BYTE m_bVoiceCount;
        BYTE m_bVoiceList;
        BYTE m_bAvailable3dFilter;
        BYTE m_bAlign0;
        CMcpxVoiceNotifier m_Notifier;
        CHrtfSource *m_pHrtfSource;
        CI3dl2Source *m_pI3dl2Source;
        CDirectSoundVoiceSettings *m_pSettings;
        DWORD m_dw3dMode;

        CMcpxVoiceClient(CMcpxAPU *pAPU, CDirectSoundVoiceSettings *pSettings);
        virtual ~CMcpxVoiceClient(void);
        virtual HRESULT Initialize(BOOL fStream);
        virtual HRESULT SetFormat(void);
        HRESULT SetMixBins(void);
        HRESULT SetVolume(void);
        HRESULT SetPitch(void);
        HRESULT SetLFO(LPCDSLFODESC pLfo);
        HRESULT SetEG(LPCDSENVELOPEDESC pEnv);
        void LoadHrtfFilter(void);
        void GetAntecedentVoice(LPBYTE pbVoiceList, CMcpxVoiceClient **ppAntecedentVoice);
        void RemoveIdleVoice(void);
        void DeactivateVoice(BOOL fBlock);
        void ActivateVoice(void);
        DWORD Commit3dSettings(void);
        void Apply3dSettings(DWORD dwChangeMask);
        HRESULT AllocateVoiceResources(void);
        void CacheMultiLfo(LPCDSLFODESC pLfo);
        void CachePitchLfo(LPCDSLFODESC pLfo);
        void CacheMultiEg(LPCDSENVELOPEDESC pEnv);
        void CacheAmplitudeEg(LPCDSENVELOPEDESC pEnv);
        HRESULT SetFilter(LPCDSFILTERDESC pFilterDesc);
        HRESULT DisconnectVoice(void);
        void ReleaseVoice(void);
        void WaitForVoiceOff(void);
        void ConvertMixBinValues(LPDWORD pdwVBin, LPDWORD pdwVoiceFormat);
        void ConvertVolumeValues(LPMCPX_VOICE_VOLUME pVolume);
        void ConvertPitchValue(LPDWORD pdwPitch);
        __inline DWORD GetVoiceCfgFMT(DWORD dwVoiceIndex)
        {
            DWORD dwCfgFMT = m_RegCache.CfgFMT;

            if(dwVoiceIndex)
            {
                dwCfgFMT |= MCPX_MAKE_REG_VALUE(NV_PAVS_VOICE_CFG_FMT_LINKED_VOICE_ON, NV1BA0_PIO_SET_VOICE_CFG_FMT_LINKED_VOICE);
            }

            return dwCfgFMT;
        }
        void ReleaseVoiceResources(void);
        DWORD BytesToSamples(DWORD dwBytes);
        DWORD SamplesToBytes(DWORD dwSamples);
        DWORD GetSslPosition(void);
        __inline class CMcpxBuffer *GetSubMixDestination(void);
        virtual BOOL ServiceVoiceInterrupt(void) = 0;
        virtual void ServiceDeferredCommand(DWORD dwCommand, DWORD dwContext) = 0;
    };

    __inline DWORD CMcpxVoiceClient::BytesToSamples(DWORD dwBytes)
    {
        if(WAVE_FORMAT_XBOX_ADPCM == m_pSettings->m_fmt.wFormatTag)
        {
            return (dwBytes / m_pSettings->m_fmt.nBlockAlign) << 6;
        }
        else
        {
            return dwBytes / m_pSettings->m_fmt.nBlockAlign;
        }
    }

    __inline DWORD CMcpxVoiceClient::SamplesToBytes(DWORD dwSamples)
    {
        if(WAVE_FORMAT_XBOX_ADPCM == m_pSettings->m_fmt.wFormatTag)
        {
            return (dwSamples >> 6) * m_pSettings->m_fmt.nBlockAlign;
        }
        else
        {
            return dwSamples * m_pSettings->m_fmt.nBlockAlign;
        }
    }

    struct DSBPOSITIONNOTIFY
    {
        DWORD dwOffset;
        HANDLE hEventNotify;
    };

    class CDirectSoundBufferSettings : public CDirectSoundVoiceSettings
    {
    public:
        LPVOID m_pvBufferData;
        DWORD m_dwBufferSize;
        DWORD m_dwPlayStart;
        DWORD m_dwPlayLength;
        DWORD m_dwLoopStart;
        DWORD m_dwLoopLength;
        DWORD m_dwInputMixBin;
        DSBPOSITIONNOTIFY *m_paNotifies;
        DWORD m_dwNotifyCount;
        HRESULT SetBufferData(LPVOID pvBufferData, DWORD dwBufferSize);
    };

    class CMcpxBuffer : public CMcpxVoiceClient
    {
    public:
        CDirectSoundBufferSettings *m_pBufferSettings;
        LPSGEHEAPRUNMARKER m_pSgeHeapEntry;
        MCPX_DEFERRED_COMMAND m_aDeferredCommands[4];
        DWORD m_dwCachedPlayCursor;
        DWORD m_dwLastNotifyPosition;
        DWORD m_dwNextNotifyIndex;
        DWORD m_dwBufferBase;

        CMcpxBuffer(CMcpxAPU *pAPU, CDirectSoundBufferSettings *pSettings);
        virtual ~CMcpxBuffer(void);
        HRESULT Initialize(void);
        HRESULT GetStatus(LPDWORD pdwStatus);
        HRESULT Stop(DWORD dwFlags);
        HRESULT Play(DWORD dwFlags);
        void PlayFromCurrent(DWORD dwFlags);
        void PlayFromPosition(DWORD dwPosition, DWORD dwFlags);
        HRESULT SetCurrentPosition(DWORD dwPlayCursor);
        HRESULT SetBufferData(void);
        HRESULT ReleaseBufferData(BOOL fChanging);
        HRESULT SetLoopRegion(void);
        HRESULT AllocateBufferResources(void);
        void ReleaseBufferResources(void);
        HRESULT MapInputBuffer(void);
        void MapEffectsBuffer(void);
        void MapBuffer(DWORD dwOffset);
        void UnmapBuffer(void);
        BOOL ScheduleDeferredCommand(DWORD dwCommand, REFERENCE_TIME rtTimeStamp, DWORD dwContext);
        void RemoveDeferredCommand(DWORD dwCommand);
        HRESULT GetCurrentPosition(LPDWORD pdwPlayCursor, LPDWORD pdwWriteCursor);
        void NotifyToPosition(DWORD dwPlayCursor, BOOL fSignal);
        void NotifyStop(void);
        void OnPositionDelta(void);
        virtual BOOL ServiceVoiceInterrupt(void);
        virtual void ServiceDeferredCommand(DWORD dwCommand, DWORD dwContext);
    };

    class CDirectSoundBuffer
    {
    public:
        BYTE m_abPad[0x20];
        CMcpxBuffer *m_pBuffer;
    };

    __inline CMcpxBuffer *CMcpxVoiceClient::GetSubMixDestination(void)
    {
        if(!m_pSettings->m_pMixinBuffer)
        {
            return NULL;
        }

        return m_pSettings->m_pMixinBuffer->m_pBuffer;
    }
}


// Pool allocations of objects.
static __inline void * __cdecl operator new(unsigned int n)
{
    return DirectSound::CMemoryManager::MemAlloc(DSOUND_OBJECT_POOL_TAG, n, TRUE);
}

static __inline void __cdecl operator delete(void *p)
{
    DirectSound::CMemoryManager::MemFree(p);
}

#endif
