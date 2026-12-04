/* JSRF Decompilation: XDK/DSound/dsound.h
The part of the XDK's public dsound.h (and the wave format of mmreg.h) that the DirectSound library uses: the format
of a buffer, the description it is made from, the entry points and the C++ faces of the two interfaces. */

// Layout: stand-in (a cut-down copy of the SDK's header: only the entry points and methods this tree calls, with forward declarations where the SDK defines the structures)
#ifndef DSOUND_H
#define DSOUND_H

#pragma pack(push, 1)
typedef struct tWAVEFORMATEX {
    WORD  wFormatTag;
    WORD  nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    WORD  nBlockAlign;
    WORD  wBitsPerSample;
    WORD  cbSize;
} WAVEFORMATEX;
#pragma pack(pop)

struct DSMIXBINVOLUMEPAIR {
    DWORD dwMixBin;
    LONG  lVolume;
};

struct DSMIXBINS {
    DWORD                dwMixBinCount;
    DSMIXBINVOLUMEPAIR * lpMixBinVolumePairs;
};

struct DSBUFFERDESC {
    DWORD             dwSize;
    DWORD             dwFlags;
    DWORD             dwBufferBytes;
    WAVEFORMATEX *    lpwfxFormat;
    const DSMIXBINS * lpMixBins;
    DWORD             dwInputMixBin;
};

typedef DWORD *LPDWORD;
typedef const void *LPCVOID;
struct IUnknown;
typedef IUnknown *LPUNKNOWN;

// The descriptions the entry points take (their layouts are in the library's dsapi.h)
struct DSCAPS {
    DWORD dwFree2DBuffers;
    DWORD dwFree3DBuffers;
    DWORD dwFreeBufferSGEs;
    DWORD dwMemoryAllocated;
};
struct DSEFFECTIMAGELOC;
typedef struct _DSEFFECTIMAGEDESC DSEFFECTIMAGEDESC;
struct DS3DBUFFER;
struct DS3DLISTENER;
typedef struct _DSI3DL2BUFFER DSI3DL2BUFFER;
typedef struct _DSI3DL2LISTENER DSI3DL2LISTENER;
struct DSLFODESC;
struct DSENVELOPEDESC;
struct DSFILTERDESC;
typedef DSCAPS *LPDSCAPS;
typedef const DSEFFECTIMAGELOC *LPCDSEFFECTIMAGELOC;
typedef DSEFFECTIMAGEDESC *LPDSEFFECTIMAGEDESC;
typedef const DS3DBUFFER *LPCDS3DBUFFER;
typedef const DS3DLISTENER *LPCDS3DLISTENER;
typedef const DSI3DL2BUFFER *LPCDSI3DL2BUFFER;
typedef const DSI3DL2LISTENER *LPCDSI3DL2LISTENER;
typedef const DSLFODESC *LPCDSLFODESC;
typedef const DSENVELOPEDESC *LPCDSENVELOPEDESC;
typedef const DSFILTERDESC *LPCDSFILTERDESC;
typedef const DSBUFFERDESC *LPCDSBUFFERDESC;
typedef const DSMIXBINS *LPCDSMIXBINS;

typedef struct IDirectSound IDirectSound;
typedef IDirectSound *LPDIRECTSOUND;
typedef struct IDirectSoundBuffer IDirectSoundBuffer;
typedef IDirectSoundBuffer *LPDIRECTSOUNDBUFFER;

extern "C" HRESULT __stdcall DirectSoundCreate(LPVOID pguidDeviceId, LPDIRECTSOUND *ppDirectSound, LPUNKNOWN pControllingUnknown);
extern "C" void __stdcall DirectSoundDoWork(void);

