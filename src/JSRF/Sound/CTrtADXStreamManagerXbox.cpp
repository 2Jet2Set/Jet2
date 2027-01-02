/* CRI ADX streams for music, voice lines and sound effects */

#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include <intrin.h>
#include "../Menu/CharacterPortraits.hpp"
#include "MusicAndVoiceLines.hpp"
#include "../Core/FRNG.hpp"
#include "../Files/Language.hpp"
#include "../Files/SaveData.hpp"

// In a network session every machine must see the same stream states, because game steps wait on them (a race's count
// starts once its voice has). The state is computed in ticks from the request: a stream starts after a fifth of a
// second and plays for the length of its file.
extern "C" int HostStreamModelled(void);   // host/net.cpp: a network session
extern "C" int HostStreamFrames(const char * name);   // host/files.cpp
extern float g_tickStep;                   // Core/TickRate.cpp: fraction of a 60 Hz frame per tick
static struct StreamModel { float age; int frames; unsigned char on, paused, loop; } s_model[4];
static StreamModel * ModelOf(ADXT h) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	for (int i = 0; mgr != NULL && i < 4; i++)
		if (mgr->handles[i] == h) return &s_model[i];
	return NULL;
}
static void StreamModelTick() {
	for (int i = 0; i < 4; i++)
		if (s_model[i].on && !s_model[i].paused) s_model[i].age += g_tickStep;
}
static void StreamStop(ADXT h) {
	StreamModel * m = ModelOf(h);
	if (m != NULL) m->on = 0;
	ADXT_Stop(h);
}
static void StreamStartFname(ADXT h, char * name) {
	StreamModel * m = ModelOf(h);
	if (m != NULL) {
		m->on = 1, m->age = 0.0f;
		m->frames = HostStreamModelled() ? HostStreamFrames(name) : 0;
		if (m->frames == 0) m->frames = 180;
	}
	ADXT_StartFname(h, name);
}
static void StreamPause(ADXT h, Sint32 on) {
	StreamModel * m = ModelOf(h);
	if (m != NULL) m->paused = on != 0;
	ADXT_Pause(h, on);
}
static void StreamSetLpFlg(ADXT h, int on) {
	StreamModel * m = ModelOf(h);
	if (m != NULL) m->loop = on != 0;
	ADXT_SetLpFlg(h, on);
}
static Sint32 StreamGetNumSmplObuf(ADXT h, Sint32 channel) {
	StreamModel * m = ModelOf(h);
	if (!HostStreamModelled() || m == NULL) return ADXT_GetNumSmplObuf(h, channel);
	return m->on && m->age >= 12.0f ? 0x2000 : 0;
}
static Sint32 StreamGetStat(ADXT h) {
	StreamModel * m = ModelOf(h);
	if (HostStreamModelled() && m != NULL) return !m->on ? 0 : m->loop || m->age < (float)m->frames ? 3 : 5;
	return ADXT_GetStat(h);
}
#define ADXT_Stop StreamStop
#define ADXT_StartFname StreamStartFname
#define ADXT_Pause StreamPause
#define ADXT_SetLpFlg StreamSetLpFlg
#define ADXT_GetStat StreamGetStat
#define ADXT_GetNumSmplObuf StreamGetNumSmplObuf

extern "C" int HostFast(void);   // host/device.cpp: JSRF_FAST, a test runs faster than real time
// The player's songs in mods/music (host/music.cpp). Mode: 0 off or none ready, 1 mixed with the game's, 2 custom
// only. Song n is music number 0x100 + n.
extern "C" int HostCustomMusicMode(void);
extern "C" int HostCustomMusicCount(void);
extern "C" int HostCustomMusicPath(int n, char * path, int size);
extern "C" int HostMusicSkip(void);   // host/input.cpp: Next song was pressed since the last call
// In the online world every music request becomes the radio (WORLD_RADIO): all songs shuffled whatever the Music
// Shuffle setting, plus custom music by its setting. It restarts whenever the music ends, because scripts there stop
// music without starting it again. A song picked in the garage (setMusicPicked) plays once, then the radio goes on.
extern "C" int HostNetState(void);    // host/online.cpp: 3 in the online world
extern "C" int HostInStory(void);     // host/start.cpp: a game is being played, not the title
double HostGameSeconds();             // host/device.cpp
void HostGameEvent(const char * format, ...);   // host/log.cpp
extern "C" void HostScreen(const char * format, ...);   // host/script.cpp: what a test waits on
void HostLog(const char * format, ...);          // host/log.cpp


// Each song plays once before the bag is reshuffled. The last bag combines all gameplay pools.
struct MusicShuffleBag {
	int songs[512];   // the game's songs and up to 400 custom ones
	int count;
	int next;
	int last;   // not drawn first after a reshuffle
};

void setMusic(int id, UINT mode);
static int s_shuffleSong = -1;      // the song shuffle drew, plays once and is followed by another
static int s_shuffleRequest = -1;   // the setMusic number it was drawn for

static MusicShuffleBag s_chapterShuffleBags[11];
static MusicShuffleBag s_allMusicShuffleBag;
// Bags of the game's songs for draws mixed with custom music, in the same order (PickCustomSong)
static MusicShuffleBag s_customChapterBags[12];
static MusicShuffleBag s_customAllBag;
static MusicShuffleBag s_customGarageBag;
static const int CUSTOM_SONG = 0x100;     // the music number of custom song 0
static const int CUSTOM_LIMIT = 400;      // the most custom songs a bag holds
static const int NO_SONG = -2;            // drawn when custom music is Only and has no songs
static int s_silentRequest = -1;          // the setMusic number that drew NO_SONG, retried if the setting changes
static const int SEWERS = 0x1A;           // Tokyo Underground's only song, asked for by its own number
static const int WORLD_RADIO = 0x70;      // the request for the online world's music
static BOOL s_picked;                     // the current request is a song picked in the garage (setMusicPicked)
static double s_quietSince = -1.0;        // when the online world's music was found to have ended
static int s_songRequest = -1;            // the setMusic number of the current song, drawn or not (Next song)
static BOOL s_nextAsked;                  // the current request is Next song's, always draw a song
static int s_songsStarted;                // songs started, for tests (HostScreen "music")
static double s_songBegan;                // when the last one started

static BOOL InWorld() {
	return HostNetState() == 3;
}

// Music Shuffle setting: 0 off, 1 each place's songs, 2 every song. Always 2 in the online world, and for Next song
// when it is off.
static int MusicShuffleMode() {
	int mode = InWorld() ? 2 : (int)g_SaveData.GetMusicShuffle();
	return mode == 0 && s_nextAsked ? 2 : mode;
}

// Writes music changes to the log and the flight recorder
static void MusicSays(const char * format, ...) {
	char line[160];
	va_list args;
	va_start(args, format);
	vsnprintf(line, sizeof line, format, args);
	va_end(args);
	HostLog("music: %s", line);
	HostGameEvent("music: %s", line);
}

// The shuffle's own generator, seeded from the processor's clock. g_fRng starts the same at every boot, and drawing
// from it here would change the game's random events.
static float ShuffleRandom() {
	static unsigned __int64 state;
	if (!state) state = __rdtsc() | 1;
	state ^= state << 13;
	state ^= state >> 7;
	state ^= state << 17;
	return (float)(state >> 40) / (float)(1ull << 24);   // 0 to just under 1
}

// Whether another song follows when one ends
static int Shuffling(int request) {
	return request == GARAGE_RADIO || MusicShuffleMode() != 0 || HostCustomMusicMode() != 0;   // always true in the online world
}

// The songs a request draws from: only custom songs, every song, or the request's own. A drawn song keeps playing
// when the next request would draw from the same songs.
static int DrawPool(int id) {
	BOOL stage = (id >= 100 && id < CUSTOM_SONG) || (id == SEWERS && HostCustomMusicMode() != 0), pool = id >= 0x50 && id < 100 && id != GARAGE_RADIO && id != WORLD_RADIO;
	if (HostCustomMusicMode() == 2 && ((stage && id < 108) || (pool && id < 0x53) || id == GARAGE_RADIO)) return -3;
	if (MusicShuffleMode() == 2 && (stage || pool)) return -4;
	return id;
}

static int DrawShuffledSong(MusicShuffleBag * bag, const int * songs, int count) {
	if (bag->count != count || bag->next >= bag->count) {
		bag->count = count;
		bag->next = 0;
		for (int i = 0; i < count; i++) bag->songs[i] = songs[i];
		for (int i = count - 1; i > 0; i--) {
			int pick = (int)(ShuffleRandom() * (float)(i + 1));
			if (pick > i) pick = i;
			int temp = bag->songs[i];
			bag->songs[i] = bag->songs[pick];
			bag->songs[pick] = temp;
		}
		if (count > 1 && bag->songs[0] == bag->last) {
			bag->songs[0] = bag->songs[count - 1];
			bag->songs[count - 1] = bag->last;
		}
	}
	bag->last = bag->songs[bag->next++];
	return bag->last;
}

// Draws from the game's songs (bag) and the custom songs, each equally likely, or from custom songs only. Custom
// songs share one bag everywhere, or a song could come again at the next place.
static MusicShuffleBag s_customBag;
static int PickCustomSong(MusicShuffleBag * bag, const int * songs, int count) {
	int mode = HostCustomMusicMode();
	int game = mode != 2 ? count < 100 ? count : 100 : 0;   // mixed, or turned off since the request
	int custom = mode != 0 ? HostCustomMusicCount() : 0;
	if (custom > CUSTOM_LIMIT) custom = CUSTOM_LIMIT;
	if (game + custom == 0) return mode == 2 ? NO_SONG : count > 0 ? songs[0] : 0x1E;
	if ((int)(ShuffleRandom() * (float)(game + custom)) < custom) {
		int all[CUSTOM_LIMIT];
		for (int i = 0; i < custom; i++) all[i] = CUSTOM_SONG + i;
		return DrawShuffledSong(&s_customBag, all, custom);
	}
	return DrawShuffledSong(bag, songs, game);
}

static int PickRandomPoolSong(int pool) {
	const RandomSongs * choice = &g_randomSongChoices[pool];
	return DrawShuffledSong(&s_chapterShuffleBags[pool], choice->songs, choice->count);
}

static int PickStagePoolSong(int stage) {
	int songs[2] = { g_stageSongs[stage].normal, g_stageSongs[stage].alternative };
	if (songs[1] < 0) songs[1] = songs[0];
	return DrawShuffledSong(&s_chapterShuffleBags[3 + stage], songs, songs[0] == songs[1] ? 1 : 2);
}

static const int * AllMusicSongs(int * counted);

static int PickAllMusicSong() {
	int count;
	const int * songs = AllMusicSongs(&count);
	return DrawShuffledSong(&s_allMusicShuffleBag, songs, count);
}

// Songs of every pool and stage, each once
static const int * AllMusicSongs(int * counted) {
	static int songs[40];
	static int count;
	if (count == 0) {
		for (int pool = 0; pool < 3; pool++) {
			for (UINT i = 0; i < g_randomSongChoices[pool].count; i++) {
				int found = 0;
				for (int j = 0; j < count; j++) if (songs[j] == g_randomSongChoices[pool].songs[i]) found = 1;
				if (!found && count < 40) songs[count++] = g_randomSongChoices[pool].songs[i];
			}
		}
		for (int stage = 0; stage < 8; stage++) {
			int stageSongs[2] = { g_stageSongs[stage].normal, g_stageSongs[stage].alternative };
			for (int i = 0; i < 2; i++) {
				if (stageSongs[i] < 0) continue;
				int found = 0;
				for (int j = 0; j < count; j++) if (songs[j] == stageSongs[i]) found = 1;
				if (!found && count < 40) songs[count++] = stageSongs[i];
			}
		}
	}
	*counted = count;
	return songs;
}

