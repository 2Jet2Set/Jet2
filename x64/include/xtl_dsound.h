// The parts of the Xbox's DirectSound the game uses. Included by xtl.h (host/sound.cpp).
#pragma once

typedef struct IDirectSound IDirectSound, * LPDIRECTSOUND;
typedef struct IDirectSoundBuffer IDirectSoundBuffer, * LPDIRECTSOUNDBUFFER;

#define WAVE_FORMAT_PCM 1
#define WAVE_FORMAT_XBOX_ADPCM 0x69
#define DSSPEAKER_ENABLE_AC3 0x10000
#define DSFX_IMMEDIATE 0
#define DSMIXBIN_FRONT_CENTER 2
#define DSI3DL2_ENVIRONMENT_PRESET_NOREVERB -10000, -10000, 0.0f, 1.0f, 1.0f, -10000, 0.0f, -10000, 0.0f, 0.0f, 0.0f, 5000.0f
#define DSI3DL2_ENVIRONMENT_PRESET_GENERIC -1000, -100, 0.0f, 1.49f, 0.83f, -2602, 0.007f, 200, 0.011f, 100.0f, 100.0f, 5000.0f
#define DSI3DL2_ENVIRONMENT_PRESET_SEWERPIPE -1000, -1000, 0.0f, 2.81f, 0.14f, 429, 0.014f, 648, 0.021f, 80.0f, 60.0f, 5000.0f
#define DSSCL_PRIORITY 2
#define DSSCL_EXCLUSIVE 3
#define DSBCAPS_CTRL3D 0x10
#define DSBCAPS_CTRLPOSITIONNOTIFY 0x100
#define DSBCAPS_LOCDEFER 0x40000
#define DSBLOCK_ENTIREBUFFER 2
#define DSBPLAY_LOOPING 1
#define DSBSTATUS_PLAYING 1
#define DSBVOLUME_MIN (-10000)
#define DSBVOLUME_MAX 0
#define DS3D_DEFERRED 1
#define DS3D_DEFAULTCONEANGLE 360
#define DS3D_DEFAULTMINDISTANCE 1.0f
#define DS3D_DEFAULTMAXDISTANCE 1000000000.0f
#define DS3D_DEFAULTDISTANCEFACTOR 1.0f
#define DS3D_DEFAULTROLLOFFFACTOR 1.0f
#define DS3D_DEFAULTDOPPLERFACTOR 1.0f

#pragma pack(push, 1)
typedef struct tWAVEFORMATEX {
	WORD wFormatTag, nChannels;
	DWORD nSamplesPerSec, nAvgBytesPerSec;
	WORD nBlockAlign, wBitsPerSample, cbSize;
} WAVEFORMATEX;
#pragma pack(pop)

typedef struct _DSCAPS { DWORD dwFree2DBuffers, dwFree3DBuffers, dwFreeBufferSGEs, dwMemoryAllocated; } DSCAPS;
typedef struct _DSMIXBINVOLUMEPAIR { DWORD dwMixBin; LONG lVolume; } DSMIXBINVOLUMEPAIR;
typedef struct _DSMIXBINS { DWORD dwMixBinCount; const DSMIXBINVOLUMEPAIR * lpMixBinVolumePairs; } DSMIXBINS;
typedef struct _DSBUFFERDESC {
	DWORD dwSize, dwFlags, dwBufferBytes;
	WAVEFORMATEX * lpwfxFormat;
	const DSMIXBINS * lpMixBins;
	DWORD dwInputMixBin;
} DSBUFFERDESC;

// position of a sound and its listener
typedef struct _DS3DBUFFER {
	DWORD dwSize;
	D3DVECTOR vPosition, vVelocity;
	DWORD dwInsideConeAngle, dwOutsideConeAngle;
	D3DVECTOR vConeOrientation;
	LONG lConeOutsideVolume;
	float flMinDistance, flMaxDistance;
	DWORD dwMode;
	float flDistanceFactor, flRolloffFactor, flDopplerFactor;
} DS3DBUFFER;
typedef struct _DS3DLISTENER {
	DWORD dwSize;
	D3DVECTOR vPosition, vVelocity, vOrientFront, vOrientTop;
	float flDistanceFactor, flRolloffFactor, flDopplerFactor;
} DS3DLISTENER;
typedef const DS3DBUFFER * LPCDS3DBUFFER;
typedef const DS3DLISTENER * LPCDS3DLISTENER;

