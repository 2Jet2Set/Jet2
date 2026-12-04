// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
/* Copyright (C) 2001 Microsoft Corporation. All Rights Reserved.
   Externally exposed DirectSound constants, with the
   values of the 4134 XBE. They are selectany, so the linker keeps only what is
   referenced and each is a section of its own, which the compiler writes in reverse.
   The writable globals are in dsapi.cpp. */
#include "segments.h"

// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned long DWORD;
typedef long LONG;
typedef float FLOAT;

#define DSGLOBAL const __declspec(selectany)

typedef struct { DWORD dwMixBin; LONG lVolume; } DSMIXBINVOLUMEPAIR;
typedef struct { DWORD dwMixBinCount; const DSMIXBINVOLUMEPAIR *lpMixBinVolumePairs; } DSMIXBINS;
typedef struct { FLOAT x, y, z; } D3DXVECTOR3;
typedef struct
{
    DWORD dwSize;
    D3DXVECTOR3 vPosition, vVelocity;
    DWORD dwInsideConeAngle, dwOutsideConeAngle;
    D3DXVECTOR3 vConeOrientation;
    LONG lConeOutsideVolume;
    FLOAT flMinDistance, flMaxDistance;
    DWORD dwMode;
    FLOAT flDistanceFactor, flRolloffFactor, flDopplerFactor;
} DS3DBUFFER;
typedef struct
{
    DWORD dwSize;
    D3DXVECTOR3 vPosition, vVelocity, vOrientFront, vOrientTop;
    FLOAT flDistanceFactor, flRolloffFactor, flDopplerFactor;
} DS3DLISTENER;
typedef struct { LONG lHFLevel; FLOAT flLFRatio; } DSI3DL2OBSTRUCTION;
typedef struct { LONG lHFLevel; FLOAT flLFRatio; } DSI3DL2OCCLUSION;
typedef struct
{
    LONG lDirect, lDirectHF, lRoom, lRoomHF;
    FLOAT flRoomRolloffFactor;
    DSI3DL2OBSTRUCTION Obstruction;
    DSI3DL2OCCLUSION Occlusion;
} DSI3DL2BUFFER;
typedef struct
{
    LONG lRoom, lRoomHF;
    FLOAT flRoomRolloffFactor, flDecayTime, flDecayHFRatio;
    LONG lReflections;
    FLOAT flReflectionsDelay;
    LONG lReverb;
    FLOAT flReverbDelay, flDiffusion, flDensity, flHFReference;
} DSI3DL2LISTENER;
typedef struct
{
    unsigned long Data1;
    unsigned short Data2;
    unsigned short Data3;
    unsigned char Data4[8];
} GUID;

// Address: 0x001B9EBC
DSGLOBAL DSMIXBINVOLUMEPAIR DirectSoundDefaultMixBinVolumePairs_Mono[] = { { 0, 0 }, { 1, 0 } };
// Address: 0x001B9EAC
DSGLOBAL DSMIXBINVOLUMEPAIR DirectSoundDefaultMixBinVolumePairs_Stereo[] = { { 0, 0 }, { 1, 0 } };
// Address: 0x001B9E8C
DSGLOBAL DSMIXBINVOLUMEPAIR DirectSoundDefaultMixBinVolumePairs_4Channel[] = { { 0, 0 }, { 1, 0 }, { 4, 0 }, { 5, 0 } };
// Address: 0x001B9E5C
DSGLOBAL DSMIXBINVOLUMEPAIR DirectSoundDefaultMixBinVolumePairs_6Channel[] = { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 5, 0 } };
// Address: 0x001B9E3C
DSGLOBAL DSMIXBINVOLUMEPAIR DirectSoundRequiredMixBinVolumePairs_3D[] = { { 6, 0 }, { 8, 0 }, { 7, 0 }, { 9, 0 } };
// Address: 0x001B9E14
DSGLOBAL DSMIXBINVOLUMEPAIR DirectSoundDefaultMixBinVolumePairs_3D[] = { { 6, 0 }, { 8, 0 }, { 7, 0 }, { 9, 0 }, { 10, 0 } };

// Address: 0x001B9E0C
DSGLOBAL DSMIXBINS DirectSoundDefaultMixBins_Mono = { 2, DirectSoundDefaultMixBinVolumePairs_Mono };
// Address: 0x001B9E04
DSGLOBAL DSMIXBINS DirectSoundDefaultMixBins_Stereo = { 2, DirectSoundDefaultMixBinVolumePairs_Stereo };
// Address: 0x001B9DFC
DSGLOBAL DSMIXBINS DirectSoundDefaultMixBins_4Channel = { 4, DirectSoundDefaultMixBinVolumePairs_4Channel };
// Address: 0x001B9DF4
DSGLOBAL DSMIXBINS DirectSoundDefaultMixBins_6Channel = { 6, DirectSoundDefaultMixBinVolumePairs_6Channel };
// Address: 0x001B9DEC
DSGLOBAL DSMIXBINS DirectSoundRequiredMixBins_3D = { 4, DirectSoundRequiredMixBinVolumePairs_3D };
// Address: 0x001B9DE4
DSGLOBAL DSMIXBINS DirectSoundDefaultMixBins_3D = { 5, DirectSoundDefaultMixBinVolumePairs_3D };

// Address: 0x001B9D98
DSGLOBAL DS3DBUFFER DirectSoundDefault3DBuffer =
{
    sizeof(DS3DBUFFER),
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    360,
    360,
    { 0.0f, 0.0f, 1.0f },
    0,
    1.0f,
    1e+09f,
    0,
    1.0f,
    1.0f,
    1.0f
};

// Address: 0x001B9D70
DSGLOBAL DSI3DL2BUFFER DirectSoundDefaultI3DL2Buffer = { 0, 0, 0, 0, 0.0f, { 0, 0.0f }, { 0, 0.25f } };

// Address: 0x001B9D30
DSGLOBAL DS3DLISTENER DirectSoundDefault3DListener =
{
    sizeof(DS3DLISTENER),
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f },
    { 0.0f, 1.0f, 0.0f },
    1.0f,
    1.0f,
    1.0f
};

// Address: 0x001B9D00
DSGLOBAL DSI3DL2LISTENER DirectSoundI3DL2ListenerPreset_Default = { -1000, -100, 0.0f, 1.49f, 0.83f, -2602, 0.007f, 200, 0.011f, 100.0f, 100.0f, 5000.0f };

// Address: 0x001B9CF0
DSGLOBAL GUID KSDATAFORMAT_SUBTYPE_PCM = { 1, 0, 0x10, { 0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71 } };
// Address: 0x001B9CE0
DSGLOBAL GUID KSDATAFORMAT_SUBTYPE_XBOX_ADPCM = { 0x69, 0, 0x10, { 0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71 } };
