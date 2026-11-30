/* JSRF Decompilation: JSRF/VersusModeSelectInput.cpp
Object 0x00139B50-0x0013A52B (in progress): the other members of the action CVersusModeSelect (declared in
VersusModeSelect.hpp): the four handlers of the pick modes 0 to 3, which Exec0Default jumps to (at 0x00139B50,
0x00139C00, 0x00139CF0 and 0x00139F40), the mode 4 handler, DrawListDefault
(slot 3) and Exec0Default (slot 1), then the jump tables of the latter.

Evidence for the edge at 0x00139B50. The constructor 0x00139970 is the first function of its class in
the source: VC7 emits it last in its object, followed by the scalar deleting destructor 0x00139B30, and
what comes after them is not part of that object. The next function (0x00139B50) is a plain member
that calls nothing of the previous object; the constructor and the destructor 0x001379E0 are the only
functions of the class that store the vtable.
*/

#include "VersusModeSelect.hpp"
#include "CFadeManager.hpp"

// Merge each pad byte at each test: caching a partial merge changes VC7 register allocation.
#define MERGED_PAD_BUTTONS(buttons) ((buttons) | ((buttons) >> 8) | ((buttons) >> 16) | ((buttons) >> 24))

// Plays sound `id` of kind 8 on the sound manager, if there is one (written out at each place in the original)
#define PLAY_MENU_SOUND(id) \
	do { \
		CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER); \
		if (sound != NULL) { \
			sound->PlaySound(8, (id), NULL); \
		} \
	} while (0)

// Address: 0x00139B50
// Status: matching
// Mode 0 (the kind of game): a button of the cancel kind (0xA) goes back to state 3 (the page closes), the
// stick (0x40 or 0x80) switches the kind, a button of the pick kind (0x5) moves on to mode 1. The
// buttons of the four pads are merged first.
void CVersusModeSelect::ReadKindInput() {

	UINT pressed = this->buttons;
	if ((MERGED_PAD_BUTTONS(pressed) & 0xA) != 0) {
		this->state = 3;
		CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
		if (sound != NULL) {
			sound->PlaySound(8, 2, NULL);
		}
	} else if ((MERGED_PAD_BUTTONS(pressed) & 0x40) == 0 && (MERGED_PAD_BUTTONS(pressed) & 0x80) == 0) {
		if ((MERGED_PAD_BUTTONS(pressed) & 5) != 0) {
			this->mode = 1;
			((CCharacterGrid *)this)->PlayMenuSound(0);
		}
	} else {
		this->kind = (this->kind == 0);
		UINT * choice = &this->choice;
		for (int i = 0; i < 4; i++) {
			choice[i] = 0;
		}
		CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
		if (sound != NULL) {
			sound->PlaySound(8, 3, NULL);
		}
	}
}

// Address: 0x00139C00
// Status: matching
// Mode 1 (the second row): a button of the cancel kind goes back to mode 0, the stick moves the choice
// (0x50, 0 to 4, wrapping), a button of the pick kind moves on to mode 2 and finds the first entry of
// the third row that choiceStageMasks allows (the mask 0x60), starting at the one that was selected.
void CVersusModeSelect::ReadChoiceInput() {
	UINT pressed = this->buttons;
	if ((MERGED_PAD_BUTTONS(pressed) & 0xA) != 0) {
		this->mode = 0;
		PLAY_MENU_SOUND(2);
	} else {
		if ((MERGED_PAD_BUTTONS(pressed) & 0x40) != 0) {
			if (this->choice == 0) {
				this->choice = 4;
			} else {
				this->choice--;
			}
		} else if (MERGED_PAD_BUTTONS(pressed) & 0x80) {
			if (this->choice == 4) {
				this->choice = 0;
			} else {
				this->choice++;
			}
		} else {
			if ((MERGED_PAD_BUTTONS(pressed) & 5) != 0) {
				this->mode = 2;
				while ((this->stageMask & (1 << this->stage)) == 0) {
					this->stage++;
					if (this->stage > 8) {
						this->stage = 0;
					}
				}
				((CCharacterGrid *)this)->PlayMenuSound(0);
			}
			return;
		}
		PLAY_MENU_SOUND(3);
	}
}

