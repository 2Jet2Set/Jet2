/* JSRF Decompilation: JSRF/Menu/CharacterPortraits.hpp
Declarations for the object at 0x00115900 (see CharacterPortraits.cpp): the tail of
the mission menu's overlay actions (CCharacterPortraits, CScrollingText), the ADX stream
manager and the music and voice-line helpers.
*/

#ifndef CHARACTERPORTRAITS_HPP
#define CHARACTERPORTRAITS_HPP

#include <string.h>
#include "CharacterGridMenu.hpp" // Progress, Motion, FileGet, rint
#include "../Effect/CLensFlare.hpp" // Progress, LightStack
#include "../../MUSASHI/MMatrix.hpp"
#include "../Files/SaveData.hpp"

extern D3DVECTOR g_defaultPosition_MAYBE;

float TextStringWidth(float scale, char * text);
void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);

// The mission menu (also declared in PauseScreen.hpp, which defines the
// classes CCharacterPortraits and CScrollingText only as far as their constructors).
#include "CPauseScreen.hpp"

#include "CCharacterPortraits.hpp"

#include "../Hud/CScrollingText.hpp"

// CRI ADX middleware (headers cri_adxt.h and cri_xpts.h)
#include "../Sound/CTrtADXStreamManagerXbox.hpp"
typedef int Sint32;
	extern "C" ADXT ADXT_Create(Sint32 maxnch, void * work, Sint32 worksize);
	extern "C" void ADXT_Destroy(ADXT adxt);
	extern "C" void ADXT_Stop(ADXT adxt);
	extern "C" void ADXT_Pause(ADXT adxt, Sint32 sw);
	extern "C" void ADXT_SetAutoRcvr(ADXT adxt, Sint32 rmode);
	extern "C" void ADXT_SetLpFlg(ADXT adxt, int flg);
	extern "C" void ADXT_SetWaitPlayStart(ADXT adxt, Sint32 flg);
	extern "C" Sint32 ADXT_GetNumSmplObuf(ADXT adxt, Sint32 chno);
	extern "C" Sint32 ADXT_GetErrCode(ADXT adxt);
	extern "C" Sint32 ADXT_GetStat(ADXT adxt);
	extern "C" void ADXT_SetOutVol(ADXT adxt, Sint32 vol);
	extern "C" void ADXT_StartFname(ADXT adxt, char * fname);

// A file of the ADX tables musicMapping, voiceLineMapping and soundEffectMapping, ended by id -1
struct FileMapping {
	int    id;
	char * path;
};
extern const FileMapping musicMapping[56];
extern const FileMapping voiceLineMapping[623];
extern const FileMapping soundEffectMapping[17];
extern char g_voiceLinePathBuf[121];
void ShowProblemWithDisc();
extern "C" void AdxxbShutdownThread();
extern "C" void FinishAdxDevices();

int  ShutdownAdx();
void FadeOutMusic(UINT seconds);
void pauseMusicVoiceStreams(BOOL paused);
void PauseThirdADXTrack(Sint32 paused);
void SwitchMusic(int prepare);
UINT GetMusicState();
void StopThirdADXTrack();
void stopAdx1();
void StopVoiceLines();
UINT GetJingleState();
UINT GetVoiceLine1State();
void StopEffectStream();
void SetEffectVolume(float volume);
void ResumeVoiceStream(BOOL index);
UINT GetVoiceLineState(int which);
void FadeStream(int slot, UINT mode, float target, UINT frames);

// The songs of the music numbers 100 and up: the one that plays and the one that plays when
// the flag at 0x108 of the manager is set; g_stageSongs is the entry of the number 100
struct StageSongs {
	int normal;
	int alternative;
};
extern const StageSongs g_stageSongs[];
// The music numbers 0x50 to 0x5F pick one of up to ten songs at random: g_randomSongChoices is the entry of 0x50
struct RandomSongs {
	UINT count;
	int  songs[10];
};
extern const RandomSongs g_randomSongChoices[];

#endif
