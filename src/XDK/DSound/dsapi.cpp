// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound API objects and entry points, checked against the 4134 XBE.
   Flags: the XBE object is __stdcall by default (/Gz) and keeps its
   inline functions as COMDAT contributions (/Gy), like i3dl2.cpp.
   Original defects reproduced: CDirectSoundVoiceSettings::SetFormat indexes
   the mixbin pair array after incrementing the count, so the shift reads the
   next, uninitialized entry.
 */
#include "segments.h"
#include "dsapi.h"

// The 3D parameter bits of hrtf.h that the API functions touch.
// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define MCPX_3DCALC_NORMPOS 0x00000001
#define MCPX_3DCALC_LEFTRIGHT 0x00000002
#define MCPX_3DCALC_DISTANCE 0x00000004
#define MCPX_3DCALC_DIRECTION 0x00000008
#define MCPX_3DCALC_CONEVOLUME 0x00000010
#define MCPX_3DCALC_FRONTREAR 0x00000020
#define MCPX_3DCALC_DOPPLER 0x00000040
#define MCPX_3DCALC_I3DL2SOURCE 0x00000080
#define DS3DPARAM_BUFFER_CONEANGLES (MCPX_3DCALC_CONEVOLUME)
#define DS3DPARAM_BUFFER_CONEORIENTATION (MCPX_3DCALC_DIRECTION | MCPX_3DCALC_CONEVOLUME)
#define DS3DPARAM_BUFFER_CONEOUTSIDEVOLUME (MCPX_3DCALC_CONEVOLUME)
#define DS3DPARAM_BUFFER_MAXDISTANCE (MCPX_3DCALC_DISTANCE)
#define DS3DPARAM_BUFFER_MINDISTANCE (MCPX_3DCALC_DISTANCE)
#define DS3DPARAM_BUFFER_POSITION (MCPX_3DCALC_NORMPOS | MCPX_3DCALC_LEFTRIGHT | MCPX_3DCALC_DISTANCE | MCPX_3DCALC_DIRECTION | MCPX_3DCALC_CONEVOLUME | MCPX_3DCALC_FRONTREAR | MCPX_3DCALC_DOPPLER | MCPX_3DCALC_I3DL2SOURCE)
#define DS3DPARAM_BUFFER_VELOCITY (MCPX_3DCALC_DOPPLER)
#define DS3DPARAM_BUFFER_DISTANCEFACTOR (MCPX_3DCALC_FRONTREAR | MCPX_3DCALC_DOPPLER)
#define DS3DPARAM_BUFFER_DOPPLERFACTOR (MCPX_3DCALC_DOPPLER)
#define DS3DPARAM_BUFFER_ROLLOFFFACTOR (MCPX_3DCALC_DISTANCE)
#define DS3DPARAM_BUFFER_I3DL2 (MCPX_3DCALC_I3DL2SOURCE)
#define DS3DPARAM_BUFFER_MASK DS3DPARAM_BUFFER_POSITION
#define DS3D_DEFERRED 0x00000001
#define DSBCAPS_CTRL3D 0x00000010
#define DSBLOCK_FROMWRITECURSOR 0x00000001
#define DSBLOCK_ENTIREBUFFER 0x00000002
#define NormalizeFloat(a) (a)
#define DSBCAPS_APPALLOCBUFFER 0x80000000
#define DSBCAPS_SUBMIXMASK 0x00082000
#define DSBCAPS_MIXIN 0x00002000
#define DSBCAPS_FXIN 0x00080000
#define DSMIXBIN_SUBMIX 31
#define DSHEADROOM_DEFAULT 1
#define DSBHEADROOM_DEFAULT_2D 600
#define DSBHEADROOM_DEFAULT_3D 0
#define DSBHEADROOM_DEFAULT_SUBMIX 0
#define DSBVOLUME_MAX 0
#define MEMALLOC(type, count) ((type *)DirectSound::CMemoryManager::MemAlloc(DSOUND_DATA_POOL_TAG, sizeof(type) * (count), TRUE))
#define DS3DPARAM_LISTENER_DISTANCEFACTOR (MCPX_3DCALC_FRONTREAR | MCPX_3DCALC_DOPPLER)
#define DS3DPARAM_LISTENER_DOPPLERFACTOR (MCPX_3DCALC_DOPPLER)
#define DS3DPARAM_LISTENER_ROLLOFFFACTOR (MCPX_3DCALC_DISTANCE)
#define DS3DPARAM_LISTENER_ORIENTATION (MCPX_3DCALC_LEFTRIGHT | MCPX_3DCALC_DISTANCE | MCPX_3DCALC_FRONTREAR)
#define DS3DPARAM_LISTENER_POSITION DS3DPARAM_BUFFER_POSITION
#define DS3DPARAM_LISTENER_VELOCITY (MCPX_3DCALC_DOPPLER)
#define MCPX_3DCALC_I3DL2LISTENER 0x00000100
#define DS3DPARAM_LISTENER_I3DL2 (MCPX_3DCALC_I3DL2SOURCE | MCPX_3DCALC_I3DL2LISTENER)
#define DS3DPARAM_LISTENER_MASK DS3DPARAM_BUFFER_POSITION
#define DSSPEAKER_IS_VALID(a) ((((a) & 0xffff) <= 2) && !((a) & 0xfffc0000))
#define CONTAINING_RECORD(address, type, field) ((type *)((char *)(address) - (unsigned long)(&((type *)0)->field)))
#define HRFROMP(p) ((p) ? S_OK : E_OUTOFMEMORY)
#define MEMALLOC_NOINIT(type, count) ((type *)DirectSound::CMemoryManager::MemAlloc(DSOUND_DATA_POOL_TAG, sizeof(type) * (count), FALSE))
#define MEMFREE(p) { if(p) { DirectSound::CMemoryManager::MemFree(p); (p) = NULL; } }
#define CopyMemory(d, s, n) memcpy(d, s, n)
extern "C" void * __cdecl memset(void *, int, unsigned int);
#pragma intrinsic(memset)
extern "C" void * __cdecl memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memcpy)

extern "C" const DSMIXBINS DirectSoundDefaultMixBins_Mono;
extern "C" const DSMIXBINS DirectSoundDefaultMixBins_Stereo;
extern "C" const DSMIXBINS DirectSoundDefaultMixBins_4Channel;
extern "C" const DSMIXBINS DirectSoundDefaultMixBins_6Channel;
extern "C" const DSMIXBINS DirectSoundDefaultMixBins_3D;
extern "C" const DS3DLISTENER DirectSoundDefault3DListener;
extern "C" const DSI3DL2LISTENER DirectSoundI3DL2ListenerPreset_Default;
extern "C" const DS3DBUFFER DirectSoundDefault3DBuffer;
extern "C" const DSI3DL2BUFFER DirectSoundDefaultI3DL2Buffer;
extern DWORD g_dwDirectSoundOverrideSpeakerConfig;
extern "C" DWORD __stdcall XGetAudioFlags(void);


struct DS3DLISTENERPARAMS
{
    DS3DLISTENER HrtfParams;
    DSI3DL2LISTENER I3dl2Params;
    DWORD dwParameterMask;
};

// Free-standing helpers of the library headers.
extern "C" LONG __stdcall XAudioCalculatePitch(DWORD dwFrequency);
#define MCPX_BASEFREQ 48000
#define MCPX_ONEOVERBASEFREQ (1.0f / 48000.0f)

// ntos.h: KeIsExecutingDpc reads PrcbData.DpcRoutineActive through the PCR.
__inline DWORD KeIsExecutingDpc(void)
{
    __asm mov eax, fs:[58h]
}

typedef struct _KFLOATING_SAVE {
    ULONG ControlWord;
    ULONG StatusWord;
    ULONG ErrorOffset;
    ULONG ErrorSelector;
    ULONG DataOffset;
    ULONG DataSelector;
    ULONG Cr0NpxState;
    ULONG Spare1;
} KFLOATING_SAVE;
extern "C" __declspec(dllimport) LONG __stdcall KeSaveFloatingPointState(KFLOATING_SAVE *);
extern "C" __declspec(dllimport) LONG __stdcall KeRestoreFloatingPointState(KFLOATING_SAVE *);

// ntos.h reads the current IRQL from the PCR (fs:[24h]).
#define PASSIVE_LEVEL 0
__inline UCHAR KeGetCurrentIrql(void)
{
    __asm movzx eax, byte ptr fs:[24h]
}

namespace DirectSound
{
    class CMemoryManager
    {
    public:
        static void *MemAlloc(DSOUND_POOL_TAG nPoolTag, DWORD cbBuffer, BOOL fZeroInit);
        static void MemFree(void *pvBuffer);
    };

    namespace WaveFormat
    {
        DWORD CreateInternalFormat(DSWAVEFORMAT *pFormat, LPCWAVEFORMATEX pwfxFormat);
    }

    class CHrtfSource;
    struct HRTFFILTERPAIR;
    typedef void(__stdcall *LPFNHRTFCALC)(CHrtfSource *pSource);
    typedef void(__stdcall *LPFNGETHRTFFILTERPAIR)(float flAzimuth, float flElevation, int fSurround, HRTFFILTERPAIR *pFilterPair);

    // The 3D calculation functions of the full HRTF algorithm (hrtf.cpp).
    class CFullHrtfSource
    {
    public:
        static void CalcNormPos(CHrtfSource *pSource);
        static void CalcLeftRightGains(CHrtfSource *pSource);
        static void CalcDistanceVolume(CHrtfSource *pSource);
        static void CalcDirection(CHrtfSource *pSource);
        static void CalcConeVolume(CHrtfSource *pSource);
        static void CalcFrontRearGains(CHrtfSource *pSource);
        static void CalcDoppler(CHrtfSource *pSource);
        static void GetHrtfFilterPair(float flAzimuth, float flElevation, int fSurround, HRTFFILTERPAIR *pFilterPair);
    };

    class CHrtfSource
    {
    public:
        static inline void SetAlgorithm_FullHrtf(void);
    };

    namespace Math
    {
        long RatioToPitch(float flRatio);

    }
}

// The calculation function table of the HRTF algorithm (hrtf.cpp, .bss at 0x001BA080).
extern DirectSound::LPFNHRTFCALC g_apfnHrtfCalculate[7];
extern DirectSound::LPFNGETHRTFFILTERPAIR g_pfnHrtfGetFilterPair;

// Address: 0x0019E340
// Status: matching
PLIST_ENTRY __stdcall RemoveEntryList(PLIST_ENTRY Entry)
{
    if(Entry->Flink != Entry)
    {
        Entry->Flink->Blink = Entry->Blink;
        Entry->Blink->Flink = Entry->Flink;

        Entry->Flink = Entry->Blink = Entry;
    }

    return Entry;
}

namespace DirectSound
{
namespace Math
{
// Index of the lowest set bit.
// Address: 0x0019E35F
// Status: matching
static unsigned int __fastcall lsb(unsigned int x)
{
    __asm
    {
        bsf eax, ecx
    }
}
}
}

// Pool allocations of API objects (0x0019E363, operator new; it is spelled by
// address because the game's own operator new would collide with its name).
// Address: 0x0019E363
// Symbol: ??2@YAPAXI@Z
// Status: matching
static void * __cdecl operator new(unsigned int n)
{
    return DirectSound::CMemoryManager::MemAlloc(DSOUND_OBJECT_POOL_TAG, n, TRUE);
}

static __inline void __cdecl operator delete(void *p)
{
    DirectSound::CMemoryManager::MemFree(p);
}

#define InitializeListHead(ListHead) \
    ((ListHead)->Flink = (ListHead)->Blink = (ListHead))

namespace DirectSound
{
    class CMcpxVoiceClient : public CRefCount
    {
    public:
        HRESULT SetPitch(void);
        HRESULT SetVolume(void);
        HRESULT SetLFO(LPCDSLFODESC pLFODesc);
        HRESULT SetEG(LPCDSENVELOPEDESC pEnvelopeDesc);
        HRESULT SetFilter(LPCDSFILTERDESC pFilterDesc);
        HRESULT SetMixBins(void);
        DWORD Commit3dSettings(void);
    };

