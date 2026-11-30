/* JSRF Decompilation: JSRF/Sound/MusicAndVoiceLines.hpp
Declarations for the music and voice-line functions of the ADX stream manager's object
(CTrtADXStreamManagerXbox.cpp; CTrtADXStreamManagerXbox is declared in CharacterPortraits.hpp) and for the
sound sources (CSoundSources.cpp; the child 0xE9 is in CVoiceQueue.hpp).
*/

#ifndef MUSICANDVOICELINES_HPP
#define MUSICANDVOICELINES_HPP

#include "../Menu/CharacterPortraits.hpp"

// The second interface of the sound system, which hands out its IDirectSound
#include "../../MUSASHI/ISoundDirectSound.hpp"
#include "../../MUSASHI/CSoundManager.hpp"
extern ISoundSystem * g_soundCOM_MAYBE;
extern const IID g_directSound8;
extern const IID g_iidSoundDirectSound;

#include <xtl.h>

	extern "C" void initAdxDevices(UINT * settings_MAYBE);
extern "C" void ADXXB_SetupSound(void * directSound_MAYBE);
extern "C" void ADXM_SetupThrd_MAYBE(int priority_MAYBE);
extern "C" void AdxxbSetupThrd();

HRESULT StartADX();
void PlaySong(int id, int fadeIn, int fadeOut);
void StartJingle(int id, UINT frames);
void playVoiceLine(UINT voiceLineId);
void PlayStreamEffect(int id);
void RestartVoiceStream(BOOL slot, int id);
void setMusic(int id, UINT mode);

#include "CSoundSources.hpp"

// The table of the sound effects of the sound sources (12 bytes each; the first dword is the sound)
struct SourceSound {
	int soundId;
	float nearDistance;
	float farDistance;
};
extern SourceSound g_sourceSounds[];
float       __fastcall vDist(D3DVECTOR * u, D3DVECTOR * v);

void AddSoundSource(int entry, D3DVECTOR * place, float nearDistance, float farDistance);
void ClearSoundSources();

#endif
