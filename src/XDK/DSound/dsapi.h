/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   Minimal declarations of the DirectSound API objects for dsapi.cpp, taken from
   dsapi.h, refcount.h and the public dsound.h 
 and adjusted to the layout of the 4134 XBE (retail: no CValidObject
   signature, four keep-alive buffers). Object sizes and offsets were checked
   against the XBE. */
// Layout: stand-in (a cut-down header: SDK structures squeezed onto single lines, kernel types under changed names and hand-made basic macros stand for the library's and the SDK's headers)
#ifndef DSOUND_DSAPI_H
#define DSOUND_DSAPI_H
#include "../Win32.h"
#include "../D3D.h"

typedef unsigned char *PUCHAR;
#define NULL 0
#define DS_OK 0
#define DSERR_GENERIC ((HRESULT)0x80004005)
#define DSERR_INVALIDCALL ((HRESULT)0x88780032)
#define FAILED(x) ((HRESULT)(x) < 0)
#define SUCCEEDED(x) ((HRESULT)(x) >= 0)
#define min(a,b) (((a) < (b)) ? (a) : (b))
#define DSMIXBIN_COUNT 32
#define DSBPLAY_FROMSTART 0x00000040
#define ASSERT(x) ((void)0)

struct _LIST_ENTRY { _LIST_ENTRY *Flink; _LIST_ENTRY *Blink; };
typedef _LIST_ENTRY LIST_ENTRY, *PLIST_ENTRY;

#include "dsound.h"
typedef DSMIXBINVOLUMEPAIR *LPDSMIXBINVOLUMEPAIR;
struct DSEFFECTIMAGELOC { DWORD dwI3DL2ReverbIndex, dwCrosstalkIndex; };
struct _DSEFFECTMAP { LPVOID lpvCodeSegment; DWORD dwCodeSize; LPVOID lpvStateSegment; DWORD dwStateSize;
    LPVOID lpvYMemorySegment; DWORD dwYMemorySize; LPVOID lpvScratchSegment; DWORD dwScratchSize; };
typedef _DSEFFECTMAP DSEFFECTMAP;
struct _DSEFFECTIMAGEDESC { DWORD dwEffectCount, dwTotalScratchSize; DSEFFECTMAP aEffectMaps[1]; };
#define DSFX_IMAGELOC_UNUSED 0xFFFFFFFF
struct D3DXVECTOR3 : public D3DVECTOR { D3DXVECTOR3() {} };
struct DS3DBUFFER { DWORD dwSize; D3DXVECTOR3 vPosition, vVelocity; DWORD dwInsideConeAngle, dwOutsideConeAngle;
    D3DXVECTOR3 vConeOrientation; LONG lConeOutsideVolume; FLOAT flMinDistance, flMaxDistance; DWORD dwMode;
    FLOAT flDistanceFactor, flRolloffFactor, flDopplerFactor; };
struct DS3DLISTENER { DWORD dwSize; D3DXVECTOR3 vPosition, vVelocity, vOrientFront, vOrientTop;
    FLOAT flDistanceFactor, flRolloffFactor, flDopplerFactor; };
struct _DSI3DL2OBSTRUCTION { LONG lHFLevel; FLOAT flLFRatio; };
typedef _DSI3DL2OBSTRUCTION DSI3DL2OBSTRUCTION;
struct _DSI3DL2OCCLUSION { LONG lHFLevel; FLOAT flLFRatio; };
typedef _DSI3DL2OCCLUSION DSI3DL2OCCLUSION;
struct _DSI3DL2BUFFER { LONG lDirect, lDirectHF, lRoom, lRoomHF; FLOAT flRoomRolloffFactor;
    DSI3DL2OBSTRUCTION Obstruction; DSI3DL2OCCLUSION Occlusion; };
struct _DSI3DL2LISTENER { LONG lRoom, lRoomHF; FLOAT flRoomRolloffFactor, flDecayTime, flDecayHFRatio;
    LONG lReflections; FLOAT flReflectionsDelay; LONG lReverb; FLOAT flReverbDelay, flDiffusion, flDensity, flHFReference; };
struct DSLFODESC { DWORD dwLFO, dwDelay, dwDelta; LONG lPitchModulation, lFilterCutOffRange, lAmplitudeModulation; };
struct DSENVELOPEDESC { DWORD dwEG, dwMode, dwDelay, dwAttack, dwHold, dwDecay, dwRelease, dwSustain;
    LONG lPitchScale, lFilterCutOff; };
