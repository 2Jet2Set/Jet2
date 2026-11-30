/* JSRF Decompilation: JSRF/CChoiceBox.cpp
Part of the object 0x000F98B0-0x000FA4F4: the action CChoiceBox (vtable
0x001D08A0, 16 slots, 0xD8 bytes), a box with two choices that the message box
(CTextBox), the menu CMissionMenu and others create. The constructor
takes two integers of the creator: it clears the first and sets the second to
1 (the choice shown), and the box answers through them. This file holds the
part up to 0x000FA06F; the object continues with 0x000FA070 (the state
machine, which calls the input handler 0x000F9C40), the scalar deleting
destructor 0x000FA440 (slot 0) and Exec0Default 0x000FA460 (slot 1).

Evidence for the edges. The previous object (vtable 0x001D07F8) ends with its
scalar deleting destructor 0x000F9890 (0x000F98AD). 0x000F98B0 is the first
function of the object, the constructor of the vtable 0x001D08A0 (exception
handler 0x00189548, which the destructor shares); then the destructor
0x000F9A80 and slot 3 (DrawListDefault, 0x000F9AE0, no jump table: three
compares), and the input handler 0x000F9C40. The next object (vtable 0x001D08E0,
constructor 0x000FA500) starts after 0x000FA4F4.
*/

#include <string.h>
#include "CChoiceBox.hpp"
#include "Files.hpp"
#include "Language.hpp"
#include "PadHost.hpp"
#include "TrtSoundXbox.hpp"
#include "../MUSASHI/CMGameGL.hpp"

// Address: 0x000F98B0
// Status: matching
// The message is a copy made with the strlen and strcpy intrinsics; hand-written
// loops form the end of the string from the argument register (lea edx, [edi+1]).
// Parameters 4 and 5 are the creator's integers (the box answers through them).
CChoiceBox::CChoiceBox(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int * answer, int * choice, UINT colour_MAYBE, char * message, int inGarage)
	: CActBase(lpParent, ActID, ActFlag) {
	this->done = answer;
	this->choice = choice;
	this->colour_MAYBE = colour_MAYBE;
	this->firstChoice = NULL;
	this->secondChoice = NULL;
	this->frame = NULL;
	this->message = NULL;
	if (message != NULL) {
		this->message = (char *)operator new(strlen(message) + 1);
		strcpy(this->message, message);
	} else {
		this->message = (char *)operator new(strlen(whichIsChosen[g_Language.Get()]) + 1);
		strcpy(this->message, whichIsChosen[g_Language.Get()]);
	}
	this->alpha = 0.0f;
	this->position.x = g_defaultPosition_MAYBE.x;
	this->position.y = g_defaultPosition_MAYBE.y;
	this->position.z = g_defaultPosition_MAYBE.z;
	this->state = 0;
	this->timer_MAYBE = 0;
	*this->done = 0;
	*this->choice = 1;
	for (int i = 0; i < 10; i++) {
		this->repeats[i].count = 0;
		this->repeats[i].delay = 0xF;
	}
	this->repeats[4].count = -1;
	this->repeats[5].count = -1;
	this->repeats[6].count = -1;
	this->repeats[7].count = -1;
	if (inGarage == 0) {
		this->firstChoice = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x48);
		this->secondChoice = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x49);
		this->frame = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x4A);
	} else {
		this->firstChoice = (Progress *)FileGet(eFILETYPE_GARAGE, 1, 2, 8);
		this->secondChoice = (Progress *)FileGet(eFILETYPE_GARAGE, 1, 2, 9);
		this->frame = (Progress *)FileGet(eFILETYPE_GARAGE, 1, 2, 7);
	}
}

// Address: 0x000FA440
// Status: matching
// CChoiceBox::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x000FA460
// Status: matching
// States: 0 and 2 (once the reconnect message is gone) move to 1; state 1 runs ShowMissingPad, then
// the input handler for one pad or for all four. The alpha rises by 1/60 per frame and is cleared
// when it reaches 0.5 or when the choice changed.
void CChoiceBox::Exec0Default() {
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
	int before = *this->choice;
	switch (this->state) {
	case 0:
		this->state = 1;
		break;
	case 1:
		if (!this->ShowMissingPad() && mission != NULL) {
			if (*(int *)(*(int *)((BYTE *)mission + 0x1040) + 0x1c) == 0) {
				this->ReadChoiceInput();
			} else {
				this->ReadChoiceAnyPad();
			}
		}
		break;
	case 2:
		if (IsMessageBoxAbsent()) {
			this->state = 1;
		}
		break;
	}
	this->alpha += 0.016666668f;
	if (this->alpha >= 0.5f) {
		this->alpha = 0.0f;
	}
	if (before != *this->choice) {
		this->alpha = 0.0f;
	}
}

