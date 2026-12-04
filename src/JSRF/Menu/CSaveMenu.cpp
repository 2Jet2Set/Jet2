/* JSRF Decompilation: JSRF/Menu/CSaveMenu.cpp
The object after Rumble: the order the compiler emits Rumble in ends there.
*/

#include <string.h>
#include "../Mission/RacePathManager.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../Event/CFadeManager.hpp"
#include "../Files/Language.hpp"
#include "../Input/PadHost.hpp"
#include "../Sound/TrtSoundXbox.hpp"

extern UINT g_objectCount;

// The vertex shader contexts of CMusashi used by the model drawing code

// Address: 0x00067E90
// Status: matching
void CSaveMenu::Exec0Default() {
	switch (this->state) {
	case 0:
		this->state = 1;
		break;
	case 1:
		if (getSomeUnknownAllocated_0x6Field()) {
			SetFadeEndColour(0, 1.0f / 12.0f);
			this->state = 2;
		}
		break;
	case 2:
		if (this->inputEnabled_MAYBE) {
			InputMenu();
		}
		break;
	case 4:
		if (this->noSaveFile == 1) {
			AllocSaveFile(1);
		}
		RecordSlot(this->menus[1].cursor);
		if (Save()) {
			this->noSaveFile = 0;
			SetSlotsUsed(0);
			ShowMessage(ioMessages[g_Language.Get()][9], -1, 0x28000000, -1);
		} else {
			ShowMessage(ioMessages[g_Language.Get()][6], -1, 0x28000000, -1);
		}
		this->state = 3;
		this->counter++;
		break;
	case 5:
		if (!DecodeKey(this->menus[1].cursor)) {
			ShowMessage(ioMessages[g_Language.Get()][8], 0x78, 0x28000000, -1);
			g_lpActMan->SetGlobal((eGLOBAL)0x1B1, 1);
			for (int i = 0; i < 4; i++) {
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CHARID_P1 + i), -1);
			}
			this->state = 7;
			this->counter++;
		} else {
			ShowMessage(ioMessages[g_Language.Get()][1], -1, 0x28000000, -1);
			this->state = 3;
			this->counter++;
		}
		break;
	case 3:
		if (IsMessageBoxAbsent()) {
			this->state = 2;
		}
		break;
	case 6:
		if (IsMessageBoxAbsent()) {
			ShowMenu(1, FALSE);
			this->current = 0;
			ShowMenu(0, TRUE);
			this->menus[this->current].cursor = 0;
			while (this->lists[this->current][this->menus[this->current].cursor].enabled == FALSE) {
				this->menus[this->current].cursor++;
			}
			this->state = 2;
		}
		break;
	case 7:
		if (IsMessageBoxAbsent()) {
			this->state = 8;
			SetFadeEndColour(0xFF000000, 1.0f / 12.0f);
		}
		break;
	case 8:
		if (getSomeUnknownAllocated_0x6Field()) {
			SetFadeEndColour(0, 1.0f / 12.0f);
			for (int i = 0; i < 3; i++) {
				if (this->children[i] > 0) {
					CActBase * child = g_lpActMan->GetAction(this->children[i]);
					if (child != NULL) {
						child->SetDelete(child);
						child->SetDeleteChild(child->m_lpChild);
					}
					this->children[i] = (eACTID)0;
				}
			}
			SetDelete(this);
			SetDeleteChild(this->m_lpChild);
		}
		break;
	}
}

// Address: 0x000681C0
// Status: matching
void CreateSaveMenu(int mode, void * headers) {
	if (g_lpActMan->GetAction(eACTID_SAVEMENU) == NULL) {
		new CSaveMenu(g_lpActMan->GetAction(eACTID_ACTSEQUENCE), eACTID_SAVEMENU, (eACTFLAG)0x10003, mode,
			(SXboxSaveInfoHeader *)headers);
	}
}

