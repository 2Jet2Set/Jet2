/* The save menu CSaveMenu: three menus of items, the save headers and the three save slots. */
#ifndef CSAVEMENU_HPP
#define CSAVEMENU_HPP

#include "../Event/Action.hpp"
#include "../Files/SaveData.hpp" // SaveSlot
#include "../Hud/RepeatTimer.hpp"
#include "../Files/CXboxSaveManager.hpp"

struct SaveMenuList;
struct SaveMenuItem;
struct SaveFile;

struct CSaveMenu : CDrawBase {
	DWORD               state;          // 0x98
	DWORD               unused_0x9C;
	int                 counter;        // 0xA0
	int                 mode;           // 0xA4, constructorArg1: 0 save, 1 load
	int                 current;        // 0xA8, current menu
	BYTE                pad_0xAC[0x334 - 0xAC];
	BOOL                inputEnabled_MAYBE; // 0x334, set by the constructor; InputMenu runs only while it is set
	int                 pendingMenu_MAYBE;
	SaveMenuList *  menus;          // 0x33C, three
	SaveMenuItem *  lists[3];       // 0x340
	SXboxSaveInfoHeader headers[9];     // 0x34C
	RepeatTimer     repeat[10];     // 0x61C, d-pad 0x1000, 0x2000, 0x8000, 0x4000, then the stick
	eACTID              children[3];    // 0x66C
	SaveFile *      m_lpvSaveData;  // 0x678
	BYTE *              keys[3];        // 0x67C
	SaveSlot        slots[3];       // 0x688
	int                 noSaveFile;      // nonzero: no save file yet

	CSaveMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int mode, SXboxSaveInfoHeader * headers);
	virtual ~CSaveMenu();
	void Exec0Default();
	void DrawListDefault(unsigned);

	// Not overridden: execute and draw as in the Default state. Inline
	// (COMDAT), folded by the linker into 0x000AECC0 and 0x000B3DE0.
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
	void DrawListCoveredPause  (unsigned phase) { DrawListDefault(phase); }
	void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }
	// Nothing drawn in the FreezeCam state (CDrawBase draws); folded into
	// 0x00011C80
	void DrawListFreezeCam(unsigned) {}

	int  GetMenuCursor(int menu);
	BOOL IsItemEnabled(int menu, int item);
	void ShowMenu(int which, BOOL create);
	void InitMenus();
	void FillSlotMenu(int source);
	// 0x00067850: defined here (compiled late, noinline) so that ConfirmItem
	// does not know it is a leaf and reloads ecx after the call.
	int GetHeaderIndex(int item);
	void SetSlotsUsed(int source);
	BOOL Save();
	BOOL RecordSlot(int slot);
	BOOL DecodeKey(UINT keyIndex);
	SaveSlot * GetSlots();
	SXboxSaveInfoHeader * GetHeader(int item);
	BOOL AllocSaveFile(int source);
	void ConfirmItem();
	void CancelMenu();
	void MoveCursorPrev();
	void MoveCursorNext();
	void MoveCursorLeft();
	void MoveCursorRight();
	void InputLoad();
	void InputSave();
	void InputMenu();
};

void CreateSaveMenu(int mode, void* headers);

#endif