// Address: 0x00115FC0
// Work area sizes follow CRI's formula for 44.1 kHz stereo: 16 streams for the music, 4 for the others
CTrtADXStreamManagerXbox::CTrtADXStreamManagerXbox(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CActBase(lpParent, ActID, ActFlag) {
	memset(&this->unused_0x44, 0, sizeof(CTrtADXStreamManagerXbox) - sizeof(CActBase));
	this->handles[0] = ADXT_Create(2, this->workAreas[0] = new char[ADXT_CALC_WORK(2, ADXT_PLY_STM, 16, 44100)], ADXT_CALC_WORK(2, ADXT_PLY_STM, 16, 44100));
	for (int i = 1; i < 4; i++) {
		this->handles[i] = ADXT_Create(2, this->workAreas[i] = new char[ADXT_CALC_WORK(2, ADXT_PLY_STM, 4, 44100)], ADXT_CALC_WORK(2, ADXT_PLY_STM, 4, 44100));
	}
	ADXT_SetAutoRcvr(this->handles[0], 2);
	ADXT_SetAutoRcvr(this->handles[1], 1);
	ADXT_SetAutoRcvr(this->handles[2], 1);
	ADXT_SetAutoRcvr(this->handles[3], 2);
	this->currentSongId = -1;
	this->effectId = -1;
	this->sameSongAllowed = 1;
	this->errorCode = 0;
}

// Address: 0x001160D0
// Index of an id in its file table, -1 if missing. The first id is 0, or 1 for voice lines.
int CTrtADXStreamManagerXbox::getAdxIndex(AdxType type, int id) {
	int i = 0;
	switch (type) {
	case 0:
	case ADXTYPE_MUSIC:
		if (id != 0) {
			do {
				if (g_musicMapping[i++].id == -1) {
					i = -1;
					break;
				}
			} while (g_musicMapping[i].id != id);
		}
		break;
	case ADXTYPE_VOICELINE1:
		if (id != 1) {
			do {
				if (g_voiceLineMapping[i++].id == -1) {
					i = -1;
					break;
				}
			} while (g_voiceLineMapping[i].id != id);
		}
		break;
	case ADXTYPE_EFFECT:
		if (id != 0) {
			do {
				if (g_soundEffectMapping[i++].id == -1) {
					i = -1;
					break;
				}
			} while (g_soundEffectMapping[i].id != id);
		}
		break;
	}
	return i;
}

// Address: 0x00116170
// Updates altSongFlag for the song number about to start
void CTrtADXStreamManagerXbox::UpdateSongFlag(int number) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		int song = mgr->currentSongId;
		if (song != -1 && song != 0 && song != 0x14 && song != 0x15 && (song < 0x1E || (song >= 0x3C && song < CUSTOM_SONG))
			&& number >= eSONG_G_PARK && number < eSONG_S_SET_01A) {
			mgr->altSongFlag ^= 1;
		}
		if (number == eSONG_SET_04) {
			mgr->altSongFlag ^= 1;
		}
		if (song == eSONG_S_SET_06 && number >= eSONG_G_PARK && number < eSONG_S_SET_01A) {
			mgr->altSongFlag = 1;
		}
		if (number >= eSONG_DJ_DEMO1 && number <= eSONG_CLR_DJ1) {
			mgr->altSongFlag = 0;
		}
		if (number == eSONG_TITLE) {
			mgr->altSongFlag = 0;
		}
	}
}

// Address: 0x00116200
inline void CTrtADXStreamManagerXbox::Stop(UINT handle) {
	switch (handle) {
	case 4:
		ADXT_Stop(this->handles[1]);
		break;
	case 5:
		ADXT_Stop(this->handles[2]);
		break;
	default:
		ADXT_Stop(this->handles[handle]);
		break;
	}
}

// Address: 0x00116240
inline void CTrtADXStreamManagerXbox::SetPause(AdxType type, BOOL val) {
	switch (type) {
	case ADXTYPE_VOICELINE2:
		ADXT_Pause(this->handles[1], val);
		break;
	case ADXTYPE_VOICELINE3:
		ADXT_Pause(this->handles[2], val);
		break;
	default:
		ADXT_Pause(this->handles[type], val);
		break;
	}
}

// Address: 0x00116290
inline void CTrtADXStreamManagerXbox::SetWaitPlayStart(AdxType type, BOOL val) {
	switch (type) {
	case ADXTYPE_VOICELINE2:
		ADXT_SetWaitPlayStart(this->handles[1], val);
		break;
	case ADXTYPE_VOICELINE3:
		ADXT_SetWaitPlayStart(this->handles[2], val);
		break;
	default:
		ADXT_SetWaitPlayStart(this->handles[type], val);
		break;
	}
}

// ADX output volume for a volume of 0 to 1: -999 for 0, else -300 to 0
static inline int ToOutVol(float volume) {
	if (1.0f - volume == 1.0f) {
		return -999;
	}
	return (int)((1.0f - volume) * -300.0f);
}

// Address: 0x001162E0
// Applies the saved volumes to the four streams. Stream 1 uses the effects volume while handle 1 plays a voice line.
void CTrtADXStreamManagerXbox::SetVolumes() {
	float music, sfx;
	g_SaveData.GetVolumeSettings(&music, &sfx);
	this->volumeSfx = sfx;
	this->volumeMusic = music;
	// through a pointer: with streamVolumes at each place it compiles differently
	float * gains = this->streamVolumes;
	float gain0 = gains[0];
	ADXT_SetOutVol(this->handles[0], ToOutVol(gain0 * gain0 * this->volumeMusic));
	float gain = gains[1];
	float v1;
	if (this->voiceLine2State == eSTREAMSTATE_PLAYS) {
		v1 = this->volumeSfx * (gain * gain);
	} else {
		v1 = gain * (gain * this->volumeMusic);
	}
	ADXT_SetOutVol(this->handles[1], ToOutVol(v1));
	ADXT_SetOutVol(this->handles[2], ToOutVol(this->volumeSfx * (gains[2] * gains[2])));
	ADXT_SetOutVol(this->handles[3], ToOutVol(this->volumeSfx * (gains[3] * gains[3])));
}

// Address: 0x00116440
// Steps the fades of the two music streams. At the target the stream is stopped, paused or kept, as the fade says.
void CTrtADXStreamManagerXbox::StepMusicFades() {
	for (int i = 0; i <= 1; i++) {
		if (this->streamFading[i] != 0 && this->streamVolumes[i] != this->fadeTarget[i]) {
			if (this->streamVolumes[i] > this->fadeTarget[i]) {
				this->streamVolumes[i] = this->streamVolumes[i] - this->fadeStep[i];
				if (this->streamVolumes[i] <= this->fadeTarget[i]) {
					this->streamVolumes[i] = this->fadeTarget[i];
					this->streamFading[i] = 0;
					switch (this->fadeEnd) {
					case eSTREAMFADEEND_STOPS:
						this->Stop(i);
						this->streamState[i] = MUSIC_STOPPED;
						break;
					case eSTREAMFADEEND_PAUSES:
						this->SetPause((AdxType)i, TRUE);
						this->streamState[i] = MUSIC_PLAYS;
						break;
					default:
						this->streamState[i] = MUSIC_PLAYS;
						break;
					}
				}
			} else {
				this->streamVolumes[i] = this->fadeStep[i] + this->streamVolumes[i];
				if (this->streamVolumes[i] >= this->fadeTarget[i]) {
					this->streamVolumes[i] = this->fadeTarget[i];
					this->streamFading[i] = 0;
					switch (this->fadeEnd) {
					case eSTREAMFADEEND_STOPS:
						this->Stop(i);
						this->streamState[i] = MUSIC_STOPPED;
						break;
					case eSTREAMFADEEND_PAUSES:
						this->SetPause((AdxType)i, TRUE);
						this->streamState[i] = MUSIC_PLAYS;
						break;
					default:
						this->streamState[i] = MUSIC_PLAYS;
						break;
					}
				}
			}
		}
	}
}

// Address: 0x001164F0
// Path of a voice line file. The directory depends on the language and the place in the table (the first 200, the
// first 400, the rest).
char * CTrtADXStreamManagerXbox::getVoiceLinePath(int mappingIndex) {
	// Address: 0x0022269C
	static char * voiceLineDirectories[6] = {
		"D:\\Media\\Z_ADX\\DJ_Demo\\",
		"D:\\Media\\Z_ADX\\DJ_Demo\\",
		"D:\\Media\\Z_ADX\\DJ_Demo\\",
		"D:\\Media\\Z_ADX\\DJ_Demo\\",
		"D:\\Media\\Z_ADX\\DJ_Demo\\",
		"D:\\Media\\Z_ADX\\DJ_Demo\\"
	};
	// Address: 0x002226B4
	static char * musenVoiceDirectories[6] = {
		"D:\\Media\\Z_ADX\\MusenJ\\",
		"D:\\Media\\Z_ADX\\Musen\\",
		"D:\\Media\\Z_ADX\\Musen\\",
		"D:\\Media\\Z_ADX\\Musen\\",
		"D:\\Media\\Z_ADX\\Musen\\",
		"D:\\Media\\Z_ADX\\Musen\\"
	};
	// Address: 0x002226CC
	static char * djVoiceDirectories[6] = {
		"D:\\Media\\Z_ADX\\DJ\\",
		"D:\\Media\\Z_ADX\\DJ\\",
		"D:\\Media\\Z_ADX\\DJ\\",
		"D:\\Media\\Z_ADX\\DJ\\",
		"D:\\Media\\Z_ADX\\DJ\\",
		"D:\\Media\\Z_ADX\\DJ\\"
	};
	int i = 0;
	do {
		if (g_voiceLineMapping[i++].id == -1) {
			i = -1;
			break;
		}
	} while (g_voiceLineMapping[i].id != 200);
	if (mappingIndex < i) {
		wsprintf(g_voiceLinePathBuf, "%s%s", djVoiceDirectories[g_Language.Get()], g_voiceLineMapping[mappingIndex].path);
	} else {
		i = 0;
		do {
			if (g_voiceLineMapping[i++].id == -1) {
				i = -1;
				break;
			}
		} while (g_voiceLineMapping[i].id != 400);
		if (mappingIndex < i) {
			wsprintf(g_voiceLinePathBuf, "%s%s", musenVoiceDirectories[g_Language.Get()], g_voiceLineMapping[mappingIndex].path);
		} else {
			wsprintf(g_voiceLinePathBuf, "%s%s", voiceLineDirectories[g_Language.Get()], g_voiceLineMapping[mappingIndex].path);
		}
	}
	return g_voiceLinePathBuf;
}

// Address: 0x001165C0
int ShutdownAdx() {
	ADXT_Finish();
	ADXXB_ShutdownDvdFs();
	return 0;
}

// Fades a stream to target by 1/60 per frame
inline void startStreamFade(CTrtADXStreamManagerXbox * mgr, int slot, float target) {
	mgr->fadeTarget[slot] = target;
	mgr->fadeStep[slot] = (1.0f / 60.0f);
	mgr->streamFading[slot] = 1;
}

// Address: 0x001165D0
// Forgets the current song and stops both music streams, with a fade to silence if seconds isn't 0
void FadeOutMusic(UINT frames) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		mgr->currentSongId = -1;
		mgr->musicState = eSTREAMSTATE_STOPPED;
		s_silentRequest = -1;   // the music was stopped, so a later settings change must not start any
		if ((float)frames > 0.0f) {   // a defect: the fade takes a second whatever frames says
			startStreamFade(mgr, 0, 0.0f);
			mgr->fadeEnd = eSTREAMFADEEND_STOPS;
			startStreamFade(mgr, 1, 0.0f);
		} else {
			ADXT_Stop(mgr->handles[0]);
			ADXT_Stop(mgr->handles[1]);
		}
	}
}

