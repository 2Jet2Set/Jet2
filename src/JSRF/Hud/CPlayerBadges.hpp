/* JSRF Decompilation: JSRF/Hud/CPlayerBadges.hpp
Declarations for the object at 0x0010C280 (see CPlayerBadges.cpp): the action
CPlayerBadges (vtable 0x001D22E0, 16 slots), the row of up to four
player badges of the mission manager: for each player a coloured sprite, the icon of the
character and a number of two digits (a score or a count of tags), laid out by the number
of players.
*/

#ifndef CPLAYERBADGES_HPP
#define CPLAYERBADGES_HPP

#include "CTickGauge.hpp"   // the quad object, the tables of glyphs, g_alphaBlendEnabled
#include "../Stage/CSysTagManager.hpp"   // g_lpTagManager
#include "../Effect/CLensFlare.hpp"   // Progress, LightStack

// The score of a player (cdecl, CClearScreen)
UINT PlayerFlagCount(UINT playerIndex);
// Limits x to min..max (fastcall, 0x0014CC60)
int __fastcall clamp(int x, int min, int max);
// Icons of the characters by character id
extern UINT charIdToIcon_MAYBE[24];

// The mission, the race state and the player records it reads (RaceMission, RacePlayerState, RacePlayer)
#include "../Mission/CRaceMarkers.hpp"
extern ePLAYERCHARID someCharIdMapping[24];
// A sprite file by offset: the texture of its mesh
// Layout: stand-in (three views of a sprite file by offset that nothing uses)
struct SpriteTexture_MAYBE {
	BYTE pad_0x00[0x10];
	int  texture;               // 0x10
};
struct SpriteMesh_MAYBE {
	BYTE              pad_0x00[0x0C];
	SpriteTexture_MAYBE * unused_0x0C;
};
struct SpriteFile_MAYBE {
	void *         vtable;
	void *         unused_0x04;
	SpriteMesh_MAYBE * mesh;       // 0x08
};

// The places of the badges: three floats per (badge + 4 * layout), twelve bytes each
extern const float g_badgePlateOffsets[][3];
extern const float g_badgeIconOffsets[][3];

// One badge (0x104 bytes)
struct PlayerBadge {
	float           position[6];    // 0x00, two places from the table at 0x001D2160 / 0x001D2220: the number's plate and the icon
	DWORD           pad_0x18[3];
	MenuVertex  digits[2][4];   // 0x24, the two digits of the number
	Progress * sprite;        // 0xE4, FileGet(eFILETYPE_SPRNORM, 0, 1, 0x81 + type), the plate
	Progress * icon;          // 0xE8, FileGet(eFILETYPE_CHARICON, ...)
	int             character;      // 0xEC, id of the character, -1 none
	D3DCOLOR        colour;         // 0xF0
	int             number;         // 0xF4, 0 to 99
	int             type;           // 0xF8, 0 none, 1-5 and 7: which plate
	int             kind;           // 0xFC, 1 and 2 tint the plate
	UINT            player;         // 0x100, the controller index of the player
};

struct CPlayerBadges : CActBase {
	CQuadBatch *   quad;           // 0x44, g_drawFactory slot 0x24 (kind 8)
	DWORD           unused_0x48;
	PlayerBadge       badges[4];      // 0x4C
	int             texIndex;       // 0x45C, FileGet(eFILETYPE_SPRNORM, 0, 0, 0)
	int             layout;         // 0x460, row of the table of places
	DWORD           foundCount_MAYBE;
	DWORD           shownFlag_MAYBE;
	int             phase;          // 0x46C, 0 counts the players, 1 makes the badges, 2 follows the numbers
	DWORD           versusMode_MAYBE;      // global 0x1B6, where the number comes from (2 and 5: score, 3: tags)
	DWORD           versusOption_MAYBE;      // global 0x1B8
	DWORD           gameKind_MAYBE;      // global 0x1BA, the kind of game
	int             players;        // 0x47C, number of badges to show
	float           position[3];    // 0x480
	eACTID          ownerId;        // 0x48C, constructor argument 4

	CPlayerBadges(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId);   // 0x0010C2B0
	virtual ~CPlayerBadges();                  // 0x0010C5B0, scalar deleting destructor 0x0010CF50
	virtual void Exec0Default();                                   // 0x0010C610
	virtual void DrawListDefault(unsigned phase);                // 0x0010CA60

	// The remainder of a division by ten (a method that does not use this); the last digit of a number
	int RemainderOfTen(int number);                                 // 0x0010C280

	// Inline slots (the Exec0 passes of the other states call Exec0Default)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
};

#endif
