/* JSRF Decompilation: JSRF/SaveSlots.cpp
Object 0x0011DA60-0x0011E0FD: the save menu page CSaveSlots (vtable 0x001D8CD0), in original
address order: the constructor (exception handler 0x0018A0D8), the destructor (a store of the
vtable and a jump to the base destructor), Exec0Default (slot 1), DrawListDefault (slot 3) and the
scalar deleting destructor (slot 0).

Edge evidence. The previous object (CTutorialPage, TutorialPage) ends with DrawListDefault at
0x0011DA5C; the constructor stores the vtable at 0x0011DA96. The unit ends where the constructor of
the next class (CSaveFileMenu, 0x0011E100) starts.
*/

#include "SaveSlots.hpp"
#include "Files.hpp"
#include "Language.hpp"
#include "LightStack.hpp"
#include "TrtSoundXbox.hpp"

// The graphics interface's vtable is read again at every call.

// Address: 0x0011DA60
// Status: matching
CSaveSlots::CSaveSlots(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int mode, int pictureSet_MAYBE) :
	CActBase(lpParent, ActID, ActFlag) {
	CSaveMenu * menu = (CSaveMenu *)g_lpActMan->GetAction(eACTID_SAVEMENU);
	this->mode = mode;
	this->pictureSet_MAYBE = pictureSet_MAYBE;
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = 0;
	this->timer_MAYBE = 0;
	int slot = menu->GetMenuCursor(1);
	this->selected = slot;
	this->previous = slot;
	if (this->pictureSet_MAYBE == 0) {
		this->headerSprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x94);
		if (this->headerSprite != NULL) {
			this->headerSprite->flags &= ~1;
			this->headerSprite->flags |= 1;
		}
		this->headerAnim = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x26);
	} else {
		this->headerSprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x95);
		if (this->headerSprite != NULL) {
			this->headerSprite->flags &= ~1;
			this->headerSprite->flags |= 1;
		}
		this->headerAnim = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x27);
	}
	this->headerFrame = 0.0f;
	for (int i = 0; i < 3; i++) {
		this->slots[i] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x97 + i);
		if (this->slots[i] != NULL) {
			this->slots[i]->flags &= ~1;
			this->slots[i]->flags |= 1;
		}
	}
	this->modeTitle = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, this->mode + 0x91);
	if (this->modeTitle != NULL) {
		this->modeTitle->flags &= ~1;
		this->modeTitle->flags |= 1;
		this->modeTitle->flags &= ~8;
	}
	this->background = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x96);
	if (this->background != NULL) {
		this->background->flags &= ~1;
		this->background->flags |= 1;
	}
	this->backgroundAnim = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x15);
	this->backgroundFrame = 0.0f;
}

// Address: 0x0011DC20
// Status: matching
// Not declared in the original: the implicit destructor (the vtable store and the base destructor).
CSaveSlots::~CSaveSlots() {
}

// Address: 0x0011DC30
// Status: matching
// Follows the slot under the cursor of the save menu: plays a sound when it changes, and steps the
// frames of the two animations (+0x6C and +0x84).
void CSaveSlots::Exec0Default() {
	CSaveMenu * menu = (CSaveMenu *)g_lpActMan->GetAction(eACTID_SAVEMENU);
	switch (this->state) {
	case 0:
	case 1:
		this->state = 3;
		this->selected = menu->GetMenuCursor(1);
		this->previous = this->selected;
		this->headerFrame = 0.0f;
		this->backgroundFrame = 0.0f;
	case 3:
		this->selected = menu->GetMenuCursor(1);
		if (this->selected != this->previous) {
			playSound(eSFXFILE_SYS, 3, NULL);
			this->previous = this->selected;
		}
		break;
	default:
		return;
	}
	if (this->backgroundAnim) {
		this->backgroundFrame = this->backgroundFrame + 1.0f;
		if (this->backgroundFrame >= (float)this->backgroundAnim->frames) {
			this->backgroundFrame = 0.0f;
		}
	}
	if (this->headerAnim) {
		this->headerFrame = this->headerFrame + 1.0f;
		if (this->headerFrame >= (float)this->headerAnim->frames) {
			this->headerFrame = 0.0f;
		}
	}
}