// Address: 0x00116670
void pauseMusicVoiceStreams(BOOL paused) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		ADXT_Pause(mgr->handles[0], paused);
		ADXT_Pause(mgr->handles[1], paused);
	}
}

// Address: 0x001166B0
void PauseVoiceLine(Sint32 paused) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		ADXT_Pause(mgr->handles[2], paused);
	}
}

// Address: 0x001166E0
// Switches to the other music stream, with a fade if it has one. With prepare, that stream only gets ready and waits
// for its start.
void SwitchMusic(int prepare) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		if (prepare != 0) {
			int next = mgr->musicAdxType ^ 1;
			mgr->SetWaitPlayStart((AdxType)next, prepare);
			mgr->streamState[next] = CTrtADXStreamManagerXbox::MUSIC_WAITS;
			return;
		}
		mgr->musicAdxType ^= 1;   // not from `next` above: it compiles differently
		int cur = mgr->musicAdxType;
		int prev = cur ^ 1;
		if (mgr->streamFades[cur] != 0) {
			mgr->streamVolumes[cur] = 0.0f;
			mgr->fadeEnd = eSTREAMFADEEND_PLAYSON;
			startStreamFade(mgr, mgr->musicAdxType, 1.0f);
		} else {
			mgr->streamVolumes[cur] = 1.0f;
			mgr->streamState[mgr->musicAdxType] = CTrtADXStreamManagerXbox::MUSIC_PLAYS;
			mgr->streamFading[mgr->musicAdxType] = 0;
		}
		mgr->SetWaitPlayStart((AdxType)mgr->musicAdxType, FALSE);
		mgr->currentSongId = mgr->nextSongId;
		if (mgr->streamFades[prev] != 0) {
			mgr->fadeEnd = eSTREAMFADEEND_STOPS;
			mgr->streamFading[prev] = 1;
			mgr->fadeTarget[prev] = 1.0f;   // a defect: 1 is the full volume it has, so the song before plays on
			mgr->fadeStep[prev] = (1.0f / 60.0f);
		} else {
			mgr->Stop(prev);
		}
	}
}

// Address: 0x001167F0
UINT GetMusicState() {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr == NULL) {
		return 0;
	}
	return mgr->musicState;
}

// How much of the music has been heard, in seconds
extern "C" void ADXT_GetTime(ADXT adxt, Sint32 * samples, Sint32 * rate);
double GetMusicSeconds() {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	Sint32 samples = 0, rate = 0;
	if (mgr != NULL) ADXT_GetTime(mgr->handles[0], &samples, &rate);
	return rate > 0 ? (double)samples / rate : 0;
}

// Address: 0x00116810
void StopVoiceLine() {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		mgr->voiceLine1State = eSTREAMSTATE_STOPPED;
		ADXT_Stop(mgr->handles[2]);
	}
}

// Address: 0x00116840
void StopJingle() {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		mgr->jingleState = eSTREAMSTATE_STOPPED;
		ADXT_Stop(mgr->handles[1]);
	}
}

// Address: 0x00116870
void StopVoiceLines() {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		mgr->voiceLine1State = eSTREAMSTATE_STOPPED;
		mgr->voiceLine2State = eSTREAMSTATE_STOPPED;
		ADXT_Stop(mgr->handles[2]);
		ADXT_Stop(mgr->handles[1]);
	}
}

// Address: 0x001168B0
UINT GetJingleState() {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr == NULL) {
		return 0;
	}
	return mgr->jingleState;
}

// Address: 0x001168D0
UINT GetVoiceLine1State() {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr == NULL) {
		return 0;
	}
	return mgr->voiceLine1State;
}

// Address: 0x001168F0
void StopEffectStream() {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL && (mgr->effectId != -1 || mgr->effectState != 0)) {   // called every frame, and stopping blocks the
																		   // sound threads
		mgr->effectState = eSTREAMSTATE_STOPPED;
		mgr->Stop(ADXTYPE_EFFECT);
		mgr->effectId = -1;
	}
}

// Address: 0x00116930
void SetEffectVolume(float volume) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		mgr->streamVolumes[3] = volume;
	}
}

// Address: 0x00116950
void ResumeVoiceStream(int slot) {
	// Address: 0x001D7768
	static const AdxType resumeStreamTypes[2] = { ADXTYPE_VOICELINE2, ADXTYPE_VOICELINE3 };
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		mgr->SetPause(resumeStreamTypes[slot], FALSE);
	}
}

// Address: 0x00116980
UINT GetVoiceLineState(int which) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr == NULL) {
		return 0;
	}
	if (which == 0) {
		return mgr->voiceLine2State;
	}
	return mgr->voiceLine1State;
}

// Address: 0x001169B0
// Fades a stream to target over frames
void FadeStream(int slot, UINT mode, float target, UINT frames) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	mgr->fadeEnd = mode;
	mgr->fadeTarget[slot] = target;
	mgr->fadeStep[slot] = 1.0f / (float)frames;
	mgr->streamFading[slot] = 1;
}

// Address: 0x00116A10
CTrtADXStreamManagerXbox::~CTrtADXStreamManagerXbox() {
	for (int i = 0; i < 4; i++) {
		this->Stop(i);
	}
	for (int n = 0; n < 4; n++) {
		ADXT_Destroy(this->handles[n]);
		delete[] this->workAreas[n];
	}
}

// Address: 0x00116AB0
// Music and effects loop, voice lines don't
void CTrtADXStreamManagerXbox::Play(AdxType type, int id) {
	int index;
	switch (type) {
	case 0:
	case ADXTYPE_MUSIC:
		s_songsStarted++;   // for the log and tests
		s_songBegan = HostGameSeconds();
		if (id >= CUSTOM_SONG) {
			// one path buffer per stream
			static char customPaths[2][40];
			char * path = customPaths[type & 1];
			if (HostCustomMusicPath(id - CUSTOM_SONG, path, sizeof customPaths[0])) {
				ADXT_SetLpFlg(this->handles[type], 0);   // a WAV has no loop, UpdateStreamStates starts it again
				ADXT_Stop(this->handles[type]);
				ADXT_StartFname(this->handles[type], path);
			}
			break;
		}
		index = this->getAdxIndex(type, id);
		if (index >= 0) {
			// a shuffled song plays once, then UpdateStreamStates starts the next
			ADXT_SetLpFlg(this->handles[type], id == s_shuffleSong && Shuffling(s_shuffleRequest) ? 0 : 1);
			ADXT_Stop(this->handles[type]);
			ADXT_StartFname(this->handles[type], g_musicMapping[index].path);
		}
		break;
	case ADXTYPE_VOICELINE1:
	case ADXTYPE_VOICELINE3:
		index = 0;
		if (id != 1) {
			do {
				if (g_voiceLineMapping[index++].id == -1) {
					index = -1;
					break;
				}
			} while (g_voiceLineMapping[index].id != id);
			if (index < 0) {
				return;
			}
		}
		ADXT_SetLpFlg(this->handles[2], 0);
		ADXT_Stop(this->handles[2]);
		ADXT_StartFname(this->handles[2], this->getVoiceLinePath(index));
		break;
	case ADXTYPE_EFFECT:
		index = this->getAdxIndex(ADXTYPE_EFFECT, id);
		if (index >= 0) {
			ADXT_SetLpFlg(this->handles[3], 1);
			ADXT_Stop(this->handles[3]);
			ADXT_StartFname(this->handles[3], g_soundEffectMapping[index].path);
		}
		break;
	case ADXTYPE_VOICELINE2:
		index = 0;
		if (id != 1) {
			do {
				if (g_voiceLineMapping[index++].id == -1) {
					index = -1;
					break;
				}
			} while (g_voiceLineMapping[index].id != id);
			if (index < 0) {
				return;
			}
		}
		ADXT_SetLpFlg(this->handles[1], 0);
		ADXT_Stop(this->handles[1]);
		ADXT_StartFname(this->handles[1], this->getVoiceLinePath(index));
		break;
	}
}

// Address: 0x00116C30
// Starts streams that have buffered enough samples and marks finished ones (status 0 or 5) as stopped
void CTrtADXStreamManagerXbox::UpdateStreamStates() {
	if (this->otherMusicStarting != 0) {
		if ((UINT)ADXT_GetNumSmplObuf(this->handles[this->musicAdxType ^ 1], 0) >= 0x2000) {
			this->otherMusicStarting = 0;
			this->musicState = eSTREAMSTATE_PLAYS;
			SwitchMusic(0);
		}
	} else if (this->musicState == eSTREAMSTATE_LOADS) {
		if ((UINT)ADXT_GetNumSmplObuf(this->handles[this->musicAdxType], 0) >= 0x2000) {
			this->musicState = eSTREAMSTATE_PLAYS;
			CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
			if (mgr != NULL) {
				mgr->SetWaitPlayStart((AdxType)mgr->musicAdxType, FALSE);
			}
		}
	}
	// Custom music was Only with no songs, so nothing plays. Repeat the request once that changes.
	if (s_silentRequest >= 0 && this->otherMusicStarting == 0 && (HostCustomMusicMode() != 2 || HostCustomMusicCount() > 0)) {
		int id = s_silentRequest;
		s_silentRequest = -1;
		this->sameSongAllowed = 1;
		setMusic(id, 0);
		return;
	}
	Sint32 stat = ADXT_GetStat(this->handles[this->musicAdxType]);
	// Next song (HostMusicSkip) ends the current song early, but not the title's, a jingle or a scene's
	int skip = HostMusicSkip();
	BOOL drawn = this->currentSongId >= 0 && this->currentSongId == s_shuffleSong && s_shuffleRequest >= 0;
	if (this->otherMusicStarting == 0 && ((stat == 5 && (drawn || this->currentSongId >= CUSTOM_SONG)) || (skip && (drawn || ((this->currentSongId >= 0x1E || this->currentSongId == SEWERS) && s_songRequest >= 0))))) {
		// When a drawn song ends, draw the next for the same request. Next song does that at once. With the shuffle off
		// it draws one song, and the request's own song follows. A picked custom song plays again.
		int request = drawn ? s_shuffleRequest : s_songRequest;
		MusicSays(skip ? "Next song: song %d ends, %.1f s since it began" : "song %d has ended, %.1f s since it began", this->currentSongId, HostGameSeconds() - s_songBegan);
		this->musicState = 0;
		this->currentSongId = -1;
		this->sameSongAllowed = 1;
		s_nextAsked = skip;
		setMusic(request, 0);
		s_nextAsked = FALSE;
		return;
	}
	if (skip && InWorld() && HostInStory() && this->currentSongId == -1 && this->otherMusicStarting == 0 && s_silentRequest < 0) {
		MusicSays("Next song: the radio begins");   // between songs, start the radio now
		setMusic(WORLD_RADIO, 0);
		return;
	}
	if (stat == ADXT_STAT_STOP || stat == ADXT_STAT_PLAYEND) {
		this->musicState = eSTREAMSTATE_STOPPED;
		this->currentSongId = -1;
	}
	// The online world always has music. The radio starts two seconds after it ends, unless a jingle plays or custom
	// music is Only with no songs.
	if (InWorld() && HostInStory() && this->currentSongId == -1 && this->otherMusicStarting == 0 && this->jingleState == 0 &&
	    this->streamFading[0] == 0 && this->streamFading[1] == 0 && s_silentRequest < 0) {
		double now = HostGameSeconds();
		if (s_quietSince < 0.0 || now < s_quietSince) s_quietSince = now;
		else if (now - s_quietSince >= 2.0) {
			s_quietSince = -1.0;
			setMusic(WORLD_RADIO, 0);
		}
	} else {
		s_quietSince = -1.0;
	}
	if (this->voiceLine1State == eSTREAMSTATE_LOADS) {
		if ((UINT)ADXT_GetNumSmplObuf(this->handles[2], 0) >= 0x2000) {
			this->voiceLine1State = eSTREAMSTATE_PLAYS;
			CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
			if (mgr != NULL) {
				ADXT_SetWaitPlayStart(mgr->handles[2], 0);
			}
		}
	}
	stat = ADXT_GetStat(this->handles[2]);
	if (stat == ADXT_STAT_STOP || stat == ADXT_STAT_PLAYEND) {
		this->voiceLine1State = eSTREAMSTATE_STOPPED;
	}
	if (this->effectState == eSTREAMSTATE_LOADS) {
		if ((UINT)ADXT_GetNumSmplObuf(this->handles[3], 0) >= 0x2000) {
			this->effectState = eSTREAMSTATE_PLAYS;
			CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
			if (mgr != NULL) {
				ADXT_SetWaitPlayStart(mgr->handles[3], 0);
			}
		}
	}
	stat = ADXT_GetStat(this->handles[3]);
	if (stat == ADXT_STAT_STOP || stat == ADXT_STAT_PLAYEND) {
		this->effectState = eSTREAMSTATE_STOPPED;
	}
	if (this->jingleState == eSTREAMSTATE_LOADS) {
		if ((UINT)ADXT_GetNumSmplObuf(this->handles[1], 0) >= 0x2000) {
			this->jingleState = eSTREAMSTATE_PLAYS;
			this->SetWaitPlayStart(ADXTYPE_MUSIC, FALSE);
		}
	}
	stat = ADXT_GetStat(this->handles[1]);
	if (stat == ADXT_STAT_STOP || stat == ADXT_STAT_PLAYEND) {
		this->jingleState = eSTREAMSTATE_STOPPED;
	}
	if (this->voiceLine2State == eSTREAMSTATE_LOADS) {
		if ((UINT)ADXT_GetNumSmplObuf(this->handles[1], 0) >= 0x2000) {
			this->voiceLine2State = eSTREAMSTATE_PLAYS;
		}
	}
	stat = ADXT_GetStat(this->handles[1]);
	if (stat == ADXT_STAT_STOP || stat == ADXT_STAT_PLAYEND) {
		this->voiceLine2State = eSTREAMSTATE_STOPPED;
	}
}

