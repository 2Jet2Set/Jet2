/* JSRF Decompilation: JSRF/CUncoveredPauseMenu.cpp
Object 0x00079B50-0x0007BC0F (provisional name): CUncoveredPauseMenu and
DemoInitializer with its camera child CDemoCamera. The next object is ActSequence (0x0007BC10).

The edge at 0x00079B50: ~CUncoveredPauseMenu (0x00079B50) shares its EH block
(funcinfo 0x1E6754) with the CUncoveredPauseMenu constructor 0x0007A8B0, and
the block has the same content as the blocks of ~CPauseScreen
(0x000780F0) and ~CRoboyMenuFull (0x00074D60), which are therefore in other
objects; the code in front of 0x00079B50 belongs to CPauseScreen
(PauseScreen.cpp).
*/

#include "CUncoveredPauseMenu.hpp"
#include "Files.hpp"
#include "Language.hpp"
#include "PadHost.hpp"
#include "TrtSoundXbox.hpp"

// The menu's entries in each language
// Address: 0x0020D254
char * g_uncoveredMenuTextsJa[4] = {
	"\203\212\203g\203\211\203C",
	"\203Q\201[\203\200\202\311\202\340\202\307\202\351",
	"\220\335\222\350\202\360\202\342\202\350\202\310\202\250\202\267",
	"\203^\203C\203g\203\213\202\311\202\340\202\307\202\351"
};

// Address: 0x0020D264
char * g_uncoveredMenuTextsEn[4] = {
	"Retry",
	"Return to Game",
	"Back to Settings",
	"Return to Title"
};

// Address: 0x0020D274
char * g_uncoveredMenuTextsFr[4] = {
	"Retry",
	"Return to Game",
	"Back to Settings",
	"Return to Title"
};

// Address: 0x0020D284
char * g_uncoveredMenuTextsGer[4] = {
	"Retry",
	"Return to Game",
	"Back to Settings",
	"Return to Title"
};

// Address: 0x0020D294
char * g_uncoveredMenuTextsEsp[4] = {
	"Retry",
	"Return to Game",
	"Back to Settings",
	"Return to Title"
};

// Address: 0x0020D2A4
char ** g_uncoveredMenuTexts[5] = {
	g_uncoveredMenuTextsJa,
	g_uncoveredMenuTextsEn,
	g_uncoveredMenuTextsFr,
	g_uncoveredMenuTextsGer,
	g_uncoveredMenuTextsEsp
};

#define ENTRY (((DemoCamEntry *)this->entries)[this->entry])
#define PLAYER_ID(manager, slot) (*(eACTID *)((BYTE *)(manager) + 0x1244 + (slot) * 4))
#define PLAYER_POS(act) ((float *)((BYTE *)(act) + 0xCA4))
// Address: 0x0007A8B0
// Status: matching
CUncoveredPauseMenu::CUncoveredPauseMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int mode) : CDrawBase(lpParent, ActID, ActFlag) {
	CMissionOverlay * child;
	g_lpActMan->SetGlobal((eGLOBAL)0x1A1, 0);
	g_lpActMan->SetGlobal((eGLOBAL)0x1AE, 0);
	g_lpActMan->SetGlobal(eGLOBAL_EXITMISSION_MAYBE, 0);
	g_lpActMan->SetGlobal((eGLOBAL)0x19C, 0);
	g_lpActMan->SetGlobal((eGLOBAL)0x19D, 0);
	child = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
	if (child != NULL) {
		child->SetChoicesOpen(1);
	}
	this->mode = mode;
	this->sprites[0] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xF0);
	this->sprites[1] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xF1);
	this->sprites[2] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xF2);
	this->sprites[3] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xF3);
	this->anims[0] = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x28);
	this->anims[1] = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x29);
	this->anims[2] = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x2A);
	this->anims[3] = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x2B);
	this->position.x = g_defaultPosition_MAYBE.x;
	this->position.y = g_defaultPosition_MAYBE.y;
	this->position.z = g_defaultPosition_MAYBE.z;
	if (this->sprites[0] != NULL) {
		this->sprites[0]->flags &= ~1;
		this->sprites[0]->flags |= 1;
		this->sprites[0]->flags &= ~8;
	}
	if (this->sprites[1] != NULL) {
		this->sprites[1]->flags &= ~1;
		this->sprites[1]->flags |= 1;
		this->sprites[1]->flags &= ~8;
	}
	if (this->sprites[2] != NULL) {
		this->sprites[2]->flags &= ~1;
		this->sprites[2]->flags |= 1;
		this->sprites[2]->flags &= ~8;
	}
	if (this->sprites[3] != NULL) {
		this->sprites[3]->flags &= ~1;
		this->sprites[3]->flags |= 1;
		this->sprites[3]->flags &= ~8;
	}
	this->frame = 0.0f;
	for (int i = 0; i < 3; i++) {
		this->highlight[i] = 0xFF;
	}
	this->selection = 0;
	this->selectionNext = 0;
	this->alpha = 0;
	this->alphaNext = 0;
	this->fade = 0.0f;
	this->angle = 0;
	this->state = 0;
}

