/* JSRF Decompilation: JSRF/CMissionMenu.cpp
Object 0x000740A0-0x00074BB2 (provisional name): CMissionMenu, a menu object
made by its parent. The scalar
deleting destructor 0x00074660 is generated with the vtable by the
constructor; it sits between PollPad and Exec0Default in the original,
where the compiled object has it in a section of its own (match.py reports
the unit as disordered for that reason).

The proposed boundary at 0x00074460 (tools/objects.py) is wrong: the scalar
deleting destructor at 0x00074660 belongs to the constructor and destructor
of this class, which are in front of it, and PollPad, the scalar deleting destructor 0x00074660 and
Exec0Default are compiled together with them (Exec0Default calls
PollPad, ReportToMissionManager and CloseMenu).
*/

#include "CMissionMenu.hpp"
#include "Language.hpp"
#include "PadHost.hpp"
#include "TrtSoundXbox.hpp"

BOOL IsMessageBoxAbsent();
void showReconnectNMessage(UINT controllerId);
void SetMenuOpen(UINT val);
void __cdecl SetBarsTarget(int target);
void SetBarsFrames(float frames);
void SetBarsAlpha(float alpha);

// The retry prompt, which nothing reads, and the continue prompt in each language.
// Address: 0x0020CFA8
char * g_continueTexts[6] = {
	"Retry",
	"\203Q\201[\203\200\202\360\221\261\202\257\202\351?",
	"Continue?",
	"Continue?(FR)",
	"Continue?(GR)",
	"Continue?(ESP"
};

// Address: 0x000740A0
// Status: matching
// The parent (the class CClearScreen calls CMissionWindow) is asked twice
// through CloseHudPart and gives the player (+0xA4), a value (+0xA8) and a
// count (+0xAC); without a parent they are 0, -1 and 1. All ten repeat
// counters start at 0 with the limit 15 (the two stick counters at -1: idle).
// Of the ten entries only the first two are enabled, and the cursor starts on
// entry 1 when bit 0 or bit 2 of the flags is set. The tests of the flag word
// have to be two single-bit tests: one test of both bits gets a different
// layout.
CMissionMenu::CMissionMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID creator, DWORD flags) :
	CActBase(lpParent, ActID, ActFlag), creatorId(creator) {
	this->flags = flags;
	CMissionWindow * owner = (CMissionWindow *)this->getParentAction();
	if (owner != NULL) {
		owner->CloseHudPart(7, 7);
		owner->CloseHudPart(8, 7);
		this->controller = owner->controller;
		this->pad = owner->pad;
		this->playerWord = owner->GetPlayerWord(8);
	} else {
		this->controller = 0;
		this->pad = -1;
		this->playerWord = 1;
	}
	this->menuFlags = 0;
	this->state = 0;
	this->cursor = 0;
	for (int i = 0; i < 10; i++) {
		this->repeats[i].count = 0;
		this->repeats[i].limit = 15;
	}
	this->repeats[4].count = -1;
	this->repeats[5].count = -1;
	for (int i = 0; i < 10; i++) {
		this->entryEnabled[i] = 0;
	}
	for (int i = 0; i < 2; i++) {
		this->entryEnabled[i] = 1;
	}
	if ((this->flags & 1) || (this->flags & 4)) {
		this->cursor = 1;
	} else {
		this->cursor = 0;
	}
	SetMenuOpen(1);
}

// Address: 0x00074660
// Status: matching
// CMissionMenu::`scalar_deleting_destructor', generated here with the vtable
// by the constructor 0x000740A0.

