/* The name of the trick just scored */

#include "TrickName.hpp"
#include "HudEdge.hpp"
#include "../Files/Language.hpp"
#include "../Mission/CMissionWindow.hpp"
#include "../Mission/MissionWindowInterface.hpp" // eTRICKNAME

// Address: 0x00104490
// Takes the trick and its kind from the parent window
CTrickName::CTrickName(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int row) :
	CActBase(lpParent, ActID, ActFlag) {
	this->row = row;
	this->trick = 0;
	this->state = STATE_NEW;
	this->counter = 0;
	this->slide = 0.0f;
	this->unused_0x48 = 0;
	this->alpha = 1.0f;
	this->trick = ((CMissionWindow *)this->m_lpParent)->trick;
	this->kind = ((CMissionWindow *)this->m_lpParent)->trickKind;
}

// Address: 0x001044F0
CTrickName::~CTrickName() {
}

// Address: 0x00104500
// States: 0 start, 2 slide in, 3 wait 120 frames, 5 fade out, 6 delete
void CTrickName::Exec0Default() {
	if (this->m_lpParent != NULL) {
		switch (this->state) {
		case STATE_NEW:
			this->counter = 0;
			this->alpha = 1.0f;
			this->slide = 0.0f;
			this->state = STATE_SLIDES_IN;
		case STATE_SLIDES_IN:
			this->slide += 0.1f;
			if (this->slide >= 1.0f) {
				this->slide = 1.0f;
				this->state = STATE_WAITS;
				return;
			}
			break;
		case STATE_WAITS:
			this->counter++;
			if (this->counter > 0x78) {
				this->state = STATE_FADES_OUT;
				return;
			}
			break;
		case STATE_FADES_OUT:
			this->alpha -= (1.0f / 30.0f);
			if (this->alpha < 0.0f) {
				this->alpha = 0.0f;
				this->state = STATE_ENDS;
				return;
			}
			break;
		case STATE_ENDS:
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			break;
		}
	}
}

// Address: 0x001045D0
// Draws the name while the parent's partFlags has bit 28, sliding in by its width. The Japanese font is smaller.
void CTrickName::DrawListDefault(unsigned phase) {
	if (this->m_lpParent != NULL && (((CMissionWindow *)this->m_lpParent)->partFlags & eWINDOWPART_TRICKNAME) && this->alpha != 0.0f) {
		float scale = 1.0f;
		if (g_Language.Get() == eLANGUAGE_JA) {
			scale = 0.8f;
		}
		if (this->kind == eTRICKNAME_INVERT) {
			float width = TextStringWidth(scale, invertTrickNames[g_Language.Get()][this->trick]);
			drawText(HudDx(-1) + g_textRowPositions[this->row][0] - (1.0f - this->slide) * width, HudDy(-1) + g_textRowPositions[this->row][1], 1.1f,
			         rint(this->alpha * 255.0f) << 24 | 0xFFFFFF, scale, scale, invertTrickNames[g_Language.Get()][this->trick]);
		} else if (this->kind < 0) {
			float width = TextStringWidth(scale, airTrickNames[g_Language.Get()][this->trick]);
			drawText(HudDx(-1) + g_textRowPositions[this->row][0] - (1.0f - this->slide) * width, HudDy(-1) + g_textRowPositions[this->row][1], 1.1f,
			         rint(this->alpha * 255.0f) << 24 | 0xFFFFFF, scale, scale, airTrickNames[g_Language.Get()][this->trick]);
		} else {
			float width = TextStringWidth(scale, grindTrickNames[g_Language.Get()][this->kind * 23 + this->trick]);
			drawText(HudDx(-1) + g_textRowPositions[this->row][0] - (1.0f - this->slide) * width, HudDy(-1) + g_textRowPositions[this->row][1], 1.1f,
			         rint(this->alpha * 255.0f) << 24 | 0xFFFFFF, scale, scale, grindTrickNames[g_Language.Get()][this->kind * 23 + this->trick]);
		}
	}
}

// Address: 0x00104790
// CTrickName::`scalar_deleting_destructor', generated with the vtable.

