/* JSRF Decompilation: JSRF/TutorialPage.cpp
Object 0x0011D230: the action CTutorialPage (vtable 0x001D8C90; the exception handler 0x0018A0B8
serves its constructor), constructor to DrawListDefault: destructor 0x0011D420, Exec0Default
0x0011D430, the tint helper 0x0011D5A0, the scalar deleting destructor 0x0011D720 and
DrawListDefault 0x0011D740.

Edge evidence. The previous object (COptionsPage, OptionsPage) ends with DrawListDefault at
0x0011D22F; the constructor of CSaveSlots (SaveSlots) follows at 0x0011DA60.
*/

#include <string.h>
#include "TutorialPage.hpp"
#include "Files.hpp"
#include "Language.hpp"
#include "LightStack.hpp"
#include "TrtSoundXbox.hpp"

extern char ** g_tutorialLabels[5];
extern char ** tutorialNames[5];
// Positions (x, y, z) of the 13 entries
extern float g_tutorialPlaces[13][3];

// Address: 0x0011D230
// Status: matching
CTutorialPage::CTutorialPage(CActBase * parent, eACTID index, UINT bitfieldValue) :
	CActBase(parent, index, (eACTFLAG)bitfieldValue) {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	memset(this->sprites, 0, sizeof(this->sprites));
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = 0;
	this->timer_MAYBE = 0;
	int page = menu->PageSelection(3);
	this->selected = page;
	this->previous = page;
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1A9) == 0) {
		this->sprites[0] = (Progress *)FileGet(eFILETYPE_MAP, 0, 1, 0x14);
		this->sprites[1] = (Progress *)FileGet(eFILETYPE_MAP, 0, 1, 0x15);
		this->background = (Progress *)FileGet(eFILETYPE_MAP, 0, 1, 0x13);
		this->frame = (Progress *)FileGet(eFILETYPE_MAP, 0, 1, 0x12);
		this->anim = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x15);
		this->overlay = (Progress *)FileGet(eFILETYPE_MAP, 0, 1, 0x16);
	} else {
		this->sprites[0] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x50);
		this->sprites[1] = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x51);
		this->background = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x4F);
		this->frame = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x4E);
		this->anim = (Motion *)FileGet(eFILETYPE_GARAGE, 0, 3, 5);
		this->overlay = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x52);
	}
	if (this->sprites[1] != NULL) {
		this->sprites[1]->flags &= ~1;
	}
	if (this->sprites[0] != NULL) {
		this->sprites[0]->flags &= ~1;
	}
	if (this->background != NULL) {
		this->background->flags &= ~1;
		this->background->flags |= 1;
		this->background->flags &= ~8;
	}
	if (this->frame != NULL) {
		this->frame->flags &= ~1;
		this->frame->flags |= 1;
	}
	this->animFrame = 0.0f;
	this->amount = 0.0f;
	this->step = 1.0f;
	this->flash = 0.5f;
}

