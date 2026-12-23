// <mmsystem.h> for every platform: the 18-byte wave format the game passes to DirectSound
#pragma once
#include <windows.h>

#pragma pack(push, 1)
typedef struct tWAVEFORMATEX {
	WORD wFormatTag, nChannels;
	DWORD nSamplesPerSec, nAvgBytesPerSec;
	WORD nBlockAlign, wBitsPerSample, cbSize;
} WAVEFORMATEX;
#pragma pack(pop)
#define WAVE_FORMAT_PCM 1