// Address: 0x00116E30
void CTrtADXStreamManagerXbox::Exec0Default() {
	this->UpdateStreamStates();
	HostScreen("music song=%d custom=%d started=%d", this->currentSongId, this->currentSongId >= CUSTOM_SONG, s_songsStarted);   // for tests
	this->StepMusicFades();
	this->SetVolumes();
	if (this->musicDucked != 0 && this->jingleState == eSTREAMSTATE_STOPPED) {
		this->fadeEnd = eSTREAMFADEEND_PLAYSON;
		this->fadeTarget[0] = 1.0f;
		this->fadeStep[0] = (1.0f / 30.0f);
		this->streamFading[0] = 1;
		this->musicDucked = 0;
	}
	for (int i = 0; i < 4; i++) {
		Sint32 err = ADXT_GetErrCode(this->handles[i]);
		if (err != 0) {
			// Log why the disc error is shown. With JSRF_FAST a stream can wait five seconds of ticks for buffer room
			// (error -2). That is only logged.
			extern void HostLog(const char * format, ...);
			if (this->errorCode != err) HostLog("ADX stream %d: error %d%s", i, err, HostFast() ? " (fast: ignored)" : ", the disc error is shown");
			this->errorCode = err;
			if (!HostFast()) ShowProblemWithDisc();
		}
	}
}

// Address: 0x00116EC0
// Starts ADX with the sound device's two interfaces
HRESULT StartADX() {
	LPDIRECTSOUND b;
	ISoundDirectSound * a;
	HRESULT hr = g_soundSystem->QueryInterface(IID_ISoundDirectSound, (void * *)&a);
	if (hr >= 0) {
		hr = a->QueryDirectSound(g_directSound8, (void * *)&b);
		if (hr >= 0) {
			hr = IDirectSound_SetCooperativeLevel(b, NULL, DSSCL_PRIORITY);
			if (hr >= 0) {
				ADXXB_SetupDvdFs(NULL);
				ADXXB_SetupSound(b);
				ADXM_SetupThrd(0);
				ADXT_Init();
				if (b != NULL) {
					IDirectSound_Release(b);
					b = NULL;
				}
				if (a != NULL) {
					a->Release();
				}
				hr = 0;
			}
		}
	}
	return hr;
}

// Address: 0x00117350
// Starts music number id: 10 to 19 are jingles, 0x50 to 0x5F pick a random song, 100 and up are stages
// (altSongFlag picks the song). mode above 1 starts it on the other stream and leaves the playing one.
void setMusic(int id, UINT fadeFrames) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		if (id >= eSONG_CLEAR && id <= 0x13) {
			StartJingle(id, fadeFrames);
			return;
		}
		// online every request is the radio's, and a song picked in the garage is its next song
		int picked = -1;
		if (InWorld() && id != 0) {
			if (s_picked) picked = id;
			id = WORLD_RADIO;
			// The radio's song plays on through script requests (stage start, respawn, door, event), and so does a
			// song drawn before joining
			if (picked < 0 && s_shuffleRequest >= 0 && mgr->currentSongId >= 0 && mgr->currentSongId == s_shuffleSong) {
				s_shuffleRequest = s_songRequest = WORLD_RADIO;
				return;
			}
			if (picked >= 0 && picked == mgr->currentSongId) {
				return;
			}
		}
		if (id < 100 || id >= CUSTOM_SONG) {
			mgr->sameSongAllowed = 0;
		}
		if (mgr->sameSongAllowed == 0 && id == mgr->currentSongId) {
			// the radio had drawn it: now it is this request's, which goes on when it ends
			if (id == s_shuffleSong) s_shuffleRequest = s_songRequest = id;
			return;
		}
		// In shuffle, a request that would draw from the same songs (DrawPool) keeps the current drawn song
		if (Shuffling(id) && mgr->sameSongAllowed == 0 && s_shuffleRequest >= 0 && DrawPool(id) == DrawPool(s_shuffleRequest) &&
		    mgr->currentSongId >= 0 && mgr->currentSongId == s_shuffleSong) {
			s_shuffleRequest = s_songRequest = id;
			return;
		}
		mgr->UpdateSongFlag(id == GARAGE_RADIO ? 0x1E : id);
		int song = id;
		BOOL shuffled = FALSE;
		int custom = id >= CUSTOM_SONG ? 0 : HostCustomMusicMode();   // 0 for a picked custom song, else the setting
		if (id == WORLD_RADIO) {
			// the picked song, else a draw of every song and of custom music by its setting
			if (picked >= 0) {
				song = picked;
			} else if (custom != 0) {
				int count;
				const int * songs = AllMusicSongs(&count);
				song = PickCustomSong(&s_customAllBag, songs, count);
			} else {
				song = PickAllMusicSong();
			}
			shuffled = TRUE;
			mgr->sameSongAllowed = 0;
		} else if (id >= CUSTOM_SONG) {
			// a picked custom song loops like any picked song
		} else if (id == SEWERS && custom != 0) {
			int count = 1;
			const int * songs = MusicShuffleMode() == 2 ? AllMusicSongs(&count) : &SEWERS;
			song = PickCustomSong(count == 1 ? &s_customChapterBags[11] : &s_customAllBag, songs, count);
			shuffled = TRUE;
		} else if (id == GARAGE_RADIO) {
			// the garage's own music: the radio songs 0x1E to 0x3B and the custom ones
			int radio[30];
			for (int i = 0; i < 30; i++) radio[i] = 0x1E + i;
			song = PickCustomSong(&s_customGarageBag, radio, 30);
			shuffled = TRUE;
		} else if (id >= 100) {
			int stage = id - 100;
			if (custom != 0 && stage >= 0 && stage < 8) {
				// what the shuffle mode would draw, plus the custom songs
				if (MusicShuffleMode() == 2) {
					int count;
					const int * songs = AllMusicSongs(&count);
					song = PickCustomSong(&s_customAllBag, songs, count);
				} else {
					int songs[2] = { g_stageSongs[stage].normal, g_stageSongs[stage].alternative };
					if (songs[1] < 0) songs[1] = songs[0];
					song = PickCustomSong(&s_customChapterBags[3 + stage], songs, songs[0] == songs[1] ? 1 : 2);
				}
				shuffled = TRUE;
			} else if (MusicShuffleMode() == 2) {
				song = PickAllMusicSong();
				shuffled = TRUE;
			} else if (MusicShuffleMode() == 1 && stage >= 0 && stage < 8) {
				song = PickStagePoolSong(stage);
				shuffled = TRUE;
			} else if (mgr->altSongFlag != 0) {
				song = g_stageSongs[stage].alternative;
			} else {
				song = g_stageSongs[stage].normal;
			}
			if (song < 0 && song != NO_SONG) {
				song = g_stageSongs[id - eSONG_STAGE].normal;
			}
			if (mgr->sameSongAllowed == 0 && song == mgr->currentSongId) {
				return;
			}
			mgr->stageSongPicked = 1;
			mgr->sameSongAllowed = 0;
		} else if (id >= eSONG_RANDOM) {
			int choice = id - eSONG_RANDOM;
			if (custom != 0 && choice >= 0 && choice < 3) {
				if (MusicShuffleMode() == 2) {
					int count;
					const int * songs = AllMusicSongs(&count);
					song = PickCustomSong(&s_customAllBag, songs, count);
				} else {
					song = PickCustomSong(&s_customChapterBags[choice], g_randomSongChoices[choice].songs, (int)g_randomSongChoices[choice].count);
				}
				shuffled = TRUE;
			} else if (MusicShuffleMode() == 2) {
				song = PickAllMusicSong();
				shuffled = TRUE;
			} else if (MusicShuffleMode() == 1 && choice >= 0 && choice < 3) {
				song = PickRandomPoolSong(choice);
				shuffled = TRUE;
			} else {
				UINT count = g_randomSongChoices[choice].count;
				int pick = (int)(g_fRng.get() * (float)count);
				if (pick >= (int)count) {   // never
					pick = count;
				}
				song = g_randomSongChoices[choice].songs[pick];
			}
		}
		if (s_nextAsked && !shuffled) {
			// Next song when nothing was drawn: draw from every song, and custom music by its setting
			int count;
			const int * songs = AllMusicSongs(&count);
			song = HostCustomMusicMode() != 0 ? PickCustomSong(&s_customAllBag, songs, count) : PickAllMusicSong();
			shuffled = TRUE;
		}
		if (song == NO_SONG) {
			// No custom song to play. Stay silent, UpdateStreamStates retries if the setting changes. A mission that
			// waits for its music (WaitRaceResultsMusic) goes on.
			s_shuffleSong = s_shuffleRequest = -1;
			mgr->otherMusicStarting = 0;
			FadeOutMusic(0);
			mgr->musicState = 2;
			s_silentRequest = id;
			MusicSays("none for request %d: the custom music is Only and has no song", id);
			return;
		}
		s_silentRequest = -1;
		s_shuffleSong = shuffled ? song : -1;
		s_shuffleRequest = shuffled ? id : -1;
		s_songRequest = id;
		MusicSays("song %d for request %d%s", song, id, shuffled ? ", drawn" : "");
		mgr->musicState = eSTREAMSTATE_LOADS;
		if (mgr->currentSongId != -1 && fadeFrames > 1) {
			SwitchMusic(1);
			PlaySong(song, 0, 1);
			mgr->otherMusicStarting = 1;
			return;
		}
		mgr->currentSongId = song;
		mgr->streamState[mgr->musicAdxType] = CTrtADXStreamManagerXbox::MUSIC_PLAYS;
		mgr->streamVolumes[mgr->musicAdxType] = 1.0f;
		mgr->streamFading[mgr->musicAdxType] = 0;
		mgr->SetWaitPlayStart((AdxType)mgr->musicAdxType, TRUE);
		mgr->Play((AdxType)mgr->musicAdxType, song);
	}
}