extern "C" ULONG __stdcall IDirectSound_AddRef(LPDIRECTSOUND pDirectSound);
extern "C" ULONG __stdcall IDirectSound_Release(LPDIRECTSOUND pDirectSound);
extern "C" HRESULT __stdcall IDirectSound_GetCaps(LPDIRECTSOUND pDirectSound, LPDSCAPS pdsc);
extern "C" HRESULT __stdcall IDirectSound_CreateSoundBuffer(LPDIRECTSOUND pDirectSound, LPCDSBUFFERDESC pdsbd, LPDIRECTSOUNDBUFFER *ppBuffer, LPUNKNOWN pUnkOuter);
extern "C" HRESULT __stdcall IDirectSound_GetSpeakerConfig(LPDIRECTSOUND pDirectSound, LPDWORD pdwSpeakerConfig);
extern "C" HRESULT __stdcall IDirectSound_DownloadEffectsImage(LPDIRECTSOUND pDirectSound, LPCVOID pvImageBuffer, DWORD dwImageSize, LPCDSEFFECTIMAGELOC pImageLoc, LPDSEFFECTIMAGEDESC *ppImageDesc);
extern "C" HRESULT __stdcall IDirectSound_GetEffectData(LPDIRECTSOUND pDirectSound, DWORD dwEffectIndex, DWORD dwOffset, LPVOID pvData, DWORD dwDataSize);
extern "C" HRESULT __stdcall IDirectSound_SetEffectData(LPDIRECTSOUND pDirectSound, DWORD dwEffectIndex, DWORD dwOffset, LPCVOID pvData, DWORD dwDataSize, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSound_SetAllParameters(LPDIRECTSOUND pDirectSound, LPCDS3DLISTENER pds3dl, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSound_SetOrientation(LPDIRECTSOUND pDirectSound, FLOAT xFront, FLOAT yFront, FLOAT zFront, FLOAT xTop, FLOAT yTop, FLOAT zTop, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSound_SetPosition(LPDIRECTSOUND pDirectSound, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSound_SetVelocity(LPDIRECTSOUND pDirectSound, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSound_SetDistanceFactor(LPDIRECTSOUND pDirectSound, FLOAT flDistanceFactor, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSound_SetDopplerFactor(LPDIRECTSOUND pDirectSound, FLOAT flDopplerFactor, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSound_SetRolloffFactor(LPDIRECTSOUND pDirectSound, FLOAT flRolloffFactor, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSound_SetI3DL2Listener(LPDIRECTSOUND pDirectSound, LPCDSI3DL2LISTENER pProperties, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSound_CommitDeferredSettings(LPDIRECTSOUND pDirectSound);

// The C++ faces: each method is an inline call of the C function with "this"
struct IDirectSound
{
    __inline HRESULT __stdcall CreateSoundBuffer(LPCDSBUFFERDESC pdsbd, LPDIRECTSOUNDBUFFER *ppBuffer, LPUNKNOWN pUnkOuter)
    {
        return IDirectSound_CreateSoundBuffer(this, pdsbd, ppBuffer, pUnkOuter);
    }
};

extern "C" ULONG __stdcall IDirectSoundBuffer_AddRef(LPDIRECTSOUNDBUFFER pBuffer);
extern "C" ULONG __stdcall IDirectSoundBuffer_Release(LPDIRECTSOUNDBUFFER pBuffer);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetFrequency(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwFrequency);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetVolume(LPDIRECTSOUNDBUFFER pBuffer, LONG lVolume);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetLFO(LPDIRECTSOUNDBUFFER pBuffer, LPCDSLFODESC pLFODesc);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetEG(LPDIRECTSOUNDBUFFER pBuffer, LPCDSENVELOPEDESC pEnvelopeDesc);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetFilter(LPDIRECTSOUNDBUFFER pBuffer, LPCDSFILTERDESC pFilter);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetMixBins(LPDIRECTSOUNDBUFFER pBuffer, LPCDSMIXBINS pMixBins);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetAllParameters(LPDIRECTSOUNDBUFFER pBuffer, LPCDS3DBUFFER pds3db, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetConeAngles(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwInsideConeAngle, DWORD dwOutsideConeAngle, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetConeOrientation(LPDIRECTSOUNDBUFFER pBuffer, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetConeOutsideVolume(LPDIRECTSOUNDBUFFER pBuffer, LONG lConeOutsideVolume, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetMaxDistance(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flMaxDistance, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetMinDistance(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flMinDistance, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetMode(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwMode, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetPosition(LPDIRECTSOUNDBUFFER pBuffer, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetVelocity(LPDIRECTSOUNDBUFFER pBuffer, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetDistanceFactor(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flDistanceFactor, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetDopplerFactor(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flDopplerFactor, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetRolloffFactor(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flRolloffFactor, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetI3DL2Source(LPDIRECTSOUNDBUFFER pBuffer, LPCDSI3DL2BUFFER pds3db, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_Play(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwReserved1, DWORD dwReserved2, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_Stop(LPDIRECTSOUNDBUFFER pBuffer);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetLoopRegion(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwLoopStart, DWORD dwLoopLength);
extern "C" HRESULT __stdcall IDirectSoundBuffer_GetStatus(LPDIRECTSOUNDBUFFER pBuffer, LPDWORD pdwStatus);
extern "C" HRESULT __stdcall IDirectSoundBuffer_GetCurrentPosition(LPDIRECTSOUNDBUFFER pBuffer, LPDWORD pdwPlayCursor, LPDWORD pdwWriteCursor);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetCurrentPosition(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwPlayCursor);
extern "C" HRESULT __stdcall IDirectSoundBuffer_SetBufferData(LPDIRECTSOUNDBUFFER pBuffer, LPVOID pvBufferData, DWORD dwBufferBytes);
extern "C" HRESULT __stdcall IDirectSoundBuffer_Lock(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwOffset, DWORD dwBytes, LPVOID *ppvAudioPtr1, LPDWORD pdwAudioBytes1, LPVOID *ppvAudioPtr2, LPDWORD pdwAudioBytes2, DWORD dwFlags);
extern "C" HRESULT __stdcall IDirectSoundBuffer_Unlock(LPDIRECTSOUNDBUFFER pBuffer, LPVOID pvLock1, DWORD dwLockSize1, LPVOID pvLock2, DWORD dwLockSize2);

struct IDirectSoundBuffer
{
    __inline ULONG __stdcall AddRef(void) { return IDirectSoundBuffer_AddRef(this); }
    __inline ULONG __stdcall Release(void) { return IDirectSoundBuffer_Release(this); }
    __inline HRESULT __stdcall SetFrequency(DWORD dwFrequency) { return IDirectSoundBuffer_SetFrequency(this, dwFrequency); }
    __inline HRESULT __stdcall SetVolume(LONG lVolume) { return IDirectSoundBuffer_SetVolume(this, lVolume); }
    __inline HRESULT __stdcall SetLFO(LPCDSLFODESC pLFODesc) { return IDirectSoundBuffer_SetLFO(this, pLFODesc); }
    __inline HRESULT __stdcall SetEG(LPCDSENVELOPEDESC pEnvelopeDesc) { return IDirectSoundBuffer_SetEG(this, pEnvelopeDesc); }
    __inline HRESULT __stdcall SetFilter(LPCDSFILTERDESC pFilterDesc) { return IDirectSoundBuffer_SetFilter(this, pFilterDesc); }
    __inline HRESULT __stdcall SetMixBins(LPCDSMIXBINS pMixBins) { return IDirectSoundBuffer_SetMixBins(this, pMixBins); }
    __inline HRESULT __stdcall SetAllParameters(LPCDS3DBUFFER pds3db, DWORD dwApply) { return IDirectSoundBuffer_SetAllParameters(this, pds3db, dwApply); }
    __inline HRESULT __stdcall SetConeOutsideVolume(LONG lConeOutsideVolume, DWORD dwApply) { return IDirectSoundBuffer_SetConeOutsideVolume(this, lConeOutsideVolume, dwApply); }
    __inline HRESULT __stdcall SetMaxDistance(FLOAT flMaxDistance, DWORD dwApply) { return IDirectSoundBuffer_SetMaxDistance(this, flMaxDistance, dwApply); }
    __inline HRESULT __stdcall SetMinDistance(FLOAT flMinDistance, DWORD dwApply) { return IDirectSoundBuffer_SetMinDistance(this, flMinDistance, dwApply); }
    __inline HRESULT __stdcall SetMode(DWORD dwMode, DWORD dwApply) { return IDirectSoundBuffer_SetMode(this, dwMode, dwApply); }
    __inline HRESULT __stdcall SetDistanceFactor(FLOAT flDistanceFactor, DWORD dwApply) { return IDirectSoundBuffer_SetDistanceFactor(this, flDistanceFactor, dwApply); }
    __inline HRESULT __stdcall SetDopplerFactor(FLOAT flDopplerFactor, DWORD dwApply) { return IDirectSoundBuffer_SetDopplerFactor(this, flDopplerFactor, dwApply); }
    __inline HRESULT __stdcall SetRolloffFactor(FLOAT flRolloffFactor, DWORD dwApply) { return IDirectSoundBuffer_SetRolloffFactor(this, flRolloffFactor, dwApply); }
    __inline HRESULT __stdcall SetI3DL2Source(LPCDSI3DL2BUFFER pds3db, DWORD dwApply) { return IDirectSoundBuffer_SetI3DL2Source(this, pds3db, dwApply); }
    __inline HRESULT __stdcall Play(DWORD dwReserved1, DWORD dwReserved2, DWORD dwFlags) { return IDirectSoundBuffer_Play(this, dwReserved1, dwReserved2, dwFlags); }
    __inline HRESULT __stdcall Stop(void) { return IDirectSoundBuffer_Stop(this); }
    __inline HRESULT __stdcall SetLoopRegion(DWORD dwLoopStart, DWORD dwLoopLength) { return IDirectSoundBuffer_SetLoopRegion(this, dwLoopStart, dwLoopLength); }
    __inline HRESULT __stdcall GetStatus(LPDWORD pdwStatus) { return IDirectSoundBuffer_GetStatus(this, pdwStatus); }
    __inline HRESULT __stdcall GetCurrentPosition(LPDWORD pdwPlayCursor, LPDWORD pdwWriteCursor) { return IDirectSoundBuffer_GetCurrentPosition(this, pdwPlayCursor, pdwWriteCursor); }
    __inline HRESULT __stdcall SetCurrentPosition(DWORD dwPlayCursor) { return IDirectSoundBuffer_SetCurrentPosition(this, dwPlayCursor); }
    __inline HRESULT __stdcall SetBufferData(LPVOID pvBufferData, DWORD dwBufferBytes) { return IDirectSoundBuffer_SetBufferData(this, pvBufferData, dwBufferBytes); }
    __inline HRESULT __stdcall Lock(DWORD dwOffset, DWORD dwBytes, LPVOID *ppvAudioPtr1, LPDWORD pdwAudioBytes1, LPVOID *ppvAudioPtr2, LPDWORD pdwAudioBytes2, DWORD dwFlags) { return IDirectSoundBuffer_Lock(this, dwOffset, dwBytes, ppvAudioPtr1, pdwAudioBytes1, ppvAudioPtr2, pdwAudioBytes2, dwFlags); }
    __inline HRESULT __stdcall Unlock(LPVOID pvLock1, DWORD dwLockSize1, LPVOID pvLock2, DWORD dwLockSize2) { return IDirectSoundBuffer_Unlock(this, pvLock1, dwLockSize1, pvLock2, dwLockSize2); }
};

#endif
