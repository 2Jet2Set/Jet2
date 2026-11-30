/* JSRF Decompilation: JSRF/RoboyMenuFull.hpp
Types of the object at 0x00074D60-0x000776EF (provisional name until evidence
names the object): CRoboyMenuFull, the full garage menu (pages of items, a
cursor per page, child objects that draw each page) and the global
resetHighScores.

The menu is a tree of 17 pages. pages (0x0020CFC0, 0x10 bytes each) holds per
page an item count, the selected item and the page to go back to; items[page]
is a heap array of 0x10-byte items (target page, enabled flag, value) filled
by the constructor's helpers. Pages with no items have a NULL entry.

Only the child classes' constructors (and the two methods the menu
calls) are declared; the sizes are those of the operator new calls.
*/

#ifndef ROBOYMENUFULL_HPP
#define ROBOYMENUFULL_HPP

#include "Action.hpp"
#include "SaveData.hpp"
#include "RacePathManager.hpp" // RepeatTimer, g_rumble, controller helpers
#include <xtl.h>

// One page of the menu (0x10 bytes; table at 0x0020CFC0)
struct RoboyMenuPage {
	int id;        // 0x00, the page's own index
	int count;     // 0x04, number of items
	int selection; // 0x08, selected item
	int parent;    // 0x0C, page reached by going back
};

// One item of a page (0x10 bytes)
struct RoboyMenuItem {
	int  id;       // 0x00
	int  page;     // 0x04, page opened by the item (page 0 and 6)
	BOOL enabled;  // 0x08
	union {        // 0x0C, setting or selection value
		int   value;
		float fValue;
	};
};

// Record of the file loaded by the constructor (FileGet), 0x10 bytes: the
// items of pages 8 to 11 are built from four runs of these
struct RoboyMenuRecord {
	DWORD unused_0x00;
	int   stageIndex; // 0x04, index into the per-stage completion flags
	DWORD value;    // copied to the item's value
	int   page;     // copied to the item's page
};

// Pages table at 0x0020CFC0 (17 pages)
extern RoboyMenuPage g_roboyMenuPages[17];
// Items of page 0 (six), copied by the constructor
extern RoboyMenuItem g_roboyMenuRootItems[6];

// Children of the menu, created and deleted by SetPageChild (constructors
// thiscall, ret 0xC; flag 0x100)
#include "CMainPage.hpp"
#include "CStageListPage.hpp"
#include "SaveSettingsPage_MAYBE.hpp"
#include "CTutorialPage.hpp"
#include "CStageScores.hpp"
#include "COptionsPage.hpp"
#include "CGarageMusicPage.hpp"

#include "CRoboyMenuFull.hpp"

void resetHighScores();
void showInsufficientMemory(int controller);

extern int g_iStageIndexToId[24];
extern int g_iJetGraffitiStageIds[13];
extern int g_iJetTechStageIds[13];
extern int g_iJetDashStageIds[13];
extern int g_iJetFlagStageIds[13];
extern DWORD g_dwJetGraffitiScoresPerStage[6][13];
extern DWORD g_dwJetTechScoresPerStage[6][13];
extern DWORD g_dwJetDashScoresPerStage[6][6];
extern DWORD g_dwJetFlagScoresPerStage[6][7];

void CreateFullRoboyMenu(void* unused, DWORD mode_MAYBE);

#endif
