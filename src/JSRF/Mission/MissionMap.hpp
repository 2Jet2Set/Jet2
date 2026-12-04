/* Object 0x001118F0-0x00113C1F: the map screen of a mission (CMissionMap) and the three
   panels of the 0x1167 object (CSoulCounters, CStageCounters, CPinPanel).
   The class CMissionMap is in CMissionMap.hpp. */
#ifndef MISSIONMAP_HPP
#define MISSIONMAP_HPP
#include "../Effect/EffectModel.hpp"
#include "../Menu/CChoiceBox.hpp"
#include "../Stage/CSysTagManager.hpp"
#include "../Menu/CharacterGridMenu.hpp"
#include "../Hud/CSpriteChild.hpp"
#include "RacePathManager.hpp"   // g_talkRegistry, TalkCharacterNode
#include "../Menu/Opening.hpp"   // LanguageGetter
#include "../Hud/CFlagMarker.hpp"   // CurrentFlagPosition

// FillPauseSummary's block: the mission's pause options, from the 0x114 dword of its output
#include "MissionStats.hpp"

// Per stage number (12 bytes each): where the map sits, what it looks at, its angles
// (in degrees) and the number of points of its path
extern D3DVECTOR g_stageCameraPositions[];
extern D3DVECTOR g_stageCameraTargets[];
extern D3DVECTOR g_stageCameraAngles[];
extern int g_stagePathCounts[];

void FillPauseSummary(struct MissionStats * out);

// The callers pass edx = 0 as a second argument, which RotateCoord ignores
void __fastcall RotateCoord(int * angles, int ignored);

// The lighting part that the direction source points to (copied whole)
struct DirectionSource;
// Layout: stand-in (a macro naming a lighting part through a cast to a made-up type)
#define g_playerDirection ((DirectionSource *)g_lightStack.ptrIntoArray1)

#include "CMissionMap.hpp"

// The object at 0x001EB938
#include "../Player/CCarriedBall.hpp"

// The 0x1167 object: the panels below ask it for the current page
#include "../Menu/CPauseScreen.hpp"

// Texts of the 0x1167 panels by language: lists of strings
extern char ** g_pausePanelTexts[5];
extern char ** g_stagePanelTexts[5];

#include "../Hud/CSoulCounters.hpp"

#include "../Hud/CStageCounters.hpp"

#include "../Menu/CPinPanel.hpp"
extern D3DVECTOR g_pinPanelEye;
extern D3DVECTOR g_pinPanelTarget;
extern D3DVECTOR g_pinPanelAngles;
#endif
