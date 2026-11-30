/* JSRF Decompilation: JSRF/CharacterPortraits.cpp
Object 0x00115770-0x00116EB7 (proposed by tools/objects.py from the exception
handler blocks): the destructor and the two passes of the overlay actions
CCharacterPortraits and CScrollingText of the mission menu, then the ADX stream manager
CTrtADXStreamManagerXbox with the music and voice-line helpers around it.

Edge evidence: the object starts with the constructor of CCharacterPortraits (0x00115770,
handler 0x00189ED8; 0x00115750 before it is the scalar deleting destructor of
CPausePage's class).
*/

#include "CharacterPortraits.hpp"
#include "Files.hpp"
#include "Language.hpp"
#include "LightStack.hpp"

extern ePLAYERCHARID someCharIdArray[24];
extern char ** charNames[5];

extern float g_portraitPositions[24][3];

// The hint of the page by language
extern char * g_backLineTexts[5];

// Inline: the body of 0x00113CD0 (slot 1), which another object holds
inline void CCharacterPortraits::Exec0Default() {
	CPauseScreen * menu = (CPauseScreen *)g_lpActMan->GetAction((eACTID)0x1167);
	if (menu == NULL && this != NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x00115770
// Status: matching
// Looks up the 0x1167 object (the page deletes itself without it), loads the sprites of the page and
// one for every character item that is enabled or set (the id of the item picks the file).
CCharacterPortraits::CCharacterPortraits(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction((eACTID)0x1167);
	if (owner == NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		return;
	}
	this->position.x = g_defaultPosition_MAYBE.x;
	this->position.y = g_defaultPosition_MAYBE.y;
	this->position.z = g_defaultPosition_MAYBE.z;
	this->state = 0;
	this->stateTimer_MAYBE = 0;
	this->frames[0] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 4);
	this->frames[1] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xD5);
	for (int i = 0; i < 24; i++) {
		if (!owner->IsItemEnabled(1, i) && !owner->GetItemValue(1, i)) {
			this->portraits[i] = NULL;
		} else {
			this->portraits[i] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, owner->GetItemId(1, i) + 0xD6);
			if (this->portraits[i] != NULL) {
				this->portraits[i]->flags &= ~1;
				this->portraits[i]->flags |= 1;
			}
		}
	}
	this->cursor = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x6B);
	this->cursorAnim = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x12);
	this->cursorFrame = 0.0f;
	this->background_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x80);
	this->blend = 0.0f;
	this->blendStep = 1.0f;
}

// Address: 0x00115900
// Status: matching
CCharacterPortraits::~CCharacterPortraits() {
}