// Address: 0x00068250
// Status: matching
// After the call to GetHeaderIndex the original reloads ecx (mov ecx, esi) for
// the next call: the callee was not a known leaf to the compiler, so it is
// defined in the class, compiled late and noinline (docs/compiler.md, callee
// register knowledge). counter = 0 is written in each branch: with one store
// after them the zero is not held in ebx.
// Confirms the item under the cursor of the current menu.
void CSaveMenu::ConfirmItem() {
	char text[0x100];
	char name[0x40];
	CActBase * child;
	switch (this->current) {
	case 2:
		child = g_lpActMan->GetAction(this->children[2]);
		if (child != NULL) {
			((CSaveConfirmMenu *)child)->SetMessage(-1);
		}
		if (this->menus[this->current].cursor == 0) {
			if (this->mode == 0) {
				int item = this->menus[0].cursor;
				if (item == 0) {
					ShowMessage(ioMessages[g_Language.Get()][5], -1, 0x28000000, -1);
					this->state = 4;
				} else {
					int header = item - 1;
					g_XboxSaveManager.Nop3Arg(header, (int)&this->headers[header].alwaysZero, name);
					wsprintf(text, ioMessages[g_Language.Get()][4], name);
					ShowMessage(text, -1, 0x28000000, -1);
					this->state = 4;
				}
				this->counter = 0;
			} else {
				ShowMessage(ioMessages[g_Language.Get()][0], -1, 0x28000000, -1);
				this->state = 5;
				this->counter = 0;
			}
		}
		ShowMenu(this->current, FALSE);
		this->current = 1;
		break;
	case 1:
		this->current = this->lists[1][this->menus[1].cursor].next;
		this->menus[this->current].cursor = 1;
		ShowMenu(this->current, TRUE);
		child = g_lpActMan->GetAction(this->children[2]);
		if (child != NULL) {
			if (this->mode == 0) {
				if (this->slots[this->menus[1].cursor].used == TRUE) {
					((CSaveConfirmMenu *)child)->SetMessage(7);
				} else {
					((CSaveConfirmMenu *)child)->SetMessage(6);
				}
			} else {
				((CSaveConfirmMenu *)child)->SetMessage(5);
			}
		}
		break;
	case 0:
		if (this->headers[GetHeaderIndex(this->menus[0].cursor)].signState > 0) {
			this->noSaveFile = 0;
			AllocSaveFile(0);
		} else {
			this->noSaveFile = 1;
			SetSlotsUsed(1);
		}
		ShowMenu(this->current, FALSE);
		this->current = this->lists[0][this->menus[0].cursor].next;
		ShowMenu(this->current, TRUE);
		FillSlotMenu(this->noSaveFile);
		this->menus[this->current].cursor = 0;
		if (this->mode == 1) {
			while (this->lists[1][this->menus[this->current].cursor].enabled == FALSE) {
				this->menus[this->current].cursor++;
			}
		}
		break;
	}
	playSound(eSFXFILE_SYS, 0, NULL);
}

// Address: 0x00068570
// Status: matching
// Cancel: closes the confirmation menu, or leaves the save menu.
void CSaveMenu::CancelMenu() {
	switch (this->current) {
	case 2:
		ShowMenu(2, FALSE);
		this->current = 1;
		break;
	case 0:
		this->state = 8;
		SetFadeEndColour(0xFF000000, 1.0f / 12.0f);
		break;
	case 1:
		this->state = 8;
		SetFadeEndColour(0xFF000000, 1.0f / 12.0f);
		break;
	}
	playSound(eSFXFILE_SYS, 2, NULL);
}

// Reads enabled into a register before it is tested, as the first search of MoveCursorPrev and MoveCursorRight does
// (`mov ebp, [esi+eax+8]; test ebp, ebp`). The volatile read in an inline is a stand-in: a plain cast leaves the compare in
// memory and a plain inline is optimized away, and either way the start cursor and the found item swap registers.
static inline BOOL itemEnabled(SaveMenuItem & item) { return *(volatile BOOL *)&item.enabled; }

// Address: 0x000685E0
// Status: matching
// Quality: stand-in (volatile helper)
// Moves the cursor along link[2] (menu 0) or to the previous enabled slot
// (menu 1). In menu 0, when no other enabled item lies that way, the
// search continues along link[1] from the neighbour.
void CSaveMenu::MoveCursorPrev() {
	switch (this->current) {
	case 1: {
		SaveMenuList * menus = this->menus;
		int c = menus[1].cursor;
		if (--c < 0) {
			c = menus[1].count - 1;
		}
		while (this->lists[1][c].enabled == FALSE) {
			if (--c < 0) {
				c = menus[1].count - 1;
			}
		}
		menus[1].cursor = c;
		break;
	}
	case 0: {
		SaveMenuItem * items = this->lists[0];
		SaveMenuList * menus = this->menus;
		int start = menus[0].cursor;
		int n = items[start].link[2];
		while (itemEnabled(items[n]) == FALSE) {
			n = items[n].link[2];
		}
		if (n == start) {
			int k = items[n != 0 ? items[start].link[2] : 2].link[1];
			while (items[k].enabled == FALSE) {
				k = items[k].link[1];
				if (n != 0) {
					if (k == items[start].link[2]) {
						goto keep;
					}
				} else if (k == items[2].link[1]) {
					goto keep;
				}
			}
			if (k != -1) {
				menus[0].cursor = k;
				return;
			}
		}
	keep:
		menus[0].cursor = n;
		break;
	}
	}
}

// Address: 0x000686D0
// Status: matching
// No separate variable for the first neighbour: items[start].link[...] is
// written at each use and VC7 shares the loads as the original does.
void CSaveMenu::MoveCursorNext() {
	switch (this->current) {
	case 1: {
		SaveMenuList * menus = this->menus;
		int c = menus[1].cursor;
		if (++c >= menus[1].count) {
			c = 0;
		}
		while (this->lists[1][c].enabled == FALSE) {
			if (++c >= menus[1].count) {
				c = 0;
			}
		}
		menus[1].cursor = c;
		break;
	}
	case 0: {
		SaveMenuItem * items = this->lists[0];
		SaveMenuList * menus = this->menus;
		int start = menus[0].cursor;
		int n = items[start].link[3];
		while (items[n].enabled == FALSE) {
			n = items[n].link[3];
		}
		if (n == start) {
			int k = items[n != 0 ? items[start].link[3] : 2].link[1];
			while (items[k].enabled == FALSE) {
				k = items[k].link[1];
				if (n != 0) {
					if (k == items[start].link[2]) {
						goto keep;
					}
				} else if (k == items[2].link[1]) {
					goto keep;
				}
			}
			if (k != -1) {
				menus[0].cursor = k;
				return;
			}
		}
	keep:
		menus[0].cursor = n;
		break;
	}
	}
}

