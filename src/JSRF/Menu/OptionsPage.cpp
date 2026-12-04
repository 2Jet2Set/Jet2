/* JSRF Decompilation: JSRF/Menu/OptionsPage.cpp
Object 0x0011CA00: the action COptionsPage (vtable 0x001D8898; the exception handler 0x0018A098
serves its constructor), constructor to DrawListDefault: destructor 0x0011CC70, Exec0Default
0x0011CC80, the tint helper 0x0011CDE0, the scalar deleting destructor 0x0011CEF0 and
DrawListDefault 0x0011CF10.

*/

#include <string.h>
#include "OptionsPage.hpp"
#include "../Files/Files.hpp"
#include "../Files/Language.hpp"
#include "../Effect/LightStack.hpp"
#include "../Sound/TrtSoundXbox.hpp"

extern char ** g_optionsPageNames[5];

// Address: 0x0011CA00
// Status: matching
// Quality: stand-in (one pointer is cleared by a memset, for the place of its store)
// The icon is cleared by a memset: the store then keeps its place before the push of the page argument, where a
// plain assignment is scheduled after it (same rule as the 8-byte memsets, docs/compiler.md).
COptionsPage::COptionsPage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	memset(this->sprites, 0, sizeof(this->sprites));
	memset(&this->icons[0], 0, sizeof(this->icons[0]));
	this->sliders[0] = NULL;
	this->sliders[1] = NULL;
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = 0;
	this->count_MAYBE = 0;
	int page = menu->PageSelection(13);
	this->selected = page;
	this->previous = page;
	for (int i = 0; i < 3; i++) {
		this->shown[i] = this->values[i] = menu->ItemValue(13, i);
	}
	this->sprites[0] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x3A);
	if (this->sprites[0] != NULL) {
		this->sprites[0]->flags &= ~1;
	}
	this->sprites[1] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x39);
	if (this->sprites[1] != NULL) {
		this->sprites[1]->flags &= ~1;
	}
	this->sprites[2] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x38);
	if (this->sprites[2] != NULL) {
		this->sprites[2]->flags &= ~1;
	}
	this->background = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x37);
	if (this->background != NULL) {
		this->background->flags &= ~1;
		this->background->flags |= 1;
		this->background->flags &= ~8;
	}
	this->frame = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x36);
	if (this->frame != NULL) {
		this->frame->flags &= ~1;
		this->frame->flags |= 1;
	}
	this->anim = (Motion *)FileGet(eFILETYPE_GARAGE, 0, 3, 0);
	this->animFrame = 0.0f;
	this->icons[0] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x3B);
	if (this->icons[0] != NULL) {
		this->icons[0]->flags &= ~1;
		this->icons[0]->flags |= 1;
	}
	this->icons[1] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x3C);
	if (this->icons[1] != NULL) {
		this->icons[1]->flags &= ~1;
		this->icons[1]->flags |= 1;
	}
	this->sliders[0] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x3D);
	if (this->sliders[0] != NULL) {
		this->sliders[0]->flags &= ~1;
		this->sliders[0]->flags |= 1;
	}
	this->sliders[1] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x3E);
	if (this->sliders[1] != NULL) {
		this->sliders[1]->flags &= ~1;
		this->sliders[1]->flags |= 1;
	}
	this->sliderAnim = (Motion *)FileGet(eFILETYPE_GARAGE, 0, 3, 1);
	this->timer_MAYBE = 0;
	this->counter_MAYBE = 0;
	this->delay_MAYBE = 0;
	this->step = 1.0f;
	this->flash = 0.5f;
}