    class CFpState
    {
    private:
        static DWORD m_dwRefCount;
        static KFLOATING_SAVE m_fps;
    public:
        void Save(void);
        void Restore(void);
    };

    class CMcpxBuffer : public CMcpxVoiceClient
    {
    public:
        BYTE m_abPad[0x118 - 8];
        CMcpxBuffer(CMcpxAPU *pDevice, CDirectSoundBufferSettings *pSettings);
        HRESULT Initialize(void);
        HRESULT Play(DWORD dwFlags);
        HRESULT Stop(DWORD dwFlags);
        HRESULT GetStatus(LPDWORD pdwStatus);
        HRESULT GetCurrentPosition(LPDWORD pdwPlayCursor, LPDWORD pdwWriteCursor);
        HRESULT SetCurrentPosition(DWORD dwPlayCursor);
        HRESULT SetLoopRegion(void);
        HRESULT SetBufferData(void);
        HRESULT ReleaseBufferData(BOOL fChanging);
    };

    class CMcpxGPDspManager
    {
    public:
        HRESULT DownloadEffectsImage(LPCVOID pvImageBuffer, DWORD dwImageSize, LPDSEFFECTIMAGEDESC *ppImageDesc);
        HRESULT SetEffectData(DWORD dwEffectIndex, DWORD dwOffset, LPCVOID pvData, DWORD dwDataSize, DWORD dwFlags);
        HRESULT GetEffectData(DWORD dwEffectIndex, DWORD dwOffset, LPVOID pvData, DWORD dwDataSize);
    };

    // Only the device state that the API objects read.
    class CMcpxAPU : public CRefCount
    {
    public:
        BYTE m_abPad0[0x0c];
        CMcpxGPDspManager *m_pGpDspManager;
        BYTE m_abPad1[0x290 - 0x18];
        WORD m_wFree2dVoices;
        WORD m_wFree3dVoices;
        BYTE m_abPad2[0x2b4 - 0x294];
        DWORD m_dwFreeBufferSGEs;
        DWORD m_dwPad3;
        DWORD m_dwEffectsFlags;

        BYTE m_abPad4[0x778 - 0x2c0];
        CMcpxAPU(CDirectSoundSettings *pSettings);
        HRESULT Initialize(void);
        HRESULT GetCaps(LPDWORD pdwFree2d, LPDWORD pdwFree3d, LPDWORD pdwFreeSGEs);
        HRESULT DownloadEffectsImage(LPCVOID pvImageBuffer, DWORD dwImageSize, LPDSEFFECTIMAGEDESC *ppImageDesc);
        void ServiceDeferredCommandsLow(void);
        DWORD Commit3dSettings(void);
    };

    class CDirectSoundSettings : public CRefCount
    {
    public:
        DWORD m_dwSpeakerConfig;
        DSEFFECTIMAGELOC m_EffectLocations;
        BYTE m_abMixBinHeadroom[DSMIXBIN_COUNT];
        DS3DLISTENERPARAMS m_3dParams;

        CDirectSoundSettings(void);
        virtual ~CDirectSoundSettings(void) {}
        void SetEffectImageLocations(LPCDSEFFECTIMAGELOC pImageLoc);
    };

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
        CDirectSoundBuffer *m_pMixinBuffer;
        DS3DSOURCEPARAMS *m_p3dParams;

        CDirectSoundVoiceSettings(void);
        virtual ~CDirectSoundVoiceSettings(void);
        HRESULT Initialize(DWORD dwFlags, LPCWAVEFORMATEX pwfxFormat, LPCDSMIXBINS pMixBins);
        __inline void SetVolume(LONG lVolume)
        {
            m_lVolume = lVolume - m_dwHeadroom;
        }
        BOOL SetFormat(LPCWAVEFORMATEX pwfxFormat, BOOL fAllowMixBins);
        void SetMixBins(LPCDSMIXBINS pMixBins);
        __inline void SetHeadroom(DWORD dwHeadroom)
        {
            LONG lDiff = m_dwHeadroom - dwHeadroom;

            m_dwHeadroom = dwHeadroom;
            m_lVolume += lDiff;
        }
        void SetOutputBuffer(CDirectSoundBuffer *pMixinBuffer);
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
        LPDSBPOSITIONNOTIFY m_paNotifies;
        DWORD m_dwNotifyCount;

        static const tWAVEFORMATEX m_wfxMixDest;

        CDirectSoundBufferSettings(void);
        virtual ~CDirectSoundBufferSettings(void);
        HRESULT Initialize(LPCDSBUFFERDESC pdsbd);
        HRESULT SetBufferData(LPVOID pvBufferData, DWORD dwBufferSize);

