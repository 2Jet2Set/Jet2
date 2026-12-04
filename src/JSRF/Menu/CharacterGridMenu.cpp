/* JSRF Decompilation: JSRF/Menu/CharacterGridMenu.cpp
The CCharacterGrid menu and its sprite CSprite, 0x0006FA70-0x000720AF.

Order. The file is written from the top down: constructor, destructor,
Exec0Default and what it calls, the cursor searches, then the small members
and the sprite class. Only the small members and the sprite come out at their
place. The constructor to SearchNextColumn wait for them, the searches from
SearchCellDir0 on wait for SearchNextColumn, InitMenu for ClaimStartCell and
Exec0Default for InitMenu. SearchCellDir3, SearchNextRow, SearchCellDir0 and
SearchNextColumn call each other in a ring; SearchCellDir2 is the last function of
the file that leads into it, so the call that holds nobody back is the one
from SearchCellDir3.

One compiler unit: the cursor searches keep ecx across GetCellRow and
GetCellColumn because those are compiled ahead of them. The sprite constructor
is inline: InitMenu calls its out-of-line copy for the variable sprite
arguments and expands the call with constant arguments.

The two tables of cursor move functions are another object's
(data_0020CC6C.cpp).
*/

#include "CCharacterGridSearch.hpp"
#include "../Event/CFadeManager.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
#include "../Files/Language.hpp"
#include "../Effect/LightStack.hpp"
#include "../Input/PadHost.hpp"

// Read the graphics interface's vtable again at every call.

// Address: 0x00070E30
// Status: matching
CCharacterGrid::CCharacterGrid(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT unused) :
	CDrawBase(lpParent, ActID, ActFlag) {
	LightSettings light;
	memset(&light, 0, sizeof(light));
	light.lightDirection1.x = 0.0f;
	light.lightDirection1.y = 0.0f;
	this->state = STATE_START;
	this->m_dwZSort = 0x14;
	light.lightDirection1.z = 1.0f;
	light.fogEnable = FALSE;
	light.lightColour = 0xFFFFFF;
	light.ambient = 0;
	g_lightStack.SetBasePart(&light);
	g_lightStack.SetPart(&light);
	g_lightStack.ApplyPartLights(FALSE);
	for (int i = 0; i < 4; i++) {
		this->ready[i] = 0;
		this->cursorIds[i] = (eACTID)0;
		this->cursorCellId[i] = -1;
		this->cursorCharId[i] = -1;
		this->cursorCell[i] = -1;
	}
	memcpy(this->cells, FileGet(eFILETYPE_GARAGE, 1, 4, 0), sizeof(this->cells));
	this->positionFiles[0] = FileGet(eFILETYPE_GARAGE, 1, 4, 1);
	this->positionFiles[1] = FileGet(eFILETYPE_GARAGE, 1, 4, 2);
	this->positionFiles[2] = FileGet(eFILETYPE_GARAGE, 1, 4, 3);
	this->UpdateCellUnlocks();
	this->unlockedCount = 0;
	for (int i = 0; i < 24; i++) {
		if (this->cells[i].unlocked != 0) {
			this->unlockedCount++;
		}
	}
	this->quadsCreated = 0;
	this->pulse = 0.0f;
	this->colourA_MAYBE = this->colourR = this->colourG = this->colourB = 100;
	this->pulseSpeed = 1.0f;
}

// Address: 0x00071360
// Status: matching
// CCharacterGrid::`scalar_deleting_destructor', generated here with
// the vtable stored by the constructor 0x70E30.

// Address: 0x00071040
// Status: matching
CCharacterGrid::~CCharacterGrid() {
	this->ReleaseQuads();
}

// Address: 0x00071CB0
// Status: matching
void CCharacterGrid::Exec0Default() {
	CVersusMenu * menu = (CVersusMenu *)g_lpActMan->GetAction(eACTID_VSMENU_MAYBE);
	switch (this->state) {
	case STATE_WAIT_MENU:
		if (menu->ShownPage() == 2) {
			this->state = STATE_INIT;
		}
		break;
	case STATE_START:
		this->state = STATE_WAIT_MENU;
		break;
	case STATE_PICK:
		this->ArePadsConnected();
		if (this->IsEveryPlayerReady()) {
			this->state = STATE_CONFIRM;
			for (int i = 0; i < 4; i++) {
				CGridCursor * cursor = (CGridCursor *)g_lpActMan->GetAction(this->cursorIds[i]);
				if (cursor != NULL) {
					cursor->SetCellPicked(TRUE);
				}
			}
			this->choice = 0;
		}
		break;
	case STATE_CONFIRM: {
		this->ArePadsConnected();
		this->AdvancePulse();
		BYTE buttons = this->ReadMenuButtons();
		if (buttons & 5) {
			switch (this->choice) {
			case 0:
				this->SetCharIdGlobals();
				this->state = STATE_FINISH;
				SetFadeEndColour(0xFF000000, 0.05f);
				this->PlayMenuSound(1);
				return;
			case 1:
				this->state = STATE_PICK;
				for (int i = 0; i < 4; i++) {
					CGridCursor * cursor = (CGridCursor *)g_lpActMan->GetAction(this->cursorIds[i]);
					if (cursor != NULL) {
						if (cursor->padLent_MAYBE == 0) {
							cursor->SetCellPicked(FALSE);
						}
						cursor->SetState(4);
					}
				}
				this->PlayMenuSound(2);
				return;
			case 2:
				this->state = STATE_WAIT_MENU;
				this->ReleaseQuads();
				menu->RequestPage(3);
				this->SetCharIdGlobals();
				for (int i = 0; i < 4; i++) {
					CGridCursor * cursor = (CGridCursor *)g_lpActMan->GetAction(this->cursorIds[i]);
					this->cursorCell[i] = cursor->GetCell();
					this->cells[this->cursorCell[i]].picked = 0;
					this->ready[i] = 0;
				}
				this->PlayMenuSound(1);
				return;
			}
		}
		if (buttons & 0xA) {
			this->state = STATE_PICK;
			for (int i = 0; i < 4; i++) {
				CGridCursor * cursor = (CGridCursor *)g_lpActMan->GetAction(this->cursorIds[i]);
				if (cursor != NULL) {
					if (cursor->padLent_MAYBE == 0) {
						cursor->SetCellPicked(FALSE);
					}
					cursor->SetState(4);
				}
			}
			CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
			if (sound != NULL) {
				sound->PlaySound(8, 2, NULL);
			}
		} else if (buttons & 0x40) {
			if (this->choice > 0) {
				this->choice--;
			} else {
				this->choice = 2;
			}
			this->PlayMenuSound(3);
		} else if (buttons & 0x80) {
			if (this->choice < 2) {
				this->choice++;
			} else {
				this->choice = 0;
			}
			this->PlayMenuSound(3);
		}
		break;
	}
	case STATE_BACK:
		this->state = STATE_WAIT_MENU;
		this->ReleaseQuads();
		menu->RequestPage(1);
		this->PlayMenuSound(2);
		break;
	case STATE_FINISH:
		if (getSomeUnknownAllocated_0x6Field()) {
			menu->RequestPage(4);
		}
		break;
	case STATE_PAD_WAIT: {
		DWORD devices = XGetDevices(&XDEVICE_TYPE_GAMEPAD_TABLE);
		UINT pads[4];
		pads[0] = devices & 1;
		pads[1] = devices & 2;
		pads[2] = devices & 4;
		pads[3] = devices & 8;
		if (pads[this->padWaitPlayer] != 0) {
			this->state = this->stateBeforePadWait;
			for (int i = 0; i < 4; i++) {
				CGridCursor * child = (CGridCursor *)g_lpActMan->GetAction(this->cursorIds[i]);
				child->SetState(4);
			}
		}
		break;
	}
	case STATE_INIT:
		this->InitMenu();
		this->state = STATE_PICK;
		break;
	}
}

