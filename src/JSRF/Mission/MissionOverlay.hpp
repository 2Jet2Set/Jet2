/* JSRF Decompilation: JSRF/Mission/MissionOverlay.hpp
Declarations for the object at 0x000FEC60 (see MissionOverlay.cpp): the action
CMissionOverlay (vtable 0x001D1C30, 0xD50 bytes), the drawing child
of the mission manager that makes the on-screen messages and keeps the pad
bookkeeping of the players, and the classes of the other objects it makes.

The classes of the other objects are declared with only their
constructors and the sizes of the operator new calls.
*/

#ifndef MISSIONOVERLAY_HPP
#define MISSIONOVERLAY_HPP

#include "CMissionOverlay.hpp"

void FillPauseSummary(struct MissionStats * out);

// Views of the objects it reads by offset
// Layout: stand-in (a padded view of the mission bin)
struct MissionBinView {
	BYTE pad_0x00[0x1C];
	int  multipleControllers;   // 0x1C
};
// Layout: stand-in (a padded view cast over CMission)
struct CMissionView : CActBase {
	BYTE            pad_0x44[0x1040 - 0x44];
	MissionBinView * missionBin;   // 0x1040
};

BOOL IsMessageBoxAbsent();
void SetMenuFlag(int kind, BOOL set);
void ClearWindows();
void SetCancelAllowed(int allowed);

// Recovered children are defined by their own units.
struct CMissionClock;
struct CPlayerBadges;
struct CLapMarkers;
struct CRaceMarkers;
struct CCountdown;

#include "../Hud/CAnimatedSprite.hpp"
#include "../Menu/CCharacterSelectOverlay.hpp"
#endif
