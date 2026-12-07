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
constexpr float OUTPUT_GAIN = 0.5f;
constexpr float MIX_CEILING = 0.98f;

struct Vector3 {
	float x = 0, y = 0, z = 0;
};

// The Xbox DirectSound layouts used by CSoundBuffer::ApplyParams.
struct Buffer3DParameters {
	DWORD size;
	Vector3 position, velocity;
	DWORD insideConeAngle, outsideConeAngle;
	Vector3 coneOrientation;
	LONG coneOutsideVolume;
	float minDistance, maxDistance;
	DWORD mode;
	float distanceFactor, rolloffFactor, dopplerFactor;
};

struct Listener3DParameters {
	DWORD size;
	Vector3 position, velocity, orientFront, orientTop;
	float distanceFactor, rolloffFactor, dopplerFactor;
};

static_assert(sizeof(Buffer3DParameters) == 0x4C);
static_assert(sizeof(Listener3DParameters) == 0x40);

struct HrtfFilter {
	BYTE coefficients[31];
	BYTE delay;
};

struct HrtfFilterPair {
	const HrtfFilter * left = nullptr;
	const HrtfFilter * right = nullptr;
	int leftDelay = 0, rightDelay = 0;
};

// The Xbox 4134 HRTF impulse responses and lookup table used by DirectSound.
const HrtfFilter s_hrtfFilters[] = {
#include "../jet2/src/XDK/DSound/hrtffull.flt"
};
const WORD s_hrtfFilterIndex[61][31] = {
#include "../jet2/src/XDK/DSound/hrtffull.idx"
};
static_assert(sizeof(s_hrtfFilters) / sizeof(*s_hrtfFilters) == 2222);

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
	Vector3 position3D;
	float minDistance = 1.0f, maxDistance = 1000000000.0f, rolloffFactor = 1.0f;
	DWORD mode3D = 0;
	bool spatial = false;
	float hrtfHistory[128] = {};
	DWORD hrtfWrite = 0;
	HrtfFilterPair hrtfCurrent, hrtfPrevious;
	int hrtfTransition = 0;
	// the ADPCM block decoded last
	long block = -1;
	SHORT decoded[64 * 2];
};

CRITICAL_SECTION s_lock;
std::vector<Buffer *> s_buffers;
bool s_started;
Vector3 s_listenerPosition;
Vector3 s_listenerFront = { 0.0f, 0.0f, 1.0f };
Vector3 s_listenerTop = { 0.0f, 1.0f, 0.0f };
float s_listenerRolloff = 1.0f;
float s_limiterGain = 1.0f;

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