// Address: 0x00079B50
// Status: matching
CUncoveredPauseMenu::~CUncoveredPauseMenu() {
	CMissionOverlay * child;
	g_lpActMan->setUncoveredPauseNextFrame(FALSE);
	child = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
	if (child != NULL) {
		child->SetChoicesOpen(0);
	}
	g_lpActMan->SetGlobal((eGLOBAL)0x1A1, 1);
}

// Address: 0x00079BE0
// Status: matching
// The position is a vector whose y and z fold into constants: that is the 8 unused bytes of the frame (x at frame 0, blend at
// 0xC). Each string is drawn in both arms of its test, the string read where it is passed: the compiler merges the two
// draws behind the arms, and the read in the second arm is a temporary that takes its turn of the scratch registers
// (a string local is the allocator's and takes none, which left every scratch register behind it one turn off).
// Draws the children, then the four sprites (the last three tinted by their
// highlight) and the strings of the current and next selection, centred on
// pos.x = 345.
void CUncoveredPauseMenu::DrawListUncoveredPause(unsigned) {
	D3DRECT viewport = { 0, 0, 640, 480 };
	LightSettings light;
	BOOL blend;
	D3DVECTOR pos;

	g_pMGameGLInterface->SetDepthBias(0);
	g_pMGameGLInterface->setViewport(&viewport);
	g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
	g_lpActMan->DrawChildren();
	blend = g_alphaBlendEnabled;
	if (g_alphaBlendEnabled != TRUE) {
		g_alphaBlendEnabled = TRUE;
		g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
	}
	g_pMGameGLInterface->SetDepthBias(-24.9f);
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	light = *g_lightStack.ptrIntoArray1;
	light.lightDirection1.x = 0.0f;
	light.lightDirection1.y = 0.0f;
	light.lightDirection1.z = 1.0f;
	light.fogEnable = FALSE;
	light.lightColour = 0xFFFFFF;
	light.ambient = 0;
	g_lightStack.PushPart();
	g_lightStack.SetPart(&light);
	g_lightStack.ApplyPartLights(FALSE);
	if (this->sprites[0] != NULL) {
		this->sprites[0]->Draw(this->anims[0], this->frame);
	}
	if (this->sprites[1] != NULL) {
		((Progress *)this->sprites[1])->SetPartColour(this->highlight[0] | 0xFFFFFF00);
		this->sprites[1]->Draw(this->anims[1], this->frame);
	}
	if (this->sprites[2] != NULL) {
		((Progress *)this->sprites[2])->SetPartColour(this->highlight[2] | 0xFFFFFF00);
		this->sprites[2]->Draw(this->anims[2], this->frame);
	}
	if (this->sprites[3] != NULL) {
		((Progress *)this->sprites[3])->SetPartColour(this->highlight[1] | 0xFFFFFF00);
		this->sprites[3]->Draw(this->anims[3], this->frame);
	}
	if (this->alphaNext != 0) {
		if (this->selectionNext == 1 && this->mode == 1) {
			pos.x = 345.0f - TextStringWidth(0.8f, g_uncoveredMenuTexts[g_Language.Get()][3]);
			pos.y = 274.0f;
			pos.z = 1.1f;
			drawTextEx(pos.x, pos.y, pos.z, (this->alphaNext << 24) | 0xFFFFFF, 0.8f, 0.8f, g_uncoveredMenuTexts[g_Language.Get()][3]);
		} else {
			pos.x = 345.0f - TextStringWidth(0.8f, g_uncoveredMenuTexts[g_Language.Get()][this->selectionNext]);
			pos.y = 274.0f;
			pos.z = 1.1f;
			drawTextEx(pos.x, pos.y, pos.z, (this->alphaNext << 24) | 0xFFFFFF, 0.8f, 0.8f, g_uncoveredMenuTexts[g_Language.Get()][this->selectionNext]);
		}
	}
	if (this->selection == 1 && this->mode == 1) {
		pos.x = 345.0f - TextStringWidth(0.8f, g_uncoveredMenuTexts[g_Language.Get()][3]);
		pos.y = 274.0f;
		pos.z = 1.1f;
		drawTextEx(pos.x, pos.y, pos.z, (this->alpha << 24) | 0xFFFFFF, 0.8f, 0.8f, g_uncoveredMenuTexts[g_Language.Get()][3]);
	} else {
		pos.x = 345.0f - TextStringWidth(0.8f, g_uncoveredMenuTexts[g_Language.Get()][this->selection]);
		pos.y = 274.0f;
		pos.z = 1.1f;
		drawTextEx(pos.x, pos.y, pos.z, (this->alpha << 24) | 0xFFFFFF, 0.8f, 0.8f, g_uncoveredMenuTexts[g_Language.Get()][this->selection]);
	}
	g_lightStack.PopPart();
	PopMatrix();
	g_pMGameGLInterface->SetDepthBias(0);
	if (g_alphaBlendEnabled != blend) {
		g_alphaBlendEnabled = blend;
		g_pMGameGLInterface->setAlphaBlendEnabled(blend);
	}
}