// Address: 0x00071850
// Status: matching
// The sprite constructor 0x000709A0 is inline: VC7 expands the second,
// constant-argument new CSprite inline
// and calls the out-of-line copy for the first. rank is set just before its
// loop (set at the top it takes the zero register early) and the sprite loop
// counts with a UINT (jb).
void CCharacterGrid::InitMenu() {
	this->unlockLimit_MAYBE = g_lpActMan->GetGlobal((eGLOBAL)0x1B8);
	for (int i = 0; i < 4; i++) {
		this->cursorCell[i] = -1;
		this->ready[i] = 0;
		this->cursorCellId[i] = -1;
		this->cursorCharId[i] = -1;
	}
	for (int i = 0; i < 24; i++) {
		this->cells[i].selectedBy = -1;
		this->cells[i].picked = 0;
	}
	for (UINT i = 0; i < 4; i++) {
		DWORD pad = g_lpActMan->GetGlobal((eGLOBAL)g_playerPadGlobalIds[i]);
		this->hasPad[i] = (pad > 0 && pad < 5) ? 1 : 0;
		this->sharesPad[i] = 0;
	}
	if (this->sharesPad[0] == 0 && this->sharesPad[1] == 0 && this->sharesPad[2] == 0 && this->sharesPad[3] == 0) {
		this->sharedPadOwner = -1;
	} else {
		this->sharedPadOwner = 0;
		while (this->hasPad[this->sharedPadOwner] == 0) {
			this->sharedPadOwner++;
		}
	}
	int rank = 0;
	for (UINT i = 0; i < 4; i++) {
		if (this->cursorCell[i] == -1 && this->hasPad[i] != 0) {
			this->cursorCell[i] = this->ClaimStartCell(rank, i);
			rank++;
		}
	}
	D3DVECTOR scale;
	scale.x = 0.4666f;
	scale.y = 0.4666f;
	scale.z = 0.4666f;
	for (UINT i = 0; i < 24; i++) {
		if (this->cells[i].unlocked != 0) {
			UINT id = this->cells[i].id;
			SpriteSource source;
			source.values[0] = 1.0f;
			source.values[1] = 0.0f;
			source.values[2] = (float)(id % 11) * 0.087890625f;
			source.values[3] = 0.0f;
			source.values[4] = 1.0f;
			source.values[5] = (float)(id / 11) * 0.087890625f;
			new CSprite(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, 3, 1, 2, -1, &((D3DVECTOR *)this->positionFiles[0])[i], NULL, &scale, &source, 0.0f, 0);
		}
	}
	for (UINT i = 0; i < 4; i++) {
		this->cursorIds[i] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MAYBE_MIN, eACTID_MENUCHILD_MAYBE_MAX);
		if (this->hasPad[i] != 0) {
			new CGridCursor(this, this->cursorIds[i], (eACTFLAG)0x100, i, this->cursorCell[i], TRUE);
		} else {
			new CGridCursor(this, this->cursorIds[i], (eACTFLAG)0x100, i, this->cursorCell[i], FALSE);
		}
	}
	new CSprite(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, 3, 1, 0, -1, NULL, NULL, NULL, NULL, 0.0f, 0);
	for (UINT i = 0; i < 4; i++) {
		new CGridLabel(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, i, this->cursorIds[i]);
	}
	if (this->quadsCreated == 0) {
		for (int i = 0; i < 5; i++) {
			g_drawFactory->createChild(1, 0, &this->quads[i]);
		}
		this->quadsCreated = 1;
	}
}

// Address: 0x00071090
// Status: matching
BOOL CCharacterGrid::ArePadsConnected() {
	DWORD devices = XGetDevices(&XDEVICE_TYPE_GAMEPAD_TABLE);
	UINT pads[4];
	pads[0] = devices & 1;
	pads[1] = devices & 2;
	pads[2] = devices & 4;
	pads[3] = devices & 8;
	for (UINT i = 0; i < 4; i++) {
		if (this->hasPad[i] != 0 && pads[i] == 0) {
			this->EnterPadWait(i);
			return FALSE;
		}
	}
	return TRUE;
}

