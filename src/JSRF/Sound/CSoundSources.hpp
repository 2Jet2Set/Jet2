/* JSRF Decompilation: JSRF/Sound/CSoundSources.hpp
The sound sources of a mission (the action 0xEA, MusicAndVoiceLines): the mission makes it, its commands add sources, and
the nearest one plays through the ADX stream manager. */

#ifndef MISSIONMANAGERCHILD_0XEA_HPP
#define MISSIONMANAGERCHILD_0XEA_HPP

#include "../Event/Action.hpp"

// A sound source that the child 0xEA keeps: a place, the distances between which its volume
// falls, and the sound effect to play
struct SoundSource {
	D3DVECTOR position;
	float     nearDistance; // 0x0C, full volume up to here
	float     farDistance;  // 0x10, silent from here
	int       soundId;      // 0x14
};

// The child 0xEA (vtable 0x1D7778, 0x410 bytes): up to 30 sound sources, sorted by their
// distance to the camera; the nearest one plays as the sound effect of the ADX stream manager.
struct CSoundSources : CActBase {
	DWORD           reserved_MAYBE;
	SoundSource sources[30];    // 0x48
	float           distances[30];  // 0x318
	UINT            order[30];      // 0x390, source numbers sorted by distance
	UINT            count;          // 0x408
	int             playingId;      // 0x40C, the sound effect that is playing, -1 for none

	CSoundSources(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CSoundSources();
	virtual void Exec0Default();
	virtual void Exec0Event();
	// the other passes call Exec0Event (inline, folded into 0x00023F10)
	void Exec0CoveredPause()   { Exec0Event(); }
	void Exec0FreezeCam()      { Exec0Event(); }
	void Exec0UncoveredPause() { Exec0Event(); }

	void AddSource(int entry, D3DVECTOR * place, float nearDistance, float farDistance);
	void QuickSortDistances(int descending, int lo, int hi);
	int  SortSourcesByDistance();
};

#endif
