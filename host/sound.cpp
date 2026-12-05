// DirectSound as the Xbox has it, on a software mixer that feeds waveOut. A buffer's play cursor is where the mixer
// is, which the streaming code (CRI's ADX) writes behind.
#include <windows.h>
#include <mmsystem.h>
#include <process.h>
#include <math.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include "host.h"

namespace {

constexpr int RATE = 48000, FRAMES = 480, BLOCKS = 4;
constexpr WORD XBOX_ADPCM = 0x0069;

// DSBUFFERDESC as the game has it: its units are packed by 4 (flags_game), so on x64 the format pointer follows the
// three words directly, where the default packing would put it four bytes further on (and the format was not read:
// every buffer was mono at 48 kHz, and ADX's music and voices played at a quarter of their speed)
#pragma pack(push, 4)
struct BufferDesc {
	DWORD size, flags, bytes;
	const WAVEFORMATEX * format;
	const void * mixBins;
	DWORD inputMixBin;
};
#pragma pack(pop)

struct Buffer {
	LONG refs = 1;
	BYTE * data = nullptr;
	DWORD bytes = 0;
	std::vector<BYTE> owned;
	WORD tag = 1, channels = 1, bits = 16;
	DWORD rate = RATE, frequency = 0;
	DWORD loopStart = 0, loopLength = 0;
	double position = 0;       // in frames
	bool playing = false, looping = false;
	float volume = 1, headroom = 1;
	// the ADPCM block decoded last
	long block = -1;
	SHORT decoded[64 * 2];
};

CRITICAL_SECTION s_lock;
std::vector<Buffer *> s_buffers;
bool s_started;

struct Locked {
	Locked() { EnterCriticalSection(&s_lock); }
	~Locked() { LeaveCriticalSection(&s_lock); }
};

DWORD Frames(const Buffer & b, DWORD bytes) {
	if (b.tag == XBOX_ADPCM) return bytes / (36 * b.channels) * 64;
	return bytes / (b.channels * b.bits / 8);
}

DWORD ByteAt(const Buffer & b, double frame) {
	if (b.tag == XBOX_ADPCM) return (DWORD)(frame / 64) * 36 * b.channels;
	return (DWORD)frame * (b.channels * b.bits / 8);
}

// Xbox ADPCM: blocks of 36 bytes a channel, a predictor and a step index, then 4 bytes of each channel in turn.
void DecodeBlock(Buffer & b, long block) {
	static const int steps[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66,
		73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658,
		724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
		4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385,
		24623, 27086, 29794, 32767 };
	static const int moves[16] = { -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8 };
	const BYTE * source = b.data + (size_t)block * 36 * b.channels;
	int channels = b.channels > 2 ? 2 : b.channels;
	for (int c = 0; c < channels; c++) {
		const BYTE * header = source + 4 * c;
		int predictor = (SHORT)(header[0] | header[1] << 8);
		int index = std::min<int>(header[2], 88);
		for (int i = 0; i < 64; i++) {
			const BYTE * word = source + 4 * b.channels + (i / 8) * 4 * b.channels + 4 * c;
			int nibble = (word[(i % 8) / 2] >> ((i & 1) * 4)) & 15;
			int step = steps[index];
			int delta = step >> 3;
			if (nibble & 4) delta += step;
			if (nibble & 2) delta += step >> 1;
			if (nibble & 1) delta += step >> 2;
			predictor = std::clamp(predictor + ((nibble & 8) ? -delta : delta), -32768, 32767);
			index = std::clamp(index + moves[nibble], 0, 88);
			b.decoded[i * 2 + c] = (SHORT)predictor;
		}
		if (channels == 1)
			for (int i = 0; i < 64; i++) b.decoded[i * 2 + 1] = b.decoded[i * 2];
	}
	b.block = block;
}

void Sample(Buffer & b, DWORD frame, float & left, float & right) {
	if (b.tag == XBOX_ADPCM) {
		long block = frame / 64;
		if (block != b.block) DecodeBlock(b, block);
		left = b.decoded[(frame % 64) * 2] / 32768.0f;
		right = b.decoded[(frame % 64) * 2 + 1] / 32768.0f;
	} else if (b.bits == 16) {
		const SHORT * s = (const SHORT *)b.data + (size_t)frame * b.channels;
		left = s[0] / 32768.0f;
		right = b.channels > 1 ? s[1] / 32768.0f : left;
	} else {
		const BYTE * s = b.data + (size_t)frame * b.channels;
		left = (s[0] - 128) / 128.0f;
		right = b.channels > 1 ? (s[1] - 128) / 128.0f : left;
	}
}

void Mix(SHORT * out) {
	float mix[FRAMES * 2] = {};
	{
		Locked lock;
		for (Buffer * b : s_buffers) {
			if (!b->playing || !b->data) continue;
			DWORD total = Frames(*b, b->bytes);
			if (!total) continue;
			DWORD loopStart = 0, loopEnd = total;
			if (b->looping && b->loopLength) {
				loopStart = Frames(*b, b->loopStart);
				loopEnd = std::min(total, loopStart + Frames(*b, b->loopLength));
			}
			double step = (double)(b->frequency ? b->frequency : b->rate) / RATE;
			float gain = b->volume * 0.7f;
			b->block = -1;
			for (int i = 0; i < FRAMES; i++) {
				DWORD end = b->looping ? loopEnd : total;
				if (b->position >= end) {
					if (!b->looping || end <= loopStart) {
						b->playing = false;
						b->position = 0;
						break;
					}
					b->position = loopStart + fmod(b->position - loopStart, (double)(end - loopStart));
				}
				float l, r;
				Sample(*b, (DWORD)b->position, l, r);
				mix[i * 2] += l * gain;
				mix[i * 2 + 1] += r * gain;
				b->position += step;
			}
		}
	}
	for (int i = 0; i < FRAMES * 2; i++) out[i] = (SHORT)(std::clamp(mix[i], -1.0f, 1.0f) * 32767);
}

unsigned __stdcall MixerThread(void *) {
	HANDLE done = CreateEventA(nullptr, FALSE, FALSE, nullptr);
	WAVEFORMATEX format = { WAVE_FORMAT_PCM, 2, RATE, RATE * 4, 4, 16, 0 };
	HWAVEOUT device = nullptr;
	// JSRF_MUTE=1 (tools/test.py): no device, as without one; the mixer still runs at its pace
	bool muted = getenv("JSRF_MUTE") && atoi(getenv("JSRF_MUTE"));
	bool silent = muted || waveOutOpen(&device, WAVE_MAPPER, &format, (DWORD_PTR)done, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR;
	static SHORT samples[BLOCKS][FRAMES * 2];
	WAVEHDR headers[BLOCKS] = {};
	if (!silent)
		for (int i = 0; i < BLOCKS; i++) {
			headers[i].lpData = (LPSTR)samples[i];
			headers[i].dwBufferLength = sizeof samples[i];
			waveOutPrepareHeader(device, &headers[i], sizeof(WAVEHDR));
			headers[i].dwFlags |= WHDR_DONE;
		}
	for (;;) {
		if (silent) {
			// without a device the cursors still have to move
			Sleep(10);
			Mix(samples[0]);
			continue;
		}
		for (int i = 0; i < BLOCKS; i++)
			if (headers[i].dwFlags & WHDR_DONE) {
				headers[i].dwFlags &= ~WHDR_DONE;
				Mix(samples[i]);
				waveOutWrite(device, &headers[i], sizeof(WAVEHDR));
			}
		WaitForSingleObject(done, 20);
	}
}

void Start() {
	if (s_started) return;
	s_started = true;
	InitializeCriticalSection(&s_lock);
	HANDLE thread = (HANDLE)_beginthreadex(nullptr, 0, MixerThread, nullptr, 0, nullptr);
	SetThreadPriority(thread, THREAD_PRIORITY_TIME_CRITICAL);
}

float Gain(LONG millibels) { return millibels <= -10000 ? 0.0f : powf(10.0f, millibels / 2000.0f); }

}  // namespace

static int s_directSound;

extern "C" {

HRESULT __stdcall DirectSoundCreate(const void *, void ** out, void *) {
	Start();
	*out = &s_directSound;
	return S_OK;
}

void __stdcall DirectSoundDoWork() {}
void __stdcall DirectSoundUseFullHRTF() {}

ULONG __stdcall IDirectSound_AddRef(void *) { return 2; }
ULONG __stdcall IDirectSound_Release(void *) { return 1; }

HRESULT __stdcall IDirectSound_CreateSoundBuffer(void *, const BufferDesc * desc, Buffer ** out, void *) {
	Buffer * b = new Buffer;
	if (desc->format) {
		b->tag = desc->format->wFormatTag;
		b->channels = desc->format->nChannels ? desc->format->nChannels : 1;
		b->rate = desc->format->nSamplesPerSec;
		b->bits = desc->format->wBitsPerSample;
		// each kind of buffer once, in the log
		static std::vector<DWORD> seen;
		DWORD kind = (DWORD)b->tag << 24 ^ (DWORD)b->channels << 20 ^ (DWORD)b->bits << 14 ^ b->rate;
		if (std::find(seen.begin(), seen.end(), kind) == seen.end()) {
			seen.push_back(kind);
			HostLog("sound buffer: format %u, %u channels, %u Hz, %u bits", b->tag, b->channels, b->rate, b->bits);
		}
	}
	if (desc->bytes) {
		b->owned.assign(desc->bytes, 0);
		b->data = b->owned.data();
		b->bytes = desc->bytes;
	}
	Locked lock;
	s_buffers.push_back(b);
	*out = b;
	return S_OK;
}

ULONG __stdcall IDirectSoundBuffer_AddRef(Buffer * b) { return InterlockedIncrement(&b->refs); }

ULONG __stdcall IDirectSoundBuffer_Release(Buffer * b) {
	LONG refs = InterlockedDecrement(&b->refs);
	if (!refs) {
		Locked lock;
		s_buffers.erase(std::remove(s_buffers.begin(), s_buffers.end(), b), s_buffers.end());
		delete b;
	}
	return refs;
}

HRESULT __stdcall IDirectSoundBuffer_SetBufferData(Buffer * b, void * data, DWORD bytes) {
	Locked lock;
	b->data = (BYTE *)data;
	b->bytes = data ? bytes : 0;
	b->position = 0;
	b->loopStart = b->loopLength = 0;
	if (!data) b->playing = false;
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_Lock(Buffer * b, DWORD offset, DWORD bytes, void ** first, DWORD * firstBytes,
                                          void ** second, DWORD * secondBytes, DWORD flags) {
	if (!b->data || !b->bytes) return E_FAIL;
	if (flags & 2) {
		offset = 0;
		bytes = b->bytes;
	}
	offset %= b->bytes;
	bytes = std::min(bytes, b->bytes);
	DWORD head = std::min(bytes, b->bytes - offset);
	*first = b->data + offset;
	*firstBytes = head;
	if (second) *second = bytes > head ? b->data : nullptr;
	if (secondBytes) *secondBytes = bytes - head;
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_Unlock(Buffer *, void *, DWORD, void *, DWORD) { return S_OK; }

HRESULT __stdcall IDirectSoundBuffer_Play(Buffer * b, DWORD, DWORD, DWORD flags) {
	Locked lock;
	if (flags & 2) b->position = 0;
	b->looping = (flags & 1) != 0;
	b->playing = true;
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_Stop(Buffer * b) {
	b->playing = false;
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_GetStatus(Buffer * b, DWORD * status) {
	*status = b->playing ? (b->looping ? 5 : 1) : 0;
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_GetCurrentPosition(Buffer * b, DWORD * play, DWORD * write) {
	Locked lock;
	DWORD at = b->bytes ? ByteAt(*b, b->position) % b->bytes : 0;
	if (play) *play = at;
	// what the mixer has taken but waveOut has not played lies between the cursors
	DWORD ahead = b->playing ? ByteAt(*b, (double)(b->frequency ? b->frequency : b->rate) * FRAMES / RATE) : 0;
	if (write) *write = b->bytes ? (at + ahead) % b->bytes : 0;
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_SetCurrentPosition(Buffer * b, DWORD bytes) {
	Locked lock;
	b->position = Frames(*b, bytes);
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_SetLoopRegion(Buffer * b, DWORD start, DWORD length) {
	b->loopStart = start;
	b->loopLength = length;
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_SetFrequency(Buffer * b, DWORD frequency) {
	b->frequency = frequency;
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_SetVolume(Buffer * b, LONG volume) {
	b->volume = Gain(volume);
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_SetHeadroom(Buffer *, DWORD) { return S_OK; }

#define DONE(name, ...) HRESULT __stdcall name(__VA_ARGS__) { return S_OK; }
DONE(IDirectSoundBuffer_SetAllParameters, void *, const void *, DWORD)
DONE(IDirectSoundBuffer_SetConeAngles, void *, DWORD, DWORD, DWORD)
DONE(IDirectSoundBuffer_SetConeOrientation, void *, float, float, float, DWORD)
DONE(IDirectSoundBuffer_SetConeOutsideVolume, void *, LONG, DWORD)
DONE(IDirectSoundBuffer_SetDistanceFactor, void *, float, DWORD)
DONE(IDirectSoundBuffer_SetDopplerFactor, void *, float, DWORD)
DONE(IDirectSoundBuffer_SetEG, void *, const void *)
DONE(IDirectSoundBuffer_SetFilter, void *, const void *)
DONE(IDirectSoundBuffer_SetI3DL2Source, void *, const void *, DWORD)
DONE(IDirectSoundBuffer_SetLFO, void *, const void *)
DONE(IDirectSoundBuffer_SetMaxDistance, void *, float, DWORD)
DONE(IDirectSoundBuffer_SetMinDistance, void *, float, DWORD)
DONE(IDirectSoundBuffer_SetMixBins, void *, const void *)
DONE(IDirectSoundBuffer_SetMode, void *, DWORD, DWORD)
DONE(IDirectSoundBuffer_SetPosition, void *, float, float, float, DWORD)
DONE(IDirectSoundBuffer_SetRolloffFactor, void *, float, DWORD)
DONE(IDirectSoundBuffer_SetVelocity, void *, float, float, float, DWORD)
DONE(IDirectSound_CommitDeferredSettings, void *)
DONE(IDirectSound_Compact, void *)
DONE(IDirectSound_SetAllParameters, void *, const void *, DWORD)
DONE(IDirectSound_SetCooperativeLevel, void *, void *, DWORD)
DONE(IDirectSound_SetDistanceFactor, void *, float, DWORD)
DONE(IDirectSound_SetDopplerFactor, void *, float, DWORD)
DONE(IDirectSound_SetEffectData, void *, DWORD, DWORD, const void *, DWORD, DWORD)
DONE(IDirectSound_SetI3DL2Listener, void *, const void *, DWORD)
DONE(IDirectSound_SetOrientation, void *, float, float, float, float, float, float, DWORD)
DONE(IDirectSound_SetPosition, void *, float, float, float, DWORD)
DONE(IDirectSound_SetRolloffFactor, void *, float, DWORD)
DONE(IDirectSound_SetVelocity, void *, float, float, float, DWORD)

HRESULT __stdcall IDirectSound_GetEffectData(void *, DWORD, DWORD, void * data, DWORD bytes) {
	memset(data, 0, bytes);
	return S_OK;
}

// The effects image is a program for the console's sound processor: its description is handed back empty.
HRESULT __stdcall IDirectSound_DownloadEffectsImage(void *, const void *, DWORD, const void *, void ** description) {
	static BYTE empty[4096];
	if (description) *description = empty;
	return S_OK;
}

HRESULT __stdcall IDirectSound_GetCaps(void *, DWORD * caps) {
	caps[0] = 192;
	caps[1] = 64;
	caps[2] = 2047;
	caps[3] = 0;
	return S_OK;
}

HRESULT __stdcall IDirectSound_GetSpeakerConfig(void *, DWORD * config) {
	*config = 0;
	return S_OK;
}

}