// Address: 0x00115910
// Status: matching
// Removes the overlay with its menu; steps the portrait cursor animation and the
// blend of the highlighted portrait, which reverses at both ends.
void CCharacterPortraits::Exec0CoveredPause() {
	CPauseScreen * menu = (CPauseScreen *)g_lpActMan->GetAction((eACTID)0x1167);
	if (menu == NULL && this != NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
	switch (this->state) {
	case 1:
		this->state = 3;
		this->prev = this->cur = menu->GetPageSelection(1);
		this->blend = 0.0f;
	case 3:
		this->cur = menu->GetPageSelection(1);
		if (this->cur != this->prev) {
			this->prev = this->cur;
			this->blend = 0.0f;
			this->blendStep = 1.0f;
		}
		if (this->cursorAnim != NULL) {
			this->cursorFrame += 1.0f;
			if (this->cursorFrame >= (float)this->cursorAnim->frames) {
				this->cursorFrame = 0.0f;
			}
		}
		this->blend += this->blendStep * 0.033333335f;
		if (this->blendStep > 0.0f) {
			if (this->blend >= 1.0f) {
				this->blend = 1.0f;
				this->blendStep = this->blendStep * -1.0f;
			}
		} else if (this->blend <= 0.0f) {
			this->blend = 0.0f;
			this->blendStep = this->blendStep * -1.0f;
		}
		break;
	}
}

// Address: 0x00115A40
// Status: matching
// Draws the menu portraits and their character labels. Product casts preserve
// the original negative multipliers followed by fadd, rather than VC7's
// positive multipliers followed by fsubr. The width of the label is measured with the id written inline.
void CCharacterPortraits::DrawListCoveredPause(unsigned pass) {
	CPauseScreen * menu = (CPauseScreen *)g_lpActMan->GetAction((eACTID)0x1167);
	switch (pass) {
	case 0:
	case 8: {
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		LightSettings light = *g_lightStack.ptrIntoArray1;
		light.lightDirection1.x = 0.0f;
		light.lightDirection1.y = 0.0f;
		light.lightDirection1.z = 1.0f;
		light.fogEnable = FALSE;
		light.lightColour = 0xFFFFFF;
		light.ambient = 0;
		g_lightStack.PushPart();
		g_lightStack.SetPart(&light);
		g_lightStack.ApplyPartLights(FALSE);
		if (this->background_MAYBE != NULL) {
			this->background_MAYBE->Draw(NULL, 0.0f);
		}
		g_pMGameGLInterface->SetDepthBias(-25.0f);
		if (this->cursor != NULL) {
			this->cursor->Draw(this->cursorAnim, this->cursorFrame);
		}
		if (this->frames[0] != NULL) {
			this->frames[0]->Draw(NULL, 0.0f);
		}
		if (this->frames[1] != NULL) {
			this->frames[1]->Draw(NULL, 0.0f);
		}
		for (int i = 0; i < 24; i++) {
			Progress ** portrait = &this->portraits[i];
			float * place = g_portraitPositions[i];
			if (*portrait == NULL) {
				continue;
			}
			PushMatrix();
			TranslateTransformed((float *)&((Progress *)*portrait)->meshes->nodeMatrix);
			SetTranslateTransformedCoord(place);
			if (menu->GetPageSelection(1) != i) {
				if (menu->GetItemValue(1, i) == 0) {
					(*portrait)->Draw(NULL, 0.0f);
				} else {
					((Progress *)*portrait)->SetPartColour(0xFF404040);
					(*portrait)->Draw(NULL, 0.0f);
					((Progress *)*portrait)->SetPartColour(0xFF94FFDB);
				}
			} else {
				UINT c = (((rint((float)(this->blend * -125.0f) + 255.0f) | 0xFFFFFF00) << 8) | rint((float)(this->blend * -70.0f) + 140.0f)) << 8;
				c |= rint(this->blend * 0.0f);
				((Progress *)*portrait)->SetPartColour(c);
				(*portrait)->Draw(NULL, 0.0f);
				((Progress *)*portrait)->SetPartColour(0xFF94FFDB);
			}
			PopMatrix();
			float width = TextStringWidth(0.6f, charNames[g_Language.Get()][someCharIdArray[menu->GetItemId(1, i)]]);
			float half = width * 0.5f;
			drawText(place[0] * 10.0f - half, (float)(place[1] * -10.0f) + 18.0f, 1.1f, 0xFFFFFFFF, 0.6f, 0.6f, charNames[g_Language.Get()][someCharIdArray[menu->GetItemId(1, i)]]);
		}
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		float width = TextStringWidth(0.7f, g_backLineTexts[g_Language.Get()]);
		drawText(576.0f - width, 410.0f, 1.1f, 0xFFFFFFFF, 0.7f, 0.7f, g_backLineTexts[g_Language.Get()]);
		break;
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}
// Address: 0x00115DB0
// Status: matching
// CCharacterPortraits::`scalar_deleting_destructor', generated with the vtable.


// Address: 0x00221A48
float g_portraitPositions[24][3] = {
	{13.0f, -11.0f, -2.634386f}, {24.0f, -11.0f, -2.634386f}, {35.0f, -11.0f, -2.634386f}, {46.0f, -11.0f, -2.634386f},
	{13.0f, -16.0f, -2.634386f}, {24.0f, -16.0f, -2.634386f}, {35.0f, -16.0f, -2.634386f}, {46.0f, -16.0f, -2.634386f},
	{13.0f, -21.0f, -2.634386f}, {24.0f, -21.0f, -2.634386f}, {35.0f, -21.0f, -2.634386f}, {46.0f, -21.0f, -2.634386f},
	{13.0f, -26.0f, -2.634386f}, {24.0f, -26.0f, -2.634386f}, {35.0f, -26.0f, -2.634386f}, {46.0f, -26.0f, -2.634386f},
	{13.0f, -31.0f, -2.634386f}, {24.0f, -31.0f, -2.634386f}, {35.0f, -31.0f, -2.634386f}, {46.0f, -31.0f, -2.634386f},
	{13.0f, -36.0f, -2.634386f}, {24.0f, -36.0f, -2.634386f}, {35.0f, -36.0f, -2.634386f}, {46.0f, -36.0f, -2.634386f},
};