// Plays a song picked on the garage's music page (Menu/GarageMusicPage.cpp). In the online world it plays once, then
// the radio goes on.
void setMusicPicked(int id) {
	s_picked = id != GARAGE_RADIO;
	setMusic(id, 0);
	s_picked = FALSE;
}

// Plays the garage's saved song (0x1E until one is picked), whatever Music Shuffle is. With custom music Only, a game
// song means the radio.
void setGarageMusic(int id) {
	setMusic(id < CUSTOM_SONG && HostCustomMusicMode() == 2 ? GARAGE_RADIO : id, 0);
}

// Address: 0x00116F50
// Plays a song on the other music stream. A prepared stream (state 2) starts at once. Otherwise fadeIn and fadeOut
// choose a fade or a cut for the new and the old stream.
void PlaySong(int id, int fadeIn, int fadeOut) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		int next = mgr->musicAdxType ^ 1;
		if (mgr->streamState[next] == CTrtADXStreamManagerXbox::MUSIC_WAITS) {
			mgr->Play((AdxType)next, id);
			mgr->streamFades[next] = fadeIn;
			mgr->streamFades[mgr->musicAdxType] = fadeOut;
			mgr->nextSongId = id;
			return;
		}
		int prev = next ^ 1;
		mgr->musicAdxType = next;
		if (fadeIn != 0) {
			mgr->streamVolumes[next] = 0.0f;
			mgr->fadeEnd = eSTREAMFADEEND_PLAYSON;
			startStreamFade(mgr, mgr->musicAdxType, 1.0f);
		} else {
			mgr->streamVolumes[next] = 1.0f;
			mgr->streamState[mgr->musicAdxType] = CTrtADXStreamManagerXbox::MUSIC_PLAYS;
			mgr->streamFading[mgr->musicAdxType] = 0;
		}
		mgr->Play((AdxType)mgr->musicAdxType, id);
		mgr->currentSongId = id;
		if (fadeOut != 0) {
			mgr->fadeEnd = eSTREAMFADEEND_STOPS;
			startStreamFade(mgr, prev, 0.0f);
		} else {
			mgr->Stop(prev);
		}
	}
}

// Address: 0x00117060
// Starts a jingle (music 10 to 19) on the second stream and fades the music out over frames
void StartJingle(int id, UINT frames) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		if (id == 0xB) {
			mgr->altSongFlag = 0;
		}
		mgr->jingleState = eSTREAMSTATE_LOADS;
		mgr->streamState[1] = CTrtADXStreamManagerXbox::MUSIC_PLAYS;
		mgr->streamVolumes[1] = 1.0f;
		mgr->streamFading[1] = 0;
		mgr->SetPause(ADXTYPE_MUSIC, FALSE);
		mgr->SetWaitPlayStart(ADXTYPE_MUSIC, TRUE);
		int index = mgr->getAdxIndex(ADXTYPE_MUSIC, id);
		if (index >= 0) {
			ADXT_SetLpFlg(mgr->handles[1], 1);
			ADXT_Stop(mgr->handles[1]);
			ADXT_StartFname(mgr->handles[1], g_musicMapping[index].path);
		}
		do {
			mgr->musicDucked = 1;
			mgr->fadeEnd = eSTREAMFADEEND_PLAYSON;
			mgr->fadeTarget[0] = 0.0f;
			mgr->fadeStep[0] = 1.0f / (float)frames;
			mgr->streamFading[0] = 1;
		} while (mgr->streamFading[0] == 0);
	}
}

BOOL VoiceLinePlaying() {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	int state = mgr != NULL ? ADXT_GetStat(mgr->handles[2]) : 0;
	return state == 3 || state == 4;   // playing, or its last bit
}

// Address: 0x00117140
void playVoiceLine(UINT voiceLineId) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		mgr->voiceLine1State = eSTREAMSTATE_LOADS;
		mgr->streamVolumes[2] = 1.0f;
		mgr->streamFading[2] = 0;
		CTrtADXStreamManagerXbox * other = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
		if (other != NULL) {
			ADXT_SetWaitPlayStart(other->handles[2], 1);
		}
		int index = 0;
		if (voiceLineId != 1) {
			do {
				if (g_voiceLineMapping[index++].id == -1) {
					index = -1;
					break;
				}
			} while (g_voiceLineMapping[index].id != voiceLineId);
			if (index < 0) {
				return;
			}
		}
		ADXT_SetLpFlg(mgr->handles[2], 0);
		ADXT_Stop(mgr->handles[2]);
		ADXT_StartFname(mgr->handles[2], mgr->getVoiceLinePath(index));
	}
}

// Address: 0x001171F0
// Does nothing if the effect is already playing
void PlayStreamEffect(int id) {
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL && mgr->effectId != id) {
		mgr->effectState = eSTREAMSTATE_LOADS;
		CTrtADXStreamManagerXbox * other = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
		if (other != NULL) {
			ADXT_SetWaitPlayStart(other->handles[3], 1);
		}
		int index = mgr->getAdxIndex(ADXTYPE_EFFECT, id);
		if (index >= 0) {
			ADXT_SetLpFlg(mgr->handles[3], 1);
			ADXT_Stop(mgr->handles[3]);
			ADXT_StartFname(mgr->handles[3], g_soundEffectMapping[index].path);
		}
		mgr->effectId = id;
	}
}

// Address: 0x00117280
// Plays voice line id on one of the two voice line streams
void PrepareVoiceStream(int slot, int id) {
	// Address: 0x001D7770
	static const AdxType prepareStreamTypes[2] = { ADXTYPE_VOICELINE2, ADXTYPE_VOICELINE3 };
	CTrtADXStreamManagerXbox * mgr = (CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER);
	if (mgr != NULL) {
		mgr->Stop(prepareStreamTypes[slot]);
		mgr->SetPause(prepareStreamTypes[slot], TRUE);
		mgr->Play(prepareStreamTypes[slot], id);
		if (slot == 0) {
			mgr->voiceLine2State = eSTREAMSTATE_LOADS;
		} else {
			mgr->voiceLine1State = eSTREAMSTATE_LOADS;
		}
		mgr->streamVolumes[1] = 1.0f;
		mgr->streamVolumes[2] = 1.0f;
		mgr->streamFading[1] = 0;
		mgr->streamFading[2] = 0;
	}
}

// Address: 0x00117330
// CTrtADXStreamManagerXbox::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x001D37B0
// The two sets of each stage, for the ids from eSONG_STAGE on
const StageSongs g_stageSongs[8] = {
	{ eSONG_S_SET_01A, eSONG_S_SET_01B },
	{ eSONG_S_SET_02A, eSONG_S_SET_02B },
	{ eSONG_S_SET_03A, eSONG_S_SET_03B },
	{ eSONG_S_SET_05A, eSONG_S_SET_05B },
	{ eSONG_S_SET_06, eSONG_SET_06 },
	{ eSONG_S_SET_07A, eSONG_S_SET_07B },
	{ eSONG_S_SET_08A, eSONG_S_SET_08B },
	{ eSONG_S_SET_09A, eSONG_S_SET_09B }
};

// Address: 0x001D37F0
// The lists of songs for the ids from eSONG_RANDOM on
const RandomSongs g_randomSongChoices[3] = {
	{ 8, {
		eSONG_BOUNCE, eSONG_OLDIES, eSONG_LIKEIT, eSONG_LETMOM, eSONG_LOVELOVE,
		eSONG_SWEET, eSONG_THATS, eSONG_BABY_T, 0, 0
	} },
	{ 9, {
		eSONG_SCRAPPY, eSONG_INTENT, eSONG_MODEL, eSONG_BIRTHDAY, eSONG_BOKFRESH,
		eSONG_ROCKITON, eSONG_WHATBOUT, eSONG_POOMPOOM, eSONG_LATCHULA, 0
	} },
	{ 5, {
		eSONG_BUTTRFLY, eSONG_DEALER, eSONG_PATHETIC, eSONG_SNEAKMAN, eSONG_FUTURE,
		0, 0, 0, 0, 0
	} }
};

// Address: 0x001D3878
const FileMapping g_musicMapping[56] = {
	{ eSONG_TITLE, "D:\\Media\\Z_ADX\\BGM\\title.adx" },
	{ eSONG_CLEAR, "D:\\Media\\Z_ADX\\BGM\\clear.adx" },
	{ eSONG_G_OVER, "D:\\Media\\Z_ADX\\BGM\\g_over.adx" },
	{ eSONG_DJ_DEMO1, "D:\\Media\\Z_ADX\\BGM\\dj_demo1.adx" },
	{ eSONG_CLR_DJ1, "D:\\Media\\Z_ADX\\BGM\\clr_dj1.adx" },
	{ eSONG_GRACE, "D:\\Media\\Z_ADX\\BGM\\grace.adx" },
	{ eSONG_SET_04, "D:\\Media\\Z_ADX\\BGM\\set_04.adx" },
	{ eSONG_ENDING_S, "D:\\Media\\Z_ADX\\BGM\\ending_s.adx" },
	{ eSONG_ENDING_L, "D:\\Media\\Z_ADX\\BGM\\ending_l.adx" },
	{ eSONG_G_PARK, "D:\\Media\\Z_ADX\\BGM\\g_park.adx" },
	{ eSONG_AISLE10, "D:\\Media\\Z_ADX\\BGM\\aisle10.adx" },
	{ eSONG_ANSWER, "D:\\Media\\Z_ADX\\BGM\\answer.adx" },
	{ eSONG_BABY_T, "D:\\Media\\Z_ADX\\BGM\\baby_t.adx" },
	{ eSONG_BIRTHDAY, "D:\\Media\\Z_ADX\\BGM\\birthday.adx" },
	{ eSONG_BOKFRESH, "D:\\Media\\Z_ADX\\BGM\\bokfresh.adx" },
	{ eSONG_BOUNCE, "D:\\Media\\Z_ADX\\BGM\\bounce.adx" },
	{ eSONG_BUTTRFLY, "D:\\Media\\Z_ADX\\BGM\\buttrfly.adx" },
	{ eSONG_CONCEPT, "D:\\Media\\Z_ADX\\BGM\\concept.adx" },
	{ eSONG_DEALER, "D:\\Media\\Z_ADX\\BGM\\dealer.adx" },
	{ eSONG_FUTURE, "D:\\Media\\Z_ADX\\BGM\\future.adx" },
	{ eSONG_INTENT, "D:\\Media\\Z_ADX\\BGM\\intent.adx" },
	{ eSONG_KOTO, "D:\\Media\\Z_ADX\\BGM\\koto.adx" },
	{ eSONG_LATCHULA, "D:\\Media\\Z_ADX\\BGM\\latchula.adx" },
	{ eSONG_LETMOM, "D:\\Media\\Z_ADX\\BGM\\letmom.adx" },
	{ eSONG_LOVELOVE, "D:\\Media\\Z_ADX\\BGM\\lovelove.adx" },
	{ eSONG_MIC, "D:\\Media\\Z_ADX\\BGM\\mic.adx" },
	{ eSONG_MODEL, "D:\\Media\\Z_ADX\\BGM\\model.adx" },
	{ eSONG_OLDIES, "D:\\Media\\Z_ADX\\BGM\\oldies.adx" },
	{ eSONG_POOMPOOM, "D:\\Media\\Z_ADX\\BGM\\poompoom.adx" },
	{ eSONG_ROCKITON, "D:\\Media\\Z_ADX\\BGM\\rockiton.adx" },
	{ eSONG_SCRAPPY, "D:\\Media\\Z_ADX\\BGM\\scrappy.adx" },
	{ eSONG_SNEAKMAN, "D:\\Media\\Z_ADX\\BGM\\sneakman.adx" },
	{ eSONG_VICTORY, "D:\\Media\\Z_ADX\\BGM\\victory.adx" },
	{ eSONG_WHATBOUT, "D:\\Media\\Z_ADX\\BGM\\whatbout.adx" },
	{ eSONG_PATHETIC, "D:\\Media\\Z_ADX\\BGM\\pathetic.adx" },
	{ eSONG_LIKEIT, "D:\\Media\\Z_ADX\\BGM\\likeit.adx" },
	{ eSONG_SWEET, "D:\\Media\\Z_ADX\\BGM\\sweet.adx" },
	{ eSONG_THATS, "D:\\Media\\Z_ADX\\BGM\\thats.adx" },
	{ eSONG_GRACE2, "D:\\Media\\Z_ADX\\BGM\\grace.adx" },
	{ eSONG_S_SET_01A, "D:\\Media\\Z_ADX\\BGM\\s_set_01a.adx" },
	{ eSONG_S_SET_01B, "D:\\Media\\Z_ADX\\BGM\\s_set_01b.adx" },
	{ eSONG_S_SET_02A, "D:\\Media\\Z_ADX\\BGM\\s_set_02a.adx" },
	{ eSONG_S_SET_02B, "D:\\Media\\Z_ADX\\BGM\\s_set_02b.adx" },
	{ eSONG_S_SET_03A, "D:\\Media\\Z_ADX\\BGM\\s_set_03a.adx" },
	{ eSONG_S_SET_05A, "D:\\Media\\Z_ADX\\BGM\\s_set_05a.adx" },
	{ eSONG_S_SET_05B, "D:\\Media\\Z_ADX\\BGM\\s_set_05b.adx" },
	{ eSONG_S_SET_06, "D:\\Media\\Z_ADX\\BGM\\s_set_06.adx" },
	{ eSONG_SET_06, "D:\\Media\\Z_ADX\\BGM\\set_06.adx" },
	{ eSONG_S_SET_07A, "D:\\Media\\Z_ADX\\BGM\\s_set_07a.adx" },
	{ eSONG_S_SET_07B, "D:\\Media\\Z_ADX\\BGM\\s_set_07b.adx" },
	{ eSONG_S_SET_08A, "D:\\Media\\Z_ADX\\BGM\\s_set_08a.adx" },
	{ eSONG_S_SET_08B, "D:\\Media\\Z_ADX\\BGM\\s_set_08b.adx" },
	{ eSONG_S_SET_09A, "D:\\Media\\Z_ADX\\BGM\\s_set_09a.adx" },
	{ eSONG_S_SET_09B, "D:\\Media\\Z_ADX\\BGM\\s_set_09b.adx" },
	{ eSONG_S_SET_03B, "D:\\Media\\Z_ADX\\BGM\\s_set_03b.adx" },
	{ -1, 0 }
};