// Address: 0x00139CF0
// Status: matching
// Mode 2 (the third row, the stage list): a cancel button goes back to mode 1; the buttons 0x10 and 0x20
// jump between the two halves of the list; the stick moves through the entries the mask allows (wrapping
// inside 0-2 and 3-8); a pick button joins the first player (or moves on to mode 3 for a single player
// game).
void CVersusModeSelect::ReadStageInput() {

	UINT pressed = this->buttons;
	if ((MERGED_PAD_BUTTONS(pressed) & 0xA) != 0) {
		this->mode = 1;
		PLAY_MENU_SOUND(2);
	} else if ((MERGED_PAD_BUTTONS(pressed) & 0x10) == 0 && (MERGED_PAD_BUTTONS(pressed) & 0x20) == 0) {
		if ((MERGED_PAD_BUTTONS(pressed) & 0x40) != 0) {
			if (this->stage > 0) {
				if (this->stage == 3) {
					this->stage = 8;
				} else {
					this->stage--;
				}
			} else {
				this->stage = 2;
			}
			while ((this->stageMask & (1 << this->stage)) == 0) {
				this->stage--;
				if (this->stage == -1) {
					this->stage = 8;
				}
			}
			((CCharacterGrid *)this)->PlayMenuSound(3);
		} else if (MERGED_PAD_BUTTONS(pressed) & 0x80) {
			if (this->stage < 8) {
				if (this->stage == 2) {
					this->stage = 0;
				} else {
					this->stage++;
				}
			} else {
				this->stage = 3;
			}
			while ((this->stageMask & (1 << this->stage)) == 0) {
				this->stage++;
				if (this->stage > 8) {
					this->stage = 3;
				}
			}
			((CCharacterGrid *)this)->PlayMenuSound(3);
		} else if ((MERGED_PAD_BUTTONS(pressed) & 5) != 0) {
			for (int j = 0; j < 4; j++) { this->players[j] = 0; }
			if (this->kind == 0 || this->choice == 1) {
				this->playerCount = 0;
				this->mode = 3;
				((CCharacterGrid *)this)->PlayMenuSound(0);
			} else {
				int player = 0;
				this->state = 2;
				this->playerCount = 1;
				UINT shift = 0;
				do {
					if ((this->buttons >> shift) & 5) {
						this->players[player] = 1;
						break;
					}
					shift += 8;
					player++;
				} while (shift < 0x20);
				PLAY_MENU_SOUND(1);
			}
		}
	} else {
		if (this->stage < 3 && (this->stageMask & (1 << (this->stage + 3)))) {
			this->stage = this->stage + 3;
		} else if (this->stage > 2 && this->stage < 6 && (this->stageMask & (1 << (this->stage - 3)))) {
			this->stage = this->stage - 3;
		}
		PLAY_MENU_SOUND(3);
	}
}

// Address: 0x00139F40
// Status: matching
// Modes 3 and 4 (the players join): for each of the four players, a player whose pad is gone is taken
// out; a cancel button takes the player out (or, for a player who has not joined, goes back to mode 2); a
// pick button of a player who has not joined puts the player in, up to the number of players the choice
// allows (5 and the sound 5 when it is full). The page moves to mode 3 when too few remain and to mode 4
// when enough have joined.
void CVersusModeSelect::ReadJoinInput() {
	int index = 0;
	UINT shift = 0;
	do {
		if (this->players[index] != 0 && this->pads[index] == 0) {
			this->players[index] = 0;
			this->playerCount--;
			if ((this->kind == 0 && this->playerCount < 2) ||
				(this->kind == 1 && this->choice == 1 && this->playerCount < 1)) {
				this->mode = 3;
			}
			PLAY_MENU_SOUND(2);
		} else if ((this->buttons >> shift) & 0xA) {
			if (this->players[index] == 0) {
				this->mode = 2;
				for (int j = 0; j < 4; j++) { this->players[j] = 0; }
				this->firstPlayer = -1;
				this->secondPlayer = -1;
				this->playerCount = 0;
				this->cursor = 0;
				PLAY_MENU_SOUND(2);
				return;
			}
			this->players[index] = 0;
			this->playerCount--;
			if ((this->kind == 0 && this->playerCount < 2) ||
				(this->kind == 1 && this->choice == 1 && this->playerCount < 1)) {
				this->mode = 3;
			}
			if (this->firstPlayer == index) {
				this->firstPlayer = this->secondPlayer;
			}
			this->secondPlayer = -1;
			PLAY_MENU_SOUND(2);
		} else if (((this->buttons >> shift) & 5) && this->players[index] == 0) {
			if (this->kind == 0 && this->stage < 6) {
				goto join;
			}
			if (this->playerCount == 2) {
				PLAY_MENU_SOUND(5);
			} else {
				if (this->firstPlayer == -1) {
					this->firstPlayer = index;
				} else {
					this->secondPlayer = index;
				}
join:
				this->players[index] = 1;
				this->playerCount++;
				if ((this->kind == 0 && this->playerCount >= 2) ||
					(this->kind == 1 && this->choice == 1)) {
					this->mode = 4;
				}
				PLAY_MENU_SOUND(4);
			}
		}
		index++;
		shift += 8;
	} while (shift < 0x20);
}