        void SetPlayRegion(DWORD dwPlayStart, DWORD dwPlayLength);
        void SetLoopRegion(DWORD dwLoopStart, DWORD dwLoopLength);
        HRESULT SetNotificationPositions(DWORD dwNotifyCount, LPCDSBPOSITIONNOTIFY paNotifies);
    };

    class CDirectSoundVoice : public CRefCount
    {
    public:
        CDirectSound *m_pDirectSound;
        CMcpxVoiceClient *m_pVoice;
        CDirectSoundVoiceSettings *m_pSettings;
        LIST_ENTRY m_le3dVoice;

        CDirectSoundVoice(CDirectSound *pDirectSound);
        virtual ~CDirectSoundVoice(void);
        void __stdcall Initialize(CMcpxVoiceClient *pVoice, CDirectSoundVoiceSettings *pSettings);
        HRESULT __stdcall SetFrequency(DWORD dwFrequency);
        HRESULT __stdcall SetPitch(LONG lPitch);
        HRESULT __stdcall SetVolume(LONG lVolume);
        HRESULT __stdcall SetLFO(LPCDSLFODESC pLFODesc);
        HRESULT __stdcall SetEG(LPCDSENVELOPEDESC pEnvelopeDesc);
        HRESULT __stdcall SetFilter(LPCDSFILTERDESC pFilterDesc);
        HRESULT __stdcall SetHeadroom(DWORD dwHeadroom);
        HRESULT __stdcall SetMixBins(LPCDSMIXBINS pMixBins);
        HRESULT __stdcall SetAllParameters(LPCDS3DBUFFER pParams, DWORD dwFlags);
        HRESULT __stdcall SetConeAngles(DWORD dwInside, DWORD dwOutside, DWORD dwFlags);
        HRESULT __stdcall SetConeOrientation(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
        HRESULT __stdcall SetConeOutsideVolume(LONG lVolume, DWORD dwFlags);
        HRESULT __stdcall SetMaxDistance(FLOAT flMaxDistance, DWORD dwFlags);
        HRESULT __stdcall SetMinDistance(FLOAT flMinDistance, DWORD dwFlags);
        HRESULT __stdcall SetMode(DWORD dwMode, DWORD dwFlags);
        HRESULT __stdcall SetPosition(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
        HRESULT __stdcall SetVelocity(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
        HRESULT __stdcall SetDistanceFactor(FLOAT flDistanceFactor, DWORD dwFlags);
        HRESULT __stdcall SetDopplerFactor(FLOAT flDopplerFactor, DWORD dwFlags);
        HRESULT __stdcall SetRolloffFactor(FLOAT flRolloffFactor, DWORD dwFlags);
        HRESULT __stdcall SetI3DL2Source(LPCDSI3DL2BUFFER pds3db, DWORD dwFlags);
        HRESULT __stdcall CommitDeferredSettings(void);
    };

    class CDirectSoundBuffer : public IDirectSoundBuffer, public CDirectSoundVoice
    {
    public:
        CDirectSoundBufferSettings *m_pSettings;
        CMcpxBuffer *m_pBuffer;

        CDirectSoundBuffer(CDirectSound *pDirectSound);
        virtual ~CDirectSoundBuffer(void);
        HRESULT __stdcall Initialize(LPCDSBUFFERDESC pdsbd);
        virtual DWORD __stdcall AddRef(void);
        virtual DWORD __stdcall Release(void);
        HRESULT __stdcall Play(DWORD dwReserved1, DWORD dwReserved2, DWORD dwFlags);
        HRESULT __stdcall Stop(void);
        HRESULT __stdcall SetLoopRegion(DWORD dwLoopStart, DWORD dwLoopLength);
        HRESULT __stdcall GetStatus(LPDWORD pdwStatus);
        HRESULT __stdcall GetCurrentPosition(LPDWORD pdwPlayCursor, LPDWORD pdwWriteCursor);
        HRESULT __stdcall SetCurrentPosition(DWORD dwPlayCursor);
        HRESULT __stdcall SetBufferData(LPVOID pvBufferData, DWORD dwBufferBytes);
        HRESULT __stdcall Lock(DWORD dwOffset, DWORD dwBytes, LPVOID *ppvAudioPtr1, LPDWORD pdwAudioBytes1, LPVOID *ppvAudioPtr2, LPDWORD pdwAudioBytes2, DWORD dwFlags);
        HRESULT __stdcall SetFrequency(DWORD dwFrequency);
        HRESULT __stdcall SetVolume(LONG lVolume);
        HRESULT __stdcall SetLFO(LPCDSLFODESC pLFODesc);
        HRESULT __stdcall SetEG(LPCDSENVELOPEDESC pEnvelopeDesc);
        HRESULT __stdcall SetFilter(LPCDSFILTERDESC pFilterDesc);
        HRESULT __stdcall SetHeadroom(DWORD dwHeadroom);
        HRESULT __stdcall SetMixBins(LPCDSMIXBINS pMixBins);
        HRESULT __stdcall SetAllParameters(LPCDS3DBUFFER pParams, DWORD dwFlags);
        HRESULT __stdcall SetConeAngles(DWORD dwInside, DWORD dwOutside, DWORD dwFlags);
        HRESULT __stdcall SetConeOrientation(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
        HRESULT __stdcall SetConeOutsideVolume(LONG lVolume, DWORD dwFlags);
        HRESULT __stdcall SetMaxDistance(FLOAT flMaxDistance, DWORD dwFlags);
        HRESULT __stdcall SetMinDistance(FLOAT flMinDistance, DWORD dwFlags);
        HRESULT __stdcall SetMode(DWORD dwMode, DWORD dwFlags);
        HRESULT __stdcall SetPosition(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
        HRESULT __stdcall SetVelocity(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
        HRESULT __stdcall SetDistanceFactor(FLOAT flDistanceFactor, DWORD dwFlags);
        HRESULT __stdcall SetDopplerFactor(FLOAT flDopplerFactor, DWORD dwFlags);
        HRESULT __stdcall SetRolloffFactor(FLOAT flRolloffFactor, DWORD dwFlags);
        HRESULT __stdcall SetI3DL2Source(LPCDSI3DL2BUFFER pds3db, DWORD dwFlags);
    };

    // Inline in the header: each calls the voice's method defined further down, so waits a pass
    // and comes out behind the scalar deleting destructor of CRefCount.
    // Address: 0x0019EE50
    // Status: matching
    __inline HRESULT CDirectSoundBuffer::SetVolume(LONG lVolume)
    {
        ENTER_EXTERNAL_METHOD();

        return CDirectSoundVoice::SetVolume(lVolume);
    }

    // Address: 0x0019EE9E
    // Status: matching
    __inline HRESULT CDirectSoundBuffer::SetLFO(LPCDSLFODESC pLFODesc)
    {
        ENTER_EXTERNAL_METHOD();

        return CDirectSoundVoice::SetLFO(pLFODesc);
    }

    // Address: 0x0019EEEC
    // Status: matching
    __inline HRESULT CDirectSoundBuffer::SetEG(LPCDSENVELOPEDESC pEnvelopeDesc)
    {
        ENTER_EXTERNAL_METHOD();

        return CDirectSoundVoice::SetEG(pEnvelopeDesc);
    }

    // Address: 0x0019EF3A
    // Status: matching
    __inline HRESULT CDirectSoundBuffer::SetFilter(LPCDSFILTERDESC pFilterDesc)
    {
        ENTER_EXTERNAL_METHOD();

        return CDirectSoundVoice::SetFilter(pFilterDesc);
    }

    // Address: 0x0019EF88
    // Status: matching
    __inline HRESULT CDirectSoundBuffer::SetHeadroom(DWORD dwHeadroom)
    {
        ENTER_EXTERNAL_METHOD();

        return CDirectSoundVoice::SetHeadroom(dwHeadroom);
    }

    // Address: 0x0019EFD6
    // Status: matching
    __inline HRESULT CDirectSoundBuffer::SetMixBins(LPCDSMIXBINS pMixBins)
    {
        ENTER_EXTERNAL_METHOD();

        return CDirectSoundVoice::SetMixBins(pMixBins);
    }

    class CDirectSound : public IDirectSound, public CRefCount
    {
    public:
        static CDirectSound *m_pDirectSound;
        CDirectSoundSettings *m_pSettings;
        CMcpxAPU *m_pDevice;
        LIST_ENTRY m_lst3dVoices;
        LPDIRECTSOUNDBUFFER m_apKeepAliveBuffers[4];

        CDirectSound(void);
        virtual ~CDirectSound(void);
        virtual DWORD __stdcall AddRef(void);
        virtual DWORD __stdcall Release(void);
        HRESULT __stdcall Initialize(void);
        HRESULT __stdcall GetCaps(DSCAPS *pdsc);
        HRESULT __stdcall CreateSoundBuffer(LPCDSBUFFERDESC pdsbd, LPDIRECTSOUNDBUFFER *ppBuffer, LPUNKNOWN pUnkOuter);
        HRESULT __stdcall GetSpeakerConfig(LPDWORD pdwSpeakerConfig);
        HRESULT __stdcall SetAllParameters(LPCDS3DLISTENER pds3dl, DWORD dwFlags);
        HRESULT __stdcall SetDistanceFactor(FLOAT flDistanceFactor, DWORD dwFlags);
        HRESULT __stdcall SetDopplerFactor(FLOAT flDopplerFactor, DWORD dwFlags);
        HRESULT __stdcall SetRolloffFactor(FLOAT flRolloffFactor, DWORD dwFlags);
        HRESULT __stdcall SetOrientation(FLOAT xFront, FLOAT yFront, FLOAT zFront, FLOAT xTop, FLOAT yTop, FLOAT zTop, DWORD dwFlags);
        HRESULT __stdcall SetPosition(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
        HRESULT __stdcall SetVelocity(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
        HRESULT __stdcall SetI3DL2Listener(LPCDSI3DL2LISTENER pProperties, DWORD dwFlags);
        HRESULT __stdcall DownloadEffectsImage(LPCVOID pvImageBuffer, DWORD dwImageSize, LPCDSEFFECTIMAGELOC pImageLoc, LPDSEFFECTIMAGEDESC *ppImageDesc);
        HRESULT __stdcall SetEffectData(DWORD dwEffectIndex, DWORD dwOffset, LPCVOID pvData, DWORD dwDataSize, DWORD dwFlags);
        HRESULT __stdcall GetEffectData(DWORD dwEffectIndex, DWORD dwOffset, LPVOID pvData, DWORD dwDataSize);
        HRESULT __stdcall CommitDeferredSettings(void);
        void __stdcall DoWork(void);
    };
}

using namespace DirectSound;


CDirectSound *CDirectSound::m_pDirectSound;


// Address: 0x001BA048
DWORD g_dwDirectSoundOverrideSpeakerConfig = 0xffffffff;

// Address: 0x001BA04C
int g_fDirectSoundInFinalRelease = 0;

// Address: 0x001BA050
RTL_CRITICAL_SECTION g_DirectSoundCriticalSection =
{
    { 1, 0, 4, 0, 0, { &g_DirectSoundCriticalSection.Event.WaitListHead, &g_DirectSoundCriticalSection.Event.WaitListHead } },
    -1,
    0,
    0
};

// Address: 0x001BA06C
DWORD g_dwDirectSoundPoolMemoryUsage = 0;

// Address: 0x001BA070
DWORD g_dwDirectSoundPhysicalMemoryUsage = 0;

// Address: 0x001BA074
DWORD g_dwDirectSoundPhysicalMemorySlop = 0;

// Address: 0x001BA078
DWORD g_dwDirectSoundPhysicalMemoryRecovered = 0;

// Address: 0x001BA07C
DWORD CFpState::m_dwRefCount = 0;
KFLOATING_SAVE CFpState::m_fps;
#define AutoFpState() DirectSound::CAutoFpState __AutoFpState
#define NEW(type) new type
#define DSBPLAY_LOOPING 0x00000001
#define ZeroMemory(d, n) memset(d, 0, n)

HRESULT DirectSoundCreateInternal(CDirectSound **ppDirectSound);

// Address: 0x0019E374
// Status: matching
void CFpState::Save(void)
{
    if(KeIsExecutingDpc())
    {
        if(!m_dwRefCount++)
        {
            KeSaveFloatingPointState(&m_fps);
        }
    }
}

// Address: 0x0019E399
// Status: matching
void CFpState::Restore(void)
{
    if(KeIsExecutingDpc())
    {
        if(!--m_dwRefCount)
        {
            KeRestoreFloatingPointState(&m_fps);
        }
    }
}

namespace DirectSound
{
    class CAutoFpState : private CFpState
    {
    public:
        CAutoFpState(void) { Save(); }
        ~CAutoFpState(void) { Restore(); }
    };
}

// Address: 0x0019E3B7
// Status: matching
__inline DWORD CRefCount::AddRef(void)
{
    return ++m_dwRefCount;
}

// Address: 0x0019E3C4
// Status: matching
__inline DWORD CRefCount::Release(void)
{
    if(m_dwRefCount > 0)
    {
        if(!--m_dwRefCount)
        {
            delete this;
            return 0;
        }
    }

    return m_dwRefCount;
}

// Selects the full HRTF algorithm: fills the calculation function table that
// CHrtfSource::Calculate3d dispatches through (hrtf.cpp). Inline in the original
// header; the XBE keeps one copy here, where DirectSoundUseFullHRTF first uses it.
// Address: 0x0019E3E7
// Status: matching
inline void CHrtfSource::SetAlgorithm_FullHrtf(void)
{
    g_apfnHrtfCalculate[0] = CFullHrtfSource::CalcNormPos;
    g_apfnHrtfCalculate[1] = CFullHrtfSource::CalcLeftRightGains;
    g_apfnHrtfCalculate[2] = CFullHrtfSource::CalcDistanceVolume;
    g_apfnHrtfCalculate[3] = CFullHrtfSource::CalcDirection;
    g_apfnHrtfCalculate[4] = CFullHrtfSource::CalcConeVolume;
    g_apfnHrtfCalculate[5] = CFullHrtfSource::CalcFrontRearGains;
    g_apfnHrtfCalculate[6] = CFullHrtfSource::CalcDoppler;
    g_pfnHrtfGetFilterPair = CFullHrtfSource::GetHrtfFilterPair;
}

// Address: 0x0019E438
// Status: matching
BOOL __stdcall DirectSoundEnterCriticalSection(void)
{
    if(KeGetCurrentIrql() != PASSIVE_LEVEL)
    {
        return FALSE;
    }

    RtlEnterCriticalSection(&g_DirectSoundCriticalSection);

    return TRUE;
}

namespace DirectSound
{
    __inline CAutoLock::CAutoLock(void)
    {
        m_fLocked = (unsigned char)DirectSoundEnterCriticalSection();
    }
    __inline CAutoLock::~CAutoLock(void)
    {
        if(m_fLocked)
        {
            DirectSoundLeaveCriticalSection();
        }
    }
}

// Reads the free voice counts and scatter/gather entries of the device.
// Address: 0x0019E456
// Status: matching
HRESULT CMcpxAPU::GetCaps(LPDWORD pdwFree2d, LPDWORD pdwFree3d, LPDWORD pdwFreeSGEs)
{
    if(pdwFree2d)
    {
        *pdwFree2d = m_wFree2dVoices;
    }

    if(pdwFree3d)
    {
        *pdwFree3d = m_wFree3dVoices;
    }

    if(pdwFreeSGEs)
    {
        *pdwFreeSGEs = m_dwFreeBufferSGEs;
    }

    return DS_OK;
}

// Address: 0x0019E48D
// Status: matching
HRESULT CMcpxAPU::DownloadEffectsImage(LPCVOID pvImageBuffer, DWORD dwImageSize, LPDSEFFECTIMAGEDESC *ppImageDesc)
{
    HRESULT hr = m_pGpDspManager->DownloadEffectsImage(pvImageBuffer, dwImageSize, ppImageDesc);

    if(SUCCEEDED(hr))
    {
        m_dwEffectsFlags |= 1;
    }
    else
    {
        m_dwEffectsFlags &= ~1;
    }

    return hr;
}

// Address: 0x0019E4BC
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_SetCooperativeLevel(LPDIRECTSOUND pDirectSound, HANDLE hWnd, DWORD dwLevel)
{
    return DS_OK;
}

// Address: 0x0019E4C1
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_Compact(LPDIRECTSOUND pDirectSound)
{
    return DS_OK;
}

// Address: 0x0019E4C6
// Status: matching
extern "C" ULONG __stdcall IDirectSound_AddRef(LPDIRECTSOUND pDirectSound)
{
    return ((CDirectSound *)pDirectSound)->AddRef();
}

// Address: 0x0019E4DC
// Status: matching
extern "C" ULONG __stdcall IDirectSound_Release(LPDIRECTSOUND pDirectSound)
{
    return ((CDirectSound *)pDirectSound)->Release();
}

// Address: 0x0019F024
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_GetCaps(LPDIRECTSOUND pDirectSound, LPDSCAPS pdsc)
{
    return ((CDirectSound *)pDirectSound)->GetCaps(pdsc);
}

// Address: 0x001A0BE2
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_CreateSoundBuffer(LPDIRECTSOUND pDirectSound, LPCDSBUFFERDESC pdsbd, LPDIRECTSOUNDBUFFER *ppBuffer, LPUNKNOWN pUnkOuter)
{
    return ((CDirectSound *)pDirectSound)->CreateSoundBuffer(pdsbd, ppBuffer, pUnkOuter);
}

// Address: 0x0019F040
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_GetSpeakerConfig(LPDIRECTSOUND pDirectSound, LPDWORD pdwSpeakerConfig)
{
    return ((CDirectSound *)pDirectSound)->GetSpeakerConfig(pdwSpeakerConfig);
}

// Address: 0x0019F40D
// Status: matching
// DirectSound::CDirectSoundVoice::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0019F05C
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_DownloadEffectsImage(LPDIRECTSOUND pDirectSound, LPCVOID pvImageBuffer, DWORD dwImageSize, LPCDSEFFECTIMAGELOC pImageLoc, LPDSEFFECTIMAGEDESC *ppImageDesc)
{
    return ((CDirectSound *)pDirectSound)->DownloadEffectsImage(pvImageBuffer, dwImageSize, pImageLoc, ppImageDesc);
}

// Address: 0x0019F083
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_GetEffectData(LPDIRECTSOUND pDirectSound, DWORD dwEffectIndex, DWORD dwOffset, LPVOID pvData, DWORD dwDataSize)
{
    return ((CDirectSound *)pDirectSound)->GetEffectData(dwEffectIndex, dwOffset, pvData, dwDataSize);
}

// Address: 0x0019F0AA
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_SetEffectData(LPDIRECTSOUND pDirectSound, DWORD dwEffectIndex, DWORD dwOffset, LPCVOID pvData, DWORD dwDataSize, DWORD dwFlags)
{
    return ((CDirectSound *)pDirectSound)->SetEffectData(dwEffectIndex, dwOffset, pvData, dwDataSize, dwFlags);
}

// Address: 0x001A081E
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_SetAllParameters(LPDIRECTSOUND pDirectSound, LPCDS3DLISTENER pds3dl, DWORD dwFlags)
{
    return ((CDirectSound *)pDirectSound)->SetAllParameters(pds3dl, dwFlags);
}

// Address: 0x001A083E
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_SetDistanceFactor(LPDIRECTSOUND pDirectSound, FLOAT flDistanceFactor, DWORD dwFlags)
{
    return ((CDirectSound *)pDirectSound)->SetDistanceFactor(flDistanceFactor, dwFlags);
}

// Address: 0x001A0862
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_SetDopplerFactor(LPDIRECTSOUND pDirectSound, FLOAT flDopplerFactor, DWORD dwFlags)
{
    return ((CDirectSound *)pDirectSound)->SetDopplerFactor(flDopplerFactor, dwFlags);
}

// Address: 0x001A0886
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_SetOrientation(LPDIRECTSOUND pDirectSound, FLOAT xFront, FLOAT yFront, FLOAT zFront, FLOAT xTop, FLOAT yTop, FLOAT zTop, DWORD dwFlags)
{
    return ((CDirectSound *)pDirectSound)->SetOrientation(xFront, yFront, zFront, xTop, yTop, zTop, dwFlags);
}

// Address: 0x001A08D0
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_SetPosition(LPDIRECTSOUND pDirectSound, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    return ((CDirectSound *)pDirectSound)->SetPosition(x, y, z, dwFlags);
}

// Address: 0x001A0905
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_SetRolloffFactor(LPDIRECTSOUND pDirectSound, FLOAT flRolloffFactor, DWORD dwFlags)
{
    return ((CDirectSound *)pDirectSound)->SetRolloffFactor(flRolloffFactor, dwFlags);
}

// Address: 0x001A0929
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_SetVelocity(LPDIRECTSOUND pDirectSound, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    return ((CDirectSound *)pDirectSound)->SetVelocity(x, y, z, dwFlags);
}

// Address: 0x0019FE28
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_CommitDeferredSettings(LPDIRECTSOUND pDirectSound)
{
    return ((CDirectSound *)pDirectSound)->CommitDeferredSettings();
}

// Address: 0x001A095E
// Status: matching
extern "C" HRESULT __stdcall IDirectSound_SetI3DL2Listener(LPDIRECTSOUND pDirectSound, LPCDSI3DL2LISTENER pProperties, DWORD dwFlags)
{
    return ((CDirectSound *)pDirectSound)->SetI3DL2Listener(pProperties, dwFlags);
}

// Address: 0x0019E4F2
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_Unlock(LPDIRECTSOUNDBUFFER pBuffer, LPVOID pvLock1, DWORD dwLockSize1, LPVOID pvLock2, DWORD dwLockSize2)
{
    return DS_OK;
}

// Address: 0x0019E4F7
// Status: matching
extern "C" ULONG __stdcall IDirectSoundBuffer_AddRef(LPDIRECTSOUNDBUFFER pBuffer)
{
    return ((CDirectSoundBuffer *)pBuffer)->AddRef();
}

// Address: 0x0019E50D
// Status: matching
extern "C" ULONG __stdcall IDirectSoundBuffer_Release(LPDIRECTSOUNDBUFFER pBuffer)
{
    return ((CDirectSoundBuffer *)pBuffer)->Release();
}

// DirectSoundUseFullHRTF: sets up the 3D filter loader to use the full HRTF table. The retail library has
// no check that an algorithm was already set.
// Address: 0x0019E523
// Status: matching
extern "C" void __stdcall DirectSoundUseFullHRTF(void)
{
    AutoLock();

    CHrtfSource::SetAlgorithm_FullHrtf();
}

// Address: 0x0019FE40
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetFrequency(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwFrequency)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetFrequency(dwFrequency);
}

// Address: 0x0019F0D4
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetVolume(LPDIRECTSOUNDBUFFER pBuffer, LONG lVolume)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetVolume(lVolume);
}

// Address: 0x0019F0F0
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetLFO(LPDIRECTSOUNDBUFFER pBuffer, LPCDSLFODESC pLFODesc)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetLFO(pLFODesc);
}

// Address: 0x0019F10C
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetEG(LPDIRECTSOUNDBUFFER pBuffer, LPCDSENVELOPEDESC pEnvelopeDesc)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetEG(pEnvelopeDesc);
}

// Address: 0x0019F128
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetFilter(LPDIRECTSOUNDBUFFER pBuffer, LPCDSFILTERDESC pFilter)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetFilter(pFilter);
}

// Address: 0x0019F144
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetHeadroom(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwHeadroom)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetHeadroom(dwHeadroom);
}

// Address: 0x0019F160
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetMixBins(LPDIRECTSOUNDBUFFER pBuffer, LPCDSMIXBINS pMixBins)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetMixBins(pMixBins);
}