// Address: 0x001D3A38
const FileMapping g_voiceLineMapping[623] = {
	{ 1, "djse001.adx" },
	{ 2, "djse002.adx" },
	{ 3, "djse003.adx" },
	{ 4, "djse004.adx" },
	{ 5, "djse005.adx" },
	{ 6, "djse006.adx" },
	{ 7, "djse007.adx" },
	{ 8, "djse008.adx" },
	{ 9, "djse009.adx" },
	{ 10, "djse010.adx" },
	{ 11, "djse011.adx" },
	{ 12, "djse012.adx" },
	{ 13, "djse013.adx" },
	{ 14, "djse014.adx" },
	{ 15, "djse015.adx" },
	{ 16, "djse016.adx" },
	{ 17, "djse017.adx" },
	{ 18, "djse018.adx" },
	{ 19, "djse019.adx" },
	{ 20, "djse020.adx" },
	{ 21, "djse021.adx" },
	{ 22, "djse022.adx" },
	{ 23, "djse023.adx" },
	{ 24, "djse024.adx" },
	{ 25, "djse025.adx" },
	{ 26, "djse026.adx" },
	{ 27, "djse027.adx" },
	{ 28, "djse028.adx" },
	{ 29, "djse029.adx" },
	{ 30, "djse030.adx" },
	{ 31, "djse031.adx" },
	{ 32, "djse032.adx" },
	{ 33, "djse033.adx" },
	{ 34, "djse034.adx" },
	{ 35, "djse035.adx" },
	{ 36, "djse036.adx" },
	{ 37, "djse037.adx" },
	{ 38, "djse038.adx" },
	{ 39, "djse039.adx" },
	{ 40, "djse040.adx" },
	{ 41, "djse041.adx" },
	{ 42, "djse042.adx" },
	{ 43, "djse043.adx" },
	{ 44, "djse044.adx" },
	{ 45, "djse045.adx" },
	{ 46, "djse046.adx" },
	{ 47, "djse047.adx" },
	{ 48, "djse048.adx" },
	{ 49, "djse049.adx" },
	{ 50, "djse050.adx" },
	{ 51, "djse051.adx" },
	{ 52, "djse052.adx" },
	{ 53, "djse053.adx" },
	{ 54, "djse054.adx" },
	{ 55, "djse055.adx" },
	{ 56, "djse056.adx" },
	{ 57, "djse057.adx" },
	{ 58, "djse058.adx" },
	{ 59, "djse059.adx" },
	{ 60, "djse060.adx" },
	{ 61, "djse061.adx" },
	{ 62, "djse062.adx" },
	{ 63, "djse063.adx" },
	{ 64, "djse064.adx" },
	{ 65, "djse065.adx" },
	{ 66, "djse066.adx" },
	{ 67, "djse067.adx" },
	{ 68, "djse068.adx" },
	{ 69, "djse069.adx" },
	{ 70, "djse070.adx" },
	{ 71, "djse071.adx" },
	{ 72, "djse072.adx" },
	{ 73, "djse073.adx" },
	{ 74, "djse074.adx" },
	{ 75, "djse075.adx" },
	{ 76, "djse076.adx" },
	{ 77, "djse077.adx" },
	{ 78, "djse078.adx" },
	{ 79, "djse079.adx" },
	{ 80, "djse080.adx" },
	{ 81, "djse081.adx" },
	{ 82, "djse082.adx" },
	{ 83, "djse083.adx" },
	{ 84, "djse084.adx" },
	{ 85, "djse085.adx" },
	{ 86, "djse086.adx" },
	{ 87, "djse087.adx" },
	{ 88, "djse088.adx" },
	{ 89, "djse089.adx" },
	{ 90, "djse090.adx" },
	{ 91, "djse091.adx" },
	{ 92, "djse092.adx" },
	{ 93, "djse093.adx" },
	{ 94, "djse094.adx" },
	{ 95, "djse095.adx" },
	{ 96, "djse096.adx" },
	{ 97, "djse097.adx" },
	{ 98, "djse098.adx" },
	{ 99, "djse099.adx" },
	{ 100, "djse101_top.adx" },
	{ 101, "djse101_last.adx" },
	{ 102, "djse103_top.adx" },
	{ 103, "djse103_last.adx" },
	{ 104, "djse105_top.adx" },
	{ 105, "djse105_last.adx" },
	{ 106, "djse107_top.adx" },
	{ 107, "djse107_last.adx" },
	{ 108, "djse109_top.adx" },
	{ 109, "djse109_last.adx" },
	{ 110, "djse111_top.adx" },
	{ 111, "djse111_last.adx" },
	{ 112, "djse113_top.adx" },
	{ 113, "djse113_last.adx" },
	{ 114, "djse115_top.adx" },
	{ 0x73, "djse115_last.adx" },
	{ 0x74, "djse117_top.adx" },
	{ 0x75, "djse117_last.adx" },
	{ 0x76, "djse119_top.adx" },
	{ 0x77, "djse119_last.adx" },
	{ 0x78, "djse121_top.adx" },
	{ 0x79, "djse121_last.adx" },
	{ 0x7a, "djse123_top.adx" },
	{ 0x7b, "djse123_last.adx" },
	{ 0x7c, "djse125_top.adx" },
	{ 0x7d, "djse125_last.adx" },
	{ 0x7e, "djse127_top.adx" },
	{ 0x7f, "djse127_last.adx" },
	{ 0x80, "djse129_top.adx" },
	{ 0x81, "djse129_last.adx" },
	{ 0x82, "djse131_top.adx" },
	{ 0x83, "djse131_last.adx" },
	{ 0x84, "djse133_top.adx" },
	{ 0x85, "djse133_last.adx" },
	{ 0x86, "djse135_top.adx" },
	{ 0x87, "djse135_last.adx" },
	{ 0x88, "djse137_top.adx" },
	{ 0x89, "djse137_last.adx" },
	{ 0x8a, "djse139_top.adx" },
	{ 0x8b, "djse139_last.adx" },
	{ 0x8c, "djse141_top.adx" },
	{ 0x8d, "djse141_last.adx" },
	{ 0x8e, "djse143_top.adx" },
	{ 0x8f, "djse143_last.adx" },
	{ 0x90, "djse145_top.adx" },
	{ 0x91, "djse145_last.adx" },
	{ 0x92, "djse147_top.adx" },
	{ 0x93, "djse147_last.adx" },
	{ 0x94, "djse149_top.adx" },
	{ 0x95, "djse149_last.adx" },
	{ 0x96, "djse151_top.adx" },
	{ 0x97, "djse151_last.adx" },
	{ 0x98, "djse152.adx" },
	{ 0x99, "djse153.adx" },
	{ 0x9a, "djse154.adx" },
	{ 0x9b, "djse155.adx" },
	{ 0x9c, "djse156.adx" },
	{ 0x9d, "djse157.adx" },
	{ 0x9e, "djse158.adx" },
	{ 0x9f, "djse159.adx" },
	{ 0xa0, "djse160.adx" },
	{ 0xa1, "djse161.adx" },
	{ 0xa2, "djse162.adx" },
	{ 0xa3, "djse163.adx" },
	{ 0xa4, "djse164.adx" },
	{ 0xa5, "djse165.adx" },
	{ 0xa6, "djse166.adx" },
	{ 0xa7, "djse167.adx" },
	{ 0xa8, "djse169_top.adx" },
	{ 0xa9, "djse169_last.adx" },
	{ 0xaa, "djse171_top.adx" },
	{ 0xab, "djse171_last.adx" },
	{ 0xac, "djse172.adx" },
	{ 0xc8, "ev000.adx" },
	{ 0xc9, "ev001.adx" },
	{ 0xca, "ev002.adx" },
	{ 0xcb, "ev003.adx" },
	{ 0xcc, "ev004.adx" },
	{ 0xcd, "ev005.adx" },
	{ 0xce, "ev006.adx" },
	{ 0xcf, "ev007.adx" },
	{ 0xd0, "ev008.adx" },
	{ 0xd1, "ev009.adx" },
	{ 0xd2, "ev010.adx" },
	{ 0xd3, "ev011.adx" },
	{ 0xd4, "ev012.adx" },
	{ 0xd5, "ev013.adx" },
	{ 0xd6, "ev014.adx" },
	{ 0xd7, "ev015.adx" },
	{ 0xd8, "ev016.adx" },
	{ 0xd9, "ev017.adx" },
	{ 0xda, "ev018.adx" },
	{ 0xdb, "ev019.adx" },
	{ 0xdc, "ev020.adx" },
	{ 0xdd, "ev021.adx" },
	{ 0xde, "ev022.adx" },
	{ 0xdf, "ev023.adx" },
	{ 0xe0, "ev024.adx" },
	{ 0xe1, "ev025.adx" },
	{ 0xe2, "ev026.adx" },
	{ 0xe3, "ev027.adx" },
	{ 0xe4, "ev028.adx" },
	{ 0xe5, "ev029.adx" },
	{ 0xe6, "ev030.adx" },
	{ 0xe7, "ev031.adx" },
	{ 0xe8, "ev032.adx" },
	{ 0xe9, "ev033.adx" },
	{ 0xea, "ev034.adx" },
	{ 0xeb, "ev035.adx" },
	{ 0xec, "ev036.adx" },
	{ 0xed, "ev037.adx" },
	{ 0xee, "ev038.adx" },
	{ 0xef, "ev039.adx" },
	{ 0xf0, "ev040.adx" },
	{ 0xf1, "ev041.adx" },
	{ 0xf2, "ev042.adx" },
	{ 0xf3, "ev043.adx" },
	{ 0xf4, "ev044.adx" },
	{ 0xf5, "ev045.adx" },
	{ 0xf6, "ev046.adx" },
	{ 0xf7, "ev047.adx" },
	{ 0xf8, "ev048.adx" },
	{ 0xf9, "ev049.adx" },
	{ 0xfa, "ev050.adx" },
	{ 0xfb, "ev051.adx" },
	{ 0xfc, "ev052.adx" },
	{ 0xfd, "ev053.adx" },
	{ 0xfe, "ev054.adx" },
	{ 0xff, "ev055.adx" },
	{ 0x100, "ev056.adx" },
	{ 0x101, "ev057.adx" },
	{ 0x102, "ev058.adx" },
	{ 0x103, "ev059.adx" },
	{ 0x104, "ev060.adx" },
	{ 0x105, "ev061.adx" },
	{ 0x106, "ev062.adx" },
	{ 0x107, "ev063.adx" },
	{ 0x108, "ev064.adx" },
	{ 0x109, "ev065.adx" },
	{ 0x10a, "ev066.adx" },
	{ 0x10b, "ev067.adx" },
	{ 0x10c, "ev068.adx" },
	{ 0x10d, "ev069.adx" },
	{ 0x10e, "ev070.adx" },
	{ 0x10f, "ev071.adx" },
	{ 0x110, "ev072.adx" },
	{ 0x111, "ev073.adx" },
	{ 0x112, "ev074.adx" },
	{ 0x113, "ev075.adx" },
	{ 0x114, "ev076.adx" },
	{ 0x115, "ev077.adx" },
	{ 0x116, "ev078.adx" },
	{ 0x117, "ev079.adx" },
	{ 0x118, "ev080.adx" },
	{ 0x119, "ev081.adx" },
	{ 0x11a, "ev082.adx" },
	{ 0x11b, "ev083.adx" },
	{ 0x11c, "ev084.adx" },
	{ 0x11d, "ev085.adx" },
	{ 0x11e, "ev086.adx" },
	{ 0x11f, "ev087.adx" },
	{ 0x120, "ev088.adx" },
	{ 0x121, "ev089.adx" },
	{ 0x122, "ev090.adx" },
	{ 0x123, "ev091.adx" },
	{ 0x124, "ev092.adx" },
	{ 0x125, "ev093.adx" },
	{ 0x126, "ev094.adx" },
	{ 0x127, "ev095.adx" },
	{ 0x128, "ev096.adx" },
	{ 0x129, "ev097.adx" },
	{ 0x12a, "ev098.adx" },
	{ 0x12b, "ev099.adx" },
	{ 0x12c, "gjv001_01.adx" },
	{ 0x12d, "gjv001_02.adx" },
	{ 0x12e, "gjv001_03.adx" },
	{ 0x12f, "gjv001_04.adx" },
	{ 0x130, "gjv001_05.adx" },
	{ 0x131, "gjv001_06.adx" },
	{ 0x132, "gjv001_07.adx" },
	{ 0x133, "gjv001_08.adx" },
	{ 0x134, "gjv001_09.adx" },
	{ 0x135, "gjv001_10.adx" },
	{ 0x136, "gjv002_01.adx" },
	{ 0x137, "gjv002_02.adx" },
	{ 0x138, "gjv002_03.adx" },
	{ 0x139, "gjv002_04.adx" },
	{ 0x13a, "gjv002_05.adx" },
	{ 0x13b, "gjv002_06.adx" },
	{ 0x13c, "gjv003_01.adx" },
	{ 0x13d, "gjv003_02.adx" },
	{ 0x13e, "gjv003_03.adx" },
	{ 0x13f, "gjv004_01.adx" },
	{ 0x140, "gjv005_01.adx" },
	{ 0x141, "gjv005_02.adx" },
	{ 0x142, "gjv005_03.adx" },
	{ 0x143, "gjv006_01.adx" },
	{ 0x144, "gjv006_02.adx" },
	{ 0x145, "gjv007_01.adx" },
	{ 0x146, "gjv007_02.adx" },
	{ 0x147, "gjv007_03.adx" },
	{ 0x148, "gjv007_04.adx" },
	{ 0x149, "gjv007_05.adx" },
	{ 0x14a, "gjv007_06.adx" },
	{ 0x14b, "gjv007_07.adx" },
	{ 0x14c, "gjv008_01.adx" },
	{ 0x14d, "gjv008_02.adx" },
	{ 0x14e, "gjv008_03.adx" },
	{ 0x14f, "gjv008_04.adx" },
	{ 0x150, "gjv008_05.adx" },
	{ 0x151, "gjv008_06.adx" },
	{ 0x152, "gjv008_07.adx" },
	{ 0x153, "gjv008_08.adx" },
	{ 0x154, "gjv008_09.adx" },
	{ 0x155, "gjv009_01.adx" },
	{ 0x156, "gjv010_01.adx" },
	{ 0x157, "gjv011_01.adx" },
	{ 0x158, "gjv000.adx" },
	{ 0x159, "gjv000.adx" },
	{ 0x15a, "gjv000.adx" },
	{ 0x15b, "gjv000.adx" },
	{ 0x15c, "gjv000.adx" },
	{ 0x15d, "gjv000.adx" },
	{ 0x190, "djv001_02.adx" },
	{ 0x191, "djv001_03.adx" },
	{ 0x192, "djv001_04.adx" },
	{ 0x193, "djv001_05.adx" },
	{ 0x194, "djv001_06.adx" },
	{ 0x195, "djv001_07.adx" },
	{ 0x196, "djv001_08.adx" },
	{ 0x197, "djv001_09.adx" },
	{ 0x198, "djv001_10.adx" },
	{ 0x199, "djv001_11.adx" },
	{ 0x19a, "djv001_12.adx" },
	{ 0x19b, "djv001_13.adx" },
	{ 0x19c, "djv001_14.adx" },
	{ 0x19d, "djv001_15.adx" },
	{ 0x19e, "djv001_16.adx" },
	{ 0x19f, "djv001_17.adx" },
	{ 0x1a0, "djv002_01.adx" },
	{ 0x1a1, "djv002_02.adx" },
	{ 0x1a2, "djv002_03.adx" },
	{ 0x1a3, "djv002_04.adx" },
	{ 0x1a4, "djv003.adx" },
	{ 0x1a5, "djv004.adx" },
	{ 0x1a6, "djv005_01.adx" },
	{ 0x1a7, "djv005_02.adx" },
	{ 0x1a8, "djv006.adx" },
	{ 0x1a9, "djv007.adx" },
	{ 0x1aa, "djv008.adx" },
	{ 0x1ab, "djv009_01.adx" },
	{ 0x1ac, "djv009_02.adx" },
	{ 0x1ad, "djv009_03.adx" },
	{ 0x1ae, "djv009_04.adx" },
	{ 0x1af, "djv009_05.adx" },
	{ 0x1b0, "djv009_06.adx" },
	{ 0x1b1, "djv009_07.adx" },
	{ 0x1b2, "djv009_08.adx" },
	{ 0x1b3, "djv009_09.adx" },
	{ 0x1b4, "djv010.adx" },
	{ 0x1b5, "djv011.adx" },
	{ 0x1b6, "djv012_01.adx" },
	{ 0x1b7, "djv012_02.adx" },
	{ 0x1b8, "djv012_03.adx" },
	{ 0x1b9, "djv013_01.adx" },
	{ 0x1ba, "djv013_02.adx" },
	{ 0x1bb, "djv014.adx" },
	{ 0x1bc, "djv015_01.adx" },
	{ 0x1bd, "djv015_02.adx" },
	{ 0x1be, "djv015_03.adx" },
	{ 0x1bf, "djv016.adx" },
	{ 0x1c0, "djv017_01.adx" },
	{ 0x1c1, "djv017_02.adx" },
	{ 0x1c2, "djv017_03.adx" },
	{ 0x1c3, "djv018.adx" },
	{ 0x1c4, "djv019_01.adx" },
	{ 0x1c5, "djv019_02.adx" },
	{ 0x1c6, "djv020.adx" },
	{ 0x1c7, "djv021_01.adx" },
	{ 0x1c8, "djv021_02.adx" },
	{ 0x1c9, "djv021_03.adx" },
	{ 0x1ca, "djv021_04.adx" },
	{ 0x1cb, "djv021_05.adx" },
	{ 0x1cc, "djv022_01adx" },
	{ 0x1cd, "djv022_02adx" },
	{ 0x1ce, "djv023.adx" },
	{ 0x1cf, "djv024.adx" },
	{ 0x1d0, "djv025_01.adx" },
	{ 0x1d1, "djv025_02.adx" },
	{ 0x1d2, "djv026.adx" },
	{ 0x1d3, "djv027_01.adx" },
	{ 0x1d4, "djv027_02.adx" },
	{ 0x1d5, "djv028_01.adx" },
	{ 0x1d6, "djv028_02.adx" },
	{ 0x1d7, "djv028_03.adx" },
	{ 0x1d8, "djv028_04.adx" },
	{ 0x1d9, "djv029_01.adx" },
	{ 0x1da, "djv029_02.adx" },
	{ 0x1db, "djv029_03.adx" },
	{ 0x1dc, "djv029_04.adx" },
	{ 0x1dd, "djv029_05.adx" },
	{ 0x1de, "djv029_06.adx" },
	{ 0x1df, "djv029_07.adx" },
	{ 0x1e0, "djv029_08.adx" },
	{ 0x1e1, "djv030_01.adx" },
	{ 0x1e2, "djv030_02.adx" },
	{ 0x1e3, "djv030_03.adx" },
	{ 0x1e4, "djv031_01.adx" },
	{ 0x1e5, "djv031_02.adx" },
	{ 0x1e6, "djv032_01.adx" },
	{ 0x1e7, "djv032_02.adx" },
	{ 0x1e8, "djv032_03.adx" },
	{ 0x1e9, "djv032_04.adx" },
	{ 0x1ea, "djv033.adx" },
	{ 0x1eb, "djv034_01.adx" },
	{ 0x1ec, "djv034_02.adx" },
	{ 0x1ed, "djv035_01.adx" },
	{ 0x1ee, "djv035_02.adx" },
	{ 0x1ef, "djv036_01.adx" },
	{ 0x1f0, "djv036_02.adx" },
	{ 0x1f1, "djv037_01.adx" },
	{ 0x1f2, "djv037_02.adx" },
	{ 0x1f3, "djv038_01.adx" },
	{ 0x1f4, "djv038_02.adx" },
	{ 0x1f5, "djv039_01.adx" },
	{ 0x1f6, "djv039_02.adx" },
	{ 0x1f7, "djv040.adx" },
	{ 0x1f8, "djv041_01.adx" },
	{ 0x1f9, "djv041_02.adx" },
	{ 0x1fa, "djv041_03.adx" },
	{ 0x1fb, "djv041_04.adx" },
	{ 0x1fc, "djv041_05.adx" },
	{ 0x1fd, "djv041_06.adx" },
	{ 0x1fe, "djv042_01.adx" },
	{ 0x1ff, "djv042_02.adx" },
	{ 0x200, "djv043_01.adx" },
	{ 0x201, "djv043_02.adx" },
	{ 0x202, "djv043_03.adx" },
	{ 0x203, "djv043_04.adx" },
	{ 0x204, "djv044_01.adx" },
	{ 0x205, "djv044_02.adx" },
	{ 0x206, "djv045_01.adx" },
	{ 0x207, "djv045_02.adx" },
	{ 0x208, "djv046_01.adx" },
	{ 0x209, "djv046_02.adx" },
	{ 0x20a, "djv046_03.adx" },
	{ 0x20b, "djv046_04.adx" },
	{ 0x20c, "djv047.adx" },
	{ 0x20d, "djv048_01.adx" },
	{ 0x20e, "djv048_02.adx" },
	{ 0x20f, "djv049_01.adx" },
	{ 0x210, "djv049_02.adx" },
	{ 0x211, "djv049_03.adx" },
	{ 0x212, "djv049_04.adx" },
	{ 0x213, "djv049_05.adx" },
	{ 0x214, "djv050.adx" },
	{ 0x215, "djv051_01.adx" },
	{ 0x216, "djv051_02.adx" },
	{ 0x217, "djv051_03.adx" },
	{ 0x218, "djv051_04.adx" },
	{ 0x219, "djv052.adx" },
	{ 0x21a, "djv053.adx" },
	{ 0x21b, "djv054_01.adx" },
	{ 0x21c, "djv054_02.adx" },
	{ 0x21d, "djv054_03.adx" },
	{ 0x21e, "djv054_04.adx" },
	{ 0x21f, "djv054_05.adx" },
	{ 0x220, "djv055_01.adx" },
	{ 0x221, "djv055_02.adx" },
	{ 0x222, "djv055_03.adx" },
	{ 0x223, "djv056.adx" },
	{ 0x224, "djv057.adx" },
	{ 0x225, "djv058_01.adx" },
	{ 0x226, "djv058_02.adx" },
	{ 0x227, "djv059_01.adx" },
	{ 0x228, "djv059_02.adx" },
	{ 0x229, "djv060.adx" },
	{ 0x22a, "djv061_01.adx" },
	{ 0x22b, "djv061_02.adx" },
	{ 0x22c, "djv061_03.adx" },
	{ 0x22d, "djv061_04.adx" },
	{ 0x22e, "djv061_05.adx" },
	{ 0x22f, "djv061_06.adx" },
	{ 0x230, "djv061_07.adx" },
	{ 0x231, "djv061_08.adx" },
	{ 0x232, "djv061_09.adx" },
	{ 0x233, "djv061_10.adx" },
	{ 0x234, "djv062.adx" },
	{ 0x235, "djv063.adx" },
	{ 0x236, "djv064.adx" },
	{ 0x237, "djv065.adx" },
	{ 0x238, "djv066.adx" },
	{ 0x239, "djv067.adx" },
	{ 0x23a, "djv068_01.adx" },
	{ 0x23b, "djv068_02.adx" },
	{ 0x23c, "djv069_01.adx" },
	{ 0x23d, "djv069_02.adx" },
	{ 0x23e, "djv070_01.adx" },
	{ 0x23f, "djv070_02.adx" },
	{ 0x240, "djv071_01.adx" },
	{ 0x241, "djv071_02.adx" },
	{ 0x242, "djv072.adx" },
	{ 0x243, "djv073.adx" },
	{ 0x244, "djv074_01.adx" },
	{ 0x245, "djv074_02.adx" },
	{ 0x246, "djv075.adx" },
	{ 0x247, "djv076_01.adx" },
	{ 0x248, "djv076_02.adx" },
	{ 0x249, "djv076_03.adx" },
	{ 0x24a, "djv077_01.adx" },
	{ 0x24b, "djv077_02.adx" },
	{ 0x24c, "djv077_03.adx" },
	{ 0x24d, "djv077_04.adx" },
	{ 0x24e, "djv077_05.adx" },
	{ 0x24f, "djv077_06.adx" },
	{ 0x250, "djv077_07.adx" },
	{ 0x251, "djv077_08.adx" },
	{ 0x252, "djv077_09.adx" },
	{ 0x253, "djv077_10.adx" },
	{ 0x254, "djv078_01.adx" },
	{ 0x255, "djv078_02.adx" },
	{ 0x256, "djv078_03.adx" },
	{ 0x257, "djv079_01.adx" },
	{ 0x258, "djv079_02.adx" },
	{ 0x259, "djv080.adx" },
	{ 0x25a, "djv081.adx" },
	{ 0x25b, "djv082.adx" },
	{ 0x25c, "djv083.adx" },
	{ 0x25d, "djv084_01.adx" },
	{ 0x25e, "djv084_02.adx" },
	{ 0x25f, "djv084_03.adx" },
	{ 0x260, "djv084_04.adx" },
	{ 0x261, "djv085_01.adx" },
	{ 0x262, "djv085_02.adx" },
	{ 0x263, "djv085_03.adx" },
	{ 0x264, "djv085_04.adx" },
	{ 0x265, "djv085_05.adx" },
	{ 0x266, "djv086.adx" },
	{ 0x267, "djv094.adx" },
	{ 0x268, "djv099_01.adx" },
	{ 0x269, "djv099_02.adx" },
	{ 0x26a, "djv099_03.adx" },
	{ 0x26b, "djv099_04.adx" },
	{ 0x26c, "djv099_05.adx" },
	{ 0x26d, "djv099_06.adx" },
	{ 0x26e, "djv099_07.adx" },
	{ 0x26f, "djv100_01.adx" },
	{ 0x270, "djv100_02b.adx" },
	{ 0x271, "djv101.adx" },
	{ 0x272, "djv102.adx" },
	{ 0x273, "djv103_01.adx" },
	{ 0x274, "djv103_02.adx" },
	{ 0x275, "djv103_03.adx" },
	{ 0x276, "djv104_01.adx" },
	{ 0x277, "djv104_02.adx" },
	{ 0x278, "djv105_01.adx" },
	{ 0x279, "djv105_02.adx" },
	{ 0x27a, "djv106_01.adx" },
	{ 0x27b, "djv106_02.adx" },
	{ 0x27c, "djv107_0.adx" },
	{ 0x27d, "djv111_01.adx" },
	{ 0x27e, "djv111_02.adx" },
	{ 0x27f, "djv111_03.adx" },
	{ 0x280, "djv112_0.adx" },
	{ 0x281, "djv000_0.adx" },
	{ 0x282, "djv000_0.adx" },
	{ 0x283, "djv000_0.adx" },
	{ 0x284, "djv000_0.adx" },
	{ 0x285, "djv000_0.adx" },
	{ 0x286, "djv000_0.adx" },
	{ 0x287, "djv000_0.adx" },
	{ 0x288, "djv000_0.adx" },
	{ 0x289, "djv000_0.adx" },
	{ 0x28a, "djv000_0.adx" },
	{ 0x28b, "djv000_0.adx" },
	{ 0x28c, "djv000_0.adx" },
	{ 0x28d, "djv000_0.adx" },
	{ 0x28e, "djv000_0.adx" },
	{ 0x28f, "djv000_0.adx" },
	{ 0x290, "djv000_0.adx" },
	{ 0x291, "djv000_0.adx" },
	{ 0x292, "djv000_0.adx" },
	{ 0x293, "djv000_0.adx" },
	{ 0x294, "djv000_0.adx" },
	{ 0x295, "djv000_0.adx" },
	{ 0x296, "djv000_0.adx" },
	{ 0x297, "djv000_0.adx" },
	{ 0x298, "djv000_0.adx" },
	{ 0x299, "djv000_0.adx" },
	{ 0x29a, "djv000_0.adx" },
	{ 0x29b, "djv000_0.adx" },
	{ 0x29c, "djv000_0.adx" },
	{ 0x29d, "djv000_0.adx" },
	{ 0x29e, "djv000_0.adx" },
	{ 0x29f, "djv000_0.adx" },
	{ 0x2a0, "djv000_0.adx" },
	{ 0x2a1, "djv000_0.adx" },
	{ 0x2a2, "djv000_0.adx" },
	{ 0x2a3, "djv000_0.adx" },
	{ 0x2a4, "djv000_0.adx" },
	{ 0x2a5, "djv000_0.adx" },
	{ 0x2a6, "djv000_0.adx" },
	{ 0x2a7, "djv000_0.adx" },
	{ 0x2a8, "djv000_0.adx" },
	{ 0x2a9, "djv000_0.adx" },
	{ 0x2aa, "djv000_0.adx" },
	{ 0x2ab, "djv000_0.adx" },
	{ 0x2ac, "djv000_0.adx" },
	{ 0x2ad, "djv000_0.adx" },
	{ 0x2ae, "djv000_0.adx" },
	{ 0x2af, "djv000_0.adx" },
	{ 0x2b0, "djv000_0.adx" },
	{ 0x2b1, "djv000_0.adx" },
	{ 0x2b2, "djv000_0.adx" },
	{ 0x2b3, "djv000_0.adx" },
	{ 0x2b4, "djv000_0.adx" },
	{ 0x2b5, "djv000_0.adx" },
	{ 0x2b6, "djv000_0.adx" },
	{ 0x2b7, "djv000_0.adx" },
	{ 0x2b8, "djv000_0.adx" },
	{ 0x2b9, "djv000_0.adx" },
	{ 0x2ba, "djv000_0.adx" },
	{ 0x2bb, "djv000_0.adx" },
	{ -1, 0 }
};

