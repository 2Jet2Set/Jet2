/* JSRF Decompilation: JSRF/Player/PlayerMethodsTwo.hpp
Declarations for the second object of CPlayer methods (0x000870B0-0x0008E124).
The class itself is in JSRF/Player/CPlayer.hpp; the helpers shared with the
first object (PlayerHelpers) are declared in JSRF/PlayerHelpers.hpp.
*/

#ifndef PLAYERMETHODSTWO_HPP
#define PLAYERMETHODSTWO_HPP

#include "PlayerHelpers.hpp"
#include "../Actor/CProjectile.hpp" // ThrowProjectile (the projectiles)

struct RailFlags { BYTE pointRail : 1; };

// The vs. settings block of FillPauseSummary (MissionStats, 0x118 bytes) as
// rollVsItem reads it: item weights by level, for players with and without a camera
void FillPauseSummary(struct MissionStats * out);
// Layout: stand-in (a padded view cast over MissionStats for the vs. item weights)
struct VsItemWeights {
	BYTE  pad_0x00[0x14];
	UINT  weightsWithCamera[4][8];
	UINT  weightsWithoutCamera[4][8];
	DWORD unused_0x114;
};
extern int vsItems_MAYBE[8];

// Overlay helpers of the player camera (cdecl)
void __cdecl SetWindowMissionFigures(UINT ActID, UINT mode);
void __cdecl StartWindowCanAnimation(UINT ActID);

// Angle of the direction (x, y) (cdecl)
int xyToAngle(float x, float y);

// The plane through three points (cdecl: the callers clean the
// stack)
// A race line from two points, the other way round than MakeSegment (cdecl)

// The outline of a tag (TagData::+0xAC, 0x50 bytes: five vertices and a
// normal), as CPlayer::tagOutline points to it while spraying
struct TagOutline {
	D3DVECTOR points[5]; // 0x00
	D3DVECTOR normal;    // 0x3C
	DWORD     pad_0x48[2];
};

// The id bits of the parts of the player's sphere collider (g_sphereColliderPartIds)
extern UINT g_sphereColliderPartIds[];

#endif