// Address: 0x0019FE5C
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetAllParameters(LPDIRECTSOUNDBUFFER pBuffer, LPCDS3DBUFFER pds3db, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetAllParameters(pds3db, dwFlags);
}

// Address: 0x0019FE7C
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetConeAngles(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwInsideConeAngle, DWORD dwOutsideConeAngle, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetConeAngles(dwInsideConeAngle, dwOutsideConeAngle, dwFlags);
}

// Address: 0x0019FEA0
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetConeOrientation(LPDIRECTSOUNDBUFFER pBuffer, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetConeOrientation(x, y, z, dwFlags);
}

// Address: 0x0019FED5
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetConeOutsideVolume(LPDIRECTSOUNDBUFFER pBuffer, LONG lConeOutsideVolume, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetConeOutsideVolume(lConeOutsideVolume, dwFlags);
}

// Address: 0x0019FEF5
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetMaxDistance(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flMaxDistance, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetMaxDistance(flMaxDistance, dwFlags);
}

// Address: 0x0019FF19
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetMinDistance(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flMinDistance, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetMinDistance(flMinDistance, dwFlags);
}

// Address: 0x0019FF3D
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetMode(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwMode, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetMode(dwMode, dwFlags);
}

// Address: 0x0019FF5D
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetPosition(LPDIRECTSOUNDBUFFER pBuffer, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetPosition(x, y, z, dwFlags);
}

// Address: 0x0019FF92
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetVelocity(LPDIRECTSOUNDBUFFER pBuffer, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetVelocity(x, y, z, dwFlags);
}

// Address: 0x0019FFC7
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetDistanceFactor(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flDistanceFactor, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetDistanceFactor(flDistanceFactor, dwFlags);
}

// Address: 0x0019FFEB
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetDopplerFactor(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flDopplerFactor, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetDopplerFactor(flDopplerFactor, dwFlags);
}

// Address: 0x001A000F
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetRolloffFactor(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flRolloffFactor, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetRolloffFactor(flRolloffFactor, dwFlags);
}

// Address: 0x001A0033
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetI3DL2Source(LPDIRECTSOUNDBUFFER pBuffer, LPCDSI3DL2BUFFER pds3db, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetI3DL2Source(pds3db, dwFlags);
}

// Address: 0x0019F17C
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_Play(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwReserved1, DWORD dwReserved2, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->Play(dwReserved1, dwReserved2, dwFlags);
}

// Address: 0x0019F1A0
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_Stop(LPDIRECTSOUNDBUFFER pBuffer)
{
    return ((CDirectSoundBuffer *)pBuffer)->Stop();
}

// Address: 0x0019F1B8
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetLoopRegion(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwLoopStart, DWORD dwLoopLength)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetLoopRegion(dwLoopStart, dwLoopLength);
}

// Address: 0x0019F1D8
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_GetStatus(LPDIRECTSOUNDBUFFER pBuffer, LPDWORD pdwStatus)
{
    return ((CDirectSoundBuffer *)pBuffer)->GetStatus(pdwStatus);
}

// Address: 0x0019F1F4
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_GetCurrentPosition(LPDIRECTSOUNDBUFFER pBuffer, LPDWORD pdwPlayCursor, LPDWORD pdwWriteCursor)
{
    return ((CDirectSoundBuffer *)pBuffer)->GetCurrentPosition(pdwPlayCursor, pdwWriteCursor);
}

// Address: 0x0019F214
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetCurrentPosition(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwPlayCursor)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetCurrentPosition(dwPlayCursor);
}

// Address: 0x001A097E
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetBufferData(LPDIRECTSOUNDBUFFER pBuffer, LPVOID pvBufferData, DWORD dwBufferBytes)
{
    return ((CDirectSoundBuffer *)pBuffer)->SetBufferData(pvBufferData, dwBufferBytes);
}

// Address: 0x001A099E
// Status: matching
// DirectSound::CDirectSoundVoiceSettings::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0019F230
// Status: matching
extern "C" HRESULT __stdcall IDirectSoundBuffer_Lock(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwOffset, DWORD dwBytes, LPVOID *ppvAudioPtr1, LPDWORD pdwAudioBytes1, LPVOID *ppvAudioPtr2, LPDWORD pdwAudioBytes2, DWORD dwFlags)
{
    return ((CDirectSoundBuffer *)pBuffer)->Lock(dwOffset, dwBytes, ppvAudioPtr1, pdwAudioBytes1, ppvAudioPtr2, pdwAudioBytes2, dwFlags);
}

// Address: 0x001A0D2F
// Status: matching
HRESULT DirectSoundCreateInternal(CDirectSound **ppDirectSound)
{
    CDirectSound *pDirectSound = NULL;
    HRESULT hr = DS_OK;

    if(CDirectSound::m_pDirectSound)
    {
        *ppDirectSound = ADDREF(CDirectSound::m_pDirectSound);
    }
    else
    {
        hr = HRFROMP(pDirectSound = NEW(CDirectSound));

        if(SUCCEEDED(hr))
        {
            hr = pDirectSound->Initialize();
        }

        if(SUCCEEDED(hr))
        {
            *ppDirectSound = pDirectSound;
        }
        else
        {
            RELEASE(pDirectSound);
        }
    }

    return hr;
}

// Address: 0x001A0D9C
// Status: matching
extern "C" HRESULT __stdcall DirectSoundCreate(LPVOID pguidDeviceId, LPDIRECTSOUND *ppDirectSound, LPUNKNOWN pControllingUnknown)
{
    CDirectSound *pDirectSound;
    HRESULT hr;

    AutoLock();

    hr = DirectSoundCreateInternal(&pDirectSound);

    if(SUCCEEDED(hr))
    {
        *ppDirectSound = pDirectSound;
    }

    return hr;
}

// Address: 0x001A7788
const tWAVEFORMATEX CDirectSoundBufferSettings::m_wfxMixDest = { 1, 1, 48000, 192000, 4, 24, 0 };





// Address: 0x0019F260
// Status: matching
extern "C" void __stdcall DirectSoundDoWork(void)
{
    AutoLock();

    if(CDirectSound::m_pDirectSound)
    {
        CDirectSound::m_pDirectSound->DoWork();
    }
}

// Address: 0x0019F289
// Status: matching
// DirectSound::CDirectSound::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0019E542
// Status: matching
extern "C" LONG __stdcall XAudioCalculatePitch(DWORD dwFrequency)
{
    LONG lPitch;

    AutoFpState();

    if(MCPX_BASEFREQ == dwFrequency)
    {
        lPitch = 0;
    }
    else
    {
        lPitch = Math::RatioToPitch((FLOAT)dwFrequency * MCPX_ONEOVERBASEFREQ);
    }

    return lPitch;
}

