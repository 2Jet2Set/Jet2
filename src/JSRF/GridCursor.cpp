/* JSRF Decompilation: JSRF/GridCursor.cpp
Object 0x001197F0-0x00119F6F: the members of the menu cursor CGridCursor (vtable 0x001D7B60)
after its constructor, in original address order.

Edge evidence. The constructor 0x001196A0 (it stores the vtable at 0x001196ED) is the last
function of the previous proposed object (U161, the sound manager), so the proposal cuts the class
in two: its destructor 0x001197F0 (a store of the vtable and a jump to the base destructor) opens
this unit. The unit ends where the constructor of the next class (CGridLabel, 0x00119F70,
handler 0x00189FB8) starts.
*/

#include "GridCursor.hpp"
#include "Files.hpp"
#include "PadHost.hpp"
#include "TrtSoundXbox.hpp"

// The graphics interface's vtable is read again at every call.

// Address: 0x001196A0
// Status: matching
CGridCursor::CGridCursor(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int playerIndex, UINT cellIndex, BOOL active) :
	CActBase(lpParent, ActID, ActFlag) {
	this->player = playerIndex;
	this->cell = cellIndex;
	this->active = active;
	this->slot = playerIndex;
	this->padLent_MAYBE = 0;
	this->target = -1;
	this->picked = 0;
	this->state = 0;
	if (((CCharacterGrid *)lpParent)->IsSharingPad(playerIndex) != 0) {
		this->marker = (Progress *)FileGet(eFILETYPE_GARAGE, 1, 2, this->player + 14);
	} else {
		this->marker = (Progress *)FileGet(eFILETYPE_GARAGE, 1, 2, this->player + 3);
	}
	this->cellHighlight = (Progress *)FileGet(eFILETYPE_GARAGE, 1, 2, 2);
	this->pickedFrame = (Progress *)FileGet(eFILETYPE_GARAGE, 1, 2, 11);
	this->groupBar = (Progress *)FileGet(eFILETYPE_GARAGE, 1, 2, 1);
	this->cellPositions = (D3DVECTOR *)FileGet(eFILETYPE_GARAGE, 1, 4, 1);
	this->playerPositions = (D3DVECTOR *)FileGet(eFILETYPE_GARAGE, 1, 4, 2);
	this->groupPositions = (D3DVECTOR *)FileGet(eFILETYPE_GARAGE, 1, 4, 3);
	this->groupScales = (float *)FileGet(eFILETYPE_GARAGE, 1, 4, 4);
	this->repeat = 0;
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
}