// Address: 0x0011DD10
// Status: matching
// The slot draw is written in each arm of the cursor test; in one place ahead of the test the loop index takes ebp and this
// goes elsewhere.
// Draws the pictures of the three slots (the one under the cursor lit, the others dimmed, an
// unused one dimmer still) and beside each a used slot's chapter and play time (hours, capped at 99,
// and minutes), or the first message of the screen for an empty one.
void CSaveSlots::DrawListDefault(unsigned phase) {
	CSaveMenu * menu = (CSaveMenu *)g_lpActMan->GetAction(eACTID_SAVEMENU);
	if (menu == NULL) {
		return;
	}
	switch (phase) {
	case 0:
	case 8: {
		SaveSlot * saved = menu->GetSlots();
		g_pMGameGLInterface->SetDepthBias(-25.0f);
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		LightSettings light = *g_lightStack.ptrIntoArray1;
		light.lightDirection1.x = 0.0f;
		light.lightDirection1.y = 0.0f;
		light.lightDirection1.z = 1.0f;
		light.fogEnable = FALSE;
		light.lightColour = 0xFFFFFF;
		light.ambient = 0x644600;
		g_lightStack.PushPart();
		g_lightStack.SetPart(&light);
		g_lightStack.ApplyPartLights(FALSE);
		if (this->background) {
			this->background->Draw(this->backgroundAnim, this->backgroundFrame);
		}
		if (this->headerSprite) {
			this->headerSprite->Draw(this->headerAnim, this->headerFrame);
		}
		if (this->modeTitle) {
			PushMatrix();
			TranslateZ(-1.0f);
			this->modeTitle->Draw(NULL, 0.0f);
			PopMatrix();
		}
		for (int i = 0; i < 3; i++) {
			if (this->slots[i]) {
				if (this->selected == i) {
					this->slots[i]->Draw(0, 0);
				} else {
					BOOL available = menu->IsItemEnabled(1, i);
					if (available) {
						this->slots[i]->SetPartColour(0xFF646464);
						this->slots[i]->Draw(0, 0);
					} else {
						this->slots[i]->SetPartColour(0xFF646464);
						this->slots[i]->alphaOverride = 0.5f;
						this->slots[i]->Draw(0, 0);
						this->slots[i]->alphaOverride = -1.0f;
					}
					this->slots[i]->SetPartColour(0xFFB2B2B2);
				}
			}
			char text[32];
			if (saved && saved[i].used) {
				float top = (float)i * 76.0f;
				drawText(290.0f, top + 132.0f, 1.1f, 0xFF000000, 0.7f, 0.7f, saveScreenMessages[g_Language.Get()][i + 1]);
				wsprintf(text, "%s %d", saveScreenMessages[g_Language.Get()][8], saved[i].chapter);
				drawText(290.0f, top + 150.0f, 1.1f, 0xFF000000, 0.75f, 0.75f, text);
				UINT minutes = saved[i].playtime / 60 % 60;
				UINT hours = saved[i].playtime / 60 / 60;
				if (hours > 99) {
					hours = 99;
				}
				wsprintf(text, "%s %02d:%02d", saveScreenMessages[g_Language.Get()][9], hours, minutes);
				drawText(290.0f, top + 168.0f, 1.1f, 0xFF000000, 0.75f, 0.75f, text);
			} else if (this->mode == 0) {
				drawText(290.0f, (float)i * 76.0f + 132.0f, 1.1f, 0xFF000000, 0.8f, 0.8f, saveScreenMessages[g_Language.Get()][0]);
			} else {
				drawText(290.0f, (float)i * 76.0f + 132.0f, 1.1f, 0xFF000000, 0.8f, 0.8f, saveScreenMessages[g_Language.Get()][0]);
			}
		}
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		drawText(86.0f, 90.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, saveScreenMessages[g_Language.Get()][4]);
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x0011E0E0
// Status: matching
// CSaveSlots::`scalar_deleting_destructor', generated with the vtable.

extern char * saveScreenMessagesJa[11];

extern char * saveScreenMessagesEn[11];

extern char * saveScreenMessagesFr[11];

extern char * saveScreenMessagesDe[11];

extern char * saveScreenMessagesEs[11];

extern char ** saveScreenMessages[5];