// Address: 0x001A0053
// Status: matching
CDirectSoundSettings::CDirectSoundSettings(void)
{
    DWORD i;

    m_3dParams.HrtfParams = DirectSoundDefault3DListener;
    m_3dParams.I3dl2Params = DirectSoundI3DL2ListenerPreset_Default;

    if(DSSPEAKER_IS_VALID(g_dwDirectSoundOverrideSpeakerConfig))
    {
        m_dwSpeakerConfig = g_dwDirectSoundOverrideSpeakerConfig;
    }
    else
    {
        m_dwSpeakerConfig = XGetAudioFlags();
    }

    for(i = 0; i < DSMIXBIN_SUBMIX; i++)
    {
        m_abMixBinHeadroom[i] = DSHEADROOM_DEFAULT;
    }

    m_abMixBinHeadroom[DSMIXBIN_SUBMIX] = 0;

    SetEffectImageLocations(NULL);
}

// Address: 0x0019E58D
// Status: matching
void CDirectSoundSettings::SetEffectImageLocations(LPCDSEFFECTIMAGELOC pImageLoc)
{
    if(pImageLoc)
    {
        m_EffectLocations = *pImageLoc;
    }
    else
    {
        memset(&m_EffectLocations, 0xff, sizeof(m_EffectLocations));
    }
}

// Address: 0x0019E5AF
// Status: matching
CDirectSound::CDirectSound(void)
    : CRefCount(2)
{
    m_pDirectSound = this;

    InitializeListHead(&m_lst3dVoices);
}

// Address: 0x0019E5CC
// Status: matching
DWORD CDirectSound::AddRef(void)
{
    ENTER_EXTERNAL_METHOD();

    return CRefCount::AddRef();
}

// Fold-of: 0x0019E5CC
DWORD CDirectSoundBuffer::AddRef(void)
{
    ENTER_EXTERNAL_METHOD();

    return CRefCount::AddRef();
}

// Address: 0x0019E613
// Status: matching
CDirectSound::~CDirectSound(void)
{
    m_pDirectSound = NULL;

    RELEASE(m_pDevice);
    RELEASE(m_pSettings);
}

// Address: 0x001A00C3
// Status: matching
DWORD CDirectSound::Release(void)
{
    DWORD dwRefCount;
    DWORD dwStatus;
    HRESULT hr;
    DWORD i;

    ENTER_EXTERNAL_METHOD();

    if((dwRefCount = CRefCount::Release()) == 4 + 1)
    {
        for(i = 0; i < 4; i++)
        {
            m_apKeepAliveBuffers[i]->Stop();
        }

        for(i = 0; i < 4; i++)
        {
            do
            {
                hr = m_apKeepAliveBuffers[i]->GetStatus(&dwStatus);
            }
            while(SUCCEEDED(hr) && (dwStatus & 1));

            RELEASE(m_apKeepAliveBuffers[i]);
        }

        dwRefCount = CRefCount::Release();
    }

    return dwRefCount;
}

// Address: 0x001A0C06
// Status: matching
HRESULT CDirectSound::Initialize(void)
{
    static const tWAVEFORMATEX wfxSilence = { 1, 1, 48000, 96000, 2, 16, 0 };
    static const SHORT asSilence[32] = { 0 };
    DSBUFFERDESC dsbd;
    DSMIXBINVOLUMEPAIR MixBinVolumePairs[8];
    DSMIXBINS MixBins;
    DWORD i, z;
    HRESULT hr;

    hr = HRFROMP(m_pSettings = NEW(CDirectSoundSettings));

    if(SUCCEEDED(hr))
    {
        hr = HRFROMP(m_pDevice = NEW(CMcpxAPU(m_pSettings)));
    }

    if(SUCCEEDED(hr))
    {
        hr = m_pDevice->Initialize();
    }

    if(SUCCEEDED(hr))
    {
        ZeroMemory(&dsbd, sizeof(dsbd));
        ZeroMemory(&MixBinVolumePairs, sizeof(MixBinVolumePairs));

        dsbd.dwSize = sizeof(dsbd);
        dsbd.lpwfxFormat = (tWAVEFORMATEX *)&wfxSilence;
        dsbd.lpMixBins = &MixBins;

        MixBins.dwMixBinCount = 8;
        MixBins.lpMixBinVolumePairs = MixBinVolumePairs;

        for(i = 0; SUCCEEDED(hr) && (i < 4); i++)
        {
            for(z = 0; z < 8; z++)
            {
                MixBinVolumePairs[z].dwMixBin = (i * 8) + z;
            }

            if(DSMIXBIN_SUBMIX == MixBinVolumePairs[7].dwMixBin)
            {
                MixBins.dwMixBinCount--;
            }

            hr = CreateSoundBuffer(&dsbd, &m_apKeepAliveBuffers[i], NULL);

            if(SUCCEEDED(hr))
            {
                hr = m_apKeepAliveBuffers[i]->SetBufferData((LPVOID)asSilence, sizeof(asSilence));
            }

            if(SUCCEEDED(hr))
            {
                hr = m_apKeepAliveBuffers[i]->Play(0, 0, DSBPLAY_LOOPING);
            }
        }
    }

    return hr;
}

// Address: 0x0019E64D
// Status: matching
HRESULT CDirectSound::GetCaps(DSCAPS *pdsc)
{
    HRESULT hr;

    ENTER_EXTERNAL_METHOD();

    hr = m_pDevice->GetCaps(&pdsc->dwFree2DBuffers, &pdsc->dwFree3DBuffers, &pdsc->dwFreeBufferSGEs);

    if(SUCCEEDED(hr))
    {
        pdsc->dwMemoryAllocated = g_dwDirectSoundPoolMemoryUsage + g_dwDirectSoundPhysicalMemoryUsage;
    }

    return hr;
}

// Address: 0x001A0B2B
// Status: matching
HRESULT CDirectSound::CreateSoundBuffer(LPCDSBUFFERDESC pdsbd, LPDIRECTSOUNDBUFFER *ppBuffer, LPUNKNOWN pControllingUnknown)
{
    CDirectSoundBuffer *pBuffer;
    HRESULT hr;

    ENTER_EXTERNAL_METHOD();

    hr = HRFROMP(pBuffer = NEW(CDirectSoundBuffer(this)));

    if(SUCCEEDED(hr))
    {
        hr = pBuffer->Initialize(pdsbd);
    }

    if(SUCCEEDED(hr))
    {
        *ppBuffer = pBuffer;
    }
    else
    {
        RELEASE(pBuffer);
    }

    return hr;
}

// Address: 0x001A0BC7
// Status: matching
// DirectSound::CDirectSoundBufferSettings::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0019E6BD
// Status: matching
HRESULT CDirectSound::GetSpeakerConfig(LPDWORD pdwSpeakerConfig)
{
    *pdwSpeakerConfig = m_pSettings->m_dwSpeakerConfig & 0x7fffffff;

    return DS_OK;
}

// Address: 0x0019E6D7
// Status: matching
HRESULT CDirectSound::DownloadEffectsImage(LPCVOID pvImageBuffer, DWORD dwImageSize, LPCDSEFFECTIMAGELOC pImageLoc, LPDSEFFECTIMAGEDESC *ppImageDesc)
{
    ENTER_EXTERNAL_METHOD();

    m_pSettings->SetEffectImageLocations(pImageLoc);

    return m_pDevice->DownloadEffectsImage(pvImageBuffer, dwImageSize, ppImageDesc);
}

// Address: 0x0019E73B
// Status: matching
HRESULT CDirectSound::SetEffectData(DWORD dwEffectIndex, DWORD dwOffset, LPCVOID pvData, DWORD dwDataSize, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return m_pDevice->m_pGpDspManager->SetEffectData(dwEffectIndex, dwOffset, pvData, dwDataSize, dwFlags);
}

// Address: 0x0019E79D
// Status: matching
HRESULT CDirectSound::GetEffectData(DWORD dwEffectIndex, DWORD dwOffset, LPVOID pvData, DWORD dwDataSize)
{
    ENTER_EXTERNAL_METHOD();

    return m_pDevice->m_pGpDspManager->GetEffectData(dwEffectIndex, dwOffset, pvData, dwDataSize);
}