// Address: 0x000687D0
// Status: matching
// As MoveCursorNext: items[start].link[...] written at each use.
void CSaveMenu::MoveCursorLeft() {
	switch (this->current) {
	case 2:
		this->menus[this->current].cursor--;
		if (this->menus[this->current].cursor < 0) {
			this->menus[this->current].cursor = this->menus[this->current].count - 1;
		}
		break;
	case 0: {
		SaveMenuItem * items = this->lists[0];
		SaveMenuList * menus = this->menus;
		int start = menus[0].cursor;
		int n = items[start].link[0];
		while (items[n].enabled == FALSE) {
			n = items[n].link[0];
		}
		if (n == start) {
			int k = items[n != 0 ? items[start].link[2] : 2].link[0];
			while (items[k].enabled == FALSE) {
				k = items[k].link[1];
				if (n != 0) {
					if (k == items[start].link[0]) {
						goto keep;
					}
				} else if (k == items[2].link[0]) {
					goto keep;
				}
			}
			if (k != -1) {
				menus[0].cursor = k;
				return;
			}
		}
	keep:
		menus[0].cursor = n;
		break;
	}
	}
}

// Address: 0x000688B0
// Status: matching
// Quality: stand-in (volatile helper)
void CSaveMenu::MoveCursorRight() {
	switch (this->current) {
	case 2:
		this->menus[this->current].cursor++;
		if (this->menus[this->current].cursor > this->menus[this->current].count - 1) {
			this->menus[this->current].cursor = 0;
		}
		break;
	case 0: {
		SaveMenuItem * items = this->lists[0];
		SaveMenuList * menus = this->menus;
		int start = menus[0].cursor;
		int n = items[start].link[1];
		while (itemEnabled(items[n]) == FALSE) {
			n = items[n].link[1];
		}
		if (n == start) {
			int k = items[n != 0 ? items[start].link[2] : 8].link[1];
			while (items[k].enabled == FALSE) {
				k = items[k].link[1];
				if (n != 0) {
					if (k == items[start].link[2]) {
						goto keep;
					}
				} else if (k == items[8].link[1]) {
					goto keep;
				}
			}
			if (k != -1) {
				menus[0].cursor = k;
				return;
			}
		}
	keep:
		menus[0].cursor = n;
		break;
	}
	}
}

// Whether any of the four pads has a button of mask pressed (held), or a
// stick axis beyond a threshold.
// The button tests are inline functions returning BOOL: written as macros
// (one || expression in the if), VC7 moves every if-body of InputLoad to
// the end of the function and saves edi at entry.
// Quality: stand-in (a static __forceinline helper; plain inline does not give the bytes)
static __forceinline BOOL anyPressed(UINT mask) {
	return (g_inputs[0].pressedButtonMask & mask) || (g_inputs[1].pressedButtonMask & mask) ||
	       (g_inputs[2].pressedButtonMask & mask) || (g_inputs[3].pressedButtonMask & mask);
}
// Quality: stand-in (a static __forceinline helper; plain inline does not give the bytes)
static __forceinline BOOL anyHeld(UINT mask) {
	return (g_inputs[0].heldButtonMask & mask) || (g_inputs[1].heldButtonMask & mask) ||
	       (g_inputs[2].heldButtonMask & mask) || (g_inputs[3].heldButtonMask & mask);
}
#define ANY_STICK(field, cond) ((g_inputs[0].field cond) || (g_inputs[1].field cond) || 	(g_inputs[2].field cond) || (g_inputs[3].field cond))

