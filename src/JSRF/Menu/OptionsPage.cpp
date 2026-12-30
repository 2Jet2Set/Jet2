/* COptionsPage: the garage menu's options page */

#include <string.h>
#include <stdio.h>
#include "OptionsPage.hpp"
#include "RoboyMenuFull.hpp"
#include "../Files/Files.hpp"
#include "../Files/Language.hpp"
#include "../Effect/LightStack.hpp"
#include "../Sound/TrtSoundXbox.hpp"

extern char ** g_optionsPageNames[5];
extern "C" int HostDisplayWidth();
extern "C" int HostDisplayHeight();
extern "C" int HostIsFullscreen();

static char * g_musicShuffleModeNames[3] = { "Normal", "Shuffle Chapter Music", "Shuffle All Music" };

void DrawTitleSettingsOverlay() {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	if (menu == NULL || menu->inGarage != 0) return;
	int selected = menu->PageSelection(13);
	char resolution[32], musicVolume[16], effectVolume[16];
	sprintf(resolution, "%d x %d", HostDisplayWidth(), HostDisplayHeight());
	float music = menu->items[13][1].fValue;
	float effects = menu->items[13][2].fValue;
	sprintf(musicVolume, "%d%%", (int)(music * 100.0f + 0.5f));
	sprintf(effectVolume, "%d%%", (int)(effects * 100.0f + 0.5f));
	int shuffle = menu->ItemValue(13, 3);
	if (shuffle < 0 || shuffle > 2) shuffle = 0;
	char * values[6] = {
		menu->ItemValue(13, 0) ? (char *)"On" : (char *)"Off", musicVolume, effectVolume,
		g_musicShuffleModeNames[shuffle], resolution, HostIsFullscreen() ? (char *)"On" : (char *)"Off"
	};
	drawText(244.0f, 72.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, "Settings");
	for (int i = 0; i < 6; i++) {
		float y = 130.0f + i * 44.0f;
		DWORD colour = selected == i ? 0xFFFFA000 : 0xFFFFFFFF;
		if (selected == i) drawText(22.0f, y, 1.1f, colour, 0.55f, 0.55f, ">");
		drawText(42.0f, y, 1.1f, colour, 0.55f, 0.55f, g_optionsPageNames[g_Language.Get()][i]);
		drawText(300.0f, y, 1.1f, colour, 0.55f, 0.55f, values[i]);
	}
	drawText(42.0f, 412.0f, 1.1f, 0xFFFFFFFF, 0.42f, 0.42f,
	         "UP/DOWN Select    LEFT/RIGHT Change    A Save    B Back");
}

