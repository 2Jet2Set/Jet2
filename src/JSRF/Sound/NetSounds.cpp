/* Sounds of the other players (Player/NetGhost.cpp). The sound banks have one voice per sound, used by the local
player, so these play the same waves in separate voices. A player's state has their loops, a count of their other
sounds and the last four of them (host/netwire.h). A lost state loses none. */

#include <math.h>
#include <string.h>
#include "TrtSoundXbox.hpp"
#include "../../MUSASHI/CSoundBuffer.hpp"
#include "../../MUSASHI/SoundSystemFactory.hpp"

// Voices of the other players: bank 60 + character, always the disc's file, so our own voice mod is only for us
extern UINT g_PlayerSoundFileMap[24];
extern "C" int HostDiscFileModded(const char * name);   // host/files.cpp
UINT OtherVoice(UINT character) { return 60 + character; }
int VoiceOfOther(UINT id) { return id >= 60 && id < 84 ? g_PlayerSoundFileMap[id - 60] : id; }   // that character's own bank
SoundBankRecord * BankRecords(UINT id) {
	id = VoiceOfOther(id);
	return id < 57 ? g_bankRecordTables[id] : g_highBankRecords;
}
extern "C" int HostVoiceModded(int character) { return HostDiscFileModded(makeSoundEffectFilepath(g_PlayerSoundFileMap[character])); }

enum { GHOSTS = 28, VOICES = 32, ONCE_MOST = 4, NEWEST = 4 };
enum { LOOP_MOVE, LOOP_BOOST, LOOP_ANIMATION, LOOP_TIRED, LOOP_AIR, LOOPS };

struct NetVoice {
	LPDIRECTSOUNDBUFFER buffer;   // NULL: free
	int       ghost;
	int       loop;       // loop index, -1 for a sound that plays once
	UINT      bank, cue;
	UINT      started;    // higher is later
	float     range;
	D3DVECTOR position;
};
static NetVoice s_voices[VOICES];
static UINT     s_started;
static BOOL     s_paused;
static struct { BOOL known; BYTE loops, count; } s_heard[GHOSTS];

#ifdef JET2_TESTS
#include "sounds.inc"
#else
static void TestHeard(int, UINT, UINT, float) {}
#endif

static void Free(NetVoice & v) {
	if (v.buffer == NULL) return;
	v.buffer->Stop();
	v.buffer->Release();
	v.buffer = NULL;
}

// Picks a voice: the one already playing this sound, else a free one, else the farthest if it is farther than this.
// The number of voices per player is limited.
static NetVoice * Take(int ghost, int loop, UINT bank, UINT cue, D3DVECTOR * listener, float distance) {
	NetVoice * oldest = NULL, * farthest = NULL, * empty = NULL;
	float most = distance;
	int count = 0;
	for (NetVoice & v : s_voices) {
		if (v.buffer == NULL) { empty = &v; continue; }
		if (loop < 0 && v.ghost == ghost && v.loop < 0) {
			if (v.bank == bank && v.cue == cue) { Free(v); return &v; }
			count++;
			if (oldest == NULL || v.started < oldest->started) oldest = &v;
		}
		float d = vDistSquared(listener, &v.position);
		if (d > most) most = d, farthest = &v;
	}
	NetVoice * v = count >= ONCE_MOST ? oldest : empty != NULL ? empty : farthest;
	if (v != NULL) Free(*v);
	return v;
}

// Wave data of the bank's own voice, valid until the bank is freed (NetSoundsRelease)
static BOOL Wave(UINT bank, UINT cue, WAVEFORMATEX ** format, BYTE ** data, DWORD * bytes) {
	CSoundManager * sounds = NULL;
	SoundObject * sound = NULL;
	BOOL found = FALSE;
	if (g_soundCOM_MAYBE->GetManager(bank, &sounds) < 0) return FALSE;
	if (sounds->GetSound(cue + 1, &sound) >= 0 && sound != NULL) {
		CSoundBuffer * own = (CSoundBuffer *)sound;
		void * first = NULL;
		DWORD size = 0;
		if (own->directSoundBuffer != NULL && own->GetFormat(format) >= 0 && own->directSoundBuffer->Lock(0, 0, &first, &size, NULL, NULL, 2) >= 0) {
			*data = (BYTE *)first + own->startPosition;
			*bytes = own->endPosition - own->startPosition;
			found = own->startPosition < own->endPosition && own->endPosition <= size;
		}
		sound->Release();
	}
	sounds->Release();
	return found;
}