// Address: 0x00079FB0
// Status: matching
// Waits for any used controller (global 0x1BC + n positive) that is
// disconnected: shows the reconnect message for it and makes it active.
BOOL CUncoveredPauseMenu::ShowReconnectMessage() {
	int i;
	for (i = 0; i < 4; i++) {
		if ((int)g_lpActMan->GetGlobal((eGLOBAL)(0x1BC + i)) > 0 && !g_inputs[i].connected) {
			showReconnectNAndStartMessage2(i);
			g_activeController_MAYBE = i;
			this->state = 7;
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x0007A010
// Status: matching
// Select: sets global 0x19B, 0x19D (mode 1 only) or 0x19C for selection 0, 1
// or 2 and starts fading out.
void CUncoveredPauseMenu::ConfirmSelection() {
	if (this->state != 3) {
		return;
	}
	if (this->selection == 0) {
		g_lpActMan->SetGlobal(eGLOBAL_EXITMISSION_MAYBE, 1);
		this->state = 5;
	} else if (this->selection == 2) {
		g_lpActMan->SetGlobal((eGLOBAL)0x19C, 1);
		this->state = 5;
	} else if (this->selection == 1) {
		if (this->mode == 1) {
			g_lpActMan->SetGlobal((eGLOBAL)0x19D, 1);
		}
		this->state = 5;
	}
	playSound(eSFXFILE_SYS, 0, NULL);
}

// Address: 0x0007A080
// Status: matching
// Back (mode 0 only).
void CUncoveredPauseMenu::GoBack() {
	if (this->state == 3 && this->mode == 0) {
		this->state = 5;
		playSound(eSFXFILE_SYS, 2, NULL);
	}
}

// Address: 0x0007A0B0
// Status: matching
// Previous selection (wrapping over three).
void CUncoveredPauseMenu::SelectPrevious() {
	if (this->state == 3) {
		this->selectionNext = this->selection - 1;
		if (this->selectionNext < 0) {
			this->selectionNext = 2;
		}
		for (int i = 0; i < 3; i++) {
			this->highlight[i] = 0xFF;
		}
		this->angle = 0;
		this->state = 4;
		playSound(eSFXFILE_SYS, 3, NULL);
	}
}

// Address: 0x0007A110
// Status: matching
// Next selection.
void CUncoveredPauseMenu::SelectNext() {
	if (this->state == 3) {
		this->selectionNext = this->selection + 1;
		if (this->selectionNext > 2) {
			this->selectionNext = 0;
		}
		for (int i = 0; i < 3; i++) {
			this->highlight[i] = 0xFF;
		}
		this->angle = 0;
		this->state = 4;
		playSound(eSFXFILE_SYS, 3, NULL);
	}
}

// Address: 0x0007A170
// Status: matching
// Input from the active controller (mode 0). Up and down only run their
// repeat timers; left and right change the selection.
void CUncoveredPauseMenu::ReadInput() {
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 4) {
		this->ConfirmSelection();
		return;
	}
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 1) {
		this->ConfirmSelection();
		return;
	}
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 8) {
		this->GoBack();
		return;
	}
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 2) {
		this->GoBack();
		return;
	}

	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x1000) {
		if (++this->timers[0].count > this->timers[0].delay) {
			this->timers[0].count = 0;
			if (--this->timers[0].delay < 10) {
				this->timers[0].delay = 10;
			}
		}
	} else {
		this->timers[0].count = 0;
		this->timers[0].delay = 15;
	}
	if (g_activeControllerInput_MAYBE.lStickY <= -0.5f) {
		if (this->timers[4].count == -1) {
			this->timers[4].count = 0;
		} else if (++this->timers[4].count > this->timers[4].delay) {
			this->timers[4].count = 0;
			if (--this->timers[4].delay < 10) {
				this->timers[4].delay = 10;
			}
		}
	} else {
		this->timers[4].count = -1;
		this->timers[4].delay = 15;
	}

	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x2000) {
		if (++this->timers[1].count > this->timers[1].delay) {
			this->timers[1].count = 0;
			if (--this->timers[1].delay < 10) {
				this->timers[1].delay = 10;
			}
		}
	} else {
		this->timers[1].count = 0;
		this->timers[1].delay = 15;
	}
	if (g_activeControllerInput_MAYBE.lStickY >= 0.5f) {
		if (this->timers[5].count == -1) {
			this->timers[5].count = 0;
		} else if (++this->timers[5].count > this->timers[5].delay) {
			this->timers[5].count = 0;
			if (--this->timers[5].delay < 10) {
				this->timers[5].delay = 10;
			}
		}
	} else {
		this->timers[5].count = -1;
		this->timers[5].delay = 15;
	}

	if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) {
		this->SelectPrevious();
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x4000) {
		if (++this->timers[3].count > this->timers[3].delay) {
			this->SelectPrevious();
			this->timers[3].count = 0;
			if (--this->timers[3].delay < 10) {
				this->timers[3].delay = 10;
			}
		}
	} else {
		this->timers[3].count = 0;
		this->timers[3].delay = 15;
	}
	if (g_activeControllerInput_MAYBE.lStickX <= -0.5f) {
		if (this->timers[7].count == -1) {
			this->timers[7].count = 0;
			this->SelectPrevious();
		} else if (++this->timers[7].count > this->timers[7].delay) {
			this->SelectPrevious();
			this->timers[7].count = 0;
			if (--this->timers[7].delay < 10) {
				this->timers[7].delay = 10;
			}
		}
	} else {
		this->timers[7].count = -1;
		this->timers[7].delay = 15;
	}

	if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) {
		this->SelectNext();
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x8000) {
		if (++this->timers[2].count > this->timers[2].delay) {
			this->SelectNext();
			this->timers[2].count = 0;
			if (--this->timers[2].delay < 10) {
				this->timers[2].delay = 10;
			}
		}
	} else {
		this->timers[2].count = 0;
		this->timers[2].delay = 15;
	}
	if (g_activeControllerInput_MAYBE.lStickX >= 0.5f) {
		if (this->timers[6].count == -1) {
			this->timers[6].count = 0;
			this->SelectNext();
		} else if (++this->timers[6].count > this->timers[6].delay) {
			this->SelectNext();
			this->timers[6].count = 0;
			if (--this->timers[6].delay < 10) {
				this->timers[6].delay = 10;
			}
		}
	} else {
		this->timers[6].count = -1;
		this->timers[6].delay = 15;
	}
}

