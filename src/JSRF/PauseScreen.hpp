/* JSRF Decompilation: JSRF/PauseScreen.hpp
Types of the object at 0x000776F0-0x00079B4F (provisional name until evidence
names the object): CPauseScreen (vtable 0x001CCD18, 0x45C bytes), an
action with the id 0x1167 and a menu of seven pages: page 0 the main list,
page 1 a grid of 24 characters, page 3 a list of 23 entries built from the
records at 0x0021C270. Its items are 0x20 bytes with four neighbour links
for the cursor of the grid pages.

CPauseScreen and its creator SpawnMenuFromFlags were split by the proposed
boundary at 0x00078210 (tools/objects.py U039/U040); the evidence for one
object 0x000776F0-0x00079B4F is in PauseScreen.cpp.
*/

#ifndef PAUSESCREEN_HPP
#define PAUSESCREEN_HPP

#include "RoboyMenuFull.hpp"  // RoboyMenuPage
#include "CUncoveredPauseMenu.hpp"  // CUncoveredPauseMenu
#include "CChoiceBox.hpp"  // CChoiceBox
#include "CPausePage.hpp"

// One item of a page (0x20 bytes)
struct PauseItem {
	int   id;      // 0x00
	int   page;    // 0x04, page opened by the item (page 0)
	BOOL  enabled; // 0x08
	DWORD value;   // 0x0C
	int   link[4]; // 0x10, neighbouring items: left, right, up, down
};

#include "SpecialFlagRecord.hpp"
extern SpecialFlagRecord g_specialFlagRecords[23];

// Pages (7), items of page 0 (4 or 2) and page 1 (24), copied by the
// constructor and FillPage0Items / FillCharacterItems
extern RoboyMenuPage g_pauseMenuPages[6];
extern PauseItem g_pausePage0Items[5];
#define g_pausePage0LastItems (g_pausePage0Items + 3)   // the last two items
extern PauseItem g_menuItemTemplate[24];
// Message by language for the CChoiceBox child of SelectItem
extern char * g_retryPrompts[];

extern ePLAYERCHARID someCharIdArray[24];
extern ePLAYERCHARID someCharIdMapping[24];

#include "MissionStats.hpp"
void FillPauseSummary(struct MissionStats * out);
DWORD StageIndex(DWORD dwStageId);
BOOL PauseAllSounds(int paused);
void PauseThirdADXTrack(int paused);
void showReconnectNAndStartMessage1(UINT controllerId);

// Views of objects read by the constructor (by offset)
struct PauseMissionView : CActBase {   // id 9
	BYTE  pad_0x44[0x104C - 0x44];
	union {
		DWORD stageId;                // 0x104C
		WORD  stageIdWords[2];
	};
};
struct PausePlayerView : CActBase {    // ids 0x2C-0x4B
	BYTE      pad_0x44[0xCA4 - 0x44];
	D3DVECTOR position;              // position
	BYTE      pad_0xCB0[0xCC0 - 0xCB0];
	DWORD     angle;
	BYTE      pad_0xCC4[0xFBC - 0xCC4];
	int       charId;              // character id
};
struct PauseManagerView : CActBase { // id 0x1163
	BYTE  pad_0x44[0x14C - 0x44];
	BYTE  mapObjectData[0xD4C - 0x14C];   // mapObjectCnt entries of 0x10 bytes
	UINT  mapObjectCnt;
};

// Children (constructors thiscall)
#include "CSoulCounters.hpp"
#include "CStageCounters.hpp"
#include "CPinPanel.hpp"
#include "CPauseMap.hpp"
#include "CCharacterPortraits.hpp"
#include "CScrollingText.hpp"

#include "CPauseScreen.hpp"

void SetMenuFlag(int kind, BOOL set);
void CreateUncoveredPause(CActBase * lpParent);
BOOL SpawnMenuFromFlags(CActBase * lpParent, DWORD missionId);

#endif