// Address: 0x00074680
// Status: matching
// The state machine of the menu (+0x94, 0-4, 5 is the closing state set by the
// helpers). Nothing happens while the pad of the player is not allocated; with
// the pad unplugged it asks for it to be reconnected. Every frame it calls
// CloseWindow on the object with the id +0xB0.
// State 0 (and the fall through into 1): with bit 0x8000000 and one player
// camera it makes the object 0x1164 and calls SetBarsTarget/e0/900; then the
// flag bits choose the first child: 0x40000000, 0x20000000, 0x10000000 or
// bit 31 an CEffectModel with the type 6, 3, 8 or 1 (state 1); 0x2000000 the
// same with +0xAC + 0x27 (state 2); bit 0 an MissionMenuLabel; bit 2 an
// CChoiceBox with the text for the language (state 4); bit 0x4000000 (also
// after the bit 0 child) goes to state 5 and calls ReportToMissionManager, the rest to
// state 3. States 1 and 2 wait until the child has set +0xA0 and then make
// the next child with the same choices (state 2 does not look at 0x2000000,
// state 1 makes the +0xAC child and goes to state 2). State 3 counts frames,
// runs PollPad and closes the menu after 420 frames when bit 1 of the
// flags is set; state 4 closes it when the text object is done.
// The choices are written out in every state: the compiler merges the common
// tails, and a shared helper changes the layout.
void CMissionMenu::Exec0Default() {
	if (!IsMessageBoxAbsent()) {
		return;
	}
	if (g_inputs[this->controller].connected == 0) {
		showReconnectNMessage(this->controller);
		return;
	}
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->creatorId);
	if (owner != NULL) {
		owner->CloseWindow();
	}
	switch (this->state) {
	case 0: {
		this->stateFrames = 0;
		if ((this->flags & 0x8000000) && g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) == 1) {
			if (g_lpActMan->GetAction((eACTID)0x1164) == NULL) {
				new CScreenBars(this, (eACTID)0x1164, (eACTFLAG)0x100, 0, 4.0f, 0);
			}
			SetBarsTarget(2);
			SetBarsFrames(1.0f);
			SetBarsAlpha(0.5f);
		}
		UINT type;
		if (this->flags & 0x40000000) {
			type = 6;
		} else if (this->flags & 0x20000000) {
			type = 3;
		} else if (this->flags & 0x10000000) {
			type = 8;
		} else if (this->flags & 0x80000000) {
			type = 1;
		} else {
			type = 0;
		}
		if (type != 0) {
			new CEffectModel(this, (eACTID)-1, (eACTFLAG)0x100, type, &this->childDone, 0x12000000, -1);
			this->state = 1;
		} else if (this->flags & 0x2000000) {
			this->childDone = 0;
			new CEffectModel(this, (eACTID)-1, (eACTFLAG)0x100, this->playerWord + 0x27, &this->childDone, 0x12000000, -1);
			this->state = 2;
		} else if (this->flags & 1) {
			new MissionMenuLabel(this, (eACTID)-1, (eACTFLAG)0x100);
			if (!(this->flags & 0x4000000)) {
				this->state = 3;
			} else {
				this->state = 5;
				this->ReportToMissionManager();
			}
		} else if (this->flags & 4) {
			this->state = 4;
			this->childDone = 0;
			new CChoiceBox(this, (eACTID)-1, (eACTFLAG)0x100, (int *)&this->childDone, (int *)&this->cursor, 0, g_continueTexts[1 + g_Language.Get()], 0);
		} else if (!(this->flags & 0x4000000)) {
			this->state = 3;
		} else {
			this->state = 5;
			this->ReportToMissionManager();
		}
	}
	case 1:
		if (this->childDone != 1) {
			break;
		}
		if (this->flags & 0x2000000) {
			this->childDone = 0;
			new CEffectModel(this, (eACTID)-1, (eACTFLAG)0x100, this->playerWord + 0x27, &this->childDone, 0x12000000, -1);
			this->state = 2;
			return;
		}
		if (this->flags & 1) {
			new MissionMenuLabel(this, (eACTID)-1, (eACTFLAG)0x100);
			if (!(this->flags & 0x4000000)) {
				this->state = 3;
			} else {
				this->state = 5;
				this->ReportToMissionManager();
			}
		} else if (this->flags & 4) {
			this->state = 4;
			this->childDone = 0;
			new CChoiceBox(this, (eACTID)-1, (eACTFLAG)0x100, (int *)&this->childDone, (int *)&this->cursor, 0, g_continueTexts[1 + g_Language.Get()], 0);
		} else if (!(this->flags & 0x4000000)) {
			this->state = 3;
		} else {
			this->state = 5;
			this->ReportToMissionManager();
		}
		break;
	case 2:
		if (this->childDone != 1) {
			break;
		}
		if (this->flags & 1) {
			new MissionMenuLabel(this, (eACTID)-1, (eACTFLAG)0x100);
			if (!(this->flags & 0x4000000)) {
				this->state = 3;
			} else {
				this->state = 5;
				this->ReportToMissionManager();
			}
		} else if (this->flags & 4) {
			this->state = 4;
			this->childDone = 0;
			new CChoiceBox(this, (eACTID)-1, (eACTFLAG)0x100, (int *)&this->childDone, (int *)&this->cursor, 0, g_continueTexts[1 + g_Language.Get()], 0);
		} else if (!(this->flags & 0x4000000)) {
			this->state = 3;
		} else {
			this->state = 5;
			this->ReportToMissionManager();
		}
		break;
	case 3:
		this->stateFrames++;
		this->PollPad();
		if ((this->flags & 2) && this->stateFrames >= 0x1a4) {
			this->cursor = 0;
			this->CloseMenu();
		}
		break;
	case 4:
		if (this->childDone == 1) {
			this->CloseMenu();
		}
		break;
	}
}

