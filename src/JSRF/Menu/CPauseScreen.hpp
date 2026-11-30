/* JSRF Decompilation: JSRF/Menu/CPauseScreen.hpp
The pause screen of a mission (vtable 0x001CCD18, 0x45C bytes, the action 0x1167, PauseScreen): a menu of seven
pages, the souls and tags of the stage, the players and the map objects that its map (CPauseMap) draws. */

#ifndef CPAUSESCREEN_HPP
#define CPAUSESCREEN_HPP

#include "../Event/Action.hpp"
#include "../Hud/RepeatTimer.hpp"
#include "../Files/SaveData.hpp"

struct RoboyMenuPage;
struct PauseItem;
struct PauseOptions;
struct MapObject;

// One player found by the constructor (0x14 bytes)
struct PausePlayer {
	int       charId;     // 0x00, -1 except for the first player
	D3DVECTOR position;   // 0x04
	int       angle;      // 0x10, the player's angleY
};

struct CPauseScreen : CDrawBase {
	DWORD               choice;
	DWORD               closed;
	RoboyMenuPage * pages;        // 0xA0
	PauseItem *      items[7];     // 0xA4
	eACTID              children[6];  // 0xC0
	RepeatTimer     timers[10];   // 0xD8
	DWORD               state;        // 0x128
	DWORD               flags;    // flag bits
	DWORD               missionId;    // constructor argument 5
	DWORD               stageId;      // 0x134, of the mission
	DWORD               file;         // 0x138, its high word
	DWORD               variant;      // 0x13C, its low word
	DWORD               returnMissionId_MAYBE;    // copy of missionId
	BOOL                hasToggle;    // any of specialEnabled set
	int                 toggle;    // 0 or 1
	ePLAYERCHARID       player1Char;    // character of player 1
	DWORD               unused_0x150;
	BOOL                specialEnabled[23];
	DWORD               soulCount;    // soul count
	DWORD               heldSouls;    // souls held in the stage
	UINT                totalTags;
	UINT                finishedTags;
	int                 tagPercent;    // percentage finishedTags of totalTags
	PauseOptions *  pauseOptions; // 0x1C4
	PausePlayer  players[32];  // 0x1C8
	int                 playerCount;  // 0x448
	MapObject *  mapObjects;   // 0x44C, copy of the map objects of the 0x1163 object
	int                 mapObjectCnt; // 0x450
	int                 mode;         // 0x454, constructor argument 4 (0-2)
	int                 page;         // 0x458

	CPauseScreen(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int mode, DWORD missionId);
	virtual ~CPauseScreen();
	virtual void Exec0Default();
	virtual void Exec0CoveredPause();
	virtual void DrawListCoveredPause(unsigned);
	// Slots 13 and 15: not overridden in the vtable (0x00011C90/0x00011C80 no-ops)

	void FillPage0Items();
	void FillStageItems();
	void FillCharacterItems();
	int  GetPageSelection(int page);
	BOOL IsItemEnabled(int kind, int key);
	int  GetItemId(int page, int item);
	DWORD GetItemValue(int page, int item);
	void SetToggleChild(int kind, BOOL create);
	void SetStageChild(int page, DWORD stageFlags, BOOL create);
	void SetPageChildren(int kind, BOOL create);
	void SelectItem();
	void GoBack();
	void PreviousToggle();
	void NextToggle();
	int  FindEnabledInGrid(int page, int start, int stop);
	int  FindEnabledDown(int page, int start, int stop);
	int  FindEnabledRight(int page, int start, int stop);
	int  FindEnabledRightDown(int page, int start, int stop);
	void MoveCursorUp();
	void MoveCursorDown();
	void MoveCursorLeft();
	void MoveCursorRight();
	void ReadInput();
};

#endif