// I3DL2 reverb
typedef struct _DSI3DL2BUFFER {
	LONG lDirect, lDirectHF, lRoom, lRoomHF;
	float flRoomRolloffFactor;
	struct { LONG lHFLevel; float flLFRatio; } Obstruction, Occlusion;
} DSI3DL2BUFFER;
typedef struct _DSI3DL2LISTENER {
	LONG lRoom, lRoomHF;
	float flRoomRolloffFactor, flDecayTime, flDecayHFRatio;
	LONG lReflections;
	float flReflectionsDelay;
	LONG lReverb;
	float flReverbDelay, flDiffusion, flDensity, flHFReference;
} DSI3DL2LISTENER;

// voice LFO
typedef struct _DSLFODESC {
	DWORD dwLFO, dwDelay, dwDelta;
	LONG lPitchModulation, lFilterCutOffRange, lAmplitudeModulation;
} DSLFODESC;
typedef struct _DSENVELOPEDESC {
	DWORD dwEG, dwMode, dwDelay, dwAttack, dwHold, dwDecay, dwRelease, dwSustain;
	LONG lPitchScale, lFilterCutOff;
} DSENVELOPEDESC;
typedef struct _DSFILTERDESC { DWORD dwMode, dwQCoefficient, adwCoefficients[4]; } DSFILTERDESC;
typedef const DSLFODESC * LPCDSLFODESC;
typedef const DSENVELOPEDESC * LPCDSENVELOPEDESC;
typedef const DSFILTERDESC * LPCDSFILTERDESC;

// The state of an effect of the DSP. Its parameters follow it.
typedef struct { BYTE state[0x20]; } DSFX_CHORUS_MONO_STATE;
typedef struct { BYTE state[0x28]; } DSFX_CHORUS_STEREO_STATE;
typedef struct { BYTE state[0x1c]; } DSFX_DISTORTION_STATE;
typedef struct { BYTE state[0x1c]; } DSFX_ECHO_MONO_STATE;
typedef struct { BYTE state[0x24]; } DSFX_ECHO_STEREO_STATE;
typedef struct { BYTE state[0x20]; } DSFX_FLANGE_MONO_STATE;
typedef struct { BYTE state[0x28]; } DSFX_FLANGE_STEREO_STATE;
typedef struct { BYTE state[0xa8]; } DSFX_I3DL2REVERB_STATE;
typedef struct { BYTE state[0x1c]; } DSFX_IIR_STATE;
typedef struct { BYTE state[0x1c]; } DSFX_IIR2_STATE;
typedef struct { BYTE state[0x48]; } DSFX_MINIREVERB_STATE;
typedef struct { BYTE state[0x24]; } DSFX_OSCILLATOR_STATE;
typedef struct { BYTE state[0x2c]; } DSFX_RMS_STATE;
typedef struct { BYTE state[0x1c]; } DSFX_SAMPLE_RATE_CONVERTER_STATE;
typedef struct { BYTE state[0x38]; } DSFX_SPLITTER_STATE;

// DSP effects program
typedef struct _DSEFFECTMAP {
	void * lpvCodeSegment; DWORD dwCodeSize;
	void * lpvStateSegment; DWORD dwStateSize;
	void * lpvYMemorySegment; DWORD dwYMemorySize;
	void * lpvScratchSegment; DWORD dwScratchSize;
} DSEFFECTMAP;
typedef struct _DSEFFECTIMAGEDESC { DWORD dwEffectCount, dwTotalScratchSize; DSEFFECTMAP aEffectMaps[1]; } DSEFFECTIMAGEDESC, * LPDSEFFECTIMAGEDESC;
typedef struct _DSEFFECTIMAGELOC { DWORD dwI3DL2ReverbIndex, dwCrosstalkIndex; } DSEFFECTIMAGELOC;
typedef const DSEFFECTIMAGELOC * LPCDSEFFECTIMAGELOC;