// Address: 0x00071100
// Status: matching
void CCharacterGrid::DrawListDefault(unsigned) {
	if (this->quadsCreated != 0) {
		switch (this->state) {
		case STATE_CONFIRM:
			this->DrawChoiceMenu(1.1f);
			break;
		case STATE_PAD_WAIT:
			this->DrawPadPrompt(1.0f);
			break;
		}
	}
}

// Address: 0x00071380
// Status: matching
// The original does not reload
// ecx = this between GetCellColumn and SearchNextColumn because VC7 already
// compiled GetCellColumn and knows it leaves ecx alone. Source shape: the
// flag test guards the stores (one return of to), and the sign test of
// flags is a bit test (test/js, where (int)flags >= 0 gives jl).
int CCharacterGrid::SearchCellDir0(int player, int cell, UINT flags) {
	int to = this->cells[cell].neighbour[0];
	do {
		if (this->cells[to].unlocked != 0 && this->cells[to].selectedBy == -1) {
			if ((flags & 0x40000000) == 0) {
				this->cells[cell].selectedBy = -1;
				this->cells[to].selectedBy = player;
				this->cursorCellId[player] = this->cells[to].id;
				this->cursorCharId[player] = this->cells[to].charId;
			}
			return to;
		}
		to = this->cells[to].neighbour[0];
	} while (to != cell);
	if ((flags & 0x80000000) == 0) {
		int found = this->SearchNextColumn(player, this->GetCellColumn(cell), TRUE);
		if (found >= 0) {
			this->cells[cell].selectedBy = -1;
			this->cells[found].selectedBy = player;
			this->cursorCellId[player] = this->cells[found].id;
			this->cursorCharId[player] = this->cells[found].charId;
			return found;
		}
	}
	if (this->cells[to].unlocked != 0 && (this->cells[to].selectedBy == -1 || this->cells[to].selectedBy == player)) {
		return to;
	}
	return -1;
}

// Address: 0x00071490
// Status: matching
// Searches direction 1; see SearchCellDir0 for the source shape and callee register use.
int CCharacterGrid::SearchCellDir1(int player, int cell, UINT flags) {
	int to = this->cells[cell].neighbour[1];
	do {
		if (this->cells[to].unlocked != 0 && this->cells[to].selectedBy == -1) {
			if ((flags & 0x40000000) == 0) {
				this->cells[cell].selectedBy = -1;
				this->cells[to].selectedBy = player;
				this->cursorCellId[player] = this->cells[to].id;
				this->cursorCharId[player] = this->cells[to].charId;
			}
			return to;
		}
		to = this->cells[to].neighbour[1];
	} while (to != cell);
	if ((flags & 0x80000000) == 0) {
		int found = this->SearchNextColumn(player, this->GetCellColumn(cell), FALSE);
		if (found >= 0) {
			this->cells[cell].selectedBy = -1;
			this->cells[found].selectedBy = player;
			this->cursorCellId[player] = this->cells[found].id;
			this->cursorCharId[player] = this->cells[found].charId;
			return found;
		}
	}
	if (this->cells[to].unlocked != 0 && (this->cells[to].selectedBy == -1 || this->cells[to].selectedBy == player)) {
		return to;
	}
	return -1;
}

// Address: 0x00071140
// Status: matching
// Searches direction 3; the same-unit callee register use matters as in
// SearchCellDir0 (here the callee is GetCellRow).
int CCharacterGrid::SearchCellDir3(int player, int cell, UINT flags) {
	int to = this->cells[cell].neighbour[3];
	do {
		if (this->cells[to].unlocked != 0 && this->cells[to].selectedBy == -1) {
			if ((flags & 0x40000000) == 0) {
				this->cells[cell].selectedBy = -1;
				this->cells[to].selectedBy = player;
				this->cursorCellId[player] = this->cells[to].id;
				this->cursorCharId[player] = this->cells[to].charId;
			}
			return to;
		}
		to = this->cells[to].neighbour[3];
	} while (to != cell);
	if ((flags & 0x80000000) == 0) {
		int found = this->SearchNextRow(player, GetCellRow(cell), TRUE);
		if (found >= 0) {
			this->cells[cell].selectedBy = -1;
			this->cells[found].selectedBy = player;
			this->cursorCellId[player] = this->cells[found].id;
			this->cursorCharId[player] = this->cells[found].charId;
			return found;
		}
	}
	if (this->cells[to].unlocked != 0 && (this->cells[to].selectedBy == -1 || this->cells[to].selectedBy == player)) {
		return to;
	}
	return -1;
}

// Address: 0x00071250
// Status: matching
// The next group's cell is found by the search SearchCellDir3 or, past the
// count unlockedCount, taken as the neighbour; the neighbour branch tests the
// cell's selectedBy and assigns the same cell either way (the two arms were
// probably different once). VC7 merges the arms only after laying out the
// test, so the original keeps a dead lea of the cell index (any field whose
// offset is not a multiple of 8 gives the same bytes).
int CCharacterGrid::SearchNextColumn(int player, int group, BOOL forward) {
	int step = (forward != 0) * 2 - 1;
	int g = group + step;
	while (g != group) {
		int cell;
		switch (g) {
		case 0: cell = 9; break;
		case 1: cell = 0xF; break;
		case 2: cell = 0x14; break;
		case 3: cell = 0x17; break;
		case 4: cell = 0x16; break;
		case 5: cell = 0x13; break;
		case 6: cell = 0xE; break;
		default: cell = -1; break;
		}
		int found;
		if (this->unlockLimit_MAYBE < this->unlockedCount) {
			found = this->SearchCellDir3(player, cell, 0xC0000000);
		} else {
			int to = this->cells[cell].neighbour[3];
			if (this->cells[to].selectedBy == -1) {
				found = to;
			} else {
				found = to;
			}
		}
		if (found >= 0) {
			return found;
		}
		g += step;
		if (forward) {
			if (g > 6) {
				g = 0;
			}
		} else if (g < 0) {
			g = 6;
		}
	}
	return -1;
}

