/* JSRF Decompilation: JSRF/Menu/BestScoreRow.hpp
Declarations for the object at 0x0011EDA0 (see BestScoreRow.cpp): the row CBestScoreRow
(vtable 0x001D8F20, 0xD8 bytes) of the best-score list of a stage in the full garage menu. The
page CStageScores makes five of them (a row per rank) for the stage under the cursor; a row reads
the best score of its rank from the save data, shows the character who made it as a portrait,
the label of the rank, the score (points for Jet Tech, a clock time for the other runs) and its
grade. The class is in CBestScoreRow.hpp.
*/

#ifndef BESTSCOREROW_HPP
#define BESTSCOREROW_HPP

#include "CCharacterGridTypes.hpp"   // CharacterGridMenu.hpp (Language, SaveData.hpp)
#include "../Effect/CLensFlare.hpp"   // Progress
#include "../Hud/CTextBox.hpp"   // drawText, TextStringWidth
#include "../../MUSASHI/MMatrix.hpp"

int __cdecl tint(float x);
extern int g_iStageIndexToId[24];
extern ePLAYERCHARID someCharIdMapping[24];
extern char ** charNames[5];
extern char ** g_lpszTestRunRankNames[5];

// The labels of the five rows (0x00225A8C) and the places of their portraits (0x00225AA0)
extern char * g_bestScoreRankLabels[5];
extern D3DVECTOR g_bestScorePlaces[5];

#include "CBestScoreRow.hpp"

#endif
