/* JSRF Decompilation: JSRF/Hud/ScrollingText.cpp
The object after CharacterPortraits: the order the compiler emits CharacterPortraits in ends there.
*/

#include "../Menu/CharacterPortraits.hpp"

extern ePLAYERCHARID someCharIdArray[24];
extern char ** charNames[5];

// Address: 0x00115DD0
// Status: matching
// +0x70 is stored last: the order of the stores is needed for code generation.
CScrollingText::CScrollingText(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, float gap_MAYBE, float y, float speed, char * text)
	: CActBase(lpParent, ActID, ActFlag) {
	this->gap_MAYBE = gap_MAYBE;
	this->y = y;
	this->link_MAYBE = NULL;
	this->state = 0;
	this->speed = speed;
	this->text = text;
	this->timer_MAYBE = 0;
}

// Address: 0x00115E20
// Status: matching
CScrollingText::~CScrollingText() {
}

// Address: 0x00115E30
// Status: matching
// Removes the line when the mission menu is gone or closing, else scrolls it from
// the right edge to the left like CMarquee.
void CScrollingText::Exec0CoveredPause() {
	CPauseScreen * menu = (CPauseScreen *)g_lpActMan->GetAction(eACTID_PAUSESCREEN);
	if (menu == NULL) {
		if (this != NULL) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	} else if (menu->flags & 0x40000000) {
		if (this != NULL) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	} else {
		switch (this->state) {
		case 0:
			this->x = 640.0f;
			this->y2 = this->y;
			this->width = TextStringWidth(1.0f, this->text);
			this->state = 1;
		case 1:
			this->x = this->x - this->speed;
			if (this->x < -this->width) {
				this->x = 640.0f;
			}
			break;
		}
	}
}

// Address: 0x00115EE0
// Status: matching
void CScrollingText::Exec0Default() {
	CPauseScreen * menu = (CPauseScreen *)g_lpActMan->GetAction(eACTID_PAUSESCREEN);
	if (menu == NULL) {
		if (this != NULL) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	} else if (menu->flags & 0x40000000) {
		if (this != NULL) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	}
}

// Address: 0x00115F40
// Status: matching
void CScrollingText::DrawListCoveredPause(unsigned pass) {
	switch (pass) {
	case 0:
	case 3:
	case 5:
	case 8:
		drawText(this->x, this->y2, 1.1f, 0xFFFFFFFF, 1.0f, 1.0f, this->text);
	}
}

// Address: 0x00115FA0
// Status: matching
// CScrollingText::`scalar_deleting_destructor', generated with the vtable.