// Address: 0x001A016E
// Status: matching
HRESULT CDirectSound::SetAllParameters(LPCDS3DLISTENER pParams, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    m_pSettings->m_3dParams.HrtfParams.vPosition.x = NormalizeFloat(pParams->vPosition.x);
    m_pSettings->m_3dParams.HrtfParams.vPosition.y = NormalizeFloat(pParams->vPosition.y);
    m_pSettings->m_3dParams.HrtfParams.vPosition.z = NormalizeFloat(pParams->vPosition.z);

    m_pSettings->m_3dParams.HrtfParams.vVelocity.x = NormalizeFloat(pParams->vVelocity.x);
    m_pSettings->m_3dParams.HrtfParams.vVelocity.y = NormalizeFloat(pParams->vVelocity.y);
    m_pSettings->m_3dParams.HrtfParams.vVelocity.z = NormalizeFloat(pParams->vVelocity.z);

    m_pSettings->m_3dParams.HrtfParams.vOrientFront.x = NormalizeFloat(pParams->vOrientFront.x);
    m_pSettings->m_3dParams.HrtfParams.vOrientFront.y = NormalizeFloat(pParams->vOrientFront.y);
    m_pSettings->m_3dParams.HrtfParams.vOrientFront.z = NormalizeFloat(pParams->vOrientFront.z);

    m_pSettings->m_3dParams.HrtfParams.vOrientTop.x = NormalizeFloat(pParams->vOrientTop.x);
    m_pSettings->m_3dParams.HrtfParams.vOrientTop.y = NormalizeFloat(pParams->vOrientTop.y);
    m_pSettings->m_3dParams.HrtfParams.vOrientTop.z = NormalizeFloat(pParams->vOrientTop.z);

    m_pSettings->m_3dParams.HrtfParams.flDistanceFactor = NormalizeFloat(pParams->flDistanceFactor);
    m_pSettings->m_3dParams.HrtfParams.flRolloffFactor = NormalizeFloat(pParams->flRolloffFactor);
    m_pSettings->m_3dParams.HrtfParams.flDopplerFactor = NormalizeFloat(pParams->flDopplerFactor);

    m_pSettings->m_3dParams.dwParameterMask |= DS3DPARAM_LISTENER_MASK;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x001A0254
// Status: matching
HRESULT CDirectSound::SetDistanceFactor(FLOAT flDistanceFactor, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    m_pSettings->m_3dParams.HrtfParams.flDistanceFactor = NormalizeFloat(flDistanceFactor);

    m_pSettings->m_3dParams.dwParameterMask |= DS3DPARAM_LISTENER_DISTANCEFACTOR;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x001A02B6
// Status: matching
HRESULT CDirectSound::SetDopplerFactor(FLOAT flDopplerFactor, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    m_pSettings->m_3dParams.HrtfParams.flDopplerFactor = NormalizeFloat(flDopplerFactor);

    m_pSettings->m_3dParams.dwParameterMask |= DS3DPARAM_LISTENER_DOPPLERFACTOR;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x001A0318
// Status: matching
HRESULT CDirectSound::SetRolloffFactor(FLOAT flRolloffFactor, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    m_pSettings->m_3dParams.HrtfParams.flRolloffFactor = NormalizeFloat(flRolloffFactor);

    m_pSettings->m_3dParams.dwParameterMask |= DS3DPARAM_LISTENER_ROLLOFFFACTOR;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x001A037A
// Status: matching
HRESULT CDirectSound::SetOrientation(FLOAT xFront, FLOAT yFront, FLOAT zFront, FLOAT xTop, FLOAT yTop, FLOAT zTop, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    m_pSettings->m_3dParams.HrtfParams.vOrientFront.x = NormalizeFloat(xFront);
    m_pSettings->m_3dParams.HrtfParams.vOrientFront.y = NormalizeFloat(yFront);
    m_pSettings->m_3dParams.HrtfParams.vOrientFront.z = NormalizeFloat(zFront);

    m_pSettings->m_3dParams.HrtfParams.vOrientTop.x = NormalizeFloat(xTop);
    m_pSettings->m_3dParams.HrtfParams.vOrientTop.y = NormalizeFloat(yTop);
    m_pSettings->m_3dParams.HrtfParams.vOrientTop.z = NormalizeFloat(zTop);

    m_pSettings->m_3dParams.dwParameterMask |= DS3DPARAM_LISTENER_ORIENTATION;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x001A040A
// Status: matching
HRESULT CDirectSound::SetPosition(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    m_pSettings->m_3dParams.HrtfParams.vPosition.x = NormalizeFloat(x);
    m_pSettings->m_3dParams.HrtfParams.vPosition.y = NormalizeFloat(y);
    m_pSettings->m_3dParams.HrtfParams.vPosition.z = NormalizeFloat(z);

    m_pSettings->m_3dParams.dwParameterMask |= DS3DPARAM_LISTENER_POSITION;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x001A0480
// Status: matching
HRESULT CDirectSound::SetVelocity(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    m_pSettings->m_3dParams.HrtfParams.vVelocity.x = NormalizeFloat(x);
    m_pSettings->m_3dParams.HrtfParams.vVelocity.y = NormalizeFloat(y);
    m_pSettings->m_3dParams.HrtfParams.vVelocity.z = NormalizeFloat(z);

    m_pSettings->m_3dParams.dwParameterMask |= DS3DPARAM_LISTENER_VELOCITY;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x001A04F6
// Status: matching
HRESULT CDirectSound::SetI3DL2Listener(LPCDSI3DL2LISTENER pParams, DWORD dwFlags)
{
    HRESULT hr = DS_OK;

    ENTER_EXTERNAL_METHOD();

    if(DSFX_IMAGELOC_UNUSED == m_pSettings->m_EffectLocations.dwI3DL2ReverbIndex)
    {
        hr = DSERR_INVALIDCALL;
    }

    if(SUCCEEDED(hr))
    {
        m_pSettings->m_3dParams.I3dl2Params.lRoom = pParams->lRoom;
        m_pSettings->m_3dParams.I3dl2Params.lRoomHF = pParams->lRoomHF;
        m_pSettings->m_3dParams.I3dl2Params.flRoomRolloffFactor = NormalizeFloat(pParams->flRoomRolloffFactor);
        m_pSettings->m_3dParams.I3dl2Params.flDecayTime = NormalizeFloat(pParams->flDecayTime);
        m_pSettings->m_3dParams.I3dl2Params.flDecayHFRatio = NormalizeFloat(pParams->flDecayHFRatio);
        m_pSettings->m_3dParams.I3dl2Params.lReflections = pParams->lReflections;
        m_pSettings->m_3dParams.I3dl2Params.flReflectionsDelay = NormalizeFloat(pParams->flReflectionsDelay);
        m_pSettings->m_3dParams.I3dl2Params.lReverb = pParams->lReverb;
        m_pSettings->m_3dParams.I3dl2Params.flReverbDelay = NormalizeFloat(pParams->flReverbDelay);
        m_pSettings->m_3dParams.I3dl2Params.flDiffusion = NormalizeFloat(pParams->flDiffusion);
        m_pSettings->m_3dParams.I3dl2Params.flDensity = NormalizeFloat(pParams->flDensity);
        m_pSettings->m_3dParams.I3dl2Params.flHFReference = NormalizeFloat(pParams->flHFReference);

        m_pSettings->m_3dParams.dwParameterMask |= DS3DPARAM_LISTENER_I3DL2;

        if(!(dwFlags & DS3D_DEFERRED))
        {
            CommitDeferredSettings();
        }
    }

    return hr;
}

// Address: 0x0019F2A4
// Status: matching
HRESULT CDirectSound::CommitDeferredSettings(void)
{
    DWORD dwParameterMask;
    LIST_ENTRY *pleVoice;

    ENTER_EXTERNAL_METHOD();

    dwParameterMask = m_pDevice->Commit3dSettings();

    for(pleVoice = m_lst3dVoices.Flink; pleVoice != &m_lst3dVoices; pleVoice = pleVoice->Flink)
    {
        CONTAINING_RECORD(pleVoice, CDirectSoundVoice, m_le3dVoice)->CommitDeferredSettings();
    }

    m_pSettings->m_3dParams.dwParameterMask &= ~dwParameterMask;

    return DS_OK;
}

// Address: 0x0019E7FC
// Status: matching
void CDirectSound::DoWork(void)
{
    ENTER_EXTERNAL_METHOD_VOID();

    m_pDevice->ServiceDeferredCommandsLow();
}

__inline CDirectSoundVoiceSettings::CDirectSoundVoiceSettings(void)
{
}

// Address: 0x001A05F2
// Status: matching
CDirectSoundVoiceSettings::~CDirectSoundVoiceSettings(void)
{
    if(m_pMixinBuffer)
    {
        SetOutputBuffer(NULL);
    }

    MEMFREE(m_p3dParams);
}

// Address: 0x001A062A
// Status: matching
HRESULT CDirectSoundVoiceSettings::Initialize(DWORD dwFlags, LPCWAVEFORMATEX pwfxFormat, LPCDSMIXBINS pMixBins)
{
    HRESULT hr = DS_OK;
    BOOL fSetMixBins;

    m_dwFlags = dwFlags;

    if(m_dwFlags & DSBCAPS_SUBMIXMASK)
    {
        m_dwHeadroom = DSBHEADROOM_DEFAULT_SUBMIX;
    }
    else if(m_dwFlags & DSBCAPS_CTRL3D)
    {
        m_dwHeadroom = DSBHEADROOM_DEFAULT_3D;
    }
    else
    {
        m_dwHeadroom = DSBHEADROOM_DEFAULT_2D;
    }

    fSetMixBins = SetFormat(pwfxFormat, !pMixBins);

    if(!fSetMixBins)
    {
        SetMixBins(pMixBins);
    }

    SetVolume(DSBVOLUME_MAX);

    if(m_dwFlags & DSBCAPS_CTRL3D)
    {
        hr = HRFROMP(m_p3dParams = MEMALLOC_NOINIT(DS3DSOURCEPARAMS, 1));

        if(SUCCEEDED(hr))
        {
            m_p3dParams->HrtfParams = DirectSoundDefault3DBuffer;
            m_p3dParams->I3dl2Params = DirectSoundDefaultI3DL2Buffer;
            m_p3dParams->dwParameterMask = DS3DPARAM_BUFFER_MASK;
        }
    }

    return hr;
}

// Address: 0x0019F320
// Status: matching
BOOL CDirectSoundVoiceSettings::SetFormat(LPCWAVEFORMATEX pwfxFormat, BOOL fAllowMixBins)
{
    BOOL fSetMixBins = FALSE;
    DWORD dwChannelMask;
    DSMIXBINS MixBins;
    DSMIXBINVOLUMEPAIR MixBinVolumePairs[8];

    if(dwChannelMask = WaveFormat::CreateInternalFormat(&m_fmt, pwfxFormat))
    {
        if(!(m_dwFlags & DSBCAPS_CTRL3D) && fAllowMixBins)
        {
            MixBins.dwMixBinCount = 0;
            MixBins.lpMixBinVolumePairs = MixBinVolumePairs;

            while(dwChannelMask && (MixBins.dwMixBinCount < 8))
            {
                MixBinVolumePairs[MixBins.dwMixBinCount].dwMixBin = Math::lsb(dwChannelMask);
                MixBinVolumePairs[MixBins.dwMixBinCount].lVolume = 0;

                MixBins.dwMixBinCount++;

                dwChannelMask &= ~(1UL << MixBinVolumePairs[MixBins.dwMixBinCount].dwMixBin);
            }

            SetMixBins(&MixBins);

            fSetMixBins = TRUE;
        }
    }

    m_lPitch = XAudioCalculatePitch(m_fmt.nSamplesPerSec);

    return fSetMixBins;
}

// Address: 0x0019E82D
// Status: matching
void CDirectSoundVoiceSettings::SetMixBins(LPCDSMIXBINS pMixBins)
{
    static const LPCDSMIXBINS apDefaultMixBins[] =
    {
        &DirectSoundDefaultMixBins_Mono,
        &DirectSoundDefaultMixBins_Stereo,
        &DirectSoundDefaultMixBins_4Channel,
        &DirectSoundDefaultMixBins_6Channel,
    };

    if(!pMixBins)
    {
        if(m_dwFlags & DSBCAPS_CTRL3D)
        {
            pMixBins = &DirectSoundDefaultMixBins_3D;
        }
        else
        {
            pMixBins = apDefaultMixBins[m_fmt.nChannels / 2];
        }
    }

    for(m_dwMixBinCount = 0; m_dwMixBinCount < (BYTE)pMixBins->dwMixBinCount; m_dwMixBinCount++)
    {
        m_abMixBins[m_dwMixBinCount] = (BYTE)pMixBins->lpMixBinVolumePairs[m_dwMixBinCount].dwMixBin;
        m_alMixBinVolumes[m_abMixBins[m_dwMixBinCount]] = pMixBins->lpMixBinVolumePairs[m_dwMixBinCount].lVolume;
    }

    if(m_pMixinBuffer)
    {
        m_abMixBins[m_dwMixBinCount] = (BYTE)m_pMixinBuffer->m_pSettings->m_dwInputMixBin;
        m_dwMixBinCount++;
    }
}

// Address: 0x0019F39C
// Status: matching
void CDirectSoundVoiceSettings::SetOutputBuffer(CDirectSoundBuffer *pMixinBuffer)
{
    DWORD dwMixBin;

    if(m_pMixinBuffer)
    {
        m_dwMixBinCount--;

        RELEASE(m_pMixinBuffer);
    }

    if(m_pMixinBuffer = ADDREF(pMixinBuffer))
    {
        dwMixBin = m_pMixinBuffer->m_pSettings->m_dwInputMixBin;

        m_dwMixBinCount = 1;
        m_abMixBins[0] = (BYTE)dwMixBin;
    }
}

// Address: 0x0019F3E3
// Status: matching
CDirectSoundVoice::CDirectSoundVoice(CDirectSound *pDirectSound)
{
    InitializeListHead(&m_le3dVoice);

    m_pDirectSound = ADDREF(pDirectSound);
}

// Address: 0x0019E8A7
// Status: matching
CDirectSoundVoice::~CDirectSoundVoice(void)
{
    RemoveEntryList(&m_le3dVoice);

    RELEASE(m_pVoice);
    RELEASE(m_pSettings);
    RELEASE(m_pDirectSound);
}

// Address: 0x0019F428
// Status: matching
void CDirectSoundVoice::Initialize(CMcpxVoiceClient *pVoice, CDirectSoundVoiceSettings *pSettings)
{
    m_pVoice = ADDREF(pVoice);
    m_pSettings = ADDREF(pSettings);

    if(m_pSettings->m_dwFlags & DSBCAPS_CTRL3D)
    {
        PLIST_ENTRY ListHead = &m_pDirectSound->m_lst3dVoices;
        PLIST_ENTRY Entry = &m_le3dVoice;

        Entry->Flink = ListHead;
        Entry->Blink = ListHead->Blink;
        Entry->Blink->Flink = Entry;
        Entry->Flink->Blink = Entry;
    }
}

// Address: 0x0019F467
// Status: matching
HRESULT CDirectSoundVoice::SetFrequency(DWORD dwFrequency)
{
    if(!dwFrequency)
    {
        dwFrequency = m_pSettings->m_fmt.nSamplesPerSec;
    }

    return SetPitch(XAudioCalculatePitch(dwFrequency));
}

// Address: 0x0019E8F4
// Status: matching
HRESULT CDirectSoundVoice::SetPitch(LONG lPitch)
{
    m_pSettings->m_lPitch = lPitch;

    return m_pVoice->SetPitch();
}

// Address: 0x0019E90D
// Status: matching
HRESULT CDirectSoundVoice::SetVolume(LONG lVolume)
{
    m_pSettings->m_lVolume = lVolume - m_pSettings->m_dwHeadroom;

    return m_pVoice->SetVolume();
}

// Address: 0x0019E929
// Status: matching
HRESULT CDirectSoundVoice::SetLFO(LPCDSLFODESC pLFODesc)
{
    return m_pVoice->SetLFO(pLFODesc);
}

// Address: 0x0019E93C
// Status: matching
HRESULT CDirectSoundVoice::SetEG(LPCDSENVELOPEDESC pEnvelopeDesc)
{
    return m_pVoice->SetEG(pEnvelopeDesc);
}

// Address: 0x0019E94F
// Status: matching
HRESULT CDirectSoundVoice::SetFilter(LPCDSFILTERDESC pFilterDesc)
{
    return m_pVoice->SetFilter(pFilterDesc);
}

// Address: 0x0019E962
// Status: matching
HRESULT CDirectSoundVoice::SetHeadroom(DWORD dwHeadroom)
{
    m_pSettings->SetHeadroom(dwHeadroom);

    return m_pVoice->SetVolume();
}

// Address: 0x0019E985
// Status: matching
HRESULT CDirectSoundVoice::SetMixBins(LPCDSMIXBINS pMixBins)
{
    m_pSettings->SetMixBins(pMixBins);

    return m_pVoice->SetMixBins();
}

// Address: 0x0019F48B
// Status: matching
HRESULT CDirectSoundVoice::SetAllParameters(LPCDS3DBUFFER pParams, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->HrtfParams.vPosition.x = NormalizeFloat(pParams->vPosition.x);
    m_pSettings->m_p3dParams->HrtfParams.vPosition.y = NormalizeFloat(pParams->vPosition.y);
    m_pSettings->m_p3dParams->HrtfParams.vPosition.z = NormalizeFloat(pParams->vPosition.z);

    m_pSettings->m_p3dParams->HrtfParams.vVelocity.x = NormalizeFloat(pParams->vVelocity.x);
    m_pSettings->m_p3dParams->HrtfParams.vVelocity.y = NormalizeFloat(pParams->vVelocity.y);
    m_pSettings->m_p3dParams->HrtfParams.vVelocity.z = NormalizeFloat(pParams->vVelocity.z);

    m_pSettings->m_p3dParams->HrtfParams.dwInsideConeAngle = pParams->dwInsideConeAngle;
    m_pSettings->m_p3dParams->HrtfParams.dwOutsideConeAngle = pParams->dwOutsideConeAngle;

    m_pSettings->m_p3dParams->HrtfParams.vConeOrientation.x = NormalizeFloat(pParams->vConeOrientation.x);
    m_pSettings->m_p3dParams->HrtfParams.vConeOrientation.y = NormalizeFloat(pParams->vConeOrientation.y);
    m_pSettings->m_p3dParams->HrtfParams.vConeOrientation.z = NormalizeFloat(pParams->vConeOrientation.z);

    m_pSettings->m_p3dParams->HrtfParams.lConeOutsideVolume = pParams->lConeOutsideVolume;

    m_pSettings->m_p3dParams->HrtfParams.flMinDistance = NormalizeFloat(pParams->flMinDistance);
    m_pSettings->m_p3dParams->HrtfParams.flMaxDistance = NormalizeFloat(pParams->flMaxDistance);

    m_pSettings->m_p3dParams->HrtfParams.dwMode = pParams->dwMode;

    m_pSettings->m_p3dParams->HrtfParams.flDistanceFactor = NormalizeFloat(pParams->flDistanceFactor);
    m_pSettings->m_p3dParams->HrtfParams.flRolloffFactor = NormalizeFloat(pParams->flRolloffFactor);
    m_pSettings->m_p3dParams->HrtfParams.flDopplerFactor = NormalizeFloat(pParams->flDopplerFactor);

    m_pSettings->m_p3dParams->dwParameterMask |= DS3DPARAM_BUFFER_MASK;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019F5C2
// Status: matching
HRESULT CDirectSoundVoice::SetConeAngles(DWORD dwInside, DWORD dwOutside, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->HrtfParams.dwInsideConeAngle = dwInside;
    m_pSettings->m_p3dParams->HrtfParams.dwOutsideConeAngle = dwOutside;

    m_pSettings->m_p3dParams->dwParameterMask |= DS3DPARAM_BUFFER_CONEANGLES;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019F605
// Status: matching
HRESULT CDirectSoundVoice::SetConeOrientation(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->HrtfParams.vConeOrientation.x = NormalizeFloat(x);
    m_pSettings->m_p3dParams->HrtfParams.vConeOrientation.y = NormalizeFloat(y);
    m_pSettings->m_p3dParams->HrtfParams.vConeOrientation.z = NormalizeFloat(z);

    m_pSettings->m_p3dParams->dwParameterMask |= DS3DPARAM_BUFFER_CONEORIENTATION;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019F657
// Status: matching
HRESULT CDirectSoundVoice::SetConeOutsideVolume(LONG lVolume, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->HrtfParams.lConeOutsideVolume = lVolume;

    m_pSettings->m_p3dParams->dwParameterMask |= DS3DPARAM_BUFFER_CONEOUTSIDEVOLUME;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019F68A
// Status: matching
HRESULT CDirectSoundVoice::SetMaxDistance(FLOAT flMaxDistance, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->HrtfParams.flMaxDistance = NormalizeFloat(flMaxDistance);

    m_pSettings->m_p3dParams->dwParameterMask |= DS3DPARAM_BUFFER_MAXDISTANCE;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019F6BD
// Status: matching
HRESULT CDirectSoundVoice::SetMinDistance(FLOAT flMinDistance, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->HrtfParams.flMinDistance = NormalizeFloat(flMinDistance);

    m_pSettings->m_p3dParams->dwParameterMask |= DS3DPARAM_BUFFER_MINDISTANCE;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019F6F0
// Status: matching
HRESULT CDirectSoundVoice::SetMode(DWORD dwMode, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->HrtfParams.dwMode = dwMode;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019F716
// Status: matching
HRESULT CDirectSoundVoice::SetPosition(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->HrtfParams.vPosition.x = NormalizeFloat(x);
    m_pSettings->m_p3dParams->HrtfParams.vPosition.y = NormalizeFloat(y);
    m_pSettings->m_p3dParams->HrtfParams.vPosition.z = NormalizeFloat(z);

    m_pSettings->m_p3dParams->dwParameterMask |= DS3DPARAM_BUFFER_POSITION;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019F768
// Status: matching
HRESULT CDirectSoundVoice::SetVelocity(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->HrtfParams.vVelocity.x = NormalizeFloat(x);
    m_pSettings->m_p3dParams->HrtfParams.vVelocity.y = NormalizeFloat(y);
    m_pSettings->m_p3dParams->HrtfParams.vVelocity.z = NormalizeFloat(z);

    m_pSettings->m_p3dParams->dwParameterMask |= DS3DPARAM_BUFFER_VELOCITY;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019F7BA
// Status: matching
HRESULT CDirectSoundVoice::SetDistanceFactor(FLOAT flDistanceFactor, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->HrtfParams.flDistanceFactor = NormalizeFloat(flDistanceFactor);

    m_pSettings->m_p3dParams->dwParameterMask |= DS3DPARAM_BUFFER_DISTANCEFACTOR;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019F7ED
// Status: matching
HRESULT CDirectSoundVoice::SetDopplerFactor(FLOAT flDopplerFactor, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->HrtfParams.flDopplerFactor = NormalizeFloat(flDopplerFactor);

    m_pSettings->m_p3dParams->dwParameterMask |= DS3DPARAM_BUFFER_DOPPLERFACTOR;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019F820
// Status: matching
HRESULT CDirectSoundVoice::SetRolloffFactor(FLOAT flRolloffFactor, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->HrtfParams.flRolloffFactor = NormalizeFloat(flRolloffFactor);

    m_pSettings->m_p3dParams->dwParameterMask |= DS3DPARAM_BUFFER_ROLLOFFFACTOR;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019F853
// Status: matching
HRESULT CDirectSoundVoice::SetI3DL2Source(LPCDSI3DL2BUFFER pParams, DWORD dwFlags)
{
    m_pSettings->m_p3dParams->I3dl2Params.lDirect = pParams->lDirect;
    m_pSettings->m_p3dParams->I3dl2Params.lDirectHF = pParams->lDirectHF;
    m_pSettings->m_p3dParams->I3dl2Params.lRoom = pParams->lRoom;
    m_pSettings->m_p3dParams->I3dl2Params.lRoomHF = pParams->lRoomHF;
    m_pSettings->m_p3dParams->I3dl2Params.flRoomRolloffFactor = NormalizeFloat(pParams->flRoomRolloffFactor);

    m_pSettings->m_p3dParams->I3dl2Params.Obstruction.lHFLevel = pParams->Obstruction.lHFLevel;
    m_pSettings->m_p3dParams->I3dl2Params.Obstruction.flLFRatio = NormalizeFloat(pParams->Obstruction.flLFRatio);

    m_pSettings->m_p3dParams->I3dl2Params.Occlusion.lHFLevel = pParams->Occlusion.lHFLevel;
    m_pSettings->m_p3dParams->I3dl2Params.Occlusion.flLFRatio = NormalizeFloat(pParams->Occlusion.flLFRatio);

    m_pSettings->m_p3dParams->dwParameterMask |= DS3DPARAM_BUFFER_I3DL2;

    if(!(dwFlags & DS3D_DEFERRED))
    {
        CommitDeferredSettings();
    }

    return DS_OK;
}

// Address: 0x0019E9A2
// Status: matching
HRESULT CDirectSoundVoice::CommitDeferredSettings(void)
{
    DWORD dwParameterMask;

    m_pSettings->m_p3dParams->dwParameterMask |= m_pDirectSound->m_pSettings->m_3dParams.dwParameterMask;

    dwParameterMask = m_pVoice->Commit3dSettings();

    m_pSettings->m_p3dParams->dwParameterMask &= ~dwParameterMask;

    return DS_OK;
}

__inline CDirectSoundBufferSettings::CDirectSoundBufferSettings(void)
{
}

// Address: 0x001A09B9
// Status: matching
CDirectSoundBufferSettings::~CDirectSoundBufferSettings(void)
{
    SetBufferData(NULL, 0);

    SetNotificationPositions(0, NULL);
}

// Address: 0x001A09DE
// Status: matching
HRESULT CDirectSoundBufferSettings::Initialize(LPCDSBUFFERDESC pdsbd)
{
    HRESULT hr;

    hr = CDirectSoundVoiceSettings::Initialize(pdsbd->dwFlags, (pdsbd->dwFlags & DSBCAPS_SUBMIXMASK) ? &m_wfxMixDest : pdsbd->lpwfxFormat, pdsbd->lpMixBins);

    if(SUCCEEDED(hr))
    {
        if(pdsbd->dwFlags & DSBCAPS_FXIN)
        {
            m_dwInputMixBin = pdsbd->dwInputMixBin;
        }
        else if(pdsbd->dwFlags & DSBCAPS_MIXIN)
        {
            m_dwInputMixBin = DSMIXBIN_SUBMIX;
        }
    }

    if(SUCCEEDED(hr))
    {
        if(pdsbd->dwBufferBytes)
        {
            hr = SetBufferData(NULL, pdsbd->dwBufferBytes);
        }
    }

    return hr;
}

// Address: 0x001A06E4
// Status: matching
HRESULT CDirectSoundBufferSettings::SetBufferData(LPVOID pvBufferData, DWORD dwBufferBytes)
{
    HRESULT hr = DS_OK;

    if(m_dwFlags & DSBCAPS_APPALLOCBUFFER)
    {
        m_pvBufferData = NULL;
    }
    else
    {
        MEMFREE(m_pvBufferData);
    }

    if(m_dwBufferSize = dwBufferBytes)
    {
        if(pvBufferData)
        {
            m_dwFlags |= DSBCAPS_APPALLOCBUFFER;

            m_pvBufferData = pvBufferData;
        }
        else
        {
            m_dwFlags &= ~DSBCAPS_APPALLOCBUFFER;

            hr = HRFROMP(m_pvBufferData = MEMALLOC_NOINIT(BYTE, m_dwBufferSize));
        }
    }

    SetPlayRegion(0, m_dwBufferSize);

    return hr;
}

// Address: 0x0019F902
// Status: matching
void CDirectSoundBufferSettings::SetPlayRegion(DWORD dwPlayStart, DWORD dwPlayLength)
{
    m_dwPlayStart = dwPlayStart;
    m_dwPlayLength = dwPlayLength;

    SetLoopRegion(0, dwPlayLength);
}

__inline void CDirectSoundBufferSettings::SetLoopRegion(DWORD dwLoopStart, DWORD dwLoopLength)
{
    m_dwLoopStart = dwLoopStart;
    m_dwLoopLength = dwLoopLength;
}

// Address: 0x0019E9DB
// Status: matching
HRESULT CDirectSoundBufferSettings::SetNotificationPositions(DWORD dwNotifyCount, LPCDSBPOSITIONNOTIFY paNotifies)
{
    HRESULT hr = DS_OK;
    DWORD i = 0;
    DSBPOSITIONNOTIFY NotifyT;

    MEMFREE(m_paNotifies);

    m_dwNotifyCount = dwNotifyCount;

    if(dwNotifyCount)
    {
        hr = HRFROMP(m_paNotifies = MEMALLOC_NOINIT(DSBPOSITIONNOTIFY, dwNotifyCount));

        if(SUCCEEDED(hr))
        {
            CopyMemory(m_paNotifies, paNotifies, sizeof(*paNotifies) * dwNotifyCount);
        }

        if(SUCCEEDED(hr))
        {
            while(i < m_dwNotifyCount - 1)
            {
                if(m_paNotifies[i].dwOffset > m_paNotifies[i + 1].dwOffset)
                {
                    NotifyT = m_paNotifies[i];
                    m_paNotifies[i] = m_paNotifies[i + 1];
                    m_paNotifies[i + 1] = NotifyT;

                    i = 0;
                }
                else
                {
                    i++;
                }
            }
        }
    }

    return hr;
}

// Address: 0x0019F926
// Status: matching
CDirectSoundBuffer::CDirectSoundBuffer(CDirectSound *pDirectSound)
    : CDirectSoundVoice(pDirectSound)
{
}

// Address: 0x0019EAB0
// Status: matching
CDirectSoundBuffer::~CDirectSoundBuffer(void)
{
    RELEASE(m_pBuffer);
    RELEASE(m_pSettings);
}

// Address: 0x0019EAE3
// Status: matching
DWORD CDirectSoundBuffer::Release(void)
{
    ENTER_EXTERNAL_METHOD();

    return CRefCount::Release();
}

// Address: 0x0019F93E
// Status: matching
// DirectSound::CDirectSoundBuffer::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0019F959
// Status: matching
HRESULT CDirectSoundBuffer::SetFrequency(DWORD dwFrequency)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetFrequency(dwFrequency);
}

// Address: 0x0019F9A7
// Status: matching
HRESULT CDirectSoundBuffer::SetAllParameters(LPCDS3DBUFFER pds3db, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetAllParameters(pds3db, dwFlags);
}

// Address: 0x0019F9F9
// Status: matching
HRESULT CDirectSoundBuffer::SetConeAngles(DWORD dwInside, DWORD dwOutside, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetConeAngles(dwInside, dwOutside, dwFlags);
}

// Address: 0x0019FA4F
// Status: matching
HRESULT CDirectSoundBuffer::SetConeOrientation(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetConeOrientation(x, y, z, dwFlags);
}

// Address: 0x0019FAB6
// Status: matching
HRESULT CDirectSoundBuffer::SetConeOutsideVolume(LONG lVolume, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetConeOutsideVolume(lVolume, dwFlags);
}

// Address: 0x0019FB08
// Status: matching
HRESULT CDirectSoundBuffer::SetMaxDistance(FLOAT flMaxDistance, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetMaxDistance(flMaxDistance, dwFlags);
}

// Address: 0x0019FB5E
// Status: matching
HRESULT CDirectSoundBuffer::SetMinDistance(FLOAT flMinDistance, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetMinDistance(flMinDistance, dwFlags);
}

// Address: 0x0019FBB4
// Status: matching
HRESULT CDirectSoundBuffer::SetMode(DWORD dwMode, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetMode(dwMode, dwFlags);
}

// Address: 0x0019FC06
// Status: matching
HRESULT CDirectSoundBuffer::SetPosition(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetPosition(x, y, z, dwFlags);
}

// Address: 0x0019FC6D
// Status: matching
HRESULT CDirectSoundBuffer::SetVelocity(FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetVelocity(x, y, z, dwFlags);
}

// Address: 0x0019FCD4
// Status: matching
HRESULT CDirectSoundBuffer::SetDistanceFactor(FLOAT flDistanceFactor, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetDistanceFactor(flDistanceFactor, dwFlags);
}

// Address: 0x0019FD2A
// Status: matching
HRESULT CDirectSoundBuffer::SetDopplerFactor(FLOAT flDopplerFactor, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetDopplerFactor(flDopplerFactor, dwFlags);
}

// Address: 0x0019FD80
// Status: matching
HRESULT CDirectSoundBuffer::SetRolloffFactor(FLOAT flRolloffFactor, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetRolloffFactor(flRolloffFactor, dwFlags);
}

// Address: 0x0019FDD6
// Status: matching
HRESULT CDirectSoundBuffer::SetI3DL2Source(LPCDSI3DL2BUFFER pds3db, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return CDirectSoundVoice::SetI3DL2Source(pds3db, dwFlags);
}

// Address: 0x001A0A43
// Status: matching
HRESULT CDirectSoundBuffer::Initialize(LPCDSBUFFERDESC pdsbd)
{
    HRESULT hr;

    ENTER_EXTERNAL_METHOD();

    hr = HRFROMP(m_pSettings = NEW(CDirectSoundBufferSettings));

    if(SUCCEEDED(hr))
    {
        hr = m_pSettings->Initialize(pdsbd);
    }

    if(SUCCEEDED(hr))
    {
        hr = HRFROMP(m_pBuffer = NEW(CMcpxBuffer(m_pDirectSound->m_pDevice, m_pSettings)));
    }

    if(SUCCEEDED(hr))
    {
        hr = m_pBuffer->Initialize();
    }

    if(SUCCEEDED(hr))
    {
        CDirectSoundVoice::Initialize(m_pBuffer, m_pSettings);
    }

    return hr;
}

// Address: 0x001A0770
// Status: matching
HRESULT CDirectSoundBuffer::SetBufferData(LPVOID pvBufferData, DWORD dwBufferBytes)
{
    const BOOL fChanging = pvBufferData || dwBufferBytes;
    HRESULT hr = DS_OK;

    ENTER_EXTERNAL_METHOD();

    if((pvBufferData != m_pSettings->m_pvBufferData) || (dwBufferBytes != m_pSettings->m_dwBufferSize))
    {
        hr = m_pBuffer->ReleaseBufferData(fChanging);

        if(SUCCEEDED(hr))
        {
            hr = m_pSettings->SetBufferData(pvBufferData, dwBufferBytes);
        }

        if(SUCCEEDED(hr) && fChanging)
        {
            hr = m_pBuffer->SetBufferData();
        }
    }

    return hr;
}

// Address: 0x0019EB2D
// Status: matching
HRESULT CDirectSoundBuffer::Play(DWORD dwReserved1, DWORD dwReserved2, DWORD dwFlags)
{
    ENTER_EXTERNAL_METHOD();

    return m_pBuffer->Play(dwFlags);
}

// Address: 0x0019EB7E
// Status: matching
HRESULT CDirectSoundBuffer::Stop(void)
{
    ENTER_EXTERNAL_METHOD();

    return m_pBuffer->Stop(0);
}

// Address: 0x0019EBCD
// Status: matching
HRESULT CDirectSoundBuffer::GetStatus(LPDWORD pdwStatus)
{
    ENTER_EXTERNAL_METHOD();

    return m_pBuffer->GetStatus(pdwStatus);
}

// Address: 0x0019EC1E
// Status: matching
HRESULT CDirectSoundBuffer::SetLoopRegion(DWORD dwLoopStart, DWORD dwLoopLength)
{
    HRESULT hr = DS_OK;

    ENTER_EXTERNAL_METHOD();

    if(dwLoopLength)
    {
        if(dwLoopStart + dwLoopLength > m_pSettings->m_dwPlayLength)
        {
            hr = DSERR_INVALIDCALL;
        }
    }
    else
    {
        dwLoopLength = m_pSettings->m_dwPlayLength - dwLoopStart;
    }

    if(SUCCEEDED(hr))
    {
        m_pSettings->SetLoopRegion(dwLoopStart, dwLoopLength);
    }

    if(SUCCEEDED(hr))
    {
        hr = m_pBuffer->SetLoopRegion();
    }

    return hr;
}

// Address: 0x0019ECA3
// Status: matching
HRESULT CDirectSoundBuffer::GetCurrentPosition(LPDWORD pdwPlayCursor, LPDWORD pdwWriteCursor)
{
    ENTER_EXTERNAL_METHOD();

    return m_pBuffer->GetCurrentPosition(pdwPlayCursor, pdwWriteCursor);
}

// Address: 0x0019ECF8
// Status: matching
HRESULT CDirectSoundBuffer::Lock(DWORD dwOffset, DWORD dwBytes, LPVOID *ppvAudioPtr1, LPDWORD pdwAudioBytes1, LPVOID *ppvAudioPtr2, LPDWORD pdwAudioBytes2, DWORD dwFlags)
{
    HRESULT hr = DS_OK;

    ENTER_EXTERNAL_METHOD();

    if(dwFlags & DSBLOCK_FROMWRITECURSOR)
    {
        hr = GetCurrentPosition(NULL, &dwOffset);
    }

    if(SUCCEEDED(hr))
    {
        if(dwFlags & DSBLOCK_ENTIREBUFFER)
        {
            dwBytes = m_pSettings->m_dwBufferSize;
        }
    }

    if(SUCCEEDED(hr))
    {
        *ppvAudioPtr1 = (BYTE *)m_pSettings->m_pvBufferData + dwOffset;
        *pdwAudioBytes1 = min(dwBytes, m_pSettings->m_dwBufferSize - dwOffset);

        if(ppvAudioPtr2 && pdwAudioBytes2)
        {
            if(*pdwAudioBytes1 < dwBytes)
            {
                *ppvAudioPtr2 = m_pSettings->m_pvBufferData;
                *pdwAudioBytes2 = dwBytes - *pdwAudioBytes1;
            }
            else
            {
                *ppvAudioPtr2 = NULL;
                *pdwAudioBytes2 = 0;
            }
        }
    }

    return hr;
}

// Address: 0x0019EDCE
// Status: matching
HRESULT CDirectSoundBuffer::SetCurrentPosition(DWORD dwPlayCursor)
{
    ENTER_EXTERNAL_METHOD();

    return m_pBuffer->SetCurrentPosition(dwPlayCursor);
}

// The first COMDAT copy of the settings reference helper (dsapi.h); the other
// objects of the library call this one.
// Address: 0x0019EE1F
// Status: matching
// Symbol: ?__AddRef@DirectSound@@YGPAVCDirectSoundSettings@1@PAV21@@Z
template CDirectSoundSettings *DirectSound::__AddRef<CDirectSoundSettings>(CDirectSoundSettings *p);

// Address: 0x0019EE34
// Status: matching
// Symbol: ??_GCRefCount@DirectSound@@UAEPAXI@Z
// CRefCount::`scalar deleting destructor', generated with the vtable. Folded with
// the one of CDirectSoundSettings, whose destructor is empty.

