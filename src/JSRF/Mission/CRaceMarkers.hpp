/* JSRF Decompilation: JSRF/Mission/CRaceMarkers.hpp
Declarations for the object at 0x0010ABD0 (see CRaceMarkers.cpp): the action
CRaceMarkers (vtable 0x001D20E0, 16 slots), the row of up to four
player markers that shows how far each player has got in a race: for each player a coloured
sprite, the icon of the character and a progress value (the section of the lap path over its
length), laid out by the number of players. A relative of CPlayerBadges
(CPlayerBadges).

*/

#ifndef CRACEMARKERS_HPP
#define CRACEMARKERS_HPP

#include "../Effect/EffectModel.hpp"   // Progress, Progress, Motion, FileGet, the matrix functions
#include "RacePathManager.hpp"   // g_RacePathManager, CSysRacePathManagerMember

#include "CMission.hpp"   // CMission, MissionBinLayout
#include "../Player/CPlayer.hpp"   // CPlayer, CPlayerInput (the player state)
extern ePLAYERCHARID someCharIdMapping[24];
// Icons of the characters by character id
extern UINT charIdToIcon_MAYBE[24];

// The object at 0x001EB938: the player and the team of the ball
#include "../Player/CCarriedBall.hpp"
// The folded body GetSecondDWORDMember (0x000149E0), called on the same object
// Layout: stand-in (a class made up to call a folded getter on g_CarriedBall)
struct CarriedBallFolded {
	DWORD GetSecondDWORDMember();
};

// One marker (0x28 bytes)
struct RaceMarker {
	Progress * sprite;      // 0x00, FileGet(eFILETYPE_SPRNORM, 0, 1, 0x88 + kind - 1), the plate
	Progress *       icon;        // 0x04, FileGet(eFILETYPE_CHARICON, ...)
	Motion * animation;   // 0x08, FileGet(eFILETYPE_SPRNORM, 0, 2, n): of the plate
	void *           iconAnim;    // 0x0C, FileGet(eFILETYPE_SPRNORM, 0, 2, n): of the icon
	D3DCOLOR         colour;      // 0x10
	int              kind;        // 0x14, 0 none, 1-6: which plate
	int              slot;        // 0x18, 1 and 2 tint the plate
	int              character;   // 0x1C, id of the character, -1 none
	UINT             player;      // 0x20, the controller index of the player
	float            progress;    // 0x24, section of the path over its length
};

struct CRaceMarkers : CActBase {
	RaceMarker   markers[4];     // 0x44
	Progress * frameA;         // 0xE4, FileGet(eFILETYPE_SPRNORM, 0, 1, 0x8F), drawn first
	Progress * frameB;         // 0xE8, FileGet(eFILETYPE_SPRNORM, 0, 1, 0xEF), drawn last
	float            position[3];    // 0xEC, (-32, 24, 1220)
	int              phase;          // 0xF8, 0 counts the players, 1 makes the markers, 2 follows the progress
	int              layout;         // 0xFC, 0 or 1: which animations
	eACTID           ownerId;        // 0x100, constructor argument 4
	float            yOffset;        // 0x104
	DWORD            unused_0x108;
	DWORD            versusMode_MAYBE;      // global 0x1B6
	DWORD            versusOption_MAYBE;      // global 0x1B8
	DWORD            gameKind_MAYBE;      // global 0x1BA, the kind of game
	int              players;        // 0x118, number of markers to show
	float            leader;         // 0x11C, progress of the team's player, -1 none
	int              leaderPlayer;   // 0x120, -1 none
	int              leaderTeam;     // 0x124, -1 none

	CRaceMarkers(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId);   // 0x0010ABD0
	virtual ~CRaceMarkers();                  // 0x0010AF00, scalar deleting destructor 0x0010B720
	virtual void Exec0Default();                                   // 0x0010AF10
	virtual void DrawListDefault(unsigned phase);                // 0x0010B430

	// Inline slots (the Exec0 passes of the other states call Exec0Default)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
};

#endif