// Address: 0x0013A140
// Status: matching
// Mode 4 (the players pick the cursor of the last row): keeps the row within what the choices allow,
// moves it with the stick (0x40 and 0x80) for the first kind of game, and sends the page to state 2
// when a player presses a button (0x1 or 0x4). Returns 1 for that.
int CVersusModeSelect::ReadCursorInput() {
	g_lpActMan->GetAction((eACTID)0x1DEB);
	UINT type = this->kind;
	UINT limit = 0;
	if (type == 0 && this->playerCount > 2) {
		limit = 3;
	}
	if (this->choice == 0) {
		limit = 0;
	}
	if (this->cursor > limit) {
		this->cursor = limit;
	}
	if (type == 1) {
		this->cursor = this->playerCount - 1;
	}
	UINT shift = 0;
	DWORD * player = this->players;
	do {
		if (*player != 0) {
			if (type == 0) {
				UINT held = this->buttons >> shift;
				if (held & 0x40) {
					if (this->cursor == 0) {
						this->cursor = limit;
					} else {
						this->cursor--;
					}
					goto moved;
				}
				if (held & 0x80) {
					if (this->cursor == limit) {
						this->cursor = 0;
					} else {
						this->cursor++;
					}
					goto moved;
				}
			}
			if ((this->buttons >> shift) & 5) {
				this->state = 2;
				CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
				if (sound != NULL) {
					sound->PlaySound(8, 1, NULL);
				}
				return 1;
			}
		}
		shift += 8;
		player++;
	} while (shift < 0x20);
	return 0;
moved:
	{
		CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
		if (sound != NULL) {
			sound->PlaySound(8, 3, NULL);
		}
	}
	return 0;
}

// Address: 0x0013A240
// Status: matching
// Slot 3. Draws the page once the versus menu is in state 1 and the quads exist: the clear, the state of
// the buttons, then the lines, the pictures of the pads and players, the labels and the sprite, each at a
// depth 10 nearer than the one before (90 down to 5).
void CVersusModeSelect::DrawListDefault(unsigned drawPass_MAYBE) {
	CVersusMenu * menu = (CVersusMenu *)g_lpActMan->GetAction((eACTID)0x1DEB);
	if (menu->ShownPage() == 1 && this->created != 0) {
		g_pMGameGLInterface->setClearColour(0);
		g_pMGameGLInterface->clear(-1);
		this->SetButtonLooks();
		if (g_pMGameGLInterface->return0() >= 0) {
			this->DrawButtonOutlines(90.0f);
			this->DrawStageGrid(80.0f);
			this->DrawBackdrop(70.0f);
			this->DrawPlayerNumbers(60.0f);
			this->DrawButtonShades(50.0f);
			this->DrawStagePicture(40.0f);
			this->DrawLabels(30.0f);
			this->DrawRules(20.0f);
			this->DrawPadNotice(10.0f);
			this->DrawMotionSprite(5.0f);
			g_pMGameGLInterface->ReturnZeroAlt();
		}
	}
}

// Address: 0x0013A340
// Status: matching
// Slot 1. The states of the page: 0 and 4 make the quads (once), 5 and 6 wait for the fade, 1 waits for
// the versus menu to leave state 1, 2 sends the choice to the globals and releases the quads, 3 closes
// the page with a fade, 7 is the page (MergePadButtons reads the pads, then the handler of the mode), 10
// waits for the pads to come back. The handlers of the modes are tail calls in the original; the case
// blocks are in this order in the object.
void CVersusModeSelect::Exec0Default() {
	CVersusMenu * menu = (CVersusMenu *)g_lpActMan->GetAction((eACTID)0x1DEB);
	switch (this->state) {
	case 0:
		this->MakeButtonQuads();
		this->state = 5;
		SetFadeStartColour(0xFF000000);
		SetFadeEndColour(0, 0.05f);
		return;
	case 5:
		if (getSomeUnknownAllocated_0x6Field() != 0) {
			SetFadeEndColour(0, 0.016666668f);
			this->state = 7;
		}
		break;
	case 6:
		if (getSomeUnknownAllocated_0x6Field() != 0) {
			menu->RequestPage(5);
			this->ReleaseButtonQuads();
			return;
		}
		break;
	case 2:
		this->state = 1;
		menu->RequestPage(2);
		this->SetGameGlobals();
		this->ReleaseButtonQuads();
		return;
	case 3:
		SetFadeEndColour(0xFF000000, 0.05f);
		this->state = 6;
		return;
	case 1:
		if (menu->ShownPage() == 1) {
			this->state = 4;
			return;
		}
		break;
	case 4:
		this->MakeButtonQuads();
		this->state = 7;
		return;
	case 10:
		this->StepModePulse();
		if (this->ReadPads() == 0) {
			switch (this->padWaitKind_MAYBE) {
			case 1:
				if (this->kind == 0) {
					if (this->playerCount + 2 <= this->padCount) {
						this->state = 7;
						return;
					}
				} else if (this->padCount != 0) {
					this->state = 7;
					return;
				}
				break;
			case 0:
				if (this->padCount > 0) {
					this->state = 7;
					return;
				}
				break;
			}
		}
		break;
	case 7:
		this->StepModePulse();
		if (this->ReadPads() != 0) {
			return;
		}
		this->MergePadButtons();
		switch (this->mode) {
		case 0:
			this->ReadKindInput();
			break;
		case 1:
			this->ReadChoiceInput();
			break;
		case 2:
			this->ReadStageInput();
			break;
		case 4:
			if (this->ReadCursorInput() == 1) {
				break;
			}
		case 3:
			this->ReadJoinInput();
			break;
		}
		break;
	}
}
