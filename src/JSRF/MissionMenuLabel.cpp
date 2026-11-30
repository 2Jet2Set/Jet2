/* JSRF Decompilation: JSRF/MissionMenuLabel.cpp
Object 0x0010F500-0x0010F86D: the action MissionMenuLabel (vtable 0x001D24F0, 16 slots; the
exception handler 0x00189CCB serves its constructor).

Evidence for the edges. The previous object (vtable 0x001D23F0, MissionClock) ends with its
scalar deleting destructor 0x0010F4E0-0x0010F4FD; 0x0010F500 is a constructor that stores the
vtable 0x001D24F0 (at 0x0010F54E, handler 0x00189CCB), followed by the destructor 0x0010F610 (only
the vtable store and the jump to the base destructor), Exec0Default (slot 1, 0x0010F620), DrawListDefault
(slot 3, 0x0010F670) and the scalar deleting destructor 0x0010F850 (slot 0). 0x0010F870 is a
constructor that stores another vtable (0x001D2538, CClearSprites). Slots 6 and 9 are the inline
draw passes of the events and the covered pause (0x000B3DE0), slots 4 and 7 the inline Exec0
passes (0x000AECC0); the others are the base bodies.
*/

#include "MissionMenuLabel.hpp"
#include "Files.hpp"
#include "Language.hpp"

// Address: 0x0010F500
// Status: matching
// Reads the mode of its parent, and from the mission (id 9) the dword that the block of
// FillPauseSummary points at. The block is not made without a mission and then not read.
MissionMenuLabel::MissionMenuLabel(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	MissionMenuView * owner = (MissionMenuView *)this->getParentAction();
	this->message = 0;
	if (g_lpActMan->GetAction(eACTID_MISSION) != NULL) {
		MissionStats out;
		FillPauseSummary(&out);
		if (out.pauseOptions != NULL) {
			this->message = out.pauseOptions->showPauseIntro;
		}
	}
	this->sprite0 = NULL;
	this->sprite1 = NULL;
	this->sprite2 = NULL;
	this->position.x = g_defaultPosition_MAYBE.x;
	this->position.y = g_defaultPosition_MAYBE.y;
	this->position.z = g_defaultPosition_MAYBE.z;
	this->unusedA_MAYBE = 0;
	this->unusedB_MAYBE = 0;
	this->shownMode = owner->mode;
	this->timer = 0.0f;
	this->sprite0 = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 4);
	this->sprite1 = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 7);
	this->sprite2 = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 5);
}

// Address: 0x0010F610
// Status: matching
MissionMenuLabel::~MissionMenuLabel() {
}

// Address: 0x0010F620
// Status: matching
// Counts the timer up and wraps it at half a second; a change of the mode of the parent starts
// it again.
void MissionMenuLabel::Exec0Default() {
	this->timer = this->timer + 0.016666668f;
	if (this->timer >= 0.5f) {
		this->timer = 0.0f;
	}
	MissionMenuView * owner = (MissionMenuView *)this->getParentAction();
	if (owner != NULL && this->shownMode != owner->mode) {
		this->shownMode = owner->mode;
		this->timer = 0.0f;
	}
}

inline void MissionMenuLabel::Exec0Event() {
	Exec0Default();
}

// Address: 0x0010F670
// Status: matching
// Passes 0 and 8 draw the first sprite, the sprite of the mode of the parent (mode 0: the
// third, tinted with the alpha that the timer gives; mode 1: the second) and the text of the
// mode below them; pass 7 sorts the action in front. The text of the modes 9 to 12 of the
// mission block is the third one while the parent is in mode 0.
void MissionMenuLabel::DrawListDefault(unsigned phase) {
	MissionMenuView * owner = (MissionMenuView *)this->getParentAction();
	switch (phase) {
	case 0:
	case 8: {
		int alpha = rint(this->timer * 255.0f);
		g_pMGameGLInterface->SetDepthBias(-25.0f);
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		if (this->sprite0 != NULL) {
			this->sprite0->Draw(NULL, 0.0f);
		}
		if (this->sprite2 != NULL) {
			if (owner->mode == 0) {
				((Progress *)this->sprite2)->SetPartColour(alpha | 0xFFFFFF00);
			}
			this->sprite2->Draw(NULL, 0.0f);
			if (owner->mode == 0) {
				((Progress *)this->sprite2)->SetPartColour(0xFFFFFFFF);
			}
		}
		if (this->sprite1 != NULL) {
			if (owner->mode == 1) {
				((Progress *)this->sprite1)->SetPartColour(alpha | 0xFFFFFF00);
			}
			this->sprite1->Draw(NULL, 0.0f);
			if (owner->mode == 1) {
				((Progress *)this->sprite1)->SetPartColour(0xFFFFFFFF);
			}
		}
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		if (this->message >= 9 && this->message <= 12) {
			if (owner->mode == 0) {
				float width = TextStringWidth(0.8f, g_modeTextsByLanguage[g_Language.Get()][2]);
				drawText(580.0f - width, 410.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, g_modeTextsByLanguage[g_Language.Get()][2]);
			} else {
				float width = TextStringWidth(0.8f, g_modeTextsByLanguage[g_Language.Get()][owner->mode]);
				drawText(580.0f - width, 410.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, g_modeTextsByLanguage[g_Language.Get()][owner->mode]);
			}
		} else {
			float width = TextStringWidth(0.8f, g_modeTextsByLanguage[g_Language.Get()][owner->mode]);
			drawText(580.0f - width, 410.0f, 1.1f, 0xFFFFFFFF, 0.8f, 0.8f, g_modeTextsByLanguage[g_Language.Get()][owner->mode]);
		}
		break;
	}
	case 7:
		this->m_fZ = 1.1f;
		break;
	}
}

// 0x0010F850 is the scalar deleting destructor (slot 0), generated with the destructor.

// Address: 0x0010F850
// Status: matching
// MissionMenuLabel::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x002216FC
char * g_modeTextsJapanese[3] = {
	"\203^\203C\203g\203\213\202\311\202\340\202\307\202\351\201H",
	"\203\212\203g\203\211\203C",
	"\203K\203\214\201[\203W\202\311\202\340\202\307\202\351"
};

// Address: 0x00221708
char * g_modeTextsEnglish[3] = {
	"RETURN TO TITLE?",
	"Retry",
	"RETURN TO GARAGE?"
};

// Address: 0x00221714
char * g_modeTextsFrench[3] = {
	"RETURN TO TITLE?(Fr)",
	"Retry(Fr)",
	"RETURN TO GARAGE?"
};

// Address: 0x00221720
char * g_modeTextsGerman[3] = {
	"RETURN TO TITLE?(Ger)",
	"Retry(Gr)",
	"RETURN TO GARAGE?"
};

// Address: 0x0022172C
char * g_modeTextsSpanish[3] = {
	"RETURN TO TITLE?(Esp)",
	"Retry(Esp)",
	"RETURN TO GARAGE?"
};

extern char * g_modeTextsJapanese[3];
extern char * g_modeTextsEnglish[3];
extern char * g_modeTextsFrench[3];
extern char * g_modeTextsGerman[3];
extern char * g_modeTextsSpanish[3];
// Address: 0x00221738
char * * g_modeTextsByLanguage[5] = {
	(char * *)g_modeTextsJapanese,
	(char * *)g_modeTextsEnglish,
	(char * *)g_modeTextsFrench,
	(char * *)g_modeTextsGerman,
	(char * *)g_modeTextsSpanish
};