// Address: 0x000715A0
// Status: matching
// Direction 0 of SearchNextColumn (see there for the identical arms).
int CCharacterGrid::SearchNextRow(int player, int group, BOOL forward) {
	int step = (forward != 0) * 2 - 1;
	int g = group + step;
	while (g != group) {
		int cell;
		switch (g) {
		case 0: cell = 0; break;
		case 1: cell = 3; break;
		case 2: cell = 8; break;
		case 3: cell = 0xE; break;
		case 4: cell = 0x13; break;
		case 5: cell = 0x16; break;
		case 6: cell = 0x17; break;
		default: cell = -1; break;
		}
		int found;
		if (this->unlockLimit_MAYBE < this->unlockedCount) {
			found = this->SearchCellDir0(player, cell, 0xC0000000);
		} else {
			int to = this->cells[cell].neighbour[0];
			if (this->cells[to].selectedBy == -1) {
				found = to;
			} else {
				found = to;
			}
		}
		if (found >= 0) {
			return found;
		}
		g += step;
		if (forward) {
			if (g > 6) {
				g = 0;
			}
		} else if (g < 0) {
			g = 6;
		}
	}
	return -1;
}

// Address: 0x00071680
// Status: matching
int CCharacterGrid::ClaimStartCell(int rank, int slot) {
	for (UINT i = 0; i < 7; i++) {
		int cell;
		switch (i) {
		case 0: cell = 0; break;
		case 1: cell = 3; break;
		case 2: cell = 8; break;
		case 3: cell = 0xE; break;
		case 4: cell = 0x13; break;
		case 5: cell = 0x16; break;
		case 6: cell = 0x17; break;
		default: cell = -1; break;
		}
		int found = this->SearchCellDir0(rank, cell, 0xC0000000);
		if (found >= 0) {
			this->cells[found].selectedBy = slot;
			this->cursorCellId[slot] = this->cells[found].id;
			this->cursorCharId[slot] = this->cells[found].charId;
			return found;
		}
	}
	return -1;
}

// Address: 0x00071740
// Status: matching
// Searches direction 2; see SearchCellDir0 (here the callee is GetCellRow).
int CCharacterGrid::SearchCellDir2(int player, int cell, UINT flags) {
	int to = this->cells[cell].neighbour[2];
	do {
		if (this->cells[to].unlocked != 0 && this->cells[to].selectedBy == -1) {
			if ((flags & 0x40000000) == 0) {
				this->cells[cell].selectedBy = -1;
				this->cells[to].selectedBy = player;
				this->cursorCellId[player] = this->cells[to].id;
				this->cursorCharId[player] = this->cells[to].charId;
			}
			return to;
		}
		to = this->cells[to].neighbour[2];
	} while (to != cell);
	if ((flags & 0x80000000) == 0) {
		int found = this->SearchNextRow(player, this->GetCellRow(cell), FALSE);
		if (found >= 0) {
			this->cells[cell].selectedBy = -1;
			this->cells[found].selectedBy = player;
			this->cursorCellId[player] = this->cells[found].id;
			this->cursorCharId[player] = this->cells[found].charId;
			return found;
		}
	}
	if (this->cells[to].unlocked != 0 && (this->cells[to].selectedBy == -1 || this->cells[to].selectedBy == player)) {
		return to;
	}
	return -1;
}

// Address: 0x0006FA70
// Status: matching
void CCharacterGrid::ReleaseQuads() {
	if (this->quadsCreated != 0) {
		for (int i = 0; i < 5; i++) {
			if (this->quads[i] != NULL) {
				this->quads[i]->Release();
				this->quads[i] = NULL;
			}
		}
		this->quadsCreated = 0;
	}
}

// Address: 0x0006FAC0
// Status: matching
// Merges the four pads into one menu button mask. Pad bits 0 and 2 give 0x5,
// bits 1 and 3 give 0xA; the face buttons 0x1000-0x8000 give 0x10-0x80 and,
// with the auto-repeat counter g_menuRepeatFrames (15 frames after a press, then
// 10), repeat while held. The counter lives in a local and is written back
// once. Each of the two merged masks is tested as two single-bit tests: with
// one mask test the loop body is small enough for VC7 to unroll the loop
// completely, where the original is unrolled by four and keeps the loop test
// (any real extra branch in the body gives that shape).
UINT CCharacterGrid::ReadMenuButtons() {
	UINT buttons = 0;
	UINT repeat = g_menuRepeatFrames;
	for (UINT i = 0; i < 4; i++) {
		UINT pressed = g_inputs[i].pressedButtonMask;
		if ((pressed & 0x1) || (pressed & 0x4)) {
			buttons |= 0x5;
		}
		if ((pressed & 0x2) || (pressed & 0x8)) {
			buttons |= 0xA;
		}
		if (pressed & 0x1000) {
			buttons |= 0x10;
			repeat = 15;
		}
		if (pressed & 0x2000) {
			buttons |= 0x20;
			repeat = 15;
		}
		if (pressed & 0x4000) {
			buttons |= 0x40;
			repeat = 15;
		}
		if (pressed & 0x8000) {
			buttons |= 0x80;
			repeat = 15;
		}
		UINT held = g_inputs[i].heldButtonMask;
		if ((held & 0x1000) && repeat == 0) {
			buttons |= 0x10;
			repeat = 10;
		}
		if ((held & 0x2000) && repeat == 0) {
			buttons |= 0x20;
			repeat = 10;
		}
		if ((held & 0x4000) && repeat == 0) {
			buttons |= 0x40;
			repeat = 10;
		}
		if ((held & 0x8000) && repeat == 0) {
			buttons |= 0x80;
			repeat = 10;
		}
	}
	g_menuRepeatFrames = repeat;
	if (g_menuRepeatFrames > 0) {
		g_menuRepeatFrames--;
	}
	return buttons;
}