struct DSFILTERDESC { DWORD dwMode, dwQCoefficient, adwCoefficients[4]; };
// The internal format keeps the block alignment in a DWORD in 4134.
struct DSWAVEFORMAT
{
    WORD wFormatTag;
    BYTE nChannels;
    BYTE wBitsPerSample;
    DWORD nSamplesPerSec;
    DWORD nBlockAlign;
};
struct DSBPOSITIONNOTIFY { DWORD dwOffset; HANDLE hEventNotify; };
typedef DSBPOSITIONNOTIFY *LPDSBPOSITIONNOTIFY;
typedef const DSBPOSITIONNOTIFY *LPCDSBPOSITIONNOTIFY;
typedef const tWAVEFORMATEX *LPCWAVEFORMATEX;

struct DS3DSOURCEPARAMS
{
    DS3DBUFFER HrtfParams;
    DSI3DL2BUFFER I3dl2Params;
    DWORD dwParameterMask;
};


// Memory the MCPX code allocates for the hardware
struct MCPX_ALLOC_CONTEXT
{
    PVOID VirtualAddress;
    ULONG PhysicalAddress;
    ULONG Size;
    BOOL fOwned;
};
typedef MCPX_ALLOC_CONTEXT *PMCPX_ALLOC_CONTEXT;

// A run of scatter-gather entries of the buffer heap (heap.cpp)
struct SGEHEAPRUNMARKER
{
    LIST_ENTRY leListEntry;
    WORD nElement;
    WORD nLength;
    union
    {
        DWORD dwRefCount;
        BOOL fAllocated;
    };
    LPVOID pvBaseAddress;
};
typedef SGEHEAPRUNMARKER *LPSGEHEAPRUNMARKER;

enum DSOUND_POOL_TAG
{
    DSOUND_OBJECT_POOL_TAG = 'boSD',
    DSOUND_DATA_POOL_TAG = 'adSD'
};


struct KEVENT_ { unsigned char Type, Absolute, Size, Inserted; LONG SignalState; LIST_ENTRY WaitListHead; };
struct RTL_CRITICAL_SECTION { KEVENT_ Event; LONG LockCount; LONG RecursionCount; void *OwningThread; };
extern int g_fDirectSoundInFinalRelease;
extern RTL_CRITICAL_SECTION g_DirectSoundCriticalSection;
extern DWORD g_dwDirectSoundPoolMemoryUsage;
extern DWORD g_dwDirectSoundPhysicalMemoryUsage;
extern "C" __declspec(dllimport) void __stdcall RtlEnterCriticalSection(RTL_CRITICAL_SECTION *CriticalSection);
extern "C" __declspec(dllimport) void __stdcall RtlLeaveCriticalSection(RTL_CRITICAL_SECTION *CriticalSection);

BOOL __stdcall DirectSoundEnterCriticalSection(void);
__inline void DirectSoundLeaveCriticalSection(void)
{
    RtlLeaveCriticalSection(&g_DirectSoundCriticalSection);
}

namespace DirectSound
{
    class CMcpxAPU;
    class CMcpxVoiceClient;
    class CMcpxBuffer;
    class CMcpxGPDspManager;
    class CDirectSound;
    class CDirectSoundBuffer;
    class CDirectSoundVoiceSettings;
    class CDirectSoundBufferSettings;
    class CDirectSoundSettings;

    class CAutoLock
    {
    private:
        BOOL m_fLocked;
    public:
        CAutoLock(void);
        ~CAutoLock(void);
    };
}
#define AutoLock() DirectSound::CAutoLock __AutoLock
#define CHECK_FINAL_RELEASE_HRESULT() \
    if(g_fDirectSoundInFinalRelease) { return DSERR_GENERIC; }
#define ENTER_EXTERNAL_METHOD() AutoLock(); CHECK_FINAL_RELEASE_HRESULT()
#define ENTER_EXTERNAL_METHOD_VOID() AutoLock(); if(g_fDirectSoundInFinalRelease) { return; }
#define RELEASE(p) { if(p) { (p)->Release(); (p) = NULL; } }

namespace DirectSound
{
    class CRefCount
    {
    protected:
        DWORD m_dwRefCount;
    public:
        CRefCount(DWORD dwInitialRefCount = 1);
        virtual ~CRefCount(void);
        virtual DWORD __stdcall AddRef(void);
        virtual DWORD __stdcall Release(void);
    };
    __inline CRefCount::CRefCount(DWORD dwInitialRefCount)
        : m_dwRefCount(dwInitialRefCount)
    {
    }
    __inline CRefCount::~CRefCount(void)
    {
    }
    template <class type> type *__AddRef(type *p)
    {
        if(p)
        {
            p->AddRef();
        }
        return p;
    }
}
#define ADDREF(p) DirectSound::__AddRef(p)
#endif