// Address: 0x001D4DB0
const FileMapping g_soundEffectMapping[17] = {
	{ 0, "D:\\Media\\Z_ADX\\Env\\effect_005.adx" },
	{ 1, "D:\\Media\\Z_ADX\\Env\\effect_006.adx" },
	{ 2, "D:\\Media\\Z_ADX\\Env\\effect_007.adx" },
	{ 3, "D:\\Media\\Z_ADX\\Env\\effect_008.adx" },
	{ 4, "D:\\Media\\Z_ADX\\Env\\effect_009.adx" },
	{ 5, "D:\\Media\\Z_ADX\\Env\\effect_010.adx" },
	{ 6, "D:\\Media\\Z_ADX\\Env\\effect_011.adx" },
	{ 7, "D:\\Media\\Z_ADX\\Env\\effect_012.adx" },
	{ 8, "D:\\Media\\Z_ADX\\Env\\effect_013.adx" },
	{ 9, "D:\\Media\\Z_ADX\\Env\\effect_014.adx" },
	{ 10, "D:\\Media\\Z_ADX\\Env\\effect_015.adx" },
	{ 11, "D:\\Media\\Z_ADX\\Env\\effect_016.adx" },
	{ 12, "D:\\Media\\Z_ADX\\Env\\effect_017.adx" },
	{ 13, "D:\\Media\\Z_ADX\\Env\\effect_018.adx" },
	{ 14, "D:\\Media\\Z_ADX\\Env\\effect_019.adx" },
	{ 15, "D:\\Media\\Z_ADX\\Env\\effect_020.adx" },
	{ -1, 0 }
};

// Address: 0x002588E0
// Unused
DWORD g_unusedAdxWords[4] = { 0 };

// Address: 0x002588F0
char g_voiceLinePathBuf[260] = { 0 };

// Address: 0x002589F4
ISoundSystem * g_soundSystem = 0;
