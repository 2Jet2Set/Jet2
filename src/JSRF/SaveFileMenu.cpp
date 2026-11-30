/* JSRF Decompilation: JSRF/SaveFileMenu.cpp
Object 0x0011E100-0x0011E8DD: the save menu page CSaveFileMenu (vtable 0x001D8E88) in original
address order: the constructor (it stores the vtable at 0x0011E136; the exception handler
0x0018A0F8 serves it), the destructor (a store of the vtable and a jump to the base destructor),
Exec0Default (slot 1), DrawListDefault (slot 3, its text loop is the second range
0x0011E850-0x0011E8B5) and the scalar deleting destructor (slot 0).

Edge evidence. The previous object ends with the scalar deleting destructor 0x0011E0E0 of
CSaveSlots. The unit ends where the constructor of the next class (CSaveConfirmMenu, 0x0011E8E0,
handler 0x0018A12F) starts.
*/

#include "SaveFileMenu.hpp"
#include "Files.hpp"
#include "Language.hpp"
#include "LightStack.hpp"
#include "TrtSoundXbox.hpp"

// The graphics interface's vtable is read again at every call.

// Address: 0x0011E100
// Status: matching
CSaveFileMenu::CSaveFileMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int mode) :
	CActBase(lpParent, ActID, ActFlag) {
	CSaveMenu * menu = (CSaveMenu *)g_lpActMan->GetAction(eACTID_SAVEMENU);
	this->mode = mode;
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = 0;
	this->timer_MAYBE = 0;
	this->selected = menu->GetMenuCursor(0);
	this->previous = this->selected;
	this->firstItem = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x94);
	if (this->firstItem != NULL) {
		this->firstItem->flags &= ~1;
		this->firstItem->flags |= 1;
	}
	this->otherItems = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x95);
	if (this->otherItems != NULL) {
		this->otherItems->flags &= ~1;
		this->otherItems->flags |= 1;
	}
	this->decorations = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x93);
	if (this->decorations != NULL) {
		this->decorations->flags &= ~1;
		this->decorations->flags |= 1;
	}
	this->modeTitle = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, this->mode + 0x91);
	if (this->modeTitle != NULL) {
		this->modeTitle->flags &= ~1;
		this->modeTitle->flags |= 1;
		this->modeTitle->flags &= ~8;
	}
	this->background = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x90);
	if (this->background != NULL) {
		this->background->flags &= ~1;
		this->background->flags |= 1;
	}
	this->backgroundAnim = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x15);
	this->frame = 0.0f;
	this->blend = 0.0f;
	this->step = 1.0f;
	this->pulse = 0.5f;
}

// Address: 0x0011E2A0
// Status: matching
// Not declared in the original: the implicit destructor (the vtable store and the base destructor).
CSaveFileMenu::~CSaveFileMenu() {
}