// Address: 0x00119EA0
// Status: matching
// CGridCursor::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00119EC0
// Status: matching
// Leaves when the versus menu is not in state 2, and while the player has a pad runs the button
// handlers (state 1; states 0 and 4 only start).
void CGridCursor::Exec0Default() {
	CVersusMenu * versus = (CVersusMenu *)g_lpActMan->GetAction(eACTID_VSMENU_MAYBE);
	if (versus->ShownPage() != 2 && this != NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
	if (this->active != 0) {
		switch (this->state) {
		case 0:
		case 4:
			this->state = 1;
			break;
		case 1:
			this->ReadPad();
			if (this->buttons & 5) {
				this->ConfirmCell();
			} else if (this->buttons & 10) {
				this->CancelSelection();
			} else if (this->buttons & 0x10) {
				this->MoveCursorDir2();
			} else if (this->buttons & 0x20) {
				this->MoveCursorDir3();
			} else if (this->buttons & 0x40) {
				this->MoveCursorDir1();
			} else if (this->buttons & 0x80) {
				this->MoveCursorDir0();
			}
			break;
		}
	}
}

// Address: 0x001197F0
// Status: matching
// Not declared in the original: the implicit destructor (the vtable store and the base destructor).
CGridCursor::~CGridCursor() {
}

// Address: 0x00119800
// Status: matching
// Reads the pad of the player into buttons: the confirm buttons (1 and 4), the back buttons (2 and
// 8) and the four directions (0x10 up to 0x80), which repeat while held (repeat counts down from
// 15, then from 10). Returns 0 when the pad of the player is not plugged in.
BOOL CGridCursor::ReadPad() {
	UINT devices = XGetDevices(&XDEVICE_TYPE_GAMEPAD_TABLE);
	UINT present[4];
	present[0] = devices & 1;
	present[1] = devices & 2;
	present[2] = devices & 4;
	present[3] = devices & 8;
	if (present[this->slot] == 0) {
		return FALSE;
	}
	this->buttons = 0;
	if (this->padLent_MAYBE == 0) {
		if ((g_inputs[this->slot].pressedButtonMask & 1) || (g_inputs[this->slot].pressedButtonMask & 4)) {
			this->buttons = 5;
		}
		if ((g_inputs[this->slot].pressedButtonMask & 2) || (g_inputs[this->slot].pressedButtonMask & 8)) {
			this->buttons |= 10;
		}
		if (g_inputs[this->slot].pressedButtonMask & 0x1000) {
			this->buttons |= 0x10;
			this->repeat = 15;
		}
		if (g_inputs[this->slot].pressedButtonMask & 0x2000) {
			this->buttons |= 0x20;
			this->repeat = 15;
		}
		if (g_inputs[this->slot].pressedButtonMask & 0x4000) {
			this->buttons |= 0x40;
			this->repeat = 15;
		}
		if (g_inputs[this->slot].pressedButtonMask & 0x8000) {
			this->buttons |= 0x80;
			this->repeat = 15;
		}
		if ((g_inputs[this->slot].heldButtonMask & 0x1000) && this->repeat == 0) {
			this->buttons |= 0x10;
			this->repeat = 10;
		}
		if ((g_inputs[this->slot].heldButtonMask & 0x2000) && this->repeat == 0) {
			this->buttons |= 0x20;
			this->repeat = 10;
		}
		if ((g_inputs[this->slot].heldButtonMask & 0x4000) && this->repeat == 0) {
			this->buttons |= 0x40;
			this->repeat = 10;
		}
		if ((g_inputs[this->slot].heldButtonMask & 0x8000) && this->repeat == 0) {
			this->buttons |= 0x80;
			this->repeat = 10;
		}
		if (this->repeat > 0) {
			this->repeat--;
		}
	}
	return TRUE;
}

// Address: 0x00119950
// Status: matching
// Hands the pad of slot padSlot to this cursor, which takes over the cell targetCell of the cursor
// that gave it up (-1: the cursor drops out and frees its cell).
void CGridCursor::TakeOverPad(int padSlot, int targetCell) {
	this->slot = padSlot;
	this->active = TRUE;
	CCharacterGrid * menu = (CCharacterGrid *)this->getParentAction();
	if (targetCell == -1) {
		this->padLent_MAYBE = FALSE;
		this->picked = FALSE;
		menu->SetPlayerPick(this->player, this->cell, 0);
		this->state = 4;
		return;
	}
	if (this->cell == -1) {
		this->cell = menu->ClaimStartCell(this->player, this->player);
	}
	this->target = targetCell;
	this->state = 4;
}

// Address: 0x001199C0
// Status: matching
// Draws, for the states of the menu draw list, the marker over the cell of the player, the
// player's own marker with its colour and the seven bars of the group of the cell.
void CGridCursor::DrawListDefault(unsigned phase) {
	CCharacterGrid * menu = (CCharacterGrid *)this->getParentAction();
	switch (phase) {
	case 0:
	case 3:
	case 5:
	case 8:
		g_pMGameGLInterface->SetDepthBias(-26.0f);
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		if (this->active != 0 && menu->cells[this->cell].unlocked != 0) {
			SpriteSource source;
			PushMatrix();
			SetTranslateTransformedCoord(&this->playerPositions[this->player].x);
			menu->GetCellTexMatrix(this->cell, source.values);
			if (this->cellHighlight != NULL) {
				this->cellHighlight->entryList->SetTextureTransformKind(0, 7);
				this->cellHighlight->entryList->SetTextureTransform(0, source.values);
				this->cellHighlight->Draw(NULL, 0.0f);
				this->cellHighlight->entryList->ResetTextureTransform(0);
			}
			if (this->pickedFrame != NULL && this->picked != 0) {
				this->pickedFrame->Draw(NULL, 0.0f);
			}
			PopMatrix();
		}
		if (this->active != 0) {
			PushMatrix();
			SetTranslateTransformedCoord(&this->cellPositions[this->cell].x);
			if (this->marker != NULL) {
				if (this->picked != 0) {
					((Progress *)this->marker)->SetPartColour(0xFFA0A0A0);
				}
				this->marker->Draw(NULL, 0.0f);
				if (this->picked != 0) {
					((Progress *)this->marker)->SetPartColour(0xFFFFFFFF);
				}
			}
			PopMatrix();
		}
		if (this->groupBar != NULL) {
			for (UINT i = 0; i < 7; i++) {
				PushMatrix();
				SetTranslateTransformedCoord(&this->groupPositions[this->player * 7 + i].x);
				if (this->active != 0 && menu->cells[this->cell].unlocked != 0) {
					ScaleX(1.0f - this->groupScales[menu->GetCellId(this->cell) * 7 + i]);
				}
				this->groupBar->Draw(NULL, 0.0f);
				PopMatrix();
			}
		}
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		break;
	case 7:
		this->m_fZ = 0.9f;
		break;
	}
}

// Address: 0x00119BD0
// Status: matching
// Picks the cell of the player, or drops it when picked is FALSE.
void CGridCursor::SetCellPicked(BOOL picked) {
	CCharacterGrid * menu = (CCharacterGrid *)this->getParentAction();
	this->picked = picked;
	menu->SetPlayerPick(this->player, this->cell, picked);
	this->state = (picked != 0) + 1;
}

// Address: 0x00119C00
// Status: matching
int CGridCursor::GetCell() {
	return this->cell;
}

// Address: 0x00119C10
// Status: matching
BOOL CGridCursor::IsActive() {
	return this->active;
}

// Address: 0x00119C20
// Status: matching
// Confirm: picks the cell if no other player holds it (the menu then gives the pad of the first
// player to the cursor that waits for it), otherwise plays the refusal sound.
void CGridCursor::ConfirmCell() {
	if (this->picked == 0) {
		CCharacterGrid * menu = (CCharacterGrid *)this->getParentAction();
		if (menu->IsCellUnavailable(this->cell) == 0) {
			this->picked = TRUE;
			menu->SetPlayerPick(this->player, this->cell, TRUE);
			if (this->slot == menu->sharedPadOwner) {
				UINT index;
				if (menu->FindUnreadyPlayer(&index)) {
					CGridCursor * other = (CGridCursor *)g_lpActMan->GetAction(menu->cursorIds[index]);
					other->TakeOverPad(this->slot, this->player);
					this->padLent_MAYBE = TRUE;
				}
			}
			playSound(eSFXFILE_SE_GRG, menu->GetCellSound(this->cell), NULL);
		} else {
			playSound(eSFXFILE_SYS, 5, NULL);
		}
	}
}

// Address: 0x00119CE0
// Status: matching
// Cancel: drops the cell, or else hands the pad back to the cursor it came from (the code of
// TakeOverPad with -1 is inline here), or else leaves the menu.
void CGridCursor::CancelSelection() {
	CCharacterGrid * menu = (CCharacterGrid *)this->getParentAction();
	if (this->picked != 0) {
		this->picked = FALSE;
		menu->SetPlayerPick(this->player, this->cell, 0);
		playSound(eSFXFILE_SYS, 2, NULL);
		return;
	}
	if (this->target == -1) {
		((CRoboyMenuFull *)menu)->SetState(9);
		playSound(eSFXFILE_SYS, 2, NULL);
		return;
	}
	CGridCursor * other = (CGridCursor *)g_lpActMan->GetAction(menu->cursorIds[this->target]);
	other->slot = this->slot;
	other->active = TRUE;
	CCharacterGrid * otherMenu = (CCharacterGrid *)other->getParentAction();
	other->padLent_MAYBE = FALSE;
	other->picked = FALSE;
	otherMenu->SetPlayerPick(other->player, other->cell, 0);
	other->state = 4;
	this->target = -1;
	this->active = FALSE;
	playSound(eSFXFILE_SYS, 2, NULL);
}

// Address: 0x00119DA0
// Status: matching
// Moves the cursor (direction 0, 1, 2 or 3 of the move table).
void CGridCursor::MoveCursorDir0() {
	if (this->picked == 0) {
		CCharacterGrid * menu = (CCharacterGrid *)this->getParentAction();
		this->cell = menu->MoveCursor(this->player, this->cell, 0);
		playSound(eSFXFILE_SYS, 8, NULL);
	}
}

// Address: 0x00119DE0
// Status: matching
void CGridCursor::MoveCursorDir1() {
	if (this->picked == 0) {
		CCharacterGrid * menu = (CCharacterGrid *)this->getParentAction();
		this->cell = menu->MoveCursor(this->player, this->cell, 1);
		playSound(eSFXFILE_SYS, 8, NULL);
	}
}

// Address: 0x00119E20
// Status: matching
void CGridCursor::MoveCursorDir2() {
	if (this->picked == 0) {
		CCharacterGrid * menu = (CCharacterGrid *)this->getParentAction();
		this->cell = menu->MoveCursor(this->player, this->cell, 2);
		playSound(eSFXFILE_SYS, 3, NULL);
	}
}

// Address: 0x00119E60
// Status: matching
void CGridCursor::MoveCursorDir3() {
	if (this->picked == 0) {
		CCharacterGrid * menu = (CCharacterGrid *)this->getParentAction();
		this->cell = menu->MoveCursor(this->player, this->cell, 3);
		playSound(eSFXFILE_SYS, 3, NULL);
	}
}