// Address: 0x0011CEF0
// Status: matching
// COptionsPage::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0011CF10
// Status: matching
// Quality: stand-in (a float of the sprite is written by raw offset 0x58; two values are ints read as floats)
void COptionsPage::DrawListDefault(unsigned pass) {
	switch (pass) {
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
		if (this->frame != NULL) {
			this->frame->Draw(this->anim, this->animFrame);
		}
		if (this->background != NULL) {
			PushMatrix();
			this->background->Draw(NULL, 0.0f);
			PopMatrix();
		}
		for (int i = 0; i < 3; i++) {
			if (i != this->selected && this->sprites[i] != NULL) {
				this->sprites[i]->Draw(NULL, 0.0f);
			}
		}
		PushMatrix();
		TranslateZ(-1.0f);
		if (this->flash > 0.0f && this->sprites[this->selected] != NULL) {
			float scale = (0.5f - this->flash) + 1.0f;
			PushMatrix();
			TranslateZ(0.5f);
			if (scale > 1.0f) {
				SetTranslateTransformedCoord(&((Progress *)this->sprites[this->selected])->meshes->sphere.x);
				SetTranslateTransformedCoord(&((Progress *)this->sprites[this->selected])->meshes->nodeMatrix.m[0]);
				Scale(scale, scale, 0.0f);
				TranslateTransformed(&((Progress *)this->sprites[this->selected])->meshes->nodeMatrix.m[0]);
				TranslateTransformed(&((Progress *)this->sprites[this->selected])->meshes->sphere.x);
			}
			if (this->flash < 1.0f) {
				((float *)this->sprites[this->selected])[0x58 / 4] = this->flash;
			}
			this->sprites[this->selected]->Draw(NULL, 0.0f);
			if (this->flash < 1.0f) {
				((float *)this->sprites[this->selected])[0x58 / 4] = -1.0f;
			}
			PopMatrix();
		}
		this->sprites[this->selected]->Draw(NULL, 0.0f);
		for (int i = 0; i < 2; i++) {
			if (this->icons[i] != NULL) {
				if (i != this->values[0]) {
					this->DrawSpriteTinted(this->icons[i], 1.0f);
				} else {
					this->icons[i]->Draw(NULL, 0.0f);
				}
			}
		}
		if (this->sliders[0] != NULL) {
			this->sliders[0]->Draw(this->sliderAnim, *(float *)&this->values[1] + *(float *)&this->values[1]);
		}
		if (this->sliders[1] != NULL) {
			this->sliders[1]->Draw(this->sliderAnim, *(float *)&this->values[2] + *(float *)&this->values[2]);
		}
		PopMatrix();
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		drawText(90.0f, 88.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, g_optionsPageNames[g_Language.Get()][this->selected]);
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x0011CC70
// Status: matching
COptionsPage::~COptionsPage() {
}

// Address: 0x0011CC80
// Status: matching
// Plays a sound when the page selection or one of the three values changes; steps the animation of the
// frame and the flash of the highlighted sprite.
void COptionsPage::Exec0Default() {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	switch (this->state) {
	case 0:
	case 1:
		this->state = 3;
		this->previous = this->selected = menu->PageSelection(13);
		for (int i = 0; i < 3; i++) {
			this->shown[i] = this->values[i] = menu->ItemValue(13, i);
		}
		this->animFrame = 0.0f;
		this->flash = 0.5f;
	case 3:
	this->selected = menu->PageSelection(13);
	if (this->selected != this->previous) {
		playSound(eSFXFILE_SYS, 3, NULL);
		this->previous = this->selected;
		this->flash = 0.5f;
		this->step = 1.0f;
	}
	for (int i = 0; i < 3; i++) {
		this->values[i] = menu->ItemValue(13, i);
		if (this->values[i] != this->shown[i]) {
			playSound(eSFXFILE_SYS, 8, NULL);
			this->shown[i] = this->values[i];
		}
	}
	if (this->anim != NULL) {
		this->animFrame += 1.0f;
		if (this->animFrame >= (float)this->anim->frames) {
			this->animFrame = 0.0f;
		}
	}
	this->flash -= 0.016666668f;
	if (this->flash < 0.0f) {
		this->flash = 0.5f;
	}
	}
}

// Address: 0x0011CDE0
// Status: matching
// Draws the sprite with its tint moved toward 130 by amount in every channel, then restores the tint
// (this is not used; the colour channels are a four-int array as in CMainPage::DrawSpriteLit).
void COptionsPage::DrawSpriteTinted(Progress * sprite, float amount) {
	if (sprite != NULL) {
		DWORD material;
		g_pMGameGLInterface->GetMaterialPart(((Progress *)sprite)->meshes->parts[1].texture, 1, &material);
		int c[4];
		c[0] = material >> 24;
		c[1] = (material >> 16) & 0xFF;
		c[2] = (material >> 8) & 0xFF;
		c[3] = material & 0xFF;
		UINT tint = ((rint((float)(130 - c[2]) * amount) + c[2]) << 8) | ((rint((float)(130 - c[1]) * amount) + c[1]) << 16) | (rint((float)(130 - c[3]) * amount) + c[3]) | (c[0] << 24);
		g_pMGameGLInterface->SetMaterialPart(((Progress *)sprite)->meshes->parts[1].texture, 1, tint);
		sprite->Draw(NULL, 0.0f);
		g_pMGameGLInterface->SetMaterialPart(((Progress *)sprite)->meshes->parts[1].texture, 1, material);
	}
}

// Address: 0x00225690
char * g_optionsPageNamesJapanese[3] = {
	"\203o\203C\203u\203\214\201[\203V\203\207\203\223",
	"\202a\202f\202l\203I\203\223\203\212\203\207\203E",
	"\202r\202d\203I\203\223\203\212\203\207\203E"
};

// Address: 0x0022569C
char * g_optionsPageNamesEnglish[3] = {
	"Vibration",
	"BGM Volume",
	"SE Volume"
};

// Address: 0x002256A8
char * g_optionsPageNamesFrench[3] = {
	"Vibration(Fr)",
	"BGM Volume(Fr)",
	"SE Volume(Fr)"
};

// Address: 0x002256B4
char * g_optionsPageNamesGerman[3] = {
	"Vibration(Ger)",
	"BGM Volume(Ger)",
	"SE Volume(Ger)"
};

// Address: 0x002256C0
char * g_optionsPageNamesSpanish[3] = {
	"Vibration(Ger)",
	"BGM Volume(Ger)",
	"SE Volume(Ger)"
};

extern char * g_optionsPageNamesJapanese[3];
extern char * g_optionsPageNamesEnglish[3];
extern char * g_optionsPageNamesFrench[3];
extern char * g_optionsPageNamesGerman[3];
extern char * g_optionsPageNamesSpanish[3];
// Address: 0x002256CC
char ** g_optionsPageNames[5] = {
	(char * *)g_optionsPageNamesJapanese,
	(char * *)g_optionsPageNamesEnglish,
	(char * *)g_optionsPageNamesFrench,
	(char * *)g_optionsPageNamesGerman,
	(char * *)g_optionsPageNamesSpanish
};