// Address: 0x0006FD50
// Status: matching
void CCharacterGrid::EnterPadWait(int player) {
	this->padWaitPlayer = player;
	this->stateBeforePadWait = this->state;
	this->state = STATE_PAD_WAIT;
	for (int i = 0; i < 4; i++) {
		CGridCursor * child = (CGridCursor *)g_lpActMan->GetAction(this->cursorIds[i]);
		child->SetState(2);
	}
}

// Address: 0x0006FDB0
// Status: matching
void CCharacterGrid::SetCharIdGlobals() {
	for (int i = 0; i < 4; i++) {
		if (this->hasPad[i] == 0 && this->sharesPad[i] == 0) {
			g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CHARID_P1 + i), -1);
		} else {
			g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CHARID_P1 + i), this->cursorCharId[i]);
		}
	}
}

// Address: 0x0006FE00
// Status: matching
BOOL CCharacterGrid::FindUnreadyPlayer(UINT * out) {
	BOOL found = FALSE;
	for (UINT i = 0; i < 4; i++) {
		if (this->sharesPad[i] != 0 && this->ready[i] == 0) {
			*out = i;
			found = TRUE;
			break;
		}
	}
	return found;
}

// Address: 0x0006FE40
// Status: matching
// Quality: stand-in (the language is cast to UINT in the switch, for the layout of its jumps)
// Draws the frame quad of the menu and the labels of the table g_padPromptLabels
// that belong to the current language and owner, one line (24 pixels) below
// the other. The language is compared unsigned (VC7 treats the enum as
// signed, hence the cast), which also gives the original's jump layout for
// the switch.
void CCharacterGrid::DrawPadPrompt(float depth) {
	// Address: 0x0020CC90
	// Symbol: ?g_padPromptLabels@?1??DrawPadPrompt@CCharacterGrid@@QAEXM@Z@4PAUMenuLabel@@A
	static MenuLabel g_padPromptLabels[23] = {
		{ 0, 0, "\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g\202P\202\311\220\332\221\261\202\265\222\274\202\265\202\304" },
		{ 0, 1, "\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g\202Q\202\311\220\332\221\261\202\265\222\274\202\265\202\304" },
		{ 0, 2, "\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g\202R\202\311\220\332\221\261\202\265\222\274\202\265\202\304" },
		{ 0, 3, "\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g\202S\202\311\220\332\221\261\202\265\222\274\202\265\202\304" },
		{ 0, -1, "\202\255\202\276\202\263\202\242\201B" },
		{ 1, -1, "Please reconnect the controller" },
		{ 1, 0, "to the controller port 1." },
		{ 1, 1, "to the controller port 2." },
		{ 1, 2, "to the controller port 3." },
		{ 1, 3, "to the controller port 4." },
		{ 2, 0, "Connect Pad Port 1(Fr)" },
		{ 2, 1, "Connect Pad Port 2(Fr)" },
		{ 2, 2, "Connect Pad Port 3(Fr)" },
		{ 2, 3, "Connect Pad Port 4(Fr)" },
		{ 3, 0, "Connect Pad Port 1(Gr)" },
		{ 3, 1, "Connect Pad Port 2(Gr)" },
		{ 3, 2, "Connect Pad Port 3(Gr)" },
		{ 3, 3, "Connect Pad Port 4(Gr)" },
		{ 4, 0, "Connect Pad Port 1(Esp)" },
		{ 4, 1, "Connect Pad Port 2(Esp)" },
		{ 4, 2, "Connect Pad Port 3(Esp)" },
		{ 4, 3, "Connect Pad Port 4(Esp)" },
		{ -1, -1, NULL }
	};
	if (this->quads[0]->BeginBatch() >= 0) {
		int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 3));
		if (g_texIndexPerStage[0] != texIndex) {
			g_texIndexPerStage[0] = texIndex;
			g_pMGameGLInterface->setTextureByIndex(0, texIndex);
		}
		MenuVertex v[4];
		v[0].x = v[2].x = 145.0f;
		v[0].y = v[1].y = 140.0f;
		v[1].x = v[3].x = 495.0f;
		v[2].y = v[3].y = 340.0f;
		v[0].u = v[2].u = 0.642578125f;
		v[0].v = v[1].v = 0.015625f;
		v[1].u = v[3].u = 0.9853515625f;
		v[2].v = v[3].v = 0.2119140625f;
		v[0].colour = v[1].colour = v[2].colour = v[3].colour = 0xFFFFFFFF;
		v[0].specular_MAYBE = v[1].specular_MAYBE = v[2].specular_MAYBE = v[3].specular_MAYBE = 0;
		this->quads[0]->SetScale(depth, -0.1f);
		this->quads[0]->WriteQuad(v, FALSE);
		this->quads[0]->EndBatch();
	}
	this->quads[0]->DrawQuads(1);
	UINT row = 0;
	for (int i = 0; g_padPromptLabels[i].language != -1; i++) {
		if (g_padPromptLabels[i].language == g_Language.Get() && (g_padPromptLabels[i].owner == this->padWaitPlayer || g_padPromptLabels[i].owner == -1)) {
			switch ((UINT)g_Language.Get()) {
			case eLANGUAGE_EN: case eLANGUAGE_FR: case eLANGUAGE_DE: case eLANGUAGE_ES:
				drawTextEx(170.0f, (float)row + 170.0f, depth, 0xFF000000, 0.8f, 0.8f, g_padPromptLabels[i].text);
				break;
			case eLANGUAGE_JA:
				drawTextEx(170.0f, (float)row + 170.0f, depth, 0xFF000000, 0.7f, 0.8f, g_padPromptLabels[i].text);
				break;
			}
			row += 0x18;
		}
	}
}

