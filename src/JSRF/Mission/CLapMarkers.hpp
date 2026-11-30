/* JSRF Decompilation: JSRF/Mission/CLapMarkers.hpp
Declarations for the object at 0x0010B740 (see CLapMarkers.cpp): the action
CLapMarkers (vtable 0x001D2120, 16 slots), the row of up to four player
markers that shows how far each player has got in a race, in its older form: the fields of the
four markers are four arrays (CRaceMarkers of CRaceMarkers has an array of
markers), and the progress is counted in laps of the whole race.

*/

#ifndef CLAPMARKERS_HPP
#define CLAPMARKERS_HPP

#include "CRaceMarkers.hpp"   // RaceMission, RacePlayerState, RacePlayer, someCharIdMapping, charIdToIcon_MAYBE

// Limits x to min..max (fastcall, 0x0014CC60)
int __fastcall clamp(int x, int min, int max);

// The block that FillPauseSummary fills from the mission; the fifth of its pause options is the number of laps
#include "MissionStats.hpp"
void FillPauseSummary(struct MissionStats * out);

struct CLapMarkers : CActBase {
	Progress * sprites[4];     // 0x44, FileGet(eFILETYPE_SPRNORM, 0, 1, 0x88 + kind - 1), the plate
	Progress *       icons[4];       // 0x54, FileGet(eFILETYPE_CHARICON, ...)
	Motion * animations[4];  // 0x64, FileGet(eFILETYPE_SPRNORM, 0, 2, n): of the plate
	void *           iconAnims[4];   // 0x74, FileGet(eFILETYPE_SPRNORM, 0, 2, n): of the icon
	float            progress[4];    // 0x84, how far the player has got, 0 to 1
	D3DCOLOR         colours[4];     // 0x94
	Progress * frame;          // 0xA4, FileGet(eFILETYPE_SPRNORM, 0, 1, 0x8F)
	DWORD            unused_0xA8;
	float            position[3];    // 0xAC, (-32, 24, 1220)
	UINT             laps;           // 0xB8, the laps of the race (3 when the mission has none)
	int              kinds[4];       // 0xBC, 0 none, 1-6: which plate
	int              slots[4];       // 0xCC, 1 and 2 tint the plate
	int              characters[4];  // 0xDC, id of the character
	UINT             players[4];     // 0xEC, the controller index of the player
	int              layout;         // 0xFC, 0 or 1: which animations
	eACTID           ownerId;        // 0x100, constructor argument 4
	float            yOffset;        // 0x104
	int              phase;          // 0x108, 0 counts the players, 1 makes the markers, 2 follows the progress
	DWORD            versusMode_MAYBE;      // global 0x1B6
	DWORD            versusOption_MAYBE;      // global 0x1B8
	DWORD            gameKind_MAYBE;      // global 0x1BA, the kind of game
	UINT             playerCount;    // 0x118, number of markers to show
	float            raceLength;     // 0x11C, the length of the lap times the laps

	CLapMarkers(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId);   // 0x0010B740
	virtual ~CLapMarkers();                  // 0x0010BA40, scalar deleting destructor 0x0010C260
	virtual void Exec0Default();                                   // 0x0010BA50
	virtual void DrawListDefault(unsigned phase);                // 0x0010BF90

	// Inline slots (the Exec0 passes of the other states call Exec0Default)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
};

#endif
