/* JSRF Decompilation: JSRF/CFlagListAllocated.hpp
Classes of the object at 0x0003B940 (provisional name until evidence names the
object): CFlagListAllocated, the action (id 0x19B5) that shows the flags of a
flag-collecting mission, and the global functions that reach it by its id.
*/

#ifndef CFLAGLISTALLOCATED_HPP
#define CFLAGLISTALLOCATED_HPP

#include "Action.hpp"
#include "CPlayer.hpp" // ColliderSphereQuery, Progress
#include <xtl.h>

// Mission bin record of a flag (0x10 bytes); only the position is used here
struct MissionBinFlag {
	D3DVECTOR position;
	DWORD     unused_0x0C;
};

// One flag (0x5C bytes). The position comes from the mission bin (16 bytes
// apart there, 12 are copied).
struct Flag {
	D3DVECTOR           position;
	int                 controllerIndex; // 0x0C, -1 until a player takes the flag
	int                 team;            // 0x10, -1 until taken
	int                 region_MAYBE;    // 0x14, handle from CStageRegions::FindRegion
	UINT                state;           // 0x18, 0 not yet its turn, 1 waiting, 2 taken (shrinks), 3 gone
	float               frame;           // 0x1C, animation frame of the model
	BOOL                drawn;           // 0x20, set when the model was drawn
	UINT                countdown;       // 0x24, frames the taken flag shrinks (starts at 30)
	float               scaleX;          // 0x28
	float               scaleY;          // 0x2C
	float               fade;            // 0x30
	float               light;           // 0x34, light value from LightStack::LightValue
	ColliderSphereQuery query;           // 0x38
};

// Spawned by SpawnFlags. The flags are taken in order: only the one at
// nextFlag is live (state 1, its collider is queried).
struct CFlagListAllocated : CActBase {
	UINT            nextFlag;   // 0x44, number of flags taken so far
	UINT            count;      // 0x48
	DWORD           unused_0x4C;   // not set by the constructor
	Flag *          flags;      // 0x50
	Progress * model;     // 0x54, FileGet(eFILETYPE_MISC, 0, 1, 0x10)
	void *          modelFrames; // 0x58, FileGet(eFILETYPE_MISC, 0, 4, 7)

	CFlagListAllocated(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, OffCnt * lpBinFlagList);
	virtual ~CFlagListAllocated();

	virtual void Exec0Default();                        // 0x0003BBA0
	virtual void Exec1Default();                        // 0x0003BC80
	virtual void DrawListDefault(unsigned phase);       // 0x0003C060

	// Same test as CActBase::GetFadeInView with other distances
	int  GetFlagFade(float * out);                     // 0x0003BCD0
	// Hands the next flag to the player (controllerIndex, team)
	BOOL TakeFlag(int controllerIndex, int team, UINT flagIndex); // 0x0003BD80
};

void SpawnFlags(CActBase * mssn, OffCnt * lpFlagList);
void DeleteFlagList();
BOOL GiveActiveFlag(UINT controllerIndex, int team, UINT flagIndex);
UINT PlayerFlagCount(UINT controllerIndex);
UINT TeamFlagCount(UINT team);
BOOL CurrentFlagPosition(D3DVECTOR * out);
int  FlagsTaken();
BOOL AllFlagsTaken();
int  FlagsLeft();
int  FlagTaker(UINT index);

#endif