// Address: 0x00070060
// Status: matching
// Draws the three cursor lines (the one of the selected player in the pulse
// colour, the others black), the frame quad of the selection and its label.
// depth is the depth, the quads are drawn at depth + 0.1 and + 0.05.
void CCharacterGrid::DrawChoiceMenu(float depth) {
	// Address: 0x0020CDA4
	// Symbol: ?g_choiceMenuTexts@?1??DrawChoiceMenu@CCharacterGrid@@QAEXM@Z@4PAPADA
	static char * g_choiceMenuTexts[15] = {
		"\202\261\202\352\202\305\202\242\202\242\201H",
		"\202\261\202\352\202\305\202\242\202\242\201H",
		"\203O\203\211\203t\203B\203e\203B\202\360\225\317\202\246\202\351",
		"Is this what ya want?",
		"Is this what ya want?",
		"Change graffiti to use",
		"Is this what ya want?(Fr)",
		"Is this what ya want?(Fr)",
		"Change graffiti to use(Fr)",
		"Is this what ya want?(Ger)",
		"Is this what ya want?(Gr)",
		"Change graffiti to use(Gr)",
		"Is this what ya want?(Esp)",
		"Is this what ya want?(Esp)",
		"Change graffiti to use(Esp)"
	};
	// Address: 0x0020CDE0
	// Symbol: ?g_choiceMenuLines@?1??DrawChoiceMenu@CCharacterGrid@@QAEXM@Z@4PAUMenuLine@@A
	static MenuLine g_choiceMenuLines[3] = {
		{ 163.0f, 241.0f, 234.0f, 280.0f },
		{ 241.0f, 241.0f, 313.0f, 280.0f },
		{ 348.0f, 241.0f, 474.0f, 280.0f }
	};
	for (UINT i = 0; i < 3; i++) {
		D3DCOLOR colour = 0xFF000000;
		if (i == this->choice) {
			colour = (((0xFFFFFF00 | this->colourR) << 8 | this->colourG) << 8) | this->colourB;
		}
		if (this->quads[2 + i]->BeginBatch() >= 0) {
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			MenuVertex v[2];
			v[0].x = g_choiceMenuLines[i].x0;
			v[0].y = g_choiceMenuLines[i].y0;
			v[1].x = g_choiceMenuLines[i].x1;
			v[1].y = g_choiceMenuLines[i].y1;
			v[0].u = v[0].v = 0.0f;
			v[1].u = v[1].v = 0.0f;
			v[0].specular_MAYBE = v[1].specular_MAYBE = 0;
			v[0].colour = v[1].colour = colour;
			this->quads[2 + i]->SetScale(depth + 0.1f, -0.1f);
			this->quads[2 + i]->WriteQuad(v, TRUE);
			this->quads[2 + i]->EndBatch();
		}
		this->quads[2 + i]->DrawQuads(1);
	}
	if (this->quads[1]->BeginBatch() >= 0) {
		int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 3));
		if (g_texIndexPerStage[0] != texIndex) {
			g_texIndexPerStage[0] = texIndex;
			g_pMGameGLInterface->setTextureByIndex(0, texIndex);
		}
		MenuVertex v[4];
		v[0].x = v[2].x = 144.0f;
		v[0].y = v[1].y = 185.0f;
		v[1].x = v[3].x = 495.0f;
		v[2].y = v[3].y = 294.0f;
		v[0].u = v[2].u = 0.642578125f;
		v[0].v = v[1].v = 0.21875f;
		v[1].u = v[3].u = 0.9853515625f;
		v[2].v = v[3].v = 0.3251953125f;
		v[0].colour = v[1].colour = v[2].colour = v[3].colour = 0xFFFFFFFF;
		v[0].specular_MAYBE = v[1].specular_MAYBE = v[2].specular_MAYBE = v[3].specular_MAYBE = 0;
		this->quads[1]->SetScale(depth + 0.05f, -0.1f);
		this->quads[1]->WriteQuad(v, FALSE);
		this->quads[1]->EndBatch();
	}
	this->quads[1]->DrawQuads(1);
	drawTextEx(160.0f, 200.0f, depth, 0xFFFFFFFF, 1.0f, 1.0f, g_choiceMenuTexts[g_Language.Get() * 3 + this->choice]);
}

// Address: 0x00070320
// Status: matching
// Advances the pulse (0..1, bounces at both ends) and derives the highlight
// colour bytes from it.
void CCharacterGrid::AdvancePulse() {
	this->pulse += this->pulseSpeed * (1.0f / 30.0f);
	if (this->pulseSpeed > 0.0f) {
		if (this->pulse >= 1.0f) {
			this->pulse = 1.0f;
			this->pulseSpeed = this->pulseSpeed * -1.0f;
		}
	} else if (this->pulse <= 0.0f) {
		this->pulse = 0.0f;
		this->pulseSpeed = this->pulseSpeed * -1.0f;
	}
	this->colourR = (BYTE)(rint(this->pulse * 110.0f) + 50.0f);
	this->colourG = (BYTE)(rint(this->pulse * -50.0f) + 50.0f);
	this->colourB = (BYTE)(rint(this->pulse * -50.0f) + 50.0f);
}

// Address: 0x00070420
// Status: matching
// Cells 0-2 and 8 are always available, the others when their character is
// unlocked.
void CCharacterGrid::UpdateCellUnlocks() {
	for (int i = 0; i < 24; i++) {
		MenuCell * cell = &this->cells[i];
		switch (cell->id) {
		case 0: case 1: case 2: case 8:
			cell->unlocked = TRUE;
			break;
		default:
			cell->unlocked = g_SaveData.IsCharacterUnlocked((ePLAYERCHARID)cell->charId);
			break;
		}
	}
}

// Address: 0x00070460
// Status: matching
void CCharacterGrid::GetCellTexMatrix(int cell, float * out) {
	out[0] = 1.0f;
	out[1] = 0.0f;
	out[2] = (float)(this->cells[cell].id % 11) * 0.087890625f;
	out[3] = 0.0f;
	out[4] = 1.0f;
	out[5] = (float)(this->cells[cell].id / 11) * 0.087890625f;
}

// Address: 0x000704E0
// Status: matching
void CCharacterGrid::GetCellVTexMatrix(int cell, float * out) {
	out[1] = 0.0f;
	out[2] = 0.0f;
	out[3] = 0.0f;
	out[0] = 1.0f;
	out[4] = 1.0f;
	out[5] = (float)this->cells[cell].id * 0.0234375f;
}