// Slots 4 and 7: not in this object's code; folded into the identical body at
// 0x000AECC0 (a virtual call of slot 1). Slots 6 and 9: folded into 0x000B3DE0
// (a virtual call of slot 3).
inline void CMissionMenu::Exec0Event() {
	this->Exec0Default();
}

inline void CMissionMenu::DrawListEvent(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CMissionMenu::Exec0CoveredPause() {
	this->Exec0Default();
}

inline void CMissionMenu::DrawListCoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x00074200
// Status: matching
// Reports this object to the object with the id 0x1163 once (two calls with
// the actor id and +0xA8), like CClearScreen's ReportToMissionManager.
void CMissionMenu::ReportToMissionManager() {
	if (!(this->menuFlags & 0x20000000)) {
		CMissionOverlay * child = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
		if (child != NULL) {
			child->SetPadAction(this->m_ActID, this->pad);
			child->ConfirmPad(this->m_ActID, this->pad);
			this->menuFlags |= 0x20000000;
		}
	}
}

// Address: 0x00074260
// Status: matching
// Closes the menu once (bit 31 of +0xB4 is the closed mark): reports it when
// bit 0x4000000 of the flags is set, hands the cursor to the object with the
// id +0xB0 (+0x1704) and calls its ForgetPart unless CloseFromOwner closed the
// menu, then deletes itself and its children.
void CMissionMenu::CloseMenu() {
	if (!(this->menuFlags & 0x80000000)) {
		if (this->flags & 0x4000000) {
			this->ReportToMissionManager();
		}
		CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->creatorId);
		if (owner != NULL) {
			owner->menuEntry = this->cursor;
			if (!(this->menuFlags & 0x40000000)) {
				owner->ForgetPart(0x13);
				owner->windowFlags |= 0x40000000;
			}
		}
		this->menuFlags |= 0x80000000;
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x000742F0
// Status: matching
// Cursor up: steps back to the next enabled entry (the entries in
// +0xB8), wrapping to 1. The wrap tests the cursor before the step, as the
// original does; entry -1 is read when the cursor is 0 and entry 0 is off.
void CMissionMenu::CursorUp() {
	int cursor = this->cursor - 1;
	this->stateFrames = 0;
	this->cursor = cursor;
	if (cursor < 0) {
		this->cursor = 1;
	}
	while (this->entryEnabled[this->cursor] == 0) {
		if (this->cursor < 0) {
			this->cursor = 1;
		} else {
			this->cursor--;
		}
	}
	playSound(eSFXFILE_SYS, 3, NULL);
}

// Address: 0x00074360
// Status: matching
// Cursor down: steps forward to the next enabled entry, wrapping to 0 when
// it is past entry 1 (the first step is not checked).
void CMissionMenu::CursorDown() {
	int cursor = this->cursor + 1;
	this->stateFrames = 0;
	this->cursor = cursor;
	while (this->entryEnabled[this->cursor] == 0) {
		if (this->cursor > 1) {
			this->cursor = 0;
		} else {
			this->cursor++;
		}
	}
	playSound(eSFXFILE_SYS, 3, NULL);
}

// Address: 0x000743C0
// Status: matching
// Marks the menu as closed by its owner (0x40000000) and closes it.
void CMissionMenu::CloseFromOwner() {
	this->menuFlags |= 0x40000000;
	this->CloseMenu();
}

// Address: 0x000743D0
// Status: matching
// Deletes the object with the id 0x1164 (the one 0x00074680 makes), closes the
// menu if that did not happen yet and undoes the call of
// SetMenuOpen the constructor makes.
CMissionMenu::~CMissionMenu() {
	CActBase * act = g_lpActMan->GetAction((eACTID)0x1164);
	if (act != NULL) {
		act->SetDelete(act);
		act->SetDeleteChild(act->m_lpChild);
	}
	this->CloseMenu();
	SetMenuOpen(0);
}

// Address: 0x00074460
// Status: matching
// Reads the pad of the player (+0xA4) in state 3. Button bits 4 and 1 close
// the menu with a sound, bits 8 and 2 only reset the frame counter. When bit
// 0 of the flags is set the d-pad (0x1000 up, 0x2000 down) and the left stick
// (y at most -0.5: up, at least 0.5: down) move the cursor: once on the first
// press, then repeating while held after the delay in the counter pair (it
// starts at 15 frames and shrinks by one per repeat down to 10). The four
// counter pairs of +0x44 (0, 1, 4, 5) are those of d-pad up, down, stick up,
// stick down; a stick counter of -1 means the stick is centred.
// The two button tests are separate single-bit tests with the same body: one
// test of both bits gives a different layout (the compiler merges the tails).
void CMissionMenu::PollPad() {
	UINT pressed = g_inputs[this->controller].pressedButtonMask;
	if (pressed & 4) {
		playSound(eSFXFILE_SYS, 0, NULL);
		this->stateFrames = 0;
		this->CloseMenu();
		return;
	}
	if (pressed & 1) {
		playSound(eSFXFILE_SYS, 0, NULL);
		this->stateFrames = 0;
		this->CloseMenu();
		return;
	}
	if (pressed & 8) {
		this->stateFrames = 0;
		return;
	}
	if (pressed & 2) {
		this->stateFrames = 0;
		return;
	}
	if (this->flags & 1) {
		if (pressed & 0x1000) {
			this->CursorUp();
		}
		if (g_inputs[this->controller].heldButtonMask & 0x1000) {
			if (++this->repeats[0].count > this->repeats[0].limit) {
				this->CursorUp();
				int lim = this->repeats[0].limit - 1;
				this->repeats[0].count = 0;
				this->repeats[0].limit = lim;
				if (this->repeats[0].limit < 10) {
					this->repeats[0].limit = 10;
				}
			}
		} else {
			this->repeats[0].count = 0;
			this->repeats[0].limit = 15;
		}
		if (g_inputs[this->controller].lStickY <= -0.5f) {
			if (this->repeats[4].count == -1) {
				this->repeats[4].count = 0;
				this->CursorUp();
			} else if (++this->repeats[4].count > this->repeats[4].limit) {
				this->CursorUp();
				int lim = this->repeats[4].limit - 1;
				this->repeats[4].count = 0;
				this->repeats[4].limit = lim;
				if (this->repeats[4].limit < 10) {
					this->repeats[4].limit = 10;
				}
			}
		} else {
			this->repeats[4].count = -1;
			this->repeats[4].limit = 15;
		}
		if (g_inputs[this->controller].pressedButtonMask & 0x2000) {
			this->CursorDown();
		}
		if (g_inputs[this->controller].heldButtonMask & 0x2000) {
			if (++this->repeats[1].count > this->repeats[1].limit) {
				this->CursorDown();
				int lim = this->repeats[1].limit - 1;
				this->repeats[1].count = 0;
				this->repeats[1].limit = lim;
				if (this->repeats[1].limit < 10) {
					this->repeats[1].limit = 10;
				}
			}
		} else {
			this->repeats[1].count = 0;
			this->repeats[1].limit = 15;
		}
		if (g_inputs[this->controller].lStickY >= 0.5f) {
			if (this->repeats[5].count == -1) {
				this->repeats[5].count = 0;
				this->CursorDown();
			} else if (++this->repeats[5].count > this->repeats[5].limit) {
				this->CursorDown();
				int lim = this->repeats[5].limit - 1;
				this->repeats[5].count = 0;
				this->repeats[5].limit = lim;
				if (this->repeats[5].limit < 10) {
					this->repeats[5].limit = 10;
				}
			}
		} else {
			this->repeats[5].count = -1;
			this->repeats[5].limit = 15;
		}
	}
}