// Address: 0x0011CA00
COptionsPage::COptionsPage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	memset(this->sprites, 0, sizeof(this->sprites));
	// a defect: the size of one pointer, so icons[1] is not cleared (it is set below)
	memset(this->icons, 0, sizeof(CModel *));
	this->sliders[0] = NULL;
	this->sliders[1] = NULL;
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = STATE_NEW;
	this->musicShuffleShown = menu->ItemValue(13, 3);
	int page = menu->PageSelection(eROBOYPAGE_OPTIONS);
	this->selected = page;
	this->previous = page;
	for (int i = 0; i < 3; i++) {
		this->shown[i] = this->values[i].value = menu->ItemValue(eROBOYPAGE_OPTIONS, i);
	}
	this->sprites[0] = (CModel *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MODEL, 0x3A);
	if (this->sprites[0] != NULL) {
		SET_MODEL_FLAG(this->sprites[0], eMODELFLAG_LIT, FALSE);
	}
	this->sprites[1] = (CModel *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MODEL, 0x39);
	if (this->sprites[1] != NULL) {
		SET_MODEL_FLAG(this->sprites[1], eMODELFLAG_LIT, FALSE);
	}
	this->sprites[2] = (CModel *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MODEL, 0x38);
	if (this->sprites[2] != NULL) {
		SET_MODEL_FLAG(this->sprites[2], eMODELFLAG_LIT, FALSE);
	}
	this->pageTitle = (CModel *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MODEL, 0x37);
	if (this->pageTitle != NULL) {
		SET_MODEL_FLAG(this->pageTitle, eMODELFLAG_LIT, TRUE);
		SET_MODEL_FLAG(this->pageTitle, eMODELFLAG_CULLED, FALSE);
	}
	this->background = (CModel *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MODEL, 0x36);
	if (this->background != NULL) {
		SET_MODEL_FLAG(this->background, eMODELFLAG_LIT, TRUE);
	}
	this->anim = (Motion *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MOTION, 0);
	this->animFrame = 0.0f;
	this->icons[0] = (CModel *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MODEL, 0x3B);
	if (this->icons[0] != NULL) {
		SET_MODEL_FLAG(this->icons[0], eMODELFLAG_LIT, TRUE);
	}
	this->icons[1] = (CModel *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MODEL, 0x3C);
	if (this->icons[1] != NULL) {
		SET_MODEL_FLAG(this->icons[1], eMODELFLAG_LIT, TRUE);
	}
	this->sliders[0] = (CModel *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MODEL, 0x3D);
	if (this->sliders[0] != NULL) {
		SET_MODEL_FLAG(this->sliders[0], eMODELFLAG_LIT, TRUE);
	}
	this->sliders[1] = (CModel *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MODEL, 0x3E);
	if (this->sliders[1] != NULL) {
		SET_MODEL_FLAG(this->sliders[1], eMODELFLAG_LIT, TRUE);
	}
	this->sliderAnim = (Motion *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MOTION, 1);
	this->unused_0xA4 = 0;
	this->unused_0xA8 = 0;
	this->amount = 0;
	this->step = 1.0f;
	this->flash = 0.5f;
}