#ifdef __cplusplus
extern "C" {
#endif

HRESULT DirectSoundCreate(GUID * device, IDirectSound ** sound, IUnknown * outer);
void DirectSoundDoWork();
void DirectSoundUseFullHRTF();

// apply: now, or with the next CommitDeferredSettings
ULONG IDirectSound_AddRef(IDirectSound * sound);
ULONG IDirectSound_Release(IDirectSound * sound);
HRESULT IDirectSound_GetCaps(IDirectSound * sound, DSCAPS * caps);
HRESULT IDirectSound_CreateSoundBuffer(IDirectSound * sound, const DSBUFFERDESC * description, IDirectSoundBuffer ** buffer, IUnknown * outer);
HRESULT IDirectSound_GetSpeakerConfig(IDirectSound * sound, DWORD * config);
HRESULT IDirectSound_SetCooperativeLevel(IDirectSound * sound, HWND window, DWORD level);
HRESULT IDirectSound_Compact(IDirectSound * sound);
HRESULT IDirectSound_DownloadEffectsImage(IDirectSound * sound, const void * image, DWORD bytes, const DSEFFECTIMAGELOC * place, DSEFFECTIMAGEDESC ** description);
HRESULT IDirectSound_GetEffectData(IDirectSound * sound, DWORD effect, DWORD offset, void * data, DWORD bytes);
HRESULT IDirectSound_SetEffectData(IDirectSound * sound, DWORD effect, DWORD offset, const void * data, DWORD bytes, DWORD apply);
HRESULT IDirectSound_SetAllParameters(IDirectSound * sound, const DS3DLISTENER * listener, DWORD apply);
HRESULT IDirectSound_SetOrientation(IDirectSound * sound, float frontX, float frontY, float frontZ, float topX, float topY, float topZ, DWORD apply);
HRESULT IDirectSound_SetPosition(IDirectSound * sound, float x, float y, float z, DWORD apply);
HRESULT IDirectSound_SetVelocity(IDirectSound * sound, float x, float y, float z, DWORD apply);
HRESULT IDirectSound_SetDistanceFactor(IDirectSound * sound, float factor, DWORD apply);
HRESULT IDirectSound_SetDopplerFactor(IDirectSound * sound, float factor, DWORD apply);
HRESULT IDirectSound_SetRolloffFactor(IDirectSound * sound, float factor, DWORD apply);
HRESULT IDirectSound_SetI3DL2Listener(IDirectSound * sound, const DSI3DL2LISTENER * listener, DWORD apply);
HRESULT IDirectSound_CommitDeferredSettings(IDirectSound * sound);

ULONG IDirectSoundBuffer_AddRef(IDirectSoundBuffer * buffer);
ULONG IDirectSoundBuffer_Release(IDirectSoundBuffer * buffer);
HRESULT IDirectSoundBuffer_SetBufferData(IDirectSoundBuffer * buffer, void * data, DWORD bytes);
HRESULT IDirectSoundBuffer_Lock(IDirectSoundBuffer * buffer, DWORD offset, DWORD bytes, void ** first, DWORD * firstBytes, void ** second, DWORD * secondBytes, DWORD flags);
HRESULT IDirectSoundBuffer_Unlock(IDirectSoundBuffer * buffer, void * first, DWORD firstBytes, void * second, DWORD secondBytes);
HRESULT IDirectSoundBuffer_Play(IDirectSoundBuffer * buffer, DWORD reserved1, DWORD reserved2, DWORD flags);
HRESULT IDirectSoundBuffer_Stop(IDirectSoundBuffer * buffer);
HRESULT IDirectSoundBuffer_SetLoopRegion(IDirectSoundBuffer * buffer, DWORD start, DWORD length);
HRESULT IDirectSoundBuffer_GetStatus(IDirectSoundBuffer * buffer, DWORD * status);
HRESULT IDirectSoundBuffer_GetCurrentPosition(IDirectSoundBuffer * buffer, DWORD * play, DWORD * write);
HRESULT IDirectSoundBuffer_SetCurrentPosition(IDirectSoundBuffer * buffer, DWORD play);
HRESULT IDirectSoundBuffer_SetFrequency(IDirectSoundBuffer * buffer, DWORD frequency);
HRESULT IDirectSoundBuffer_SetVolume(IDirectSoundBuffer * buffer, LONG volume);
HRESULT IDirectSoundBuffer_SetHeadroom(IDirectSoundBuffer * buffer, DWORD headroom);
HRESULT IDirectSoundBuffer_SetMixBins(IDirectSoundBuffer * buffer, const DSMIXBINS * bins);
HRESULT IDirectSoundBuffer_SetLFO(IDirectSoundBuffer * buffer, const DSLFODESC * lfo);
HRESULT IDirectSoundBuffer_SetEG(IDirectSoundBuffer * buffer, const DSENVELOPEDESC * envelope);
HRESULT IDirectSoundBuffer_SetFilter(IDirectSoundBuffer * buffer, const DSFILTERDESC * filter);
HRESULT IDirectSoundBuffer_SetAllParameters(IDirectSoundBuffer * buffer, const DS3DBUFFER * place, DWORD apply);
HRESULT IDirectSoundBuffer_SetMode(IDirectSoundBuffer * buffer, DWORD mode, DWORD apply);
HRESULT IDirectSoundBuffer_SetPosition(IDirectSoundBuffer * buffer, float x, float y, float z, DWORD apply);
HRESULT IDirectSoundBuffer_SetVelocity(IDirectSoundBuffer * buffer, float x, float y, float z, DWORD apply);
HRESULT IDirectSoundBuffer_SetConeAngles(IDirectSoundBuffer * buffer, DWORD inside, DWORD outside, DWORD apply);
HRESULT IDirectSoundBuffer_SetConeOrientation(IDirectSoundBuffer * buffer, float x, float y, float z, DWORD apply);
HRESULT IDirectSoundBuffer_SetConeOutsideVolume(IDirectSoundBuffer * buffer, LONG volume, DWORD apply);
HRESULT IDirectSoundBuffer_SetMinDistance(IDirectSoundBuffer * buffer, float distance, DWORD apply);
HRESULT IDirectSoundBuffer_SetMaxDistance(IDirectSoundBuffer * buffer, float distance, DWORD apply);
HRESULT IDirectSoundBuffer_SetDistanceFactor(IDirectSoundBuffer * buffer, float factor, DWORD apply);
HRESULT IDirectSoundBuffer_SetDopplerFactor(IDirectSoundBuffer * buffer, float factor, DWORD apply);
HRESULT IDirectSoundBuffer_SetRolloffFactor(IDirectSoundBuffer * buffer, float factor, DWORD apply);
HRESULT IDirectSoundBuffer_SetI3DL2Source(IDirectSoundBuffer * buffer, const DSI3DL2BUFFER * source, DWORD apply);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
struct IDirectSound {
	ULONG AddRef() { return IDirectSound_AddRef(this); }
	ULONG Release() { return IDirectSound_Release(this); }
	HRESULT CreateSoundBuffer(const DSBUFFERDESC * description, IDirectSoundBuffer ** buffer, IUnknown * outer) { return IDirectSound_CreateSoundBuffer(this, description, buffer, outer); }
	HRESULT SetAllParameters(const DS3DLISTENER * listener, DWORD apply) { return IDirectSound_SetAllParameters(this, listener, apply); }
	HRESULT GetCaps(DSCAPS * caps) { return IDirectSound_GetCaps(this, caps); }
	HRESULT GetSpeakerConfig(DWORD * config) { return IDirectSound_GetSpeakerConfig(this, config); }
	HRESULT SetCooperativeLevel(HWND window, DWORD level) { return IDirectSound_SetCooperativeLevel(this, window, level); }
	HRESULT SetPosition(float x, float y, float z, DWORD apply) { return IDirectSound_SetPosition(this, x, y, z, apply); }
	HRESULT Compact() { return IDirectSound_Compact(this); }
	HRESULT CommitDeferredSettings() { return IDirectSound_CommitDeferredSettings(this); }
	HRESULT DownloadEffectsImage(const void * image, DWORD bytes, const DSEFFECTIMAGELOC * place, DSEFFECTIMAGEDESC ** description) { return IDirectSound_DownloadEffectsImage(this, image, bytes, place, description); }
	HRESULT GetEffectData(DWORD effect, DWORD offset, void * data, DWORD bytes) { return IDirectSound_GetEffectData(this, effect, offset, data, bytes); }
	HRESULT SetEffectData(DWORD effect, DWORD offset, const void * data, DWORD bytes, DWORD apply) { return IDirectSound_SetEffectData(this, effect, offset, data, bytes, apply); }
	HRESULT SetOrientation(float frontX, float frontY, float frontZ, float topX, float topY, float topZ, DWORD apply) { return IDirectSound_SetOrientation(this, frontX, frontY, frontZ, topX, topY, topZ, apply); }
	HRESULT SetVelocity(float x, float y, float z, DWORD apply) { return IDirectSound_SetVelocity(this, x, y, z, apply); }
	HRESULT SetDistanceFactor(float factor, DWORD apply) { return IDirectSound_SetDistanceFactor(this, factor, apply); }
	HRESULT SetDopplerFactor(float factor, DWORD apply) { return IDirectSound_SetDopplerFactor(this, factor, apply); }
	HRESULT SetRolloffFactor(float factor, DWORD apply) { return IDirectSound_SetRolloffFactor(this, factor, apply); }
	HRESULT SetI3DL2Listener(const DSI3DL2LISTENER * listener, DWORD apply) { return IDirectSound_SetI3DL2Listener(this, listener, apply); }
};
struct IDirectSoundBuffer {
	ULONG AddRef() { return IDirectSoundBuffer_AddRef(this); }
	ULONG Release() { return IDirectSoundBuffer_Release(this); }
	HRESULT Lock(DWORD offset, DWORD bytes, void ** first, DWORD * firstBytes, void ** second, DWORD * secondBytes, DWORD flags) { return IDirectSoundBuffer_Lock(this, offset, bytes, first, firstBytes, second, secondBytes, flags); }
	HRESULT Unlock(void * first, DWORD firstBytes, void * second, DWORD secondBytes) { return IDirectSoundBuffer_Unlock(this, first, firstBytes, second, secondBytes); }
	HRESULT Play(DWORD reserved1, DWORD reserved2, DWORD flags) { return IDirectSoundBuffer_Play(this, reserved1, reserved2, flags); }
	HRESULT Stop() { return IDirectSoundBuffer_Stop(this); }
	HRESULT SetLoopRegion(DWORD start, DWORD length) { return IDirectSoundBuffer_SetLoopRegion(this, start, length); }
	HRESULT GetStatus(DWORD * status) { return IDirectSoundBuffer_GetStatus(this, status); }
	HRESULT GetCurrentPosition(DWORD * play, DWORD * write) { return IDirectSoundBuffer_GetCurrentPosition(this, play, write); }
	HRESULT SetCurrentPosition(DWORD play) { return IDirectSoundBuffer_SetCurrentPosition(this, play); }
	HRESULT SetBufferData(void * data, DWORD bytes) { return IDirectSoundBuffer_SetBufferData(this, data, bytes); }
	HRESULT SetFrequency(DWORD frequency) { return IDirectSoundBuffer_SetFrequency(this, frequency); }
	HRESULT SetVolume(LONG volume) { return IDirectSoundBuffer_SetVolume(this, volume); }
	HRESULT SetMixBins(const DSMIXBINS * bins) { return IDirectSoundBuffer_SetMixBins(this, bins); }
	HRESULT SetLFO(const DSLFODESC * lfo) { return IDirectSoundBuffer_SetLFO(this, lfo); }
	HRESULT SetEG(const DSENVELOPEDESC * envelope) { return IDirectSoundBuffer_SetEG(this, envelope); }
	HRESULT SetFilter(const DSFILTERDESC * filter) { return IDirectSoundBuffer_SetFilter(this, filter); }
	HRESULT SetAllParameters(const DS3DBUFFER * place, DWORD apply) { return IDirectSoundBuffer_SetAllParameters(this, place, apply); }
	HRESULT SetMode(DWORD mode, DWORD apply) { return IDirectSoundBuffer_SetMode(this, mode, apply); }
	HRESULT SetPosition(float x, float y, float z, DWORD apply) { return IDirectSoundBuffer_SetPosition(this, x, y, z, apply); }
	HRESULT SetMinDistance(float distance, DWORD apply) { return IDirectSoundBuffer_SetMinDistance(this, distance, apply); }
	HRESULT SetMaxDistance(float distance, DWORD apply) { return IDirectSoundBuffer_SetMaxDistance(this, distance, apply); }
	HRESULT SetConeOutsideVolume(LONG volume, DWORD apply) { return IDirectSoundBuffer_SetConeOutsideVolume(this, volume, apply); }
	HRESULT SetI3DL2Source(const DSI3DL2BUFFER * source, DWORD apply) { return IDirectSoundBuffer_SetI3DL2Source(this, source, apply); }
	HRESULT SetVelocity(float x, float y, float z, DWORD apply) { return IDirectSoundBuffer_SetVelocity(this, x, y, z, apply); }
	HRESULT SetConeAngles(DWORD inside, DWORD outside, DWORD apply) { return IDirectSoundBuffer_SetConeAngles(this, inside, outside, apply); }
	HRESULT SetConeOrientation(float x, float y, float z, DWORD apply) { return IDirectSoundBuffer_SetConeOrientation(this, x, y, z, apply); }
	HRESULT SetDistanceFactor(float factor, DWORD apply) { return IDirectSoundBuffer_SetDistanceFactor(this, factor, apply); }
	HRESULT SetDopplerFactor(float factor, DWORD apply) { return IDirectSoundBuffer_SetDopplerFactor(this, factor, apply); }
	HRESULT SetRolloffFactor(float factor, DWORD apply) { return IDirectSoundBuffer_SetRolloffFactor(this, factor, apply); }
};
#endif
