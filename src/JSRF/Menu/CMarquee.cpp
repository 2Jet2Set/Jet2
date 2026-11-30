/* JSRF Decompilation: JSRF/Menu/CMarquee.cpp
Object 0x000F97D0-0x000F98AD: the action CMarquee (vtable 0x001D07F8, 16
slots), a line of text that scrolls from the right edge of the screen (640) to
the left until it has left it, then starts again.
*/

#include "CMarquee.hpp"

// Address: 0x000F97D0
// Status: matching
// frame_MAYBE is stored last; stored earlier VC7 defers the store of the argument at 0x4C past the vtable.
CMarquee::CMarquee(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, float gap_MAYBE, float y, float speed, char * text)
	: CActBase(lpParent, ActID, ActFlag) {
	this->gap_MAYBE = gap_MAYBE;
	this->y = y;
	this->link_MAYBE = NULL;
	this->state = 0;
	this->speed = speed;
	this->text = text;
	this->frame_MAYBE = 0;
}

// Address: 0x000F9820
// Status: matching
CMarquee::~CMarquee() {
}

// Address: 0x000F9830
// Status: matching
void CMarquee::Exec0Default() {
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

// Inline: the body of 0x00115F40 (slot 3)
inline void CMarquee::DrawListDefault(unsigned phase) {
	switch (phase) {
	case 0:
	case 3:
	case 5:
	case 8:
		drawText(this->x, this->y2, 1.1f, 0xFFFFFFFF, 1.0f, 1.0f, this->text);
	}
}

// Address: 0x000F9890
// Status: matching
// CMarquee::`scalar_deleting_destructor', generated with the vtable.