static void Start(int ghost, int loop, UINT bank, UINT cue, D3DVECTOR * position) {
	CTrtSoundXbox * manager = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	int i = manager != NULL ? manager->FindWavInfo(bank) : -1;
	if (i < 0 || cue >= manager->wavInfoArrs[i]->count) return;
	WavInfo * wav = manager->wavInfoArrs[i];
	const SoundBankRecord & record = wav->entries[cue];
	float range = record.range * 10.0f, distance = vDistSquared(&manager->listener, position);
	if (range <= 0.0f || distance > range * range) return;   // sounds without a range are only heard by their own player
	WAVEFORMATEX * format;
	BYTE * data;
	DWORD bytes;
	if (!Wave(bank, cue, &format, &data, &bytes)) return;
	NetVoice * v = Take(ghost, loop, bank, cue, &manager->listener, distance);
	if (v == NULL) return;

	DSBUFFERDESC desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = 0x40110;   // same as DescribeBank
	desc.lpwfxFormat = format;
	if (IDirectSound_CreateSoundBuffer(NULL, &desc, &v->buffer, NULL) < 0) { v->buffer = NULL; return; }
	v->ghost = ghost;
	v->loop = loop;
	v->bank = bank;
	v->cue = cue;
	v->started = ++s_started;
	v->range = range;
	v->position = *position;
	float quiet = 1.0f - manager->volume;
	v->buffer->SetBufferData(data, bytes);
	v->buffer->SetVolume(quiet == 1.0f ? -10000 : (int)(quiet * quiet * -2500.0f));   // same as StartSoundCopy
	v->buffer->SetMinDistance(record.minDistance, 0);
	v->buffer->SetMaxDistance(record.range, 0);
	IDirectSoundBuffer_SetPosition(v->buffer, position->x, position->y, position->z, 0);
	v->buffer->Play(0, 0, record.playMode_MAYBE == 0 ? 1 : 0);
	TestHeard(ghost, bank, cue, sqrtf(distance));
}

// Updates a player's sounds each tick. bank has the skates' sounds, voiceBank their voice.
void NetSoundsTick(int ghost, D3DVECTOR * position, UINT bank, UINT voiceBank, BYTE loops, BYTE count, const BYTE * newest) {
	BOOL known = s_heard[ghost].known;
	BYTE was = known ? s_heard[ghost].loops : 0, made = known ? (BYTE)(count - s_heard[ghost].count) : 0;
	s_heard[ghost] = { TRUE, s_paused ? (BYTE)0 : loops, count };
	if (s_paused) return;

	CTrtSoundXbox * manager = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	BOOL playing[LOOPS] = {};
	for (NetVoice & v : s_voices) {
		if (v.buffer == NULL || v.ghost != ghost) continue;
		DWORD status = 0;
		v.buffer->GetStatus(&status);
		if (!(status & 1) || manager == NULL || vDistSquared(&manager->listener, position) > v.range * v.range) { Free(v); continue; }
		v.position = *position;
		IDirectSoundBuffer_SetPosition(v.buffer, position->x, position->y, position->z, 0);
		if (v.loop >= 0) playing[v.loop] = TRUE;
	}

	for (int n = made < NEWEST ? made : made < 128 ? NEWEST : 0; n > 0; n--) {
		BYTE sound = newest[NEWEST - n];
		Start(ghost, -1, sound & 0x80 ? voiceBank : bank, sound & 0x7F, position);
	}

	static const UINT moves[4] = { 0, 3, 4, 0x18 }, cues[LOOPS] = { 0, 6, 4, 15, 0x17 };   // same as CPlayer::PlayMoveLoop and the rest
	for (int k = 0; k < LOOPS; k++) {
		int now = k == LOOP_MOVE ? loops & 3 : loops >> (k + 1) & 1, before = k == LOOP_MOVE ? was & 3 : was >> (k + 1) & 1;
		if (playing[k] && now != before)
			for (NetVoice & v : s_voices)
				if (v.ghost == ghost && v.loop == k) Free(v);
		// the scream of a fall plays once
		if (now && (now != before || (!playing[k] && k != LOOP_AIR)))
			Start(ghost, k, k >= LOOP_TIRED ? voiceBank : bank, k == LOOP_MOVE ? moves[now] : cues[k], position);
	}
}

// The player has left
void NetSoundsEnd(int ghost) {
	if (!s_heard[ghost].known) return;
	s_heard[ghost].known = FALSE;
	for (NetVoice & v : s_voices)
		if (v.ghost == ghost) Free(v);
}

// Called by the sound manager (x64/edits.py) when all sounds stop or pause, or a bank is freed
void NetSoundsStop() {
	for (NetVoice & v : s_voices) Free(v);
}
void NetSoundsPause(BOOL paused) {
	s_paused = paused;
	if (paused) NetSoundsStop();
}
void NetSoundsRelease(UINT bank) {
	for (NetVoice & v : s_voices)
		if (v.bank == bank) Free(v);
}