// Address: 0x0011D720
// Status: matching
// CTutorialPage::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0011D740
// Status: matching
void CTutorialPage::DrawListDefault(unsigned pass) {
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
		if (this->overlay != NULL) {
			this->overlay->Draw(NULL, 0.0f);
		}
		if (this->background != NULL) {
			this->background->Draw(NULL, 0.0f);
		}
		for (int i = 0; i < 13; i++) {
			int pick;
			if (i != this->selected && (pick = menu->ItemValue(3, i)) >= 0 && pick <= 1 && this->sprites[pick] != NULL) {
				PushMatrix();
				SetTranslateTransformedCoord(g_tutorialPlaces[i]);
				Scale(0.8f, 0.8f, 0.8f);
				this->sprites[pick]->Draw(NULL, 0.0f);
				PopMatrix();
			}
		}
		int pick = menu->ItemValue(3, this->selected);
		if (pick >= 0 && pick <= 1) {
			PushMatrix();
			SetTranslateTransformedCoord(g_tutorialPlaces[this->selected]);
			if (this->flash >= 0.0f && this->sprites[pick] != NULL) {
				float scale = ((0.5f - this->flash) + 1.0f) * 0.8f;
				PushMatrix();
				TranslateZ(0.5f);
				if (scale >= 0.8f) {
					Scale(scale, scale, 0.0f);
				}
				if (this->flash < 1.0f) {
					((float *)this->sprites[pick])[0x58 / 4] = this->flash;
				}
				this->sprites[pick]->Draw(NULL, 0.0f);
				if (this->flash < 1.0f) {
					((float *)this->sprites[pick])[0x58 / 4] = -1.0f;
				}
				PopMatrix();
			}
			this->DrawSpriteHighlight(pick, this->amount);
			PopMatrix();
		}
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		drawText(90.0f, 88.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, g_tutorialLabels[g_Language.Get()][this->selected]);
		drawText(290.0f, 256.0f, 1.1f, 0xFF000000, 0.8f, 0.8f, tutorialNames[g_Language.Get()][this->selected]);
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x0011D420
// Status: matching
CTutorialPage::~CTutorialPage() {
}

// Address: 0x0011D430
// Status: matching
// Steps the animation of the frame and the pulse of the lit picture like CMainPage::Exec0Default.
void CTutorialPage::Exec0Default() {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	switch (this->state) {
	case 0:
	case 1:
		this->state = 3;
		this->previous = this->selected = menu->PageSelection(3);
		this->animFrame = 0.0f;
		this->amount = 0.0f;
		this->flash = 0.5f;
	case 3:
	this->selected = menu->PageSelection(3);
	if (this->selected != this->previous) {
		playSound(eSFXFILE_SYS, 8, NULL);
		this->previous = this->selected;
		this->flash = 0.5f;
		this->amount = 0.0f;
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

// Address: 0x0011D5A0
// Status: matching
// Draws sprite index with the part whose material is 0xFF007FB2 tinted toward white (red toward black) by
// amount and shrunk to 0.8, then restores the material. The material is uninitialized when the sprite has
// no parts (original defect). The colour channels are a four-int array (see CMainPage::DrawSpriteLit).
void CTutorialPage::DrawSpriteHighlight(int index, float amount) {
	if (this->sprites[index] != NULL) {
		ProgressMesh * mesh = ((Progress *)this->sprites[index])->meshes;
		UINT i;
		DWORD material;
		for (i = 0; i < mesh->partCount; i++) {
			g_pMGameGLInterface->GetMaterialPart(mesh->parts[i].texture, 1, &material);
			if (material == 0xFF007FB2) {
				break;
			}
			mesh = ((Progress *)this->sprites[index])->meshes;
		}
		int c[4];
		c[0] = material >> 24;
		c[1] = (material >> 16) & 0xFF;
		c[2] = (material >> 8) & 0xFF;
		c[3] = material & 0xFF;
		UINT tint = ((rint((float)(255 - c[2]) * amount) + c[2]) << 8) | ((rint((float)-c[1] * amount) + c[1]) << 16) | (rint((float)(255 - c[3]) * amount) + c[3]) | (c[0] << 24);
		g_pMGameGLInterface->SetMaterialPart(((Progress *)this->sprites[index])->meshes->parts[i].texture, 1, tint);
		Scale(0.8f, 0.8f, 0.8f);
		this->sprites[index]->Draw(NULL, 0.0f);
		g_pMGameGLInterface->SetMaterialPart(((Progress *)this->sprites[index])->meshes->parts[i].texture, 1, material);
	}
}

extern char ** tutorialNames[5];

extern float g_tutorialPlaces[13][3];

extern char * g_tutorialLabelsJapanese[13];

extern char * g_tutorialLabelsEnglish[13];

extern char * g_tutorialLabelsFrench[13];

extern char * g_tutorialLabelsGerman[13];

extern char * g_tutorialLabelsSpanish[13];

extern char ** g_tutorialLabels[5];

extern char * g_tutorialNamesJapanese[13];

extern char * g_tutorialNamesEnglish[13];

extern char * g_tutorialNamesFrench[13];

extern char * g_tutorialNamesGerman[13];

extern char * g_tutorialNamesSpanish[13];

extern char * g_saveScreenTitlesJapanese[2];

extern char * g_saveScreenTitlesEnglish[2];

extern char * g_saveScreenTitlesFrench[2];

extern char * g_saveScreenTitlesGerman[2];

extern char * g_saveScreenTitlesSpanish[2];

extern char ** g_saveScreenTitles[5];
// Address: 0x002256E0
char * g_tutorialLabelsJapanese[13] = {
	"\203v\203\211\203N\203e\203B\203X\202P",
	"\203v\203\211\203N\203e\203B\203X\202Q",
	"\203v\203\211\203N\203e\203B\203X\202R",
	"\203v\203\211\203N\203e\203B\203X\202S",
	"\203v\203\211\203N\203e\203B\203X\202T",
	"\203v\203\211\203N\203e\203B\203X\202U",
	"\203v\203\211\203N\203e\203B\203X\202V",
	"\203v\203\211\203N\203e\203B\203X\202W",
	"\203v\203\211\203N\203e\203B\203X\202X",
	"\203v\203\211\203N\203e\203B\203X\202P\202O",
	"\203v\203\211\203N\203e\203B\203X\202P\202P",
	"\203v\203\211\203N\203e\203B\203X\202P\202Q",
	"\203v\203\211\203N\203e\203B\203X\202P\202R"
};

// Address: 0x00225714
char * g_tutorialLabelsEnglish[13] = {
	"Basics 1",
	"Basics 2",
	"Basics 3",
	"Basics 4",
	"Basics 5",
	"Basics 6",
	"Basics 7",
	"Basics 8",
	"Basics 9",
	"Basics 10",
	"Basics 11",
	"Basics 12",
	"Basics 13"
};

// Address: 0x00225748
char * g_tutorialLabelsFrench[13] = {
	"Basics 1",
	"Basics 2",
	"Basics 3",
	"Basics 4",
	"Basics 5",
	"Basics 6",
	"Basics 7",
	"Basics 8",
	"Basics 9",
	"Basics 10",
	"Basics 11",
	"Basics 12",
	"Basics 13"
};

// Address: 0x0022577C
char * g_tutorialLabelsGerman[13] = {
	"Basics 1",
	"Basics 2",
	"Basics 3",
	"Basics 4",
	"Basics 5",
	"Basics 6",
	"Basics 7",
	"Basics 8",
	"Basics 9",
	"Basics 10",
	"Basics 11",
	"Basics 12",
	"Basics 13"
};

// Address: 0x002257B0
char * g_tutorialLabelsSpanish[13] = {
	"Basics 1",
	"Basics 2",
	"Basics 3",
	"Basics 4",
	"Basics 5",
	"Basics 6",
	"Basics 7",
	"Basics 8",
	"Basics 9",
	"Basics 10",
	"Basics 11",
	"Basics 12",
	"Basics 13"
};

extern char * g_tutorialLabelsJapanese[13];
extern char * g_tutorialLabelsEnglish[13];
extern char * g_tutorialLabelsFrench[13];
extern char * g_tutorialLabelsGerman[13];
extern char * g_tutorialLabelsSpanish[13];
// Address: 0x002257E4
char ** g_tutorialLabels[5] = {
	g_tutorialLabelsJapanese,
	g_tutorialLabelsEnglish,
	g_tutorialLabelsFrench,
	g_tutorialLabelsGerman,
	g_tutorialLabelsSpanish
};

// Address: 0x002257F8
char * g_tutorialNamesJapanese[13] = {
	"\212\356\226{\221\200\215\354",
	"\203P\201[\203J\203\223\202\306\203o\203g\203\213$n      \201[\212\356\226{\225\322\201[",
	"\203^\201[\203\223",
	"\203E\203H\201[\203\213\203\211\203C\203h",
	"\223d\222\214\203O\203\211\203C\203\223\203h",
	"\203P\201[\203J\203\223\202\306\203o\203g\203\213$n      \201[\203X\203e\203b\203v\203A\203b\203v\225\322\201[",
	"\203O\203\211\203t\203B\203e\203B\202\314\225`\202\253\225\373$n      \201[\203X\203e\203b\203v\203A\203b\203v\225\322\201[",
	"\203O\203\211\203C\203\223\203h\203R\203\223\203r\203l\201[\203V\203\207\203\223",
	"\203i\203]\203e\201[\203v",
	"\203n\201[\203t\203p\203C\203v",
	"\223d\222\214\203O\203\211\203C\203\223\203h$n      \201[\203X\203e\203b\203v\203A\203b\203v\225\322\201[",
	"\203\215\203b\203N\203_\203b\203V\203\205",
	"\230A\221\261\202\305\203G\203A\201["
};

// Address: 0x0022582C
char * g_tutorialNamesEnglish[13] = {
	"Basic Controls",
	"Cop Battle$n        -Beginner-",
	"Turning",
	"Wallride",
	"Phone Pole Grind",
	"Cop Battle$n        -A Step Up-",
	"Drawin' Graffiti$n        -A Step Up-",
	"Grind Combos",
	"What's a \"Mystery Tape\"?",
	"Halfpipe",
	"Phone Pole Grind$n        -A Step Up-",
	"Lock Dash",
	"Combo Air"
};

// Address: 0x00225860
char * g_tutorialNamesFrench[13] = {
	"Basic Controls",
	"Cop Battle$n        -Beginner-",
	"Turning",
	"Wallride",
	"Phone Pole Grind",
	"Cop Battle$n        -A Step Up-",
	"Drawin' Graffiti$n        -A Step Up-",
	"Grind Combos",
	"What's a \"Mystery Tape\"?",
	"Halfpipe",
	"Phone Pole Grind$n        -A Step Up-",
	"Lock Dash",
	"Combo Air"
};

// Address: 0x00225894
char * g_tutorialNamesGerman[13] = {
	"Basic Controls",
	"Cop Battle$n        -Beginner-",
	"Turning",
	"Wallride",
	"Phone Pole Grind",
	"Cop Battle$n        -A Step Up-",
	"Drawin' Graffiti$n        -A Step Up-",
	"Grind Combos",
	"What's a \"Mystery Tape\"?",
	"Halfpipe",
	"Phone Pole Grind$n        -A Step Up-",
	"Lock Dash",
	"Combo Air"
};

// Address: 0x002258C8
char * g_tutorialNamesSpanish[13] = {
	"Basic Controls",
	"Cop Battle$n        -Beginner-",
	"Turning",
	"Wallride",
	"Phone Pole Grind",
	"Cop Battle$n        -A Step Up-",
	"Drawin' Graffiti$n        -A Step Up-",
	"Grind Combos",
	"What's a \"Mystery Tape\"?",
	"Halfpipe",
	"Phone Pole Grind$n        -A Step Up-",
	"Lock Dash",
	"Combo Air"
};

extern char * g_tutorialNamesJapanese[13];
extern char * g_tutorialNamesEnglish[13];
extern char * g_tutorialNamesFrench[13];
extern char * g_tutorialNamesGerman[13];
extern char * g_tutorialNamesSpanish[13];
// Address: 0x002258FC
char ** tutorialNames[5] = {
	g_tutorialNamesJapanese,
	g_tutorialNamesEnglish,
	g_tutorialNamesFrench,
	g_tutorialNamesGerman,
	g_tutorialNamesSpanish
};

// Address: 0x00225910
float g_tutorialPlaces[13][3] = { { 9.0f, -17.665049f, -1.5f }, { 12.8f, -17.665049f, -1.5f }, { 16.599987f, -17.665049f, -1.5f }, { 20.399979f, -17.665049f, -1.5f }, { 24.199963f, -17.665049f, -1.5f }, { 27.999954f, -17.665049f, -1.5f }, { 31.79995f, -17.665049f, -1.5f }, { 35.59994f, -17.665049f, -1.5f }, { 39.399937f, -17.665049f, -1.5f }, { 43.199955f, -17.665049f, -1.5f }, { 46.999958f, -17.665049f, -1.5f }, { 50.79992f, -17.665049f, -1.5f }, { 54.599945f, -17.665049f, -1.5f } };