// Address: 0x0007A4E0
// Status: matching
// Input from every used controller (mode 1), as ReadInput; back is
// written out here instead of calling GoBack.
void CUncoveredPauseMenu::ReadAllControllers() {
	int i;
	for (i = 0; i < 4; i++) {
		if ((int)g_lpActMan->GetGlobal((eGLOBAL)(0x1BC + i)) > 0) {
			Inputs * input = &g_inputs[i];
			if (input->pressedButtonMask & 4) {
				this->ConfirmSelection();
				return;
			}
			if (input->pressedButtonMask & 1) {
				this->ConfirmSelection();
				return;
			}
			if (input->pressedButtonMask & 8) {
				if (this->state == 3 && this->mode == 0) {
					this->state = 5;
					playSound(eSFXFILE_SYS, 2, NULL);
				}
				return;
			}
			if (input->pressedButtonMask & 2) {
				if (this->state == 3 && this->mode == 0) {
					this->state = 5;
					playSound(eSFXFILE_SYS, 2, NULL);
				}
				return;
			}

			if (input->heldButtonMask & 0x1000) {
				if (++this->timers[0].count > this->timers[0].delay) {
					this->timers[0].count = 0;
					if (--this->timers[0].delay < 10) {
						this->timers[0].delay = 10;
					}
				}
			} else {
				this->timers[0].count = 0;
				this->timers[0].delay = 15;
			}
			if (input->lStickY <= -0.5f) {
				if (this->timers[4].count == -1) {
					this->timers[4].count = 0;
				} else if (++this->timers[4].count > this->timers[4].delay) {
					this->timers[4].count = 0;
					if (--this->timers[4].delay < 10) {
						this->timers[4].delay = 10;
					}
				}
			} else {
				this->timers[4].count = -1;
				this->timers[4].delay = 15;
			}

			if (input->heldButtonMask & 0x2000) {
				if (++this->timers[1].count > this->timers[1].delay) {
					this->timers[1].count = 0;
					if (--this->timers[1].delay < 10) {
						this->timers[1].delay = 10;
					}
				}
			} else {
				this->timers[1].count = 0;
				this->timers[1].delay = 15;
			}
			if (input->lStickY >= 0.5f) {
				if (this->timers[5].count == -1) {
					this->timers[5].count = 0;
				} else if (++this->timers[5].count > this->timers[5].delay) {
					this->timers[5].count = 0;
					if (--this->timers[5].delay < 10) {
						this->timers[5].delay = 10;
					}
				}
			} else {
				this->timers[5].count = -1;
				this->timers[5].delay = 15;
			}

			if (input->pressedButtonMask & 0x4000) {
				this->SelectPrevious();
			}
			if (input->heldButtonMask & 0x4000) {
				if (++this->timers[3].count > this->timers[3].delay) {
					this->SelectPrevious();
					this->timers[3].count = 0;
					if (--this->timers[3].delay < 10) {
						this->timers[3].delay = 10;
					}
				}
			} else {
				this->timers[3].count = 0;
				this->timers[3].delay = 15;
			}
			if (input->lStickX <= -0.5f) {
				if (this->timers[7].count == -1) {
					this->timers[7].count = 0;
					this->SelectPrevious();
				} else if (++this->timers[7].count > this->timers[7].delay) {
					this->SelectPrevious();
					this->timers[7].count = 0;
					if (--this->timers[7].delay < 10) {
						this->timers[7].delay = 10;
					}
				}
			} else {
				this->timers[7].count = -1;
				this->timers[7].delay = 15;
			}

			if (input->pressedButtonMask & 0x8000) {
				this->SelectNext();
			}
			if (input->heldButtonMask & 0x8000) {
				if (++this->timers[2].count > this->timers[2].delay) {
					this->SelectNext();
					this->timers[2].count = 0;
					if (--this->timers[2].delay < 10) {
						this->timers[2].delay = 10;
					}
				}
			} else {
				this->timers[2].count = 0;
				this->timers[2].delay = 15;
			}
			if (input->lStickX >= 0.5f) {
				if (this->timers[6].count == -1) {
					this->timers[6].count = 0;
					this->SelectNext();
				} else if (++this->timers[6].count > this->timers[6].delay) {
					this->SelectNext();
					this->timers[6].count = 0;
					if (--this->timers[6].delay < 10) {
						this->timers[6].delay = 10;
					}
				}
			} else {
				this->timers[6].count = -1;
				this->timers[6].delay = 15;
			}
		}
	}
}

// Address: 0x0007AB20
// Status: matching
// CUncoveredPauseMenu::`scalar_deleting_destructor', generated here with the
// vtable by the constructor.
