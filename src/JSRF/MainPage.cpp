/* JSRF Decompilation: JSRF/MainPage.cpp
Object 0x0011BAD0 (constructor 0x0011BAD0-0x0011BC9E): the action CMainPage (vtable
0x001D8638; the exception handler 0x0018A058 serves its constructor).

Edge evidence. The previous object (CCharacterSelectOverlay) ends with Exec0Default at 0x0011BAAB.
The constructor is followed by the destructor 0x0011BCA0 (only a store of the vtable 0x001D8638
and a jump to the base destructor), which is the next proposed object (U168), so the proposal
cuts a class in two: the destructor, Exec0Default (0x0011BCB0), the scalar deleting destructor
(0x0011C050) and DrawListDefault (0x0011C070) of the same class belong to this object.
*/

#include <string.h>
#include "MainPage.hpp"
#include "Files.hpp"
#include "Language.hpp"
#include "LightStack.hpp"
#include "TrtSoundXbox.hpp"

// Address: 0x0011BAD0
// Status: matching
CMainPage::CMainPage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	memset(this->sprites, 0, sizeof(this->sprites));
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = 0;
	this->timer_MAYBE = 0;
	int page = menu->PageSelection(0);
	this->selected = page;
	this->previous = page;
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1A9) == 0) {
		for (int i = 0; i < 6; i++) {
			this->sprites[i] = (Progress *)FileGet(eFILETYPE_MAP, 0, 1, 8 + i);
		}
		this->frame = (Progress *)FileGet(eFILETYPE_MAP, 0, 1, 7);
		if (this->frame != NULL) {
			this->frame->flags &= ~1;
			this->frame->flags |= 1;
		}
		this->anim = (Motion *)FileGet(eFILETYPE_MAP, 0, 2, 0);
	} else {
		for (int i = 0; i < 6; i++) {
			this->sprites[i] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x44 + i);
		}
		this->frame = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x43);
		if (this->frame != NULL) {
			this->frame->flags &= ~1;
			this->frame->flags |= 1;
		}
		this->anim = (Motion *)FileGet(eFILETYPE_GARAGE, 0, 3, 4);
	}
	if (this->sprites[0] != NULL) {
		this->sprites[0]->flags &= ~1;
	}
	if (this->sprites[1] != NULL) {
		this->sprites[1]->flags &= ~1;
	}
	if (this->sprites[2] != NULL) {
		this->sprites[2]->flags &= ~1;
	}
	if (this->sprites[3] != NULL) {
		this->sprites[3]->flags &= ~1;
	}
	if (this->sprites[4] != NULL) {
		this->sprites[4]->flags &= ~1;
	}
	if (this->sprites[5] != NULL) {
		this->sprites[5]->flags &= ~1;
	}
	this->animFrame = 0;
	this->amount = 0;
	this->step = 1.0f;
	this->flash = 0.5f;
}

extern char ** g_mainPageHints[5];

