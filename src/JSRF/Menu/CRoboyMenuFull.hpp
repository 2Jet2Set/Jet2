/* The full garage menu CRoboyMenuFull (vtable 0x001CCCD8, 0x17C bytes, RoboyMenuFull): 17 pages of items, each
shown by a child action. */
#ifndef CROBOYMENUFULL_HPP
#define CROBOYMENUFULL_HPP

#include "../Event/Action.hpp"
#include "../Hud/RepeatTimer.hpp"

struct RoboyMenuPage;
struct RoboyMenuItem;
struct RoboyMenuRecord;

// The full garage menu (vtable 0x001CCCD8, 0x17C bytes)
struct CRoboyMenuFull : CDrawBase {
	DWORD               state;        // 0x98, 3 running, 5 waiting for a controller, 7 closing
	DWORD               inGarage;     // global 0x1A9 (CreateFullRoboyMenu inGarage)
	int                 page;         // 0xA0, current page
	BOOL                inputEnabled;     // input enabled
	float               musicVolume;     // music volume when the menu opened
	float               effectVolume;     // effect volume when the menu opened
	RoboyMenuPage * pages;        // 0xB0, g_roboyMenuPages
	RoboyMenuItem * items[17];    // 0xB4, per page
	RoboyMenuRecord * file;       // 0xF8
	RepeatTimer     timers[10];   // 0xFC, held buttons and stick directions
	eACTID              children[11]; // 0x14C
	UINT                count;        // 0x178, number of items of page 5

	CRoboyMenuFull(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CRoboyMenuFull();
	virtual void Exec0Default();
	virtual void Exec0CoveredPause();
	// Slot 9: folded into the identical CPauseScreen::DrawListCoveredPause
	// (0x00077730, next object)
	virtual void DrawListCoveredPause(unsigned);
	// Slots 13 and 15: inline, folded into 0x000AECC0 (a virtual call of slot
	// 1) and 0x000B3DE0 (a virtual call of slot 3)
	virtual void Exec0UncoveredPause();
	virtual void DrawListUncoveredPause(unsigned);

	int  PageSelection(int page);
	int  ItemId(int page, int item);
	int  ItemValue(int page, int item);
	BOOL IsItemEnabled(int page, int item);
	void SetState(DWORD state);
	void SetPageChild(int page, BOOL create);
	void FillFlagItems();
	void FillOptionItems();
	void FillMusicItems();
	void FillStageItems();
	void SelectItem();
	void GoBack();
	void CursorUp();
	void CursorDown();
	void CursorLeft();
	void CursorRight();
	void PollController();
};

#endif
