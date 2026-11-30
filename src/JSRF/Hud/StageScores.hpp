/* JSRF Decompilation: JSRF/Hud/StageScores.hpp
Declarations for the object at 0x0011A210 (see StageScores.cpp): the action CStageScores
(vtable 0x001D7C20, 0x98 bytes), a page of the full garage menu (CRoboyMenuFull, page 8 + n) that
shows the stage under the cursor with a preview sprite, its name and the five rows (children,
class CBestScoreRow) of its best scores. It also unlocks the character of a stage when all its
test runs are done. The class is in CStageScores.hpp.
*/

#ifndef STAGESCORES_HPP
#define STAGESCORES_HPP

#include <string.h>
#include "../Menu/CCharacterGridTypes.hpp"   // CharacterGridMenu.hpp (Progress, Motion)
#include "../Menu/CUncoveredPauseMenu.hpp"   // RacePathManager.hpp (Progress), TextStringWidth, drawTextEx
#include "CTextBox.hpp"   // drawText
#include "../Menu/Opening.hpp"   // LanguageGetter
#include "../../MUSASHI/MMatrix.hpp"

#include "../Menu/CRoboyMenuFull.hpp"

#include "../Menu/CBestScoreRow.hpp"

// The stage number to the id of the stage (0x0021C098), the character that a stage unlocks (0x0021C1FC)
// and the tags that come with some characters
extern int g_iStageIndexToId[24];
extern int g_iStageToCharIdArrayIndex[14];
extern UINT tagIdsPoisonJam[5];
extern UINT tagIdsImmortals[5];
extern UINT tagIdsZeroBeat[5];
extern char ** stageNames[5];
extern ePLAYERCHARID someCharIdArray[24];
extern UINT g_activeController_MAYBE;
void showCharacterJoinMessage(int character, int controller);

// Positions of the preview sprite by cell (12 bytes each, 0x00225028) and the texts under the stage
// (a char ** by language, 0x002250F8)
extern D3DVECTOR g_stageCellPositions[];
extern char ** g_pressStart[5];

#include "CStageScores.hpp"

#endif