// Address: 0x00070530
// Status: matching
void CCharacterGrid::SetPlayerPick(int player, int cell, DWORD picked) {
	this->cells[cell].picked = picked;
	this->ready[player] = picked;
}

// Address: 0x00070550
// Status: matching
// Dispatches to the cursor move function of a direction; the callers keep the
// returned cell.
int CCharacterGrid::MoveCursor(int player, int cell, int direction) {
	return (this->*g_gridMoveFuncs[direction])(player, cell, 0);
}

// Address: 0x00070570
// Status: matching
// Moves the cursor of a player from a cell to its neighbour in one direction
// unless another player is there or the flags forbid it, and returns the
// neighbour either way (the caller keeps it as the current cell). The four
// functions differ in the direction only; MoveCursor calls them through
// the table at 0x0020CC7C. The return value is what makes VC7 keep the
// neighbour in a register and the player in another one.
int CCharacterGrid::MoveCursorDir0(int player, int cell, UINT flags) {
	int to = this->cells[cell].neighbour[0];
	if (this->cells[to].selectedBy != player && (flags & 0x40000000) == 0) {
		this->cells[cell].selectedBy = -1;
		this->cells[to].selectedBy = player;
		this->cursorCellId[player] = this->cells[to].id;
		this->cursorCharId[player] = this->cells[to].charId;
	}
	return to;
}

// Address: 0x000705E0
// Status: matching
// Direction 1; see MoveCursorDir0.
int CCharacterGrid::MoveCursorDir1(int player, int cell, UINT flags) {
	int to = this->cells[cell].neighbour[1];
	if (this->cells[to].selectedBy != player && (flags & 0x40000000) == 0) {
		this->cells[cell].selectedBy = -1;
		this->cells[to].selectedBy = player;
		this->cursorCellId[player] = this->cells[to].id;
		this->cursorCharId[player] = this->cells[to].charId;
	}
	return to;
}

// Address: 0x00070650
// Status: matching
// Direction 2; see MoveCursorDir0.
int CCharacterGrid::MoveCursorDir2(int player, int cell, UINT flags) {
	int to = this->cells[cell].neighbour[2];
	if (this->cells[to].selectedBy != player && (flags & 0x40000000) == 0) {
		this->cells[cell].selectedBy = -1;
		this->cells[to].selectedBy = player;
		this->cursorCellId[player] = this->cells[to].id;
		this->cursorCharId[player] = this->cells[to].charId;
	}
	return to;
}

// Address: 0x000706C0
// Status: matching
// Direction 3; see MoveCursorDir0.
int CCharacterGrid::MoveCursorDir3(int player, int cell, UINT flags) {
	int to = this->cells[cell].neighbour[3];
	if (this->cells[to].selectedBy != player && (flags & 0x40000000) == 0) {
		this->cells[cell].selectedBy = -1;
		this->cells[to].selectedBy = player;
		this->cursorCellId[player] = this->cells[to].id;
		this->cursorCharId[player] = this->cells[to].charId;
	}
	return to;
}

// Address: 0x00070730
// Status: matching
int CCharacterGrid::GetCellRow(UINT cell) {
	switch (cell) {
	case 0:
		return 0;
	case 1: case 2: case 3:
		return 1;
	case 4: case 5: case 6: case 7: case 8:
		return 2;
	case 9: case 10: case 11: case 12: case 13: case 14:
		return 3;
	case 15: case 16: case 17: case 18: case 19:
		return 4;
	case 20: case 21: case 22:
		return 5;
	case 23:
		return 6;
	default:
		return -1;
	}
}

// Address: 0x000707C0
// Status: matching
int CCharacterGrid::GetCellColumn(UINT cell) {
	switch (cell) {
	case 9:
		return 0;
	case 4: case 10: case 15:
		return 1;
	case 1: case 5: case 11: case 16: case 20:
		return 2;
	case 0: case 2: case 6: case 17: case 21: case 23:
		return 3;
	case 3: case 7: case 12: case 18: case 22:
		return 4;
	case 8: case 13: case 19:
		return 5;
	case 14:
		return 6;
	default:
		return -1;
	}
}

// Address: 0x00070850
// Status: matching
DWORD CCharacterGrid::GetCellId(int cell) {
	return this->cells[cell].id;
}

// Address: 0x00070870
// Status: matching
DWORD CCharacterGrid::GetCellSound(int cell) {
	return this->cells[cell].sound;
}

// Address: 0x00070890
// Status: matching
BOOL CCharacterGrid::IsCellUnavailable(int cell) {
	if (this->cells[cell].unlocked != 0 && this->cells[cell].picked == 0) {
		return FALSE;
	}
	return TRUE;
}

// Address: 0x000708C0
// Status: matching
// Whether as many players hold a selection as there are active players.
// result is declared first: declared later or returned as a plain comparison,
// VC7 produces sete or a different register assignment.
BOOL CCharacterGrid::IsEveryPlayerReady() {
	BOOL result = FALSE;
	int active = 0;
	if (this->hasPad[0] != 0 || this->sharesPad[0] != 0) {
		active = 1;
	}
	if (this->hasPad[1] != 0 || this->sharesPad[1] != 0) {
		active++;
	}
	if (this->hasPad[2] != 0 || this->sharesPad[2] != 0) {
		active++;
	}
	if (this->hasPad[3] != 0 || this->sharesPad[3] != 0) {
		active++;
	}
	int ready = 0;
	if (this->ready[0] == 1) {
		ready = 1;
	}
	if (this->ready[1] == 1) {
		ready++;
	}
	if (this->ready[2] == 1) {
		ready++;
	}
	if (this->ready[3] == 1) {
		ready++;
	}
	if (ready == active) {
		result = TRUE;
	}
	return result;
}

// Address: 0x00070960
// Status: matching
void CCharacterGrid::PlayMenuSound(UINT soundId) {
	CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (sound != NULL) {
		sound->PlaySound(8, soundId, NULL);
	}
}

