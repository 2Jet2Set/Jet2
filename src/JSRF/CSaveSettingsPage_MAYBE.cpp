/* JSRF Decompilation: JSRF/CSaveSettingsPage_MAYBE.cpp
Object 0x0011FA50-0x0012016F: the menu page CSaveSettingsPage_MAYBE (vtable 0x001D9090): the constructor, then the destructor (a store of the vtable and a jump to the
base destructor), Exec0Default (slot 1), DrawSpriteLit, the scalar deleting destructor (slot 0) and
DrawListDefault (slot 3).

Edge evidence. The constructor (0x0011FA50, it stores the vtable at 0x0011FA85) opens this object;
the proposal cut the class at 0x0011FC00. The unit ends
where the destructor of the next class (vtable 0x001D90D0) starts, at 0x00120170. The class is the
sibling of CMainPage (MainPage.cpp): the same pulse and the same lit sprite.
*/

#include "CSaveSettingsPage_MAYBE.hpp"
#include "Files.hpp"
#include "Language.hpp"
#include "LightStack.hpp"
#include "TrtSoundXbox.hpp"

extern char ** g_saveSettingsNames[5];

// Address: 0x0011FA50
// Status: matching
CSaveSettingsPage_MAYBE::CSaveSettingsPage_MAYBE(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	memset(this->sprites, 0, sizeof(this->sprites));
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = 0;
	this->timer_MAYBE = 0;
	this->selected = menu->PageSelection(1);
	this->previous = this->selected;
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1A9) == 0) {
		this->sprites[0] = (Progress *)FileGet(eFILETYPE_MAP, 0, 1, 0x11);
		this->sprites[1] = (Progress *)FileGet(eFILETYPE_MAP, 0, 1, 0x10);
		this->background = (Progress *)FileGet(eFILETYPE_MAP, 0, 1, 0xF);
		this->frame = (Progress *)FileGet(eFILETYPE_MAP, 0, 1, 0xE);
		this->anim = (Motion *)FileGet(eFILETYPE_MAP, 0, 2, 0);
	} else {
		this->sprites[0] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x4D);
		this->sprites[1] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x4C);
		this->background = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x4B);
		this->frame = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x4A);
		this->anim = (Motion *)FileGet(eFILETYPE_GARAGE, 0, 3, 4);
	}
	if (this->sprites[0] != NULL) {
		((Progress *)this->sprites[0])->flags &= ~1;
	}
	if (this->sprites[1] != NULL) {
		((Progress *)this->sprites[1])->flags &= ~1;
	}
	if (this->background != NULL) {
		((Progress *)this->background)->flags &= ~1;
		((Progress *)this->background)->flags |= 1;
		((Progress *)this->background)->flags &= ~8;
	}
	if (this->frame != NULL) {
		this->frame->flags &= ~1;
		this->frame->flags |= 1;
	}
	this->animFrame = 0.0f;
	this->amount = 0;
	this->step = 1.0f;
	this->flash = 0.5f;
}

