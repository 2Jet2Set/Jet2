// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound wave format conversion,
   checked against the 4134 XBE. Only the conversion to the internal format
   is recovered so far. */
#include "segments.h"
#include "dsapi.h"

#define WAVE_FORMAT_PCM 1
#define WAVE_FORMAT_XBOX_ADPCM 0x69
#define WAVE_FORMAT_EXTENSIBLE 0xFFFE
extern "C" int __cdecl memcmp(const void *, const void *, unsigned int);
#pragma intrinsic(memcmp)

struct GUID_
{
    unsigned long Data1;
    unsigned short Data2;
    unsigned short Data3;
    unsigned char Data4[8];
};
#define IsEqualGUID(a, b) (!memcmp(&(a), &(b), sizeof(GUID_)))

typedef const tWAVEFORMATEX *LPCWAVEFORMATEX_;
typedef const tWAVEFORMATEX *LPCXBOXADPCMWAVEFORMAT_;

struct WAVEFORMATEXTENSIBLE_
{
    tWAVEFORMATEX Format;
    union
    {
        WORD wValidBitsPerSample;
        WORD wSamplesPerBlock;
        WORD wReserved;
    } Samples;
    DWORD dwChannelMask;
    GUID_ SubFormat;
};
typedef const WAVEFORMATEXTENSIBLE_ *LPCWAVEFORMATEXTENSIBLE_;

typedef DSWAVEFORMAT *LPDSWAVEFORMAT;

extern "C" const GUID_ KSDATAFORMAT_SUBTYPE_PCM;
extern "C" const GUID_ KSDATAFORMAT_SUBTYPE_XBOX_ADPCM;

namespace DirectSound
{
    namespace WaveFormat
    {
        void PcmToInternalFormat(LPDSWAVEFORMAT pDest, LPCWAVEFORMATEX_ pSource);
        void AdpcmToInternalFormat(LPDSWAVEFORMAT pDest, LPCXBOXADPCMWAVEFORMAT_ pSource);
        DWORD ExtensibleToInternalFormat(LPDSWAVEFORMAT pDest, LPCWAVEFORMATEXTENSIBLE_ pSource);
        DWORD CreateInternalFormat(LPDSWAVEFORMAT pDest, LPCWAVEFORMATEX_ pSource);
    }
}

using namespace DirectSound;

// ADPCM block shapes between mcpvoice's tables and heap's threshold: samples per block,
// bits per sample, bytes per block and a word nothing in the link reads.
struct AdpcmBlockShape
{
    DWORD dwSamplesPerBlock;
    DWORD dwBitsPerSample;
    WORD wBytesPerBlock;
    WORD wFlags_MAYBE;
};

// Layout: stand-in (nothing refers to these, and no form that drops its references leaves them behind)
// Address: 0x001B9F18
extern const AdpcmBlockShape g_adpcmBlockShapeFlagged_MAYBE = { 64, 4, 36, 4 };
// Layout: stand-in (as above)
// Address: 0x001B9F24
extern const AdpcmBlockShape g_adpcmBlockShape_MAYBE = { 64, 4, 36, 0 };

// Address: 0x001A4B2B
// Status: matching
void WaveFormat::PcmToInternalFormat(LPDSWAVEFORMAT pDest, LPCWAVEFORMATEX_ pSource)
{
    pDest->wFormatTag = WAVE_FORMAT_PCM;
    pDest->nChannels = (BYTE)pSource->nChannels;
    pDest->wBitsPerSample = (BYTE)pSource->wBitsPerSample;
    pDest->nSamplesPerSec = pSource->nSamplesPerSec;
    pDest->nBlockAlign = (BYTE)pSource->nBlockAlign;
}

// Address: 0x001A4B54
// Status: matching
void WaveFormat::AdpcmToInternalFormat(LPDSWAVEFORMAT pDest, LPCXBOXADPCMWAVEFORMAT_ pSource)
{
    static const BYTE wBitsPerSample = 4;

    pDest->wFormatTag = WAVE_FORMAT_XBOX_ADPCM;
    pDest->nChannels = (BYTE)pSource->nChannels;
    pDest->wBitsPerSample = (BYTE)wBitsPerSample;
    pDest->nSamplesPerSec = pSource->nSamplesPerSec;
    pDest->nBlockAlign = (BYTE)pSource->nBlockAlign;
}

// Address: 0x001A4B7B
// Status: matching
DWORD WaveFormat::ExtensibleToInternalFormat(LPDSWAVEFORMAT pDest, LPCWAVEFORMATEXTENSIBLE_ pSource)
{
    if(IsEqualGUID(pSource->SubFormat, KSDATAFORMAT_SUBTYPE_PCM))
    {
        PcmToInternalFormat(pDest, &pSource->Format);
    }
    else if(IsEqualGUID(pSource->SubFormat, KSDATAFORMAT_SUBTYPE_XBOX_ADPCM))
    {
        AdpcmToInternalFormat(pDest, (LPCXBOXADPCMWAVEFORMAT_)&pSource->Format);
    }

    return pSource->dwChannelMask;
}

// Address: 0x001A4BC4
// Status: matching
DWORD WaveFormat::CreateInternalFormat(LPDSWAVEFORMAT pDest, LPCWAVEFORMATEX_ pSource)
{
    DWORD dwChannelMask = 0;

    switch(pSource->wFormatTag)
    {
        case WAVE_FORMAT_PCM:
            PcmToInternalFormat(pDest, pSource);
            break;

        case WAVE_FORMAT_XBOX_ADPCM:
            AdpcmToInternalFormat(pDest, (LPCXBOXADPCMWAVEFORMAT_)pSource);
            break;

        case WAVE_FORMAT_EXTENSIBLE:
            dwChannelMask = ExtensibleToInternalFormat(pDest, (LPCWAVEFORMATEXTENSIBLE_)pSource);
            break;

        default:
            break;
    }

    return dwChannelMask;
}