float Dot(const Vector3 & a, const Vector3 & b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vector3 Cross(const Vector3 & a, const Vector3 & b) {
	return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}

float Length(const Vector3 & v) {
	return sqrtf(Dot(v, v));
}

Vector3 Normalize(Vector3 v) {
	float length = Length(v);
	if (length > 1e-6f) {
		v.x /= length;
		v.y /= length;
		v.z /= length;
	} else {
		v = {};
	}
	return v;
}

// Matches the Xbox HRTF source's distance-to-millibels curve in hrtf.cpp.
float DistanceGain(const Buffer & b, float distance) {
	const float rolloff = s_listenerRolloff * b.rolloffFactor;
	if (distance <= b.minDistance || !(rolloff > 0.0f) || !(b.minDistance > 0.0f)) return 1.0f;
	float attenuation = distance >= b.maxDistance
		? (b.maxDistance / b.minDistance - 1.0f) * rolloff + 1.0f
		: distance / b.minDistance * rolloff;
	return attenuation >= 1.0f ? 1.0f / attenuation : 1.0f;
}

int Truncate(float value) {
	return static_cast<int>(value);
}

HrtfFilterPair GetHrtfFilterPair(float azimuth, float elevation) {
	int roundedElevation = Truncate(elevation >= 0.0f ? elevation + 3.0f : elevation - 3.0f);
	int nElevation = roundedElevation / 6 * 6;
	int absElevation = abs(nElevation);
	float absAzimuth = fabsf(azimuth);
	int nAzimuth;
	if (absElevation == 90) {
		nAzimuth = 0;
	} else if (absElevation > 60) {
		nAzimuth = Truncate(absAzimuth + 6.0f) / 12 * 12;
	} else if (absElevation > 30) {
		nAzimuth = Truncate(absAzimuth + 3.0f) / 6 * 6;
	} else {
		nAzimuth = Truncate(absAzimuth + 1.5f) / 3 * 3;
	}
	nAzimuth = std::clamp(nAzimuth, 0, 180) / 3;
	int elevationIndex = std::clamp((nElevation + 90) / 6, 0, 30);
	WORD index = s_hrtfFilterIndex[nAzimuth][elevationIndex];
	HrtfFilterPair pair;
	if (azimuth >= 0.0f) {
		pair.left = &s_hrtfFilters[index];
		pair.right = &s_hrtfFilters[index + 1];
		pair.leftDelay = pair.left->delay;
	} else {
		pair.right = &s_hrtfFilters[index];
		pair.left = &s_hrtfFilters[index + 1];
		pair.rightDelay = pair.right->delay;
	}
	return pair;
}

HrtfFilterPair HrtfForBuffer(const Buffer & b, float & attenuation) {
	attenuation = 1.0f;
	if (!b.spatial || b.mode3D == 2) return {};
	Vector3 direction = b.position3D;
	if (b.mode3D == 0) {
		direction.x -= s_listenerPosition.x;
		direction.y -= s_listenerPosition.y;
		direction.z -= s_listenerPosition.z;
	}
	float distance = Length(direction);
	attenuation = DistanceGain(b, distance);
	if (b.channels != 1) return {};
	if (distance <= 1e-6f) return GetHrtfFilterPair(0.0f, 0.0f);
	direction = { direction.x / distance, direction.y / distance, direction.z / distance };
	Vector3 leftAxis = Normalize(Cross(s_listenerFront, s_listenerTop));
	float frontDot = Dot(s_listenerFront, direction);
	float sideDot = Dot(leftAxis, direction);
	float topDot = Dot(s_listenerTop, direction);
	float horizontal = sqrtf(frontDot * frontDot + sideDot * sideDot);
	float absTop = fabsf(topDot);
	float elevation = 0.0f;
	if (absTop < horizontal) elevation = absTop / horizontal * 45.0f;
	else if (absTop > 1e-6f) elevation = 90.0f - horizontal / absTop * 45.0f;
	if (topDot < 0.0f) elevation = -elevation;
	float absFront = fabsf(frontDot), absSide = fabsf(sideDot);
	float azimuth = 0.0f;
	if (absFront > absSide) azimuth = absSide / absFront * 45.0f;
	else if (absSide != 0.0f) azimuth = 90.0f - absFront / absSide * 45.0f;
	if (frontDot < 0.0f) azimuth = 180.0f - azimuth;
	if (sideDot < 0.0f) azimuth = -azimuth;
	return GetHrtfFilterPair(azimuth, elevation);
}

float FilterSample(const Buffer & b, const HrtfFilter * filter, int delay) {
	float sample = 0.0f;
	for (int tap = 0; tap < 31; tap++) {
		int coefficient = static_cast<signed char>(filter->coefficients[tap]);
		DWORD at = (b.hrtfWrite - (DWORD)tap - (DWORD)delay) & 127;
		sample += b.hrtfHistory[at] * (coefficient / 128.0f);
	}
	return sample;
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
			float gain = b->volume * OUTPUT_GAIN;
			float distanceGain;
			HrtfFilterPair nextHrtf = HrtfForBuffer(*b, distanceGain);
			gain *= distanceGain;
			if (nextHrtf.left != b->hrtfCurrent.left || nextHrtf.right != b->hrtfCurrent.right ||
			    nextHrtf.leftDelay != b->hrtfCurrent.leftDelay || nextHrtf.rightDelay != b->hrtfCurrent.rightDelay) {
				if (!b->hrtfCurrent.left || !nextHrtf.left) {
					b->hrtfPrevious = nextHrtf;
					b->hrtfCurrent = nextHrtf;
					b->hrtfTransition = 0;
				} else {
					b->hrtfPrevious = b->hrtfCurrent;
					b->hrtfCurrent = nextHrtf;
					b->hrtfTransition = FRAMES;
				}
			}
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
				if (b->hrtfCurrent.left && b->channels == 1) {
					b->hrtfHistory[b->hrtfWrite] = l;
					float filteredLeft = FilterSample(*b, b->hrtfCurrent.left, b->hrtfCurrent.leftDelay);
					float filteredRight = FilterSample(*b, b->hrtfCurrent.right, b->hrtfCurrent.rightDelay);
					if (b->hrtfTransition > 0 && b->hrtfPrevious.left) {
						float blend = 1.0f - (float)b->hrtfTransition / FRAMES;
						float oldLeft = FilterSample(*b, b->hrtfPrevious.left, b->hrtfPrevious.leftDelay);
						float oldRight = FilterSample(*b, b->hrtfPrevious.right, b->hrtfPrevious.rightDelay);
						filteredLeft = oldLeft + (filteredLeft - oldLeft) * blend;
						filteredRight = oldRight + (filteredRight - oldRight) * blend;
						b->hrtfTransition--;
					}
					l = filteredLeft;
					r = filteredRight;
					b->hrtfWrite = (b->hrtfWrite + 1) & 127;
				}
				mix[i * 2] += l * gain;
				mix[i * 2 + 1] += r * gain;
				b->position += step;
			}
		}
	}
	float peak = 0.0f;
	for (float sample : mix) peak = std::max(peak, fabsf(sample));
	float target = peak > MIX_CEILING ? MIX_CEILING / peak : 1.0f;
	if (target < s_limiterGain) {
		s_limiterGain = target;
	} else {
		s_limiterGain += (target - s_limiterGain) * 0.12f;
	}
	for (int i = 0; i < FRAMES * 2; i++)
		out[i] = (SHORT)(std::clamp(mix[i] * s_limiterGain, -1.0f, 1.0f) * 32767);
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

