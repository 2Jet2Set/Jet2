/* JSRF Decompilation: JSRF/SaveConfirmMenu.cpp
Object 0x0011E8E0-0x0011ED9D: the save menu page CSaveConfirmMenu (vtable 0x001D8EC8) in original
address order: the constructor (it stores the vtable at 0x0011E914; the exception handler
0x0018A118 serves it), the destructor (a store of the vtable and a jump to the base destructor),
Exec0Default (slot 1), DrawListDefault (slot 3), the setter of the message SetMessage and the
scalar deleting destructor (slot 0).

Edge evidence. The previous object ends with the scalar deleting destructor 0x0011E8C0 of
CSaveFileMenu. The unit ends where the destructor of the next class (CBestScoreRow, 0x0011EDA0, a
store of the vtable 0x001D8F20 and a jump to the base destructor) starts; the constructor of that
class (0x0011F1C0) is in the middle of its members.
*/

#include "SaveConfirmMenu.hpp"
#include "Files.hpp"
#include "Language.hpp"
#include "LightStack.hpp"
#include "TrtSoundXbox.hpp"

// The graphics interface's vtable is read again at every call.

// Address: 0x0011E8E0
// Status: matching
CSaveConfirmMenu::CSaveConfirmMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	CSaveMenu * menu = (CSaveMenu *)g_lpActMan->GetAction(eACTID_SAVEMENU);
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = 0;
	this->previousState_MAYBE = 0;
	this->message = -1;
	this->selected = menu->GetMenuCursor(2);
	this->previous = this->selected;
	this->buttons[0] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x9A);
	if (this->buttons[0] != NULL) {
		this->buttons[0]->flags &= ~1;
	}
	this->buttons[1] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x9B);
	if (this->buttons[1] != NULL) {
		this->buttons[1]->flags &= ~1;
	}
	this->blend = 0.0f;
	this->step = 1.0f;
	this->pulse = 0.5f;
}

// Address: 0x0011E9D0
// Status: matching
// Not declared in the original: the implicit destructor (the vtable store and the base destructor).
CSaveConfirmMenu::~CSaveConfirmMenu() {
}

// Address: 0x0011E9E0
// Status: matching
// Follows the button under the cursor of the save menu: restarts the pulse and plays a sound when
// it changes; steps the blend (which reverses at both ends) and the pulse (which restarts from 0.5
// when it runs out).
void CSaveConfirmMenu::Exec0Default() {
	CSaveMenu * menu = (CSaveMenu *)g_lpActMan->GetAction(eACTID_SAVEMENU);
	if (menu == NULL) {
		return;
	}
	switch (this->state) {
	case 0:
	case 1:
		this->state = 3;
		this->selected = menu->GetMenuCursor(2);
		this->previous = this->selected;
		this->blend = 0.0f;
		this->pulse = 0.5f;
	case 3:
		this->selected = menu->GetMenuCursor(2);
		if (this->selected != this->previous) {
			playSound(eSFXFILE_SYS, 8, NULL);
			this->previous = this->selected;
			this->blend = 0.0f;
			this->pulse = 0.5f;
			this->step = 1.0f;
		}
		break;
	default:
		return;
	}
	this->blend = this->step * 0.033333335f + this->blend;
	if (this->step > 0.0f) {
		if (this->blend >= 1.0f) {
			this->blend = 1.0f;
			this->step = this->step * -1.0f;
		}
	} else if (this->blend <= 0.0f) {
		this->blend = 0.0f;
		this->step = this->step * -1.0f;
	}
	this->pulse = this->pulse - 0.016666668f;
	if (this->pulse < 0.0f) {
		this->pulse = 0.5f;
	}
}

// Address: 0x0011EAF0
// Status: matching
// Draws the two buttons. The one under the cursor is drawn twice: first grown around its centre
// and fading with the pulse, then tinted with a grey that follows the blend (the Progress colour
// is reset to white after it). Then the message, if one is set; the depth is set either way.
void CSaveConfirmMenu::DrawListDefault(unsigned phase) {
	CSaveMenu * menu = (CSaveMenu *)g_lpActMan->GetAction(eACTID_SAVEMENU);
	if (menu == NULL) {
		return;
	}
	int i = 0;
	switch (phase) {
	case 0:
	case 8: {
		g_pMGameGLInterface->SetDepthBias(-25.0f);
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		TranslateZ(-1.0f);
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
		for (i = 0; i < 2; i++) {
			if (this->buttons[i]) {
				if (this->selected == i) {
					float scale = (0.5f - this->pulse) + 1.0f;
					int c = rint(255.0f - this->blend * 155.0f);
					PushMatrix();
					TranslateZ(0.5f);
					if (scale > 1.0f) {
						SetTranslateTransformedCoord(&this->buttons[i]->meshes->sphere.x);
						SetTranslateTransformedCoord((float *)&this->buttons[i]->meshes->nodeMatrix);
						Scale(scale, scale, 0.0f);
						TranslateTransformed((float *)&this->buttons[i]->meshes->nodeMatrix);
						TranslateTransformed(&this->buttons[i]->meshes->sphere.x);
					}
					if (this->pulse < 1.0f) {
						this->buttons[i]->alphaOverride = this->pulse;
					}
					this->buttons[i]->Draw(0, 0);
					if (this->pulse < 1.0f) {
						this->buttons[i]->alphaOverride = -1.0f;
					}
					PopMatrix();
					this->buttons[i]->SetPartColour(((c | 0xFFFFFF00) << 8) | c);
					this->buttons[i]->Draw(0, 0);
					this->buttons[i]->SetPartColour(0xFFFFFFFF);
				} else {
					this->buttons[i]->Draw(0, 0);
				}
			}
		}
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		if (this->message != -1) {
			drawText(232.0f, 374.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, saveScreenMessages[g_Language.Get()][this->message]);
		}
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x0011ED70
// Status: matching
// Sets the message that the page shows (an index into saveScreenMessages, or -1 for none).
void CSaveConfirmMenu::SetMessage(int messageIndex) {
	this->message = messageIndex;
}

// Address: 0x0011ED80
// Status: matching
// CSaveConfirmMenu::`scalar_deleting_destructor', generated with the vtable.