// Address: 0x0011C050
// Status: matching
// CMainPage::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0011C070
// Status: matching
void CMainPage::DrawListDefault(unsigned pass) {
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
		for (int i = 0; i < 6; i++) {
			if (i != this->selected && this->sprites[i] != NULL) {
				if (menu->IsItemEnabled(0, i) == 1) {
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
		drawText(66.0f, 290.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, g_mainPageHints[g_Language.Get()][this->selected]);
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x0011BCA0
// Status: matching
CMainPage::~CMainPage() {
}

// Address: 0x0011BCB0
// Status: matching
// Steps the animation of the frame sprite and the pulse of the lit sprite, which reverses at both ends;
// a change of the selected page plays a sound and restarts the pulse.
void CMainPage::Exec0Default() {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	switch (this->state) {
	case 0:
	case 1:
		this->state = 3;
		this->previous = this->selected = menu->PageSelection(0);
		this->animFrame = 0.0f;
		this->amount = 0.0f;
		this->flash = 0.5f;
	case 3:
	this->selected = menu->PageSelection(0);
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

// Address: 0x0011BE20
// Status: matching
// Draws sprite index lit up: red moves toward 0 and green and blue toward 255 by amount, then restores the tint.
// The colour channels are a four-int array (unused elements keep their stack slots; see docs/compiler.md).
void CMainPage::DrawSpriteLit(int index, float amount) {
	if (this->sprites[index] != NULL) {
		DWORD material;
		g_pMGameGLInterface->GetMaterialPart(((Progress *)this->sprites[index])->meshes->parts[1].texture, 1, &material);
		int c[4];
		c[0] = material >> 24;
		c[1] = (material >> 16) & 0xFF;
		c[2] = (material >> 8) & 0xFF;
		c[3] = material & 0xFF;
		UINT tint = ((rint((float)(255 - c[2]) * amount) + c[2]) << 8) | ((rint((float)-c[1] * amount) + c[1]) << 16) | (rint((float)(255 - c[3]) * amount) + c[3]) | (c[0] << 24);
		g_pMGameGLInterface->SetMaterialPart(((Progress *)this->sprites[index])->meshes->parts[1].texture, 1, tint);
		this->sprites[index]->Draw(NULL, 0.0f);
		g_pMGameGLInterface->SetMaterialPart(((Progress *)this->sprites[index])->meshes->parts[1].texture, 1, material);
	}
}

// Address: 0x0011BF50
// Status: matching
// Draws sprite index at half brightness, then restores the tint.
void CMainPage::DrawSpriteDim(int index) {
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

// Address: 0x002255A0
char * g_mainPageHintsJapanese[6] = {
	"\203Q\201[\203\200\202\314\225\333\221\266\202\342\202\242\202\353\202\242\202\353\202\310\220\335\222\350\202\360\202\267\202\351\213@\224\\\202\276",
	"\203v\203\214\203C\203\204\201[\203L\203\203\203\211\203N\203^\201[\202\360\225\317\202\246\202\347\202\352\202\351\202\272",
	"\212\356\226{\203A\203N\203V\203\207\203\223\202\360\203I\203\214\202\252\213\263\202\246\202\304\202\342\202\351\202\346",
	"\203O\203\211\203t\203B\203e\203B\202\314\202\261\202\306\202\310\202\347\202\261\202\352\202\276\202\310",
	"\203K\203\214\201[\203W\203p\201[\203N\202\314\211\271\212y\202\360\225\317\202\246\202\347\202\352\202\351\202\272",
	"\203g\203\211\203C\203A\203\213\203~\203b\203V\203\207\203\223\202\311\222\247\220\355\202\267\202\351\202\251\201H"
};

// Address: 0x002255B8
char * g_mainPageHintsEnglish[6] = {
	"Save your game and stuff here.",
	"You can pick any character!",
	"I'll teach ya the basics.",
	"All things graffiti, right here.",
	"Change your Garage BGM here.",
	"You wanna go for a test run?"
};

// Address: 0x002255D0
char * g_mainPageHintsFrench[6] = {
	"Save your game and stuff here.(Fr)",
	"You can pick any character!(Fr)",
	"I'll teach ya the basics.(Fr)",
	"All things graffiti, right here.(Fr)",
	"Change your Garage BGM here.(Fr)",
	"You wanna go for a test run?(Fr)"
};

// Address: 0x002255E8
char * g_mainPageHintsGerman[6] = {
	"Save your game and stuff here.(Ger)",
	"You can pick any character!(Ger)",
	"I'll teach ya the basics.(Ger)",
	"All things graffiti, right here.(Ger)",
	"Change your Garage BGM here.(Ger)",
	"You wanna go for a test run?(Ger)"
};

// Address: 0x00225600
char * g_mainPageHintsSpanish[6] = {
	"Save your game and stuff here.(Esp)",
	"You can pick any character!(Esp)",
	"I'll teach ya the basics.(Esp)",
	"All things graffiti, right here.(Esp)",
	"Change your Garage BGM here.(Esp)",
	"You wanna go for a test run?(Esp)"
};

extern char * g_mainPageHintsJapanese[6];
extern char * g_mainPageHintsEnglish[6];
extern char * g_mainPageHintsFrench[6];
extern char * g_mainPageHintsGerman[6];
extern char * g_mainPageHintsSpanish[6];
// Address: 0x00225618
char ** g_mainPageHints[5] = {
	(char * *)g_mainPageHintsJapanese,
	(char * *)g_mainPageHintsEnglish,
	(char * *)g_mainPageHintsFrench,
	(char * *)g_mainPageHintsGerman,
	(char * *)g_mainPageHintsSpanish
};