// Address: 0x0011FE90
// Status: matching
// CSaveSettingsPage_MAYBE::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0011FEB0
// Status: matching
// Draws the background, the frame and the two sprites, the selected one pulsing and lit, with the lighting
// of the menu on, and the hint text of the selected page; pass 7 only resets the depth offset.
void CSaveSettingsPage_MAYBE::DrawListDefault(unsigned phase) {
	switch (phase) {
	case 0:
	case 8: {
		BOOL lighting = g_lighting;
		if (g_lighting != 1) {
			g_lighting = 1;
			g_pMGameGLInterface->setLighting(1);
		}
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
			TranslateZ(-1.0f);
			this->background->Draw(NULL, 0.0f);
			PopMatrix();
		}
		for (int i = 0; i < 2; i++) {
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
				SetTranslateTransformedCoord(&((Progress *)this->sprites[this->selected])->meshes->nodeMatrix.m[0]);
				Scale(scale, scale, 0.0f);
				TranslateTransformed(&((Progress *)this->sprites[this->selected])->meshes->nodeMatrix.m[0]);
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
		this->DrawSpriteLit(this->selected, this->amount);
		PopMatrix();
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		if (g_lighting != lighting) {
			g_lighting = lighting;
			g_pMGameGLInterface->setLighting(lighting);
		}
		drawText(66.0f, 290.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, g_saveSettingsNames[g_Language.Get()][this->selected]);
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x0011FC00
// Status: matching
// Not declared in the original: the implicit destructor (the vtable store and the base destructor).
CSaveSettingsPage_MAYBE::~CSaveSettingsPage_MAYBE() {
}

// Address: 0x0011FC10
// Status: matching
// Steps the animation of the frame sprite and the pulse of the lit sprite, which reverses at both ends;
// a change of the selected page plays a sound and restarts the pulse.
void CSaveSettingsPage_MAYBE::Exec0Default() {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	switch (this->state) {
	case 0:
	case 1:
		this->state = 3;
		this->previous = this->selected = menu->PageSelection(1);
		this->animFrame = 0.0f;
		this->amount = 0.0f;
		this->flash = 0.5f;
	case 3:
	this->selected = menu->PageSelection(1);
	if (this->selected != this->previous) {
		playSound(eSFXFILE_SYS, 8, NULL);
		this->previous = this->selected;
		this->amount = 0.0f;
		this->flash = 0.5f;
		this->step = 1.0f;
	}
	if (this->anim != NULL) {
		this->animFrame += 1.0f;
		if (this->animFrame >= (float)this->anim->frames) {
			this->animFrame = 0.0f;
		}
	}
	this->amount += this->step * 0.033333335f;
	if (this->step > 0.0f) {
		if (this->amount >= 1.0f) {
			this->amount = 1.0f;
			this->step = this->step * -1.0f;
		}
	} else if (this->amount <= 0.0f) {
		this->amount = 0.0f;
		this->step = this->step * -1.0f;
	}
	this->flash -= 0.016666668f;
	if (this->flash < 0.0f) {
		this->flash = 0.5f;
	}
	}
}

// Address: 0x0011FD60
// Status: matching
// The channels go into an int array: its two extra dwords of frame (sub esp, 0x14) and its stores keep the
// index in ebp without folding the address of the sprite, as the original does; four int locals gave a
// 0xC frame and the folded address. The same array matches CMainPage::DrawSpriteLit.
// Found by permute.py, reduced by llm_permute --tidy and by hand.
// Draws sprite index lit up: red moves toward 0 and green and blue toward 255 by amount, then restores the tint.
void CSaveSettingsPage_MAYBE::DrawSpriteLit(int index, float amount) {
	if (this->sprites[index] != NULL) {
		UINT colour;
		g_pMGameGLInterface->GetMaterialPart(((Progress *)this->sprites[index])->meshes->parts[1].texture, 1, (DWORD *)&colour);
		int argb[4] = {colour >> 24, (colour >> 16) & 0xFF, (colour >> 8) & 0xFF, colour & 0xFF};
		UINT tint = ((rint((float)(255 - argb[2]) * amount) + argb[2]) << 8) | ((rint((float)-argb[1] * amount) + argb[1]) << 16) | (rint((float)(255 - argb[3]) * amount) + argb[3]) | (argb[0] << 24);
		g_pMGameGLInterface->SetMaterialPart(((Progress *)this->sprites[index])->meshes->parts[1].texture, 1, tint);
		this->sprites[index]->Draw(NULL, 0.0f);
		g_pMGameGLInterface->SetMaterialPart(((Progress *)this->sprites[index])->meshes->parts[1].texture, 1, colour);
	}
}

// Address: 0x00225ADC
char * g_saveSettingsNamesJapanese[2] = {
	"\203Q\201[\203\200\202\360\225\333\221\266\202\267\202\351",
	"\220\335\222\350\202\360\225\317\215X\202\267\202\351"
};

// Address: 0x00225AE4
char * g_saveSettingsNamesEnglish[2] = {
	"Save game data",
	"Change Settings"
};

// Address: 0x00225AEC
char * g_saveSettingsNamesFrench[2] = {
	"Save game data(Fr)",
	"Change Settings(Fr)"
};

// Address: 0x00225AF4
char * g_saveSettingsNamesGerman[2] = {
	"Save game data(Ger)",
	"Change Settings(Ger)"
};

// Address: 0x00225AFC
char * g_saveSettingsNamesSpanish[2] = {
	"Save game data(Esp)",
	"Change Settings(Esp)"
};

extern char * g_saveSettingsNamesJapanese[2];
extern char * g_saveSettingsNamesEnglish[2];
extern char * g_saveSettingsNamesFrench[2];
extern char * g_saveSettingsNamesGerman[2];
extern char * g_saveSettingsNamesSpanish[2];
// Address: 0x00225B04
char ** g_saveSettingsNames[5] = {
	(char * *)g_saveSettingsNamesJapanese,
	(char * *)g_saveSettingsNamesEnglish,
	(char * *)g_saveSettingsNamesFrench,
	(char * *)g_saveSettingsNamesGerman,
	(char * *)g_saveSettingsNamesSpanish
};