// Address: 0x000689A0
// Status: matching
// Quality: stand-in (both pad loops leave through a goto to one store at the end of the function, for where that block lands)
// Both controller loops jump to one `found` exit at the end of the function;
// VC7 lays that block out after its last predecessor, the second loop, as in
// the original. A store and return in each loop was laid out after the first.
// Menu input from any controller (load mode). A held direction repeats
// after `delay` frames, the delay shrinking to 10.
void CSaveMenu::InputLoad() {
	UINT i;
	if (anyPressed(4)) {
		ConfirmItem();
		for (i = 0; i < 4; i++) {
			if (g_inputs[i].pressedButtonMask & 5) {
				goto found;
			}
		}
		return;
	}
	if (anyPressed(1)) {
		ConfirmItem();
		for (i = 0; i < 4; i++) {
			if (g_inputs[i].pressedButtonMask & 5) {
				goto found;
			}
		}
		return;
	}
	if (anyPressed(8)) {
		CancelMenu();
		return;
	}
	if (anyPressed(2)) {
		CancelMenu();
		return;
	}

	if (anyPressed(0x1000)) {
		MoveCursorPrev();
		return;
	}
	if (anyHeld(0x1000)) {
		if (++this->repeat[0].count > this->repeat[0].delay) {
			MoveCursorPrev();
			this->repeat[0].count = 0;
			if (--this->repeat[0].delay < 10) {
				this->repeat[0].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[0].count = 0;
		this->repeat[0].delay = 15;
	}
	if (ANY_STICK(lStickY, <= -0.5f)) {
		if (this->repeat[4].count == -1) {
			this->repeat[4].count = 0;
			MoveCursorPrev();
			return;
		}
		if (++this->repeat[4].count > this->repeat[4].delay) {
			MoveCursorPrev();
			this->repeat[4].count = 0;
			if (--this->repeat[4].delay < 10) {
				this->repeat[4].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[4].count = -1;
		this->repeat[4].delay = 15;
	}

	if (anyPressed(0x2000)) {
		MoveCursorNext();
		return;
	}
	if (anyHeld(0x2000)) {
		if (++this->repeat[1].count > this->repeat[1].delay) {
			MoveCursorNext();
			this->repeat[1].count = 0;
			if (--this->repeat[1].delay < 10) {
				this->repeat[1].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[1].count = 0;
		this->repeat[1].delay = 15;
	}
	if (ANY_STICK(lStickY, >= 0.5f)) {
		if (this->repeat[5].count == -1) {
			this->repeat[5].count = 0;
			MoveCursorNext();
			return;
		}
		if (++this->repeat[5].count > this->repeat[5].delay) {
			MoveCursorNext();
			this->repeat[5].count = 0;
			if (--this->repeat[5].delay < 10) {
				this->repeat[5].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[5].count = -1;
		this->repeat[5].delay = 15;
	}

	if (anyPressed(0x4000)) {
		MoveCursorLeft();
		return;
	}
	if (anyHeld(0x4000)) {
		if (++this->repeat[3].count > this->repeat[3].delay) {
			MoveCursorLeft();
			this->repeat[3].count = 0;
			if (--this->repeat[3].delay < 10) {
				this->repeat[3].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[3].count = 0;
		this->repeat[3].delay = 15;
	}
	if (ANY_STICK(lStickX, <= -0.5f)) {
		if (this->repeat[7].count == -1) {
			this->repeat[7].count = 0;
			MoveCursorLeft();
			return;
		}
		if (++this->repeat[7].count > this->repeat[7].delay) {
			MoveCursorLeft();
			this->repeat[7].count = 0;
			if (--this->repeat[7].delay < 10) {
				this->repeat[7].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[7].count = -1;
		this->repeat[7].delay = 15;
	}

	if (anyPressed(0x8000)) {
		MoveCursorRight();
		return;
	}
	if (anyHeld(0x8000)) {
		if (++this->repeat[2].count > this->repeat[2].delay) {
			MoveCursorRight();
			this->repeat[2].count = 0;
			if (--this->repeat[2].delay < 10) {
				this->repeat[2].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[2].count = 0;
		this->repeat[2].delay = 15;
	}
	if (ANY_STICK(lStickX, >= 0.5f)) {
		if (this->repeat[6].count == -1) {
			this->repeat[6].count = 0;
			MoveCursorRight();
			return;
		}
		if (++this->repeat[6].count > this->repeat[6].delay) {
			MoveCursorRight();
			this->repeat[6].count = 0;
			if (--this->repeat[6].delay < 10) {
				this->repeat[6].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[6].count = -1;
		this->repeat[6].delay = 15;
	}
	return;
found:
	g_activeController_MAYBE = i;
}

// Address: 0x00069040
// Status: matching
// Menu input from the active controller only (save mode).
void CSaveMenu::InputSave() {
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 4) {
		ConfirmItem();
		return;
	}
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 1) {
		ConfirmItem();
		return;
	}
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 8) {
		CancelMenu();
		return;
	}
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 2) {
		CancelMenu();
		return;
	}

	if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x1000) {
		MoveCursorPrev();
		return;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x1000) {
		if (++this->repeat[0].count > this->repeat[0].delay) {
			MoveCursorPrev();
			this->repeat[0].count = 0;
			if (--this->repeat[0].delay < 10) {
				this->repeat[0].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[0].count = 0;
		this->repeat[0].delay = 15;
	}
	if (g_activeControllerInput_MAYBE.lStickY <= -0.5f) {
		if (this->repeat[4].count == -1) {
			this->repeat[4].count = 0;
			MoveCursorPrev();
			return;
		}
		if (++this->repeat[4].count > this->repeat[4].delay) {
			MoveCursorPrev();
			this->repeat[4].count = 0;
			if (--this->repeat[4].delay < 10) {
				this->repeat[4].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[4].count = -1;
		this->repeat[4].delay = 15;
	}

	if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x2000) {
		MoveCursorNext();
		return;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x2000) {
		if (++this->repeat[1].count > this->repeat[1].delay) {
			MoveCursorNext();
			this->repeat[1].count = 0;
			if (--this->repeat[1].delay < 10) {
				this->repeat[1].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[1].count = 0;
		this->repeat[1].delay = 15;
	}
	if (g_activeControllerInput_MAYBE.lStickY >= 0.5f) {
		if (this->repeat[5].count == -1) {
			this->repeat[5].count = 0;
			MoveCursorNext();
			return;
		}
		if (++this->repeat[5].count > this->repeat[5].delay) {
			MoveCursorNext();
			this->repeat[5].count = 0;
			if (--this->repeat[5].delay < 10) {
				this->repeat[5].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[5].count = -1;
		this->repeat[5].delay = 15;
	}

	if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) {
		MoveCursorLeft();
		return;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x4000) {
		if (++this->repeat[3].count > this->repeat[3].delay) {
			MoveCursorLeft();
			this->repeat[3].count = 0;
			if (--this->repeat[3].delay < 10) {
				this->repeat[3].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[3].count = 0;
		this->repeat[3].delay = 15;
	}
	if (g_activeControllerInput_MAYBE.lStickX <= -0.5f) {
		if (this->repeat[7].count == -1) {
			this->repeat[7].count = 0;
			MoveCursorLeft();
			return;
		}
		if (++this->repeat[7].count > this->repeat[7].delay) {
			MoveCursorLeft();
			this->repeat[7].count = 0;
			if (--this->repeat[7].delay < 10) {
				this->repeat[7].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[7].count = -1;
		this->repeat[7].delay = 15;
	}

	if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) {
		MoveCursorRight();
		return;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x8000) {
		if (++this->repeat[2].count > this->repeat[2].delay) {
			MoveCursorRight();
			this->repeat[2].count = 0;
			if (--this->repeat[2].delay < 10) {
				this->repeat[2].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[2].count = 0;
		this->repeat[2].delay = 15;
	}
	if (g_activeControllerInput_MAYBE.lStickX >= 0.5f) {
		if (this->repeat[6].count == -1) {
			this->repeat[6].count = 0;
			MoveCursorRight();
			return;
		}
		if (++this->repeat[6].count > this->repeat[6].delay) {
			MoveCursorRight();
			this->repeat[6].count = 0;
			if (--this->repeat[6].delay < 10) {
				this->repeat[6].delay = 10;
			}
			return;
		}
	} else {
		this->repeat[6].count = -1;
		this->repeat[6].delay = 15;
	}
}

// Address: 0x001FB948
SaveMenuItem g_saveMenuItemTemplate[9] = {
	{ 0, 1, 0, 0xffffffff, { 7, 1, 0, 0 } },
	{ 1, 1, 0, 0xffffffff, { 0, 3, 2, 2 } },
	{ 2, 1, 0, 0xffffffff, { 8, 4, 1, 1 } },
	{ 3, 1, 0, 0xffffffff, { 1, 5, 4, 4 } },
	{ 4, 1, 0, 0xffffffff, { 2, 6, 3, 3 } },
	{ 5, 1, 0, 0xffffffff, { 3, 7, 6, 6 } },
	{ 6, 1, 0, 0xffffffff, { 4, 8, 5, 5 } },
	{ 7, 1, 0, 0xffffffff, { 5, 0, 8, 8 } },
	{ 8, 1, 0, 0xffffffff, { 6, 2, 7, 7 } }
};

// Address: 0x001FBA68
int g_saveMenuHeaderIndices[9] = { 8, 0, 1, 2, 3, 4, 5, 6, 7 };

extern char * saveScreenMessagesJa[11];
// Address: 0x001FBA8C
char * saveScreenMessagesJa[11] = {
	"\220V\213K\203Q\201[\203\200\203f\201[\203^",
	"\203Q\201[\203\200\203f\201[\203^\202P",
	"\203Q\201[\203\200\203f\201[\203^\202Q",
	"\203Q\201[\203\200\203f\201[\203^\202R",
	"\203Q\201[\203\200\203f\201[\203^\202\360\221I\221\360\202\265\202\353",
	"\202\261\202\314\203Q\201[\203\200\203f\201[\203^\202\360\203\215\201[\203h\202\267\202\351\202\272",
	"\220V\202\265\202\242\203Q\201[\203\200\203f\201[\203^\202\360\215\354\202\351\202\272",
	"\202\261\202\314\203Q\201[\203\200\203f\201[\203^\202\311\217\343\217\221\202\253\202\267\202\351\202\274",
	"\203`\203\203\203v\203^\201[\201F",
	"\203v\203\214\203C\203W\203J\203\223\201F",
	"\213\363\203L\203u\203\215\203b\203N\220\224\201F%d%s"
};

extern char * saveScreenMessagesEn[11];
// Address: 0x001FBAB8
char * saveScreenMessagesEn[11] = {
	"New Game Data",
	"Game Data 1",
	"Game Data 2",
	"Game Data 3",
	"Pick a Game Data,already",
	"You wanna load this one?",
	"Wanna create a new game data? ",
	"You wanna overwrite this game data?",
	"Chapter:",
	"Play Time:",
	"Free Block Num: %d%s"
};

extern char * saveScreenMessagesFr[11];
// Address: 0x001FBAE4
char * saveScreenMessagesFr[11] = {
	"New File(Fr)",
	"File 1(Fr)",
	"File 2(Fr)",
	"File 3(Fr)",
	"Pick a File,already(Fr)",
	"You wanna load this one?(Fr)",
	"Wanna create a new file?(Fr) ",
	"You wanna overwrite this file?(Fr)",
	"Chapter:(Fr)",
	"Play Time:(Fr)",
	"Free Block Num: %d%s"
};

extern char * saveScreenMessagesDe[11];
// Address: 0x001FBB10
char * saveScreenMessagesDe[11] = {
	"New File(Ger)",
	"File 1(Ger)",
	"File 2(Ger)",
	"File 3(Ger)",
	"Pick a File,already(Ger)",
	"You wanna load this one?(Ger)",
	"Wanna create a new file?(Ger) ",
	"You wanna overwrite this file?(Ger)",
	"Chapter:(Ger)",
	"Play Time:(Ger)",
	"Free Block Num: %d%s"
};

extern char * saveScreenMessagesEs[11];
// Address: 0x001FBB3C
char * saveScreenMessagesEs[11] = {
	"New File(Esp)",
	"File 1(Esp)",
	"File 2(Esp)",
	"File 3(Esp)",
	"Pick a File,already(Esp)",
	"You wanna load this one?(Esp)",
	"Wanna create a new file?(Esp) ",
	"You wanna overwrite this file?(Esp)",
	"Chapter:(Esp)",
	"Play Time:(Esp)",
	"Free Block Num: %d%s"
};

extern char ** saveScreenMessages[5];
// Address: 0x001FBB68
// Layout: stand-in (the five tables are cast to the type they decay to)
char ** saveScreenMessages[5] = {
	(char * *)saveScreenMessagesJa,
	(char * *)saveScreenMessagesEn,
	(char * *)saveScreenMessagesFr,
	(char * *)saveScreenMessagesDe,
	(char * *)saveScreenMessagesEs
};

// Address: 0x001FBB7C
char * ioMessagesJa[15] = {
	"\223\307\202\335\202\261\202\335\222\206\201B",
	"JSRF Game Save Data\202\360\223\307\202\335\202\261\202\337\202\334$n\202\271\202\361\201B$n\202`\203{\203^\203\223\202\360\211\237\202\265\202\304\221\261\202\257\202\304\202\255\202\276\202\263\202\242\201B",
	"Xbox \203\201\203\202\203\212\203\206\203j\203b\203g <%s> \202\252$n\216g\227p\222\206\202\311\216\346\202\350\212O\202\263\202\352\202\334\202\265\202\275\201B$n\203t\203@\203C\203\213\202\314\223\307\202\335\202\261\202\335\202\305\226\342\221\350\202\252\224\255\220\266\202\265\202\334\202\265\202\275\201B$n\202` \202\360\211\237\202\265\202\304\221\261\202\257\202\304\202\255\202\276\202\263\202\242\201B",
	"\203Q\201[\203\200\202\360\220V\213K\202\311\225\333\221\266\202\267\202\351\202\275\202\337\202\311\225K\227v$n\202\310\213\363\202\253\203u\203\215\203b\203N\202\252\202\240\202\350\202\334\202\271\202\361\201B$n\203Q\201[\203\200\202\360\225\333\221\266\202\267\202\351\202\311\202\315\201A\202\240\202\306%d\203u\203\215$n\203b\203N\202\314\213\363\202\253\227e\227\312\202\252\225K\227v\202\305\202\267\201B$n\202`\203{\203^\203\223\202\360\211\237\202\265\202\304\225\333\221\266\202\271\202\270\202\311\221\261\202\257\202\351$n\202\251\201A\202a\203{\203^\203\223\202\360\211\237\202\265\202\304\213\363\202\253\203u\203\215\203b\203N$n\202\360\212m\225\333\202\265\202\304\202\255\202\276\202\263\202\242\201B",
	"\203\201\203\202\203\212\203\206\203j\203b\203g\201\203%s\201\204\202\311\225\333\221\266\222\206\202\305\202\267\201B$n\203\201\203\202\203\212\203\206\203j\203b\203g\202\342\203R\203\223\203g\203\215\201[\203\211\201[\202\360\216\346\202\350\212O\202\263\202\310\202\242\202\305\202\255\202\276\202\263\202\242\201B",
	"\225\333\221\266\222\206\201B",
	"Failed saving.",
	"Failed saving.",
	"\203\215\201[\203h\202\252\217I\202\355\202\350\202\334\202\265\202\275\201B",
	"\203Z\201[\203u\202\252\217I\202\355\202\350\202\334\202\265\202\275\201B$n\202`\203{\203^\203\223\202\360\211\237\202\265\202\304\221\261\202\257\202\304\202\255\202\276\202\263\202\242\201B",
	"\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g%d\202\311\220\332\221\261\202\265\222\274$n\202\265\202\304\202\255\202\276\202\263\202\242\201B",
	"\203f\203B\203X\203N\202\311\226\342\221\350\202\252\202\240\202\350\202\334\202\267\201B$n\203f\203B\203X\203N\202\252\202\346\202\262\202\352\202\304\202\242\202\351\202\251\201A\217\235\202\302\202\242$n\202\304\202\242\202\351\211\302\224\\\220\253\202\252\202\240\202\350\202\334\202\267\201B",
	"\203R\203\223\203g\203\215\201[\203\211\202\360\220\332\221\261\202\265\222\274\202\265\202\304\202\255\202\276\202\263$n\202\242\201B",
	"\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g%d\202\311\220\332\221\261\202\265\222\274$n\202\265\201A\202r\202s\202`\202q\202s\203{\203^\203\223\202\360\211\237\202\265\202\304\221\261\202\257$n\202\304\202\255\202\276\202\263\202\242\201B",
	"\203O\203\211\203t\203B\203e\203B\201E\203f\201[\203^\202\314\210\352\225\224\202\334\202\275\202\315$n\221S\225\224\202\360\223\307\202\335\202\261\202\337\202\334\202\271\202\361\201B$n\202`\203{\203^\203\223\202\360\211\237\202\265\202\304\221\261\202\257\202\304\202\255\202\276\202\263\202\242\201B"
};

// Address: 0x001FBBB8
char * ioMessagesEn[15] = {
	"Now loading.",
	"Unable to load JSRF Game Save $nData.$nPress the A button to continue.",
	"Xbox \203\201\203\202\203\212\203\206\203j\203b\203g <%s> \202\252\216g\227p\222\206\202\311\216\346\202\350\212O\202\263\202\352\202\334\202\265\202\275\201B$n\203t\203@\203C\203\213\202\314\223\307\202\335\202\261\202\335\202\305\226\342\221\350\202\252\224\255\220\266\202\265\202\334\202\265\202\275\201B$n\202` \202\360\211\237\202\265\202\304\221\261\202\257\202\304\202\255\202\276\202\263\202\242\201B",
	"Insufficient memory. To create a $nnew save game, %d more free blocks $nare required.$nPress the A button to continue $nwithout saving, or press the B $nbutton to try to create free $nblocks of memory.",
	"\203\201\203\202\203\212\203\206\203j\203b\203g<%s>\202\311\225\333\221\266\222\206\202\305\202\267\201B$n\203\201\203\202\203\212\203\206\203j\203b\203g\202\342\203R\203\223\203g\203\215\201[\203\211\201[\202\360\216\346\202\350\212O\202\263\202\310\202\242\202\305\202\255\202\276\202\263\202\242\201B",
	"saving...",
	"Failed saving.",
	"Failed saving.",
	"Done loading.",
	"Done saving.$nPress the A button to continue.",
	"Please reconnect the controller $nto the controller port %d.",
	"There's a problem with the disc $nyou're using. $nIt may be dirty or damaged.",
	"Please reconnect the controller.",
	"Please reconnect the controller $nto the controller port %d and $npress START to continue.",
	"Unable to load Graffiti. $nPress the A button to continue."
};

// Address: 0x001FBBF4
char * ioMessagesFr[15] = {
	"\203Z\201[\203u\203f\201[\203^\202\360\223\307\202\335\215\236\202\335\222\206\202\305\202\267\201B$n\203\201\203\202\203\212\203\206\203j\203b\203g\202\342\203R\203\223\203g\203\215\201[\203\211\202\360\216\346\202\350\212O\202\263\202\310\202\242\202\305\202\255\202\276\202\263\202\242\201B",
	"Unable to load the saved data.$nPress A to continue.",
	"Xbox \203\201\203\202\203\212\203\206\203j\203b\203g <%s> \202\252\216g\227p\222\206\202\311\216\346\202\350\212O\202\263\202\352\202\334\202\265\202\275\201B$n\203t\203@\203C\203\213\202\314\223\307\202\335\202\261\202\335\202\305\226\342\221\350\202\252\224\255\220\266\202\265\202\334\202\265\202\275\201B$n\202` \202\360\211\237\202\265\202\304\221\261\202\257\202\304\202\255\202\276\202\263\202\242\201B",
	"Insufficient memory. To create a $nnew save game, %d more free blocks $nare required.$nPress the A button to continue $nwithout saving, or press the $nB button to try to create free $nblocks of memory.",
	"\203\201\203\202\203\212\203\206\203j\203b\203g<%s>\202\311\225\333\221\266\222\206\202\305\202\267\201B$n\203\201\203\202\203\212\203\206\203j\203b\203g\202\342\203R\203\223\203g\203\215\201[\203\211\201[\202\360\216\346\202\350\212O\202\263\202\310\202\242\202\305\202\255\202\276\202\263\202\242\201B",
	"Saving game data. $nPlease don't turn off your Xbox $nconsole.",
	"$n$n$n        Failed saving.",
	"$n$n$n        Failed saving.",
	"$n$n$n        Done loading.",
	"$n$n$n        Done saving.",
	"Please reconnect the controller $nto the controller port %d and $npress START to continue.",
	"There's a problem with the disc $nyou're using. $nIt may be dirty or damaged.",
	"Please reconnect the controller $nand press START to continue.",
	"Please reconnect the controller $nto the controller port %d and $npress START to continue.",
	"Unable to load Graffiti. $nPress the A button to continue."
};

// Address: 0x001FBC30
char * ioMessagesDe[15] = {
	"\203Z\201[\203u\203f\201[\203^\202\360\223\307\202\335\215\236\202\335\222\206\202\305\202\267\201B$n\203\201\203\202\203\212\203\206\203j\203b\203g\202\342\203R\203\223\203g\203\215\201[\203\211\202\360\216\346\202\350\212O\202\263\202\310\202\242\202\305\202\255\202\276\202\263\202\242\201B",
	"Unable to load the saved data.$nPress A to continue.",
	"Xbox \203\201\203\202\203\212\203\206\203j\203b\203g <%s> \202\252\216g\227p\222\206\202\311\216\346\202\350\212O\202\263\202\352\202\334\202\265\202\275\201B$n\203t\203@\203C\203\213\202\314\223\307\202\335\202\261\202\335\202\305\226\342\221\350\202\252\224\255\220\266\202\265\202\334\202\265\202\275\201B$n\202` \202\360\211\237\202\265\202\304\221\261\202\257\202\304\202\255\202\276\202\263\202\242\201B",
	"Insufficient memory. To create a $nnew save game, %d more free blocks $nare required.$nPress the A button to continue $nwithout saving, or press the $nB button to try to create free $nblocks of memory.",
	"\203\201\203\202\203\212\203\206\203j\203b\203g<%s>\202\311\225\333\221\266\222\206\202\305\202\267\201B$n\203\201\203\202\203\212\203\206\203j\203b\203g\202\342\203R\203\223\203g\203\215\201[\203\211\201[\202\360\216\346\202\350\212O\202\263\202\310\202\242\202\305\202\255\202\276\202\263\202\242\201B",
	"Saving game data. $nPlease don't turn off your Xbox $nconsole.",
	"$n$n$n        Failed saving.",
	"$n$n$n        Failed saving.",
	"$n$n$n        Done loading.",
	"$n$n$n        Done saving.",
	"Please reconnect the controller $nto the controller port %d and $npress START to continue.",
	"There's a problem with the disc $nyou're using. $nIt may be dirty or damaged.",
	"Please reconnect the controller $nand press START to continue.",
	"Please reconnect the controller $nto the controller port %d and $npress START to continue.",
	"Unable to load Graffiti. $nPress the A button to continue."
};

// Address: 0x001FBC6C
char * ioMessagesEs[15] = {
	"\203Z\201[\203u\203f\201[\203^\202\360\223\307\202\335\215\236\202\335\222\206\202\305\202\267\201B$n\203\201\203\202\203\212\203\206\203j\203b\203g\202\342\203R\203\223\203g\203\215\201[\203\211\202\360\216\346\202\350\212O\202\263\202\310\202\242\202\305\202\255\202\276\202\263\202\242\201B",
	"Unable to load the saved data.$nPress A to continue.",
	"Xbox \203\201\203\202\203\212\203\206\203j\203b\203g <%s> \202\252\216g\227p\222\206\202\311\216\346\202\350\212O\202\263\202\352\202\334\202\265\202\275\201B$n\203t\203@\203C\203\213\202\314\223\307\202\335\202\261\202\335\202\305\226\342\221\350\202\252\224\255\220\266\202\265\202\334\202\265\202\275\201B$n\202` \202\360\211\237\202\265\202\304\221\261\202\257\202\304\202\255\202\276\202\263\202\242\201B",
	"Insufficient memory. To create a $nnew save game, %d more free blocks $nare required.$nPress the A button to continue $nwithout saving, or press the $nB button to try to create free $nblocks of memory.",
	"\203\201\203\202\203\212\203\206\203j\203b\203g<%s>\202\311\225\333\221\266\222\206\202\305\202\267\201B$n\203\201\203\202\203\212\203\206\203j\203b\203g\202\342\203R\203\223\203g\203\215\201[\203\211\201[\202\360\216\346\202\350\212O\202\263\202\310\202\242\202\305\202\255\202\276\202\263\202\242\201B",
	"Saving game data. $nPlease don't turn off your Xbox $nconsole.",
	"$n$n$n        Failed saving.",
	"$n$n$n        Failed saving.",
	"$n$n$n        Done loading.",
	"$n$n$n        Done saving.",
	"Please reconnect the controller $nto the controller port %d and $npress START to continue.",
	"There's a problem with the disc $nyou're using. $nIt may be dirty or damaged.",
	"Please reconnect the controller $nand press START to continue.",
	"Please reconnect the controller $nto the controller port %d and $npress START to continue.",
	"Unable to load Graffiti. $nPress the A button to continue."
};

extern char * ioMessagesJa[15];
extern char * ioMessagesEn[15];
extern char * ioMessagesFr[15];
extern char * ioMessagesDe[15];
extern char * ioMessagesEs[15];
// Address: 0x001FBCA8
// Layout: stand-in (the five tables are cast to the type they decay to)
char ** ioMessages[5] = {
	(char * *)ioMessagesJa,
	(char * *)ioMessagesEn,
	(char * *)ioMessagesFr,
	(char * *)ioMessagesDe,
	(char * *)ioMessagesEs
};