// Address: 0x0011E2B0
// Status: matching
// Follows the item under the cursor of the save menu: restarts the pulse and plays a sound when it
// changes; steps the animation, the blend (which reverses at both ends) and the pulse (which
// restarts from 0.5 when it runs out).
void CSaveFileMenu::Exec0Default() {
	CSaveMenu * menu = (CSaveMenu *)g_lpActMan->GetAction(eACTID_SAVEMENU);
	if (menu == NULL) {
		return;
	}
	switch (this->state) {
	case 0:
	case 1:
		this->state = 3;
		this->selected = menu->GetMenuCursor(0);
		this->previous = this->selected;
		this->frame = 0.0f;
		this->blend = 0.0f;
		this->pulse = 0.5f;
	case 3:
		this->selected = menu->GetMenuCursor(0);
		if (this->selected != this->previous) {
			playSound(eSFXFILE_SYS, 3, NULL);
			this->previous = this->selected;
			this->blend = 0.0f;
			this->pulse = 0.5f;
			this->step = 1.0f;
		}
		break;
	default:
		return;
	}
	if (this->backgroundAnim != NULL) {
		this->frame = this->frame + 1.0f;
		if (this->frame >= (float)this->backgroundAnim->frames) {
			this->frame = 0.0f;
		}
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

// Address: 0x0011E420
// Status: matching
// Draws the picture behind the items, the first item and the items 1 to 8 at their places (an item
// that cannot be chosen is dimmed, the one under the cursor is drawn twice, the first time scaled
// up and fading with the pulse), the four decorations, the title of the screen and, under it, the
// name of the item or the name of the save under the cursor (a wide string, two bytes per
// character above 0xFF).
// The name is 64 bytes (32 characters of two bytes) below the light: the low byte stored in both arms counts twice
// for the frame's sort (5 references against 64 bytes; with one store the name goes above the light). The first
// character is read through the header and both pointers are taken from it inside the guard of the do loop: a
// pointer copied from the other is folded into it.
void CSaveFileMenu::DrawListDefault(unsigned phase) {
	CSaveMenu * menu = (CSaveMenu *)g_lpActMan->GetAction(eACTID_SAVEMENU);
	if (menu == NULL) {
		return;
	}
	switch (phase) {
	case 0:
	case 8: {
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
			this->background->Draw(this->backgroundAnim, this->frame);
		}
		if (this->modeTitle) {
			PushMatrix();
			TranslateZ(-1.0f);
			this->modeTitle->Draw(0, 0);
			PopMatrix();
		}
		if (this->firstItem) {
			PushMatrix();
			SetTranslateTransformedCoord(&g_saveFileMenuPlaces[0].x);
			if (menu->IsItemEnabled(0, 0)) {
				if (this->selected == 0) {
					float scale = (0.5f - this->pulse) + 1.0f;
					PushMatrix();
					TranslateZ(0.5f);
					if (scale > 1.0f) {
						Scale(scale, scale, 0.0f);
					}
					if (this->pulse < 1.0f) {
						this->firstItem->alphaOverride = this->pulse;
					}
					this->firstItem->Draw(0, 0);
					if (this->pulse < 1.0f) {
						this->firstItem->alphaOverride = -1.0f;
					}
					PopMatrix();
				}
				this->firstItem->Draw(0, 0);
			} else {
				this->firstItem->alphaOverride = 0.7f;
				this->firstItem->Draw(0, 0);
				this->firstItem->alphaOverride = -1.0f;
			}
			PopMatrix();
		}
		if (this->otherItems) {
			int i = 1;
			do {
				PushMatrix();
				SetTranslateTransformedCoord(&g_saveFileMenuPlaces[i].x);
				if (menu->IsItemEnabled(0, i)) {
					if (this->selected == i) {
						float scale = (0.5f - this->pulse) + 1.0f;
						PushMatrix();
						TranslateZ(0.5f);
						if (scale > 1.0f) {
							Scale(scale, scale, 0.0f);
						}
						if (this->pulse < 1.0f) {
							this->otherItems->alphaOverride = this->pulse;
						}
						this->otherItems->Draw(0, 0);
						if (this->pulse < 1.0f) {
							this->otherItems->alphaOverride = -1.0f;
						}
						PopMatrix();
					}
					this->otherItems->Draw(0, 0);
				} else if (menu->GetHeader(i)->lastHeader != 0) {
					this->otherItems->alphaOverride = 0.7f;
					this->otherItems->Draw(0, 0);
					this->otherItems->alphaOverride = -1.0f;
				}
				PopMatrix();
				i++;
			} while (i < 9);
		}
		if (this->decorations) {
			int i = 9;
			do {
				PushMatrix();
				SetTranslateTransformedCoord(&g_saveFileMenuPlaces[i].x);
				this->decorations->Draw(0, 0);
				PopMatrix();
				i++;
			} while (i < 13);
		}
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		drawText(86.0f, 90.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, g_saveScreenTitles[g_Language.Get()][this->mode]);
		if (this->selected == 0) {
			drawText(240.0f, 374.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, g_saveFileItemNames[g_Language.Get()][8]);
		} else {
			SXboxSaveInfoHeader * header = menu->GetHeader(this->selected);
			USHORT c = header->alwaysZero;
			if (c == 0) {
				drawText(240.0f, 374.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, g_saveFileItemNames[g_Language.Get()][this->selected - 1]);
			} else {
				char name[64];
				UINT n = 0;
				int len = 0;
				if (c > 0) {
					USHORT * wide = &header->alwaysZero;
					USHORT * cursor = &header->alwaysZero;
					do {
						if (c > 0xFF) {
							name[len++] = (char)(c >> 8);
							name[len++] = (char)*cursor;
						} else {
							name[len++] = (char)*cursor;
						}
						if (n >= 0x1F) {
							break;
						}
						c = wide[1];
						wide++;
						n++;
						cursor = wide;
					} while (c > 0);
				}
				name[len] = '\0';
				drawText(240.0f, 374.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, name);
			}
		}
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x0011E8C0
// Status: matching
// CSaveFileMenu::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x002259B0
char * g_saveScreenTitlesJapanese[2] = {
	"\225\333\221\266\202\267\202\351\217\352\217\212\202\360\221I\221\360\202\265\202\353", "\203f\201[\203^\202\252\223\374\202\301\202\304\202\242\202\351\217\352\217\212\202\360\221I\221\360\202\265\202\353"
};

// Address: 0x002259B8
char * g_saveScreenTitlesEnglish[2] = {
	"Select a Media for Data Saving", "Select a Media for Data Loading"
};

// Address: 0x002259C0
char * g_saveScreenTitlesFrench[2] = {
	"Select a Media for Data Saving(Fr)", "Select a Media for Data Loading(Fr)"
};

// Address: 0x002259C8
char * g_saveScreenTitlesGerman[2] = {
	"Select a Media for Data Saving(Ger)", "Select a Media for Data Loading(Ger)"
};

// Address: 0x002259D0
char * g_saveScreenTitlesSpanish[2] = {
	"Select a Media for Data Saving(Esp)", "Select a Media for Data Loading(Esp)"
};

extern char * g_saveScreenTitlesJapanese[2];
extern char * g_saveScreenTitlesEnglish[2];
extern char * g_saveScreenTitlesFrench[2];
extern char * g_saveScreenTitlesGerman[2];
extern char * g_saveScreenTitlesSpanish[2];
// Address: 0x002259D8
char ** g_saveScreenTitles[5] = {
	g_saveScreenTitlesJapanese, g_saveScreenTitlesEnglish, g_saveScreenTitlesFrench, g_saveScreenTitlesGerman, g_saveScreenTitlesSpanish
};

// Address: 0x002259F0
D3DVECTOR g_saveFileMenuPlaces[13] = { { 14.412255f, -17.98721f, 0.0f }, { 27.09515f, -14.57385f, 0.0f }, { 27.09515f, -22.32734f, 0.0f }, { 36.09515f, -14.57385f, 0.0f }, { 36.09515f, -22.32734f, 0.0f }, { 45.09515f, -14.57385f, 0.0f }, { 45.09515f, -22.32734f, 0.0f }, { 54.09515f, -14.57385f, 0.0f }, { 54.09515f, -22.32734f, 0.0f }, { 27.09515f, -31.44024f, 0.0f }, { 36.23414f, -31.44024f, 0.0f }, { 45.23414f, -31.44024f, 0.0f }, { 54.23414f, -31.44024f, 0.0f } };