// Address: 0x0011CF10
void COptionsPage::DrawListDefault(unsigned pass) {
	switch (pass) {
	case eDRAWPHASE_OPAQUE1:
	case eDRAWPHASE_SORTED2: {
		CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
		g_pMGameGLInterface->SetDepthBias(-25.0f);
		PushIdentityMatrix();
		TranslateCoord(&this->position);
		PUSH_FRONT_LIGHT(0x644600);
		if (this->background != NULL) {
			this->background->Draw(this->anim, this->animFrame);
		}
		if (this->pageTitle != NULL) {
			PushMatrix();
			this->pageTitle->Draw(NULL, 0.0f);
			PopMatrix();
		}
		for (int i = 0; i < 3; i++) {
			if (i != this->selected && this->sprites[i] != NULL) {
				this->sprites[i]->Draw(NULL, 0.0f);
			}
		}
		PushMatrix();
		TranslateZ(-1.0f);
		if (this->selected < 3 && this->flash > 0.0f && this->sprites[this->selected] != NULL) {
			float scale = (0.5f - this->flash) + 1.0f;
			PushMatrix();
			TranslateZ(0.5f);
			if (scale > 1.0f) {
				TranslateCoord(&(this->sprites[this->selected])->meshes->sphere.centre);
				TranslateCoord(&(this->sprites[this->selected])->meshes->placement.position);
				Scale(scale, scale, 0.0f);
				TranslateNegativeCoord(&(this->sprites[this->selected])->meshes->placement.position);
				TranslateNegativeCoord(&(this->sprites[this->selected])->meshes->sphere.centre);
			}
			if (this->flash < 1.0f) {
				this->sprites[this->selected]->alphaOverride = this->flash;
			}
			this->sprites[this->selected]->Draw(NULL, 0.0f);
			if (this->flash < 1.0f) {
				this->sprites[this->selected]->alphaOverride = -1.0f;
			}
			PopMatrix();
		}
		if (this->selected < 3 && this->sprites[this->selected] != NULL) this->sprites[this->selected]->Draw(NULL, 0.0f);
		for (int i = 0; i < 2; i++) {
			if (this->icons[i] != NULL) {
				if (i != this->values[0].value) {
					this->DrawSpriteTinted(this->icons[i], 1.0f);
				} else {
					this->icons[i]->Draw(NULL, 0.0f);
				}
			}
		}
		if (this->sliders[0] != NULL) {
			this->sliders[0]->Draw(this->sliderAnim, this->values[1].fValue + this->values[1].fValue);
		}
		if (this->sliders[1] != NULL) {
			this->sliders[1]->Draw(this->sliderAnim, this->values[2].fValue + this->values[2].fValue);
		}
		PopMatrix();
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		if (menu->inGarage != 0) {
			drawText(90.0f, 88.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, g_optionsPageNames[g_Language.Get()][this->selected]);
		}
		char resolution[32];
		sprintf(resolution, "%d x %d", HostDisplayWidth(), HostDisplayHeight());
		int shuffle = menu->ItemValue(13, 3);
		if (shuffle < 0 || shuffle > 2) shuffle = 0;
		if (menu->inGarage != 0) {
			DWORD resolutionColour = this->selected == 4 ? 0xFFFFFFFF : 0xA0FFFFFF;
			DWORD fullscreenColour = this->selected == 5 ? 0xFFFFFFFF : 0xA0FFFFFF;
			DWORD shuffleColour = this->selected == 3 ? 0xFFFFFFFF : 0xA0FFFFFF;
			drawText(42.0f, 155.0f, 1.1f, resolutionColour, 0.65f, 0.65f, "Resolution");
			drawText(42.0f, 174.0f, 1.1f, resolutionColour, 0.65f, 0.65f, resolution);
			drawText(42.0f, 205.0f, 1.1f, fullscreenColour, 0.65f, 0.65f, "Fullscreen");
			drawText(42.0f, 224.0f, 1.1f, fullscreenColour, 0.65f, 0.65f, HostIsFullscreen() ? (char *)"On" : (char *)"Off");
			drawText(42.0f, 255.0f, 1.1f, shuffleColour, 0.65f, 0.65f, "Music Shuffle");
			drawText(42.0f, 274.0f, 1.1f, shuffleColour, 0.65f, 0.65f, g_musicShuffleModeNames[shuffle]);
		}
	}
	case eDRAWPHASE_DEPTH2:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x0011CC70
COptionsPage::~COptionsPage() {
}

// Address: 0x0011CC80
// Plays a sound when the page selection or one of the three values changes, and advances the frame's animation and
// the selected sprite's flash
void COptionsPage::Exec0Default() {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	switch (this->state) {
	case STATE_NEW:
	case STATE_START:
		this->state = STATE_RUNS;
		this->previous = this->selected = menu->PageSelection(eROBOYPAGE_OPTIONS);
		for (int i = 0; i < 3; i++) {
			this->shown[i] = this->values[i].value = menu->ItemValue(eROBOYPAGE_OPTIONS, i);
		}
		this->musicShuffleShown = menu->ItemValue(13, 3);
		this->animFrame = 0.0f;
		this->flash = 0.5f;
	case STATE_RUNS:
	this->selected = menu->PageSelection(eROBOYPAGE_OPTIONS);
	if (this->selected != this->previous) {
		playSound(eSFXFILE_SYS, eSYSSOUND_CURSOR, NULL);
		this->previous = this->selected;
		this->flash = 0.5f;
		this->step = 1.0f;
	}
	for (int i = 0; i < 3; i++) {
		this->values[i].value = menu->ItemValue(eROBOYPAGE_OPTIONS, i);
		if (this->values[i].value != this->shown[i]) {
			playSound(eSFXFILE_SYS, eSYSSOUND_CURSOR2, NULL);
			this->shown[i] = this->values[i].value;
		}
	}
	int musicShuffle = menu->ItemValue(13, 3);
	if (musicShuffle != this->musicShuffleShown) {
		playSound(eSFXFILE_SYS, 8, NULL);
		this->musicShuffleShown = musicShuffle;
	}
	if (this->anim != NULL) {
		this->animFrame += 1.0f;
		if (this->animFrame >= (float)this->anim->frames) {
			this->animFrame = 0.0f;
		}
	}
	this->flash -= (1.0f / 60.0f);
	if (this->flash < 0.0f) {
		this->flash = 0.5f;
	}
	}
}

// Address: 0x0011CDE0
// Draws the sprite with each colour channel moved toward 130 by amount, then restores its tint
void COptionsPage::DrawSpriteTinted(CModel * sprite, float amount) {
	if (sprite != NULL) {
		DWORD material;
		g_pMGameGLInterface->GetMaterialPart(sprite->meshes->parts[1].texture, eMATERIALPART_DIFFUSE, &material);
		int c[4];
		c[0] = material >> 24;
		c[1] = (material >> 16) & 0xFF;
		c[2] = (material >> 8) & 0xFF;
		c[3] = material & 0xFF;
		UINT tint = ((rint((float)(130 - c[2]) * amount) + c[2]) << 8) | ((rint((float)(130 - c[1]) * amount) + c[1]) << 16) | (rint((float)(130 - c[3]) * amount) + c[3]) | (c[0] << 24);
		g_pMGameGLInterface->SetMaterialPart(sprite->meshes->parts[1].texture, eMATERIALPART_DIFFUSE, tint);
		sprite->Draw(NULL, 0.0f);
		g_pMGameGLInterface->SetMaterialPart(sprite->meshes->parts[1].texture, eMATERIALPART_DIFFUSE, material);
	}
}

// Address: 0x00225690
char * g_optionsPageNamesJapanese[6] = {
	"\203o\203C\203u\203\214\201[\203V\203\207\203\223",
	"\202a\202f\202l\203I\203\223\203\212\203\207\203E",
	"\202r\202d\203I\203\223\203\212\203\207\203E",
	"Music Shuffle",
	"Screen Resolution",
	"Fullscreen"
};

// Address: 0x0022569C
char * g_optionsPageNamesEnglish[6] = {
	"Vibration",
	"BGM Volume",
	"SE Volume",
	"Music Shuffle",
	"Screen Resolution",
	"Fullscreen"
};

// Address: 0x002256A8
char * g_optionsPageNamesFrench[6] = {
	"Vibration(Fr)",
	"BGM Volume(Fr)",
	"SE Volume(Fr)",
	"Musique aleatoire",
	"Resolution ecran",
	"Plein ecran"
};

// Address: 0x002256B4
char * g_optionsPageNamesGerman[6] = {
	"Vibration(Ger)",
	"BGM Volume(Ger)",
	"SE Volume(Ger)",
	"Musik Shuffle",
	"Bildschirmauflosung",
	"Vollbild"
};

// Address: 0x002256C0
char * g_optionsPageNamesSpanish[6] = {
	"Vibration(Ger)",
	"BGM Volume(Ger)",
	"SE Volume(Ger)",
	"Musica aleatoria",
	"Resolucion pantalla",
	"Pantalla completa"
};

extern char * g_optionsPageNamesJapanese[6];
extern char * g_optionsPageNamesEnglish[6];
extern char * g_optionsPageNamesFrench[6];
extern char * g_optionsPageNamesGerman[6];
extern char * g_optionsPageNamesSpanish[6];
// Address: 0x002256CC
char ** g_optionsPageNames[5] = {
	(char * *)g_optionsPageNamesJapanese,
	(char * *)g_optionsPageNamesEnglish,
	(char * *)g_optionsPageNamesFrench,
	(char * *)g_optionsPageNamesGerman,
	(char * *)g_optionsPageNamesSpanish
};