// Address: 0x000F9A80
// Status: matching
// Frees the copy of the message.
CChoiceBox::~CChoiceBox() {
	if (this->message != NULL) {
		delete this->message;
	}
}

// Address: 0x000F9AE0
// Status: matching
// Pass 0 and 8 draw the two choices (the lit one at full colour, the other
// faded by alpha) in a frame, with the message above; pass 7 sorts the box in front.
void CChoiceBox::DrawListDefault(unsigned phase) {
	int a;
	int * choice;
	switch (phase) {
	case 0:
	case 8: {
		a = rint(this->alpha * 255.0f);
		g_pMGameGLInterface->SetDepthBias(-27.0f);
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		if (this->firstChoice != NULL) {
			if (!(*this->choice)) {
				this->firstChoice->SetPartColour(((a | 0xFFFFFF00) << 8) | a);
			}
			this->firstChoice->Draw(0, 0);
			choice = this->choice;  // reloaded into a local: fixes the register of the second test
			if (*choice == 0) {
				this->firstChoice->SetPartColour(0xFFFFFFFF);
			}
		}
		if (this->secondChoice != NULL) {
			if (*this->choice == 1) {
				this->secondChoice->SetPartColour(((a | 0xFFFFFF00) << 8) | a);
			}
			this->secondChoice->Draw(0, 0);
			if (*this->choice == 1) {
				this->secondChoice->SetPartColour(0xFFFFFFFF);
			}
		}
		if (this->frame != NULL) {
			this->frame->Draw(0, 0);
		}
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		if (this->message != NULL) {
			float width = TextStringWidth(1.0f, this->message);
			// The parentheses and the temporaries are needed for code generation (the argument order of drawText).
			float x = 320.0f - (width * 0.5f);
			drawText(x, 210.0f, 1.1f, 0xFF000000, 1.0f, 1.0f, this->message);
		}
		break;
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x000F9C40
// Status: matching
// Input of the box for any pad: the same as ReadChoiceInput over g_inputs[0-3] (a button counts if any pad
// has it).
void CChoiceBox::ReadChoiceAnyPad() {
	if (!(g_inputs[0].pressedButtonMask & 5 || g_inputs[1].pressedButtonMask & 5 || g_inputs[2].pressedButtonMask & 5 || g_inputs[3].pressedButtonMask & 5)) {
		if (!(g_inputs[0].pressedButtonMask & 0xA || g_inputs[1].pressedButtonMask & 0xA || g_inputs[2].pressedButtonMask & 0xA || g_inputs[3].pressedButtonMask & 0xA)) {
			if (g_inputs[0].pressedButtonMask & 0x4000 || g_inputs[1].pressedButtonMask & 0x4000 || g_inputs[2].pressedButtonMask & 0x4000 || g_inputs[3].pressedButtonMask & 0x4000) {
				(*this->choice)--;
				if (*this->choice < 0) {
					*this->choice = 1;
				}
				playSound(eSFXFILE_SYS, 8, NULL);
			}
			BOOL leftHeld = g_inputs[0].heldButtonMask & 0x4000 || g_inputs[1].heldButtonMask & 0x4000 || g_inputs[2].heldButtonMask & 0x4000 || g_inputs[3].heldButtonMask & 0x4000;
			if (leftHeld) {
				this->repeats[3].count++;
				if (this->repeats[3].count > this->repeats[3].delay) {
					(*this->choice)--;
					if (*this->choice < 0) {
						*this->choice = 1;
					}
					playSound(eSFXFILE_SYS, 8, NULL);
					this->repeats[3].count = 0;
					this->repeats[3].delay--;
					if (this->repeats[3].delay < 10) {
						this->repeats[3].delay = 10;
					}
				}
			} else {
				this->repeats[3].count = 0;
				this->repeats[3].delay = 15;
			}
			if (g_inputs[0].lStickX <= -0.5f || g_inputs[1].lStickX <= -0.5f || g_inputs[2].lStickX <= -0.5f || g_inputs[3].lStickX <= -0.5f) {
				if (this->repeats[7].count == -1) {
					this->repeats[7].count = 0;
					(*this->choice)--;
					if (*this->choice < 0) {
						*this->choice = 1;
					}
					playSound(eSFXFILE_SYS, 8, NULL);
				} else {
					this->repeats[7].count++;
					if (this->repeats[7].count > this->repeats[7].delay) {
						(*this->choice)--;
						if (*this->choice < 0) {
							*this->choice = 1;
						}
						playSound(eSFXFILE_SYS, 8, NULL);
						this->repeats[7].count = 0;
						this->repeats[7].delay--;
						if (this->repeats[7].delay < 10) {
							this->repeats[7].delay = 10;
						}
					}
				}
			} else {
				this->repeats[7].count = -1;
				this->repeats[7].delay = 15;
			}
			if (g_inputs[0].pressedButtonMask & 0x8000 || g_inputs[1].pressedButtonMask & 0x8000 || g_inputs[2].pressedButtonMask & 0x8000 || g_inputs[3].pressedButtonMask & 0x8000) {
				(*this->choice)++;
				if (*this->choice >= 2) {
					*this->choice = 0;
				}
				playSound(eSFXFILE_SYS, 8, NULL);
			}
			BOOL rightHeld = g_inputs[0].heldButtonMask & 0x8000 || g_inputs[1].heldButtonMask & 0x8000 || g_inputs[2].heldButtonMask & 0x8000 || g_inputs[3].heldButtonMask & 0x8000;
			if (rightHeld) {
				this->repeats[2].count++;
				if (this->repeats[2].count > this->repeats[2].delay) {
					(*this->choice)++;
					if (*this->choice >= 2) {
						*this->choice = 0;
					}
					playSound(eSFXFILE_SYS, 8, NULL);
					this->repeats[2].count = 0;
					this->repeats[2].delay--;
					if (this->repeats[2].delay < 10) {
						this->repeats[2].delay = 10;
					}
				}
			} else {
				this->repeats[2].count = 0;
				this->repeats[2].delay = 15;
			}
			if (g_inputs[0].lStickX >= 0.5f || g_inputs[1].lStickX >= 0.5f || g_inputs[2].lStickX >= 0.5f || g_inputs[3].lStickX >= 0.5f) {
				if (this->repeats[6].count == -1) {
					this->repeats[6].count = 0;
					(*this->choice)++;
					if (*this->choice >= 2) {
						*this->choice = 0;
					}
					playSound(eSFXFILE_SYS, 8, NULL);
					return;
				}
				this->repeats[6].count++;
				if (this->repeats[6].count > this->repeats[6].delay) {
					(*this->choice)++;
					if (*this->choice >= 2) {
						*this->choice = 0;
					}
					playSound(eSFXFILE_SYS, 8, NULL);
					this->repeats[6].count = 0;
					this->repeats[6].delay--;
					if (this->repeats[6].delay < 10) {
						this->repeats[6].delay = 10;
					}
				}
			} else {
				this->repeats[6].count = -1;
				this->repeats[6].delay = 15;
			}
		} else {
			*this->choice = 1;
			*this->done = 1;
			SetDelete(this);
			SetDeleteChild(this->m_lpChild);
			playSound(eSFXFILE_SYS, 2, NULL);
		}
	} else {
		*this->done = 1;
		SetDelete(this);
		SetDeleteChild(this->m_lpChild);
		playSound(eSFXFILE_SYS, 1, NULL);
	}
}

// Address: 0x000FA070
// Status: matching
// Input of the box for the active controller (the same as ReadChoiceAnyPad over the four pads, which
// the mission action chooses when it flags a multi-pad session).
void CChoiceBox::ReadChoiceInput() {
	if (!(g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {
		if (!(g_activeControllerInput_MAYBE.pressedButtonMask & 0xA)) {
			if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) {
				(*this->choice)--;
				if (*this->choice < 0) {
					*this->choice = 1;
				}
				playSound(eSFXFILE_SYS, 8, NULL);
			}
			if (g_activeControllerInput_MAYBE.heldButtonMask & 0x4000) {
				this->repeats[3].count++;
				if (this->repeats[3].count > this->repeats[3].delay) {
					(*this->choice)--;
					if (*this->choice < 0) {
						*this->choice = 1;
					}
					playSound(eSFXFILE_SYS, 8, NULL);
					this->repeats[3].count = 0;
					this->repeats[3].delay--;
					if (this->repeats[3].delay < 10) {
						this->repeats[3].delay = 10;
					}
				}
			} else {
				this->repeats[3].count = 0;
				this->repeats[3].delay = 15;
			}
			if (g_activeControllerInput_MAYBE.lStickX <= -0.5f) {
				if (this->repeats[7].count == -1) {
					this->repeats[7].count = 0;
					(*this->choice)--;
					if (*this->choice < 0) {
						*this->choice = 1;
					}
					playSound(eSFXFILE_SYS, 8, NULL);
				} else {
					this->repeats[7].count++;
					if (this->repeats[7].count > this->repeats[7].delay) {
						(*this->choice)--;
						if (*this->choice < 0) {
							*this->choice = 1;
						}
						playSound(eSFXFILE_SYS, 8, NULL);
						this->repeats[7].count = 0;
						this->repeats[7].delay--;
						if (this->repeats[7].delay < 10) {
							this->repeats[7].delay = 10;
						}
					}
				}
			} else {
				this->repeats[7].count = -1;
				this->repeats[7].delay = 15;
			}
			if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) {
				(*this->choice)++;
				if (*this->choice >= 2) {
					*this->choice = 0;
				}
				playSound(eSFXFILE_SYS, 8, NULL);
			}
			if (g_activeControllerInput_MAYBE.heldButtonMask & 0x8000) {
				this->repeats[2].count++;
				if (this->repeats[2].count > this->repeats[2].delay) {
					(*this->choice)++;
					if (*this->choice >= 2) {
						*this->choice = 0;
					}
					playSound(eSFXFILE_SYS, 8, NULL);
					this->repeats[2].count = 0;
					this->repeats[2].delay--;
					if (this->repeats[2].delay < 10) {
						this->repeats[2].delay = 10;
					}
				}
			} else {
				this->repeats[2].count = 0;
				this->repeats[2].delay = 15;
			}
			if (g_activeControllerInput_MAYBE.lStickX >= 0.5f) {
				if (this->repeats[6].count == -1) {
					this->repeats[6].count = 0;
					(*this->choice)++;
					if (*this->choice >= 2) {
						*this->choice = 0;
					}
					playSound(eSFXFILE_SYS, 8, NULL);
					return;
				}
				this->repeats[6].count++;
				if (this->repeats[6].count > this->repeats[6].delay) {
					(*this->choice)++;
					if (*this->choice >= 2) {
						*this->choice = 0;
					}
					playSound(eSFXFILE_SYS, 8, NULL);
					this->repeats[6].count = 0;
					this->repeats[6].delay--;
					if (this->repeats[6].delay < 10) {
						this->repeats[6].delay = 10;
					}
				}
			} else {
				this->repeats[6].count = -1;
				this->repeats[6].delay = 15;
			}
		} else {
			*this->choice = 1;
			*this->done = 1;
			SetDelete(this);
			SetDeleteChild(this->m_lpChild);
			playSound(eSFXFILE_SYS, 2, NULL);
		}
	} else {
		*this->done = 1;
		SetDelete(this);
		SetDeleteChild(this->m_lpChild);
		playSound(eSFXFILE_SYS, 1, NULL);
	}
}

// Address: 0x000FA390
// Status: matching
// Looks for a pad that is needed but not connected: the active one, or (when the mission flags a
// multi-pad session) any with a positive global 0x1BC + n. Shows the reconnect message and moves the
// box to state 2.
BOOL CChoiceBox::ShowMissingPad() {
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL) {
		if (*(int *)(*(int *)((BYTE *)mission + 0x1040) + 0x1c) == 0) {
			if (g_inputs[g_activeController_MAYBE].connected == 0) {
				showReconnectNMessage(g_activeController_MAYBE);
				this->state = 2;
				return TRUE;
			}
		} else {
			UINT n = 0;
			BOOL * connected = &g_inputs[0].connected;
			do {
				if ((int)g_lpActMan->GetGlobal((eGLOBAL)(n + 0x1BC)) > 0 && *connected == 0) {
					showReconnectNMessage(n);
					this->state = 2;
					return TRUE;
				}
				connected += 0x10;
				n++;
			} while ((int)connected < (int)&g_activeControllerInput_MAYBE.connected);
		}
	}
	return FALSE;
}

// Address: 0x0021D5B8
char * whichIsChosen[5] = {
	"\202\307\202\244\202\267\202\351\201H",
	"Which is chosen?",
	"Which is chosen?(Fr)",
	"Which is chosen?(Ger)",
	"Which is chosen?(Esp)"
};

