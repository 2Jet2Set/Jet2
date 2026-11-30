/* JSRF Decompilation: JSRF/TrickName.cpp
Object 0x00104490-0x001047AD: the action CTrickName (vtable 0x001D1ED8, 16 slots; no
exception handler).

Evidence for the edges. The previous object (vtable 0x001D1E98, CNumberPair) ends with
its scalar deleting destructor 0x00104470-0x0010448D; 0x00104490 is a constructor that
stores the vtable 0x001D1ED8, followed by the destructor 0x001044F0 (only a store of the
vtable and a jump to the base destructor), Exec0Default (slot 1, 0x00104500, jump table
0x001045B0), DrawListDefault (slot 3, 0x001045D0) and the scalar deleting destructor
0x00104790 (slot 0, called from the vtable only). 0x001047B0 is a constructor that stores
another vtable (0x001D1F18, handler 0x00189958).
*/

#include "TrickName.hpp"
#include "Language.hpp"

// Address: 0x00104490
// Status: matching
// Takes the trick (and its kind) that the parent window has scored.
CTrickName::CTrickName(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int row) :
	CActBase(lpParent, ActID, ActFlag) {
	this->row = row;
	this->trick = 0;
	this->state = 0;
	this->counter = 0;
	this->slide = 0.0f;
	this->spare1_MAYBE = 0;
	this->alpha = 1.0f;
	this->trick = *(int *)((BYTE *)this->m_lpParent + 0x16DC);
	this->kind = *(int *)((BYTE *)this->m_lpParent + 0x16E0);
}

// Address: 0x001044F0
// Status: matching
// Not declared in the original: the implicit destructor (the vtable store and the base destructor).
CTrickName::~CTrickName() {
}

// Address: 0x00104500
// Status: matching
// The states: 0 starts (falls into 2), 2 slides in (0.1 per frame), 3 waits 0x78 frames,
// 5 fades out (1/30 per frame), 6 deletes.
void CTrickName::Exec0Default() {
	if (this->m_lpParent != NULL) {
		switch (this->state) {
		case 0:
			this->counter = 0;
			this->alpha = 1.0f;
			this->slide = 0.0f;
			this->state = 2;
		case 2:
			this->slide += 0.1f;
			if (this->slide >= 1.0f) {
				this->slide = 1.0f;
				this->state = 3;
				return;
			}
			break;
		case 3:
			this->counter++;
			if (this->counter > 0x78) {
				this->state = 5;
				return;
			}
			break;
		case 5:
			this->alpha -= 0.033333335f;
			if (this->alpha < 0.0f) {
				this->alpha = 0.0f;
				this->state = 6;
				return;
			}
			break;
		case 6:
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			break;
		}
	}
}

// Address: 0x001045D0
// Status: matching
// Draws the name of the trick (the parent must show it: bit 0x10000000 of its word at
// 0x16AC) in every pass, sliding in by the width of the text. The Japanese font is smaller.
void CTrickName::DrawListDefault(unsigned phase) {
	if (this->m_lpParent != NULL && (*(UINT *)((BYTE *)this->m_lpParent + 0x16AC) & 0x10000000) && this->alpha != 0.0f) {
		float scale = 1.0f;
		if (g_Language.Get() == eLANGUAGE_JA) {
			scale = 0.8f;
		}
		if (this->kind == 3) {
			float width = TextStringWidth(scale, invertTrickNames[g_Language.Get()][this->trick]);
			drawText(g_textRowPositions_MAYBE[this->row][0] - (1.0f - this->slide) * width, g_textRowPositions_MAYBE[this->row][1], 1.1f,
			         rint(this->alpha * 255.0f) << 24 | 0xFFFFFF, scale, scale, invertTrickNames[g_Language.Get()][this->trick]);
		} else if (this->kind < 0) {
			float width = TextStringWidth(scale, airTrickNames[g_Language.Get()][this->trick]);
			drawText(g_textRowPositions_MAYBE[this->row][0] - (1.0f - this->slide) * width, g_textRowPositions_MAYBE[this->row][1], 1.1f,
			         rint(this->alpha * 255.0f) << 24 | 0xFFFFFF, scale, scale, airTrickNames[g_Language.Get()][this->trick]);
		} else {
			float width = TextStringWidth(scale, grindTrickNames[g_Language.Get()][this->kind * 23 + this->trick]);
			drawText(g_textRowPositions_MAYBE[this->row][0] - (1.0f - this->slide) * width, g_textRowPositions_MAYBE[this->row][1], 1.1f,
			         rint(this->alpha * 255.0f) << 24 | 0xFFFFFF, scale, scale, grindTrickNames[g_Language.Get()][this->kind * 23 + this->trick]);
		}
	}
}

// 0x00104790 is the scalar deleting destructor (slot 0), generated with the destructor.

// Address: 0x00104790
// Status: matching
// CTrickName::`scalar_deleting_destructor', generated with the vtable.

extern char * g_airTrickNamesJapanese[76];

extern char * g_airTrickNamesEnglish[76];

extern char * g_airTrickNamesFrench[76];

extern char * g_airTrickNamesGerman[76];

extern char * g_airTrickNamesSpanish[24];

extern char * g_grindTrickNamesJapanese[70];

extern char * g_grindTrickNamesEnglish[70];

extern char * g_grindTrickNamesFrench[70];

extern char * g_grindTrickNamesGerman[70];

extern char * g_grindTrickNamesSpanish[69];

extern char ** grindTrickNames[5];

extern char * g_invertTrickNamesJapanese[3];

extern char * g_invertTrickNamesEnglish[3];

extern char * g_invertTrickNamesFrench[3];

extern char * g_invertTrickNamesGerman[3];

extern char * g_invertTrickNamesSpanish[3];

extern char ** invertTrickNames[5];


extern float g_textRowPositions_MAYBE[15][2];
