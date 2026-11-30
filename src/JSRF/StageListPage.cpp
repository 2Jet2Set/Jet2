/* JSRF Decompilation: JSRF/StageListPage.cpp
Object 0x0011C310: the action CStageListPage (vtable 0x001D8798; the exception handler 0x0018A078
serves its constructor). Its members follow the constructor: destructor 0x0011C4B0, Exec0Default
0x0011C4C0, the darkening helper 0x0011C630, the scalar deleting destructor 0x0011C730 and
DrawListDefault 0x0011C750. The lighting helper CSaveSettingsPage_MAYBE::DrawSpriteLit lies far behind, in a later object.

Edge evidence. The previous object (CMainPage, MainPage) ends with DrawListDefault at
0x0011C306; the next object starts with the constructor of COptionsPage at 0x0011CA00.
*/

#include <string.h>
#include "StageListPage.hpp"
#include "Files.hpp"
#include "Language.hpp"
#include "LightStack.hpp"
#include "TrtSoundXbox.hpp"

extern char ** g_stageListModeNames[5];

// Address: 0x0011C310
// Status: matching
CStageListPage::CStageListPage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	memset(this->sprites, 0, sizeof(this->sprites));
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = 0;
	this->timer_MAYBE = 0;
	int page = menu->PageSelection(6);
	this->selected = page;
	this->previous = page;
	this->sprites[0] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x15);
	if (this->sprites[0] != NULL) {
		this->sprites[0]->flags &= ~1;
	}
	this->sprites[1] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x19);
	if (this->sprites[1] != NULL) {
		this->sprites[1]->flags &= ~1;
	}
	this->sprites[2] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x17);
	if (this->sprites[2] != NULL) {
		this->sprites[2]->flags &= ~1;
	}
	this->sprites[3] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x13);
	if (this->sprites[3] != NULL) {
		this->sprites[3]->flags &= ~1;
	}
	this->background = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x1C);
	if (this->background != NULL) {
		this->background->flags &= ~1;
		this->background->flags |= 1;
		this->background->flags &= ~8;
	}
	this->frame = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x1B);
	if (this->frame != NULL) {
		this->frame->flags &= ~1;
		this->frame->flags |= 1;
	}
	this->anim = (Motion *)FileGet(eFILETYPE_GARAGE, 0, 3, 0);
	this->animFrame = 0.0f;
	this->amount = 0.0f;
	this->step = 1.0f;
	this->flash = 0.5f;
}

// Address: 0x0011C730
// Status: matching
// CStageListPage::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0011C750
// Status: matching
void CStageListPage::DrawListDefault(unsigned pass) {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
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
		for (int i = 0; i < 4; i++) {
			if (i != this->selected && this->sprites[i] != NULL) {
				if (menu->IsItemEnabled(6, i) == 1) {
					this->sprites[i]->Draw(NULL, 0.0f);
				} else {
					this->DrawSpriteDim(i);
				}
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
		drawText(90.0f, 290.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, g_stageListModeNames[g_Language.Get()][this->selected]);
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x0011C4B0
// Status: matching
CStageListPage::~CStageListPage() {
}

// Address: 0x0011C4C0
// Status: matching
// Steps the animation of the frame sprite and the pulse of the lit sprite like CMainPage::Exec0Default.
void CStageListPage::Exec0Default() {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	switch (this->state) {
	case 0:
	case 1:
		this->state = 3;
		this->previous = this->selected = menu->PageSelection(6);
		this->animFrame = 0.0f;
		this->amount = 0.0f;
		this->flash = 0.5f;
	case 3:
	this->selected = menu->PageSelection(6);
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

// Draws sprite index lit up: red moves toward 0 and green and blue toward 255 by amount, then restores
// the tint. Folded into the identical CSaveSettingsPage_MAYBE::DrawSpriteLit (0x0011FD60).
void CStageListPage::DrawSpriteLit(int index, float amount) {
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

// Address: 0x0011C630
// Status: matching
// Draws sprite index at half brightness (like CMainPage::DrawSpriteDim), then restores the tint.
void CStageListPage::DrawSpriteDim(int index) {
	if (this->sprites[index] != NULL) {
		DWORD material;
		g_pMGameGLInterface->GetMaterialPart(((Progress *)this->sprites[index])->meshes->parts[1].texture, 1, &material);
		int c[4];
		c[0] = material >> 24;
		c[1] = (material >> 16) & 0xFF;
		c[2] = (material >> 8) & 0xFF;
		c[3] = material & 0xFF;
		UINT tint = (((((c[0] << 8) | rint((float)c[1] * 0.5f)) << 8) | rint((float)c[2] * 0.5f)) << 8) | rint((float)c[3] * 0.5f);
		g_pMGameGLInterface->SetMaterialPart(((Progress *)this->sprites[index])->meshes->parts[1].texture, 1, tint);
		this->sprites[index]->Draw(NULL, 0.0f);
		g_pMGameGLInterface->SetMaterialPart(((Progress *)this->sprites[index])->meshes->parts[1].texture, 1, material);
	}
}

// Address: 0x0022562C
char * g_stageListModeNamesJapanese[4] = {
	"\203W\203F\203b\203g\203O\203\211\203t\203B\203e\203B",
	"\203W\203F\203b\203g\203e\203N",
	"\203W\203F\203b\203g\203_\203b\203V\203\205",
	"\203W\203F\203b\203g\203t\203\211\203b\203O"
};

// Address: 0x0022563C
char * g_stageListModeNamesEnglish[4] = {
	"Jet Graffiti",
	"Jet Tech",
	"Jet Dash",
	"Jet Flag"
};

// Address: 0x0022564C
char * g_stageListModeNamesFrench[4] = {
	"Jet Graffiti(Fr)",
	"Jet Tech(Fr)",
	"Jet Dash(Fr)",
	"Jet Flag(Fr)"
};

// Address: 0x0022565C
char * g_stageListModeNamesGerman[4] = {
	"Jet Graffiti(Ger)",
	"Jet Tech(Ger)",
	"Jet Dash(Ger)",
	"Jet Flag(Ger)"
};

// Address: 0x0022566C
char * g_stageListModeNamesSpanish[4] = {
	"Jet Graffiti(Esp)",
	"Jet Tech(Esp)",
	"Jet Dash(Esp)",
	"Jet Flag(Esp)"
};

extern char * g_stageListModeNamesJapanese[4];
extern char * g_stageListModeNamesEnglish[4];
extern char * g_stageListModeNamesFrench[4];
extern char * g_stageListModeNamesGerman[4];
extern char * g_stageListModeNamesSpanish[4];
// Address: 0x0022567C
char ** g_stageListModeNames[5] = {
	(char * *)g_stageListModeNamesJapanese,
	(char * *)g_stageListModeNamesEnglish,
	(char * *)g_stageListModeNamesFrench,
	(char * *)g_stageListModeNamesGerman,
	(char * *)g_stageListModeNamesSpanish
};