HRESULT __stdcall IDirectSoundBuffer_SetAllParameters(Buffer * b, const Buffer3DParameters * p, DWORD) {
	if (!p || p->size != sizeof(Buffer3DParameters)) return E_INVALIDARG;
	Locked lock;
	b->position3D = p->position;
	b->minDistance = p->minDistance;
	b->maxDistance = p->maxDistance;
	b->rolloffFactor = p->rolloffFactor;
	b->mode3D = p->mode;
	b->spatial = true;
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_SetMinDistance(Buffer * b, float distance, DWORD) {
	Locked lock;
	b->minDistance = distance;
	b->spatial = true;
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_SetMaxDistance(Buffer * b, float distance, DWORD) {
	Locked lock;
	b->maxDistance = distance;
	b->spatial = true;
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_SetRolloffFactor(Buffer * b, float factor, DWORD) {
	Locked lock;
	b->rolloffFactor = factor;
	b->spatial = true;
	return S_OK;
}

HRESULT __stdcall IDirectSoundBuffer_SetPosition(Buffer * b, float x, float y, float z, DWORD) {
	Locked lock;
	b->position3D = { x, y, z };
	b->spatial = true;
	return S_OK;
}

HRESULT __stdcall IDirectSound_SetAllParameters(void *, const Listener3DParameters * p, DWORD) {
	if (!p || p->size != sizeof(Listener3DParameters)) return E_INVALIDARG;
	Locked lock;
	s_listenerPosition = p->position;
	s_listenerFront = p->orientFront;
	s_listenerTop = p->orientTop;
	s_listenerRolloff = p->rolloffFactor;
	return S_OK;
}

HRESULT __stdcall IDirectSound_SetPosition(void *, float x, float y, float z, DWORD) {
	Locked lock;
	s_listenerPosition = { x, y, z };
	return S_OK;
}

HRESULT __stdcall IDirectSound_SetOrientation(void *, float fx, float fy, float fz, float tx, float ty, float tz, DWORD) {
	Locked lock;
	s_listenerFront = { fx, fy, fz };
	s_listenerTop = { tx, ty, tz };
	return S_OK;
}

HRESULT __stdcall IDirectSound_SetRolloffFactor(void *, float factor, DWORD) {
	Locked lock;
	s_listenerRolloff = factor;
	return S_OK;
}

#define DONE(name, ...) HRESULT __stdcall name(__VA_ARGS__) { return S_OK; }
DONE(IDirectSoundBuffer_SetConeAngles, void *, DWORD, DWORD, DWORD)
DONE(IDirectSoundBuffer_SetConeOrientation, void *, float, float, float, DWORD)
DONE(IDirectSoundBuffer_SetConeOutsideVolume, void *, LONG, DWORD)
DONE(IDirectSoundBuffer_SetDistanceFactor, void *, float, DWORD)
DONE(IDirectSoundBuffer_SetDopplerFactor, void *, float, DWORD)
DONE(IDirectSoundBuffer_SetEG, void *, const void *)
DONE(IDirectSoundBuffer_SetFilter, void *, const void *)
DONE(IDirectSoundBuffer_SetI3DL2Source, void *, const void *, DWORD)
DONE(IDirectSoundBuffer_SetLFO, void *, const void *)
DONE(IDirectSoundBuffer_SetMixBins, void *, const void *)
DONE(IDirectSoundBuffer_SetMode, void *, DWORD, DWORD)
DONE(IDirectSoundBuffer_SetVelocity, void *, float, float, float, DWORD)
DONE(IDirectSound_CommitDeferredSettings, void *)
DONE(IDirectSound_Compact, void *)
DONE(IDirectSound_SetCooperativeLevel, void *, void *, DWORD)
DONE(IDirectSound_SetDistanceFactor, void *, float, DWORD)
DONE(IDirectSound_SetDopplerFactor, void *, float, DWORD)
DONE(IDirectSound_SetEffectData, void *, DWORD, DWORD, const void *, DWORD, DWORD)
DONE(IDirectSound_SetI3DL2Listener, void *, const void *, DWORD)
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