// Address: 0x00070990
// Status: matching
DWORD CCharacterGrid::IsSharingPad(int index) {
	return this->sharesPad[index];
}

// Address: 0x000709A0
// Status: matching
inline CSprite::CSprite(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int kind, UINT fileGroup, UINT spriteFile,
	int animFile, D3DVECTOR * translation, D3DVECTOR * rotationIn, D3DVECTOR * scaleIn, SpriteSource * source,
	float depthBias, int flagBits) :
	CActBase(lpParent, ActID, ActFlag) {
	this->flags = flagBits;
	this->kind = kind;
	this->group = fileGroup;
	this->spriteId = spriteFile;
	this->animId = animFile;
	if (translation != NULL) {
		this->offset.x = translation->x;
		this->offset.y = translation->y;
		this->offset.z = translation->z;
	} else {
		this->offset.x = 0.0f;
		this->offset.y = 0.0f;
		this->offset.z = 0.0f;
	}
	if (rotationIn != NULL) {
		this->rotation.x = rotationIn->x;
		this->rotation.y = rotationIn->y;
		this->rotation.z = rotationIn->z;
	} else {
		this->rotation.x = 0.0f;
		this->rotation.y = 0.0f;
		this->rotation.z = 0.0f;
	}
	if (scaleIn != NULL) {
		this->scale.x = scaleIn->x;
		this->scale.y = scaleIn->y;
		this->scale.z = scaleIn->z;
	} else {
		this->scale.x = 1.0f;
		this->scale.y = 1.0f;
		this->scale.z = 1.0f;
	}
	if (source != NULL) {
		this->hasTexMatrix = TRUE;
		this->texMatrix = *source;
	} else {
		this->hasTexMatrix = FALSE;
	}
	this->depth = depthBias;
	this->image = NULL;
	this->anim = NULL;
	this->animFlags_MAYBE = 0;
	this->animFrame = 0;
	this->frameOffset_MAYBE = 0;
	this->basePosition.x = g_defaultPosition_MAYBE.x;
	this->basePosition.y = g_defaultPosition_MAYBE.y;
	this->basePosition.z = g_defaultPosition_MAYBE.z;
	this->animState = 0;
	this->animLoop_MAYBE = 0;
	switch (kind) {
	case 1:
		this->image = (Progress *)FileGet(eFILETYPE_CHARICON, fileGroup, 0, spriteFile);
		if (animFile != -1) {
			this->anim = (Motion *)FileGet(eFILETYPE_CHARICON, this->group, 0, animFile);
		}
		break;
	case 2:
		this->image = (Progress *)FileGet(eFILETYPE_MAP, fileGroup, 0, spriteFile);
		if (animFile != -1) {
			this->anim = (Motion *)FileGet(eFILETYPE_MAP, this->group, 0, animFile);
		}
		break;
	case 3:
		this->image = (Progress *)FileGet(eFILETYPE_GARAGE, fileGroup, 2, spriteFile);
		break;
	default:
		this->image = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, spriteFile);
		if (animFile != -1) {
			this->anim = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, animFile);
		}
		break;
	}
	if (this->flags & 0x80000000) {
		this->image->flags &= ~1;
		this->image->flags |= 1;
	}
}

// Address: 0x00071340
// Status: matching
// CSprite::`scalar_deleting_destructor', generated here with the vtable
// that the constructor in CharacterGridMenu stores and the destructor at 0x70BD0.

// Address: 0x00070BD0
// Status: matching
CSprite::~CSprite() {
}

// Address: 0x00070BE0
// Status: matching
// Removes the sprite (and its children) as soon as the versus menu has left
// state 2, and steps the animation frame: animFrame counts frames of the
// animation resource anim and wraps after its last one.
void CSprite::Exec0Default() {
	CVersusMenu * menu = (CVersusMenu *)g_lpActMan->GetAction(eACTID_VSMENU_MAYBE);
	if (menu->ShownPage() != 2 && this != NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
	switch (this->animState) {
	case 0:
		this->animFrame = 0.0f;
		this->animState = 1;
	case 1:
		if (this->anim != NULL) {
			this->animFrame += 1.0f;
			if (this->animFrame > (float)this->anim->frames - 1.0f) {
				this->animFrame = 0.0f;
			}
		}
		break;
	}
}

// Address: 0x00070C90
// Status: matching
// Quality: stand-in (the rotation is declared as floats and cast to the ints it holds)
void CSprite::DrawListDefault(unsigned state) {
	switch (state) {
	case 0: case 3: case 5: case 8:
		g_pMGameGLInterface->SetDepthBias(this->depth - 25.0f);
		PushIdentityMatrix();
		if (this->flags & 0x80000000) {
			LightSettings light = *g_lightStack.ptrIntoArray1;
			light.lightDirection1.x = 0.0f;
			light.lightDirection1.y = 0.0f;
			light.lightDirection1.z = 1.0f;
			light.fogEnable = FALSE;
			light.lightColour = 0xFFFFFF;
			light.ambient = 0;
			g_lightStack.PushPart();
			g_lightStack.SetPart(&light);
			g_lightStack.ApplyPartLights(FALSE);
		}
		SetTranslateTransformedCoord(&this->basePosition.x);
		SetTranslateTransformedCoord(&this->offset.x);
		RotateCoord((int *)&this->rotation, 0);
		ScaleCoord(&this->scale.x);
		if (this->image != NULL) {
			if (this->hasTexMatrix != 0) {
				this->image->entryList->SetTextureTransformKind(0, 7);
				this->image->entryList->SetTextureTransform(0, this->texMatrix.values);
			}
			this->image->Draw(this->anim, this->animFrame);
			if (this->hasTexMatrix != 0) {
				this->image->entryList->ResetTextureTransform(0);
			}
		}
		if (this->flags & 0x80000000) {
			g_lightStack.PopPart();
		}
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		break;
	case 7:
		this->m_fZ = 0.9f;
		break;
	}
}






// Address: 0x002577D0
UINT g_menuRepeatFrames = 0;
