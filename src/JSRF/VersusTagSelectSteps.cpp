/* JSRF Decompilation: JSRF/VersusTagSelectSteps.cpp
CVersusTagSelect, 0x00134D70-0x00134F00.
*/

#include "VersusTagSelectStart.hpp"
#include "Files.hpp"
#include "PadHost.hpp"

// Address: 0x00134D70
// Status: matching
// Gives every player who is not in the game (colour not above 0) a pick for each of the five kinds: the
// first tag number (0 to 0x1B) that no other player has taken for a soul tag of that kind.
// Tail-called by Exec0Default.
void CVersusTagSelect::AssignFreeTags() {
	for (int i = 0; i < 4; i++) {
		if (this->players[i].colour <= 0) {
			for (int j = 0; j < 5; j++) {
				for (int soul = 0; soul < 0x1C; soul++) {
					int k = 0;
					while (k == i || this->tags[k].custom[j] >= 0 || soul != this->tags[k].selected[j]) {
						k++;
						if (k >= 4) {
							this->tags[i].selected[j] = soul;
							goto nextKind;
						}
					}
				}
nextKind:;
			}
		}
	}
}

// Address: 0x00134E00
// Status: matching
// Once the versus menu is in state 3: when a player who is in the game and is not in state 1 presses
// A or B (buttons 8 and 2, which VC7 tests as one mask), the action moves to state 6 and the sound manager plays a sound (8, 2);
// returns 1 then, else 0.
int CVersusTagSelect::IsBackPressed_MAYBE() {
	CVersusMenu * menu = (CVersusMenu *)g_lpActMan->GetAction((eACTID)0x1DEB);
	if (menu->ShownPage() == 3) {
		int count = 0;
		if (this->players[0].colour >= 0 && this->players[0].state != 1 && ((g_inputs[g_playerControllers[0]].pressedButtonMask & 8) || (g_inputs[g_playerControllers[0]].pressedButtonMask & 2))) {
			count = 1;
		}
		if (this->players[1].colour >= 0 && this->players[1].state != 1 && ((g_inputs[g_playerControllers[1]].pressedButtonMask & 8) || (g_inputs[g_playerControllers[1]].pressedButtonMask & 2))) {
			count++;
		}
		if (this->players[2].colour >= 0 && this->players[2].state != 1 && ((g_inputs[g_playerControllers[2]].pressedButtonMask & 8) || (g_inputs[g_playerControllers[2]].pressedButtonMask & 2))) {
			count++;
		}
		if (this->players[3].colour >= 0 && this->players[3].state != 1 && ((g_inputs[g_playerControllers[3]].pressedButtonMask & 8) || (g_inputs[g_playerControllers[3]].pressedButtonMask & 2))) {
			count++;
		}
		if (count != 0) {
			this->state = 6;
			CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
			if (sound != NULL) {
				sound->PlaySound(8, 2, 0);
			}
			return 1;
		}
	}
	return 0;
}

// Address: 0x00134F00
// Status: matching
// In state 5 the count starts after the loop and player 1's test is split into two ifs: so the
// count shares ebx with the zero register of the state 4 loop and ebx is pushed before the
// jump table as in the original (found by permute.py).
// Slot 1. The steps of the choice (the state, 0 to 0xB): 0 and 1 wait for the versus menu to be in
// state 3; 2 reads the colours and the pads and starts the choice; 4 starts it again; 5 lets the
// players pick (pads lost: 9, which waits for them) until every player is done (state 5 or 6),
// then gives the free tags to the players who are not in the game (7); 6 goes back to waiting;
// 7 shows the progress screen; 8 starts loading (10, 11 wait for the textures of the
// tags) and hands the result to the versus menu with 2 or 4.
void CVersusTagSelect::Exec0Default() {
	CVersusMenu * menu = (CVersusMenu *)g_lpActMan->GetAction((eACTID)0x1DEB);
	switch (this->state) {
	case 0:
		this->state = 1;
		return;
	case 1:
		if (menu->ShownPage() == 3) {
			this->state = 2;
		}
		break;
	case 2:
		this->StartSelection();
		this->state = 5;
		return;
	case 3:
		break;
	case 4:
		this->state = 5;
		this->ResetPicks();
		for (int i = 0; i < 4; i++) {
			this->players[i].state = 0;
			this->repeat[i].up = 0;
			this->repeat[i].down = 0;
			this->repeat[i].left = 0;
			this->repeat[i].right = 0;
		}
		return;
	case 9:
		if (this->HasAllPads() == 1) {
			this->state = 5;
		}
		break;
	case 5:
		if (this->HasAllPads() == 0) {
			this->state = 9;
			return;
		}
		if (this->IsBackPressed_MAYBE() != 1) {
			this->StepPulse();
			for (int i = 0; i < 4; i++) {
				this->StepPlayer(i);
			}
			int count = 0;
			if (this->players[0].state == 6 || this->players[0].state == 5) {
				count = 1;
			}
			if (this->players[1].state == 6) {
				count++;
			} else if (this->players[1].state == 5) {
				count++;
			}
			if (this->players[2].state == 6 || this->players[2].state == 5) {
				count++;
			}
			if (this->players[3].state == 6 || this->players[3].state == 5) {
				count++;
			}
			if (count == 4) {
				this->state = 7;
				this->AssignFreeTags();
				return;
			}
		}
		break;
	case 6:
		this->ReleaseQuads();
		this->ReleaseTagSurfaces();
		this->state = 1;
		menu->RequestPage(2);
		return;
	case 7:
		this->state = 8;
		g_lpProgress->Show(0, 1);
		return;
	case 8:
		this->state = 10;
		this->SavePicks();
		return;
	case 10:
		if (FileQueue(eFILETYPE_MARKPRESSORTEX, 7) == 1) {
			this->state = 11;
		}
		break;
	case 11:
		if (FileCheck(eFILETYPE_MARKPRESSORTEX, 1)) {
			this->ReleaseQuads();
			this->ReleaseTagSurfaces();
			menu->RequestPage(4);
		}
		break;
	}
}

// Address: 0x0022C6E4
int g_playerControllers[4] = { 0, 1, 2, 3 };
