/* JSRF Decompilation: JSRF/Menu/PauseMap.hpp
Declarations for the object at 0x00113C40 (see PauseMap.cpp): the action CPauseMap
(vtable 0x001D2B28, 16 slots, 0x194 bytes), the map of the pause screen of a mission. It is
created by the 0x1167 object (CPauseScreen, PauseScreen) and deletes itself when that
object is gone. It draws the map file of the stage with the tag, soul and character markers,
the pins of the mission and the path; the right stick tilts the map.
The class shares its drawing with CMissionMap (MissionMap), the map of a running mission.
*/

#ifndef PAUSEMAP_HPP
#define PAUSEMAP_HPP

#include "../Effect/EffectModel.hpp"   // CEffectModel, Progress, FileGet
#include "../Mission/MissionMap.hpp"   // CMissionMap and the map file it shares with this class
#include "../Stage/CSysTagManager.hpp"   // CSysTagManagerChild, g_lpTagManager
#include "CUncoveredPauseMenu.hpp"   // g_defaultPosition_MAYBE, RacePathManager (LightStack, g_talkRegistry)
#include "../../MUSASHI/MMatrix.hpp"



#ifndef JSRF_EACTID_UNKNOWN_0x1167
#define JSRF_EACTID_UNKNOWN_0x1167
const eACTID eACTID_UNKNOWN_0x1167 = (eACTID)0x1167;   // the 0x1167 object (CPauseScreen)
#endif

#include "CPauseScreen.hpp"

// Tables by stage number (12 bytes each): where the camera sits, what it looks at, its angles
extern D3DVECTOR g_stageCameraPositions[];
extern D3DVECTOR g_stageCameraTargets[];
extern D3DVECTOR g_stageCameraAngles[];
// Number of points of the path of each stage
extern int g_stagePathCounts[];

extern CCarriedBall g_CarriedBall;
// Layout: stand-in (a padded view of GraffitiSoulNode, which CPlayer.hpp declares)
struct SoulRecord {
	D3DVECTOR       position;   // 0x00, in hundredths
	DWORD           soulId;     // 0x0C
	BYTE            pad_0x10[0x38 - 0x10];
	SoulRecord * next;      // 0x38
};
extern struct GraffitiSoulList g_graffitiSoulList;
#include "../Core/DWORDGetters.hpp"
int __cdecl CurrentFlagPosition(D3DVECTOR * out);
DWORD __cdecl StageIndex(DWORD dwStageId);
int __cdecl ATan(float a, float b);
void __fastcall RotateCoord(int * angles, int ignored);

#include "CPauseMap.hpp"

#endif
