/* JSRF Decompilation: JSRF/PopupSprite.cpp
Object 0x00106390-0x00106B8F: the action CPopupSprite (vtable 0x001D1FD8, 16 slots; the
exception handler 0x001899B8 serves its constructor).

Evidence for the edges. The previous object (vtable 0x001D1F98, CTickGauge) ends with its
scalar deleting destructor 0x00106370-0x0010638D; 0x00106390 is the destructor of the next
class (only a store of the vtable 0x001D1FD8 and a jump to the base destructor), followed by
Exec0Default (slot 1, 0x001063A0, jump table 0x00106564), two small members (0x00106580,
0x00106590), the placement helper 0x001065C0 (jump table 0x0010678C), the constructor
0x001067A0 (which stores the vtable; handler 0x001899B8), the scalar deleting destructor
0x001068C0 (slot 0) and DrawListDefault (slot 3, 0x001068E0, with a jump table at 0x00106B74
and a byte table at 0x00106B80). The functions that follow (0x00106B90 on) are free functions.

The sprite (a 2D model and an animation of the game files, type SPRNORM) is drawn at the screen
position of a point (the camera target of the owner's player, or a position given to the
constructor), moved by a placement that depends on the number of cameras. It grows from ten
times its size to its own (state 2), plays its animation in a loop (3) and shrinks away
again (5). The constants of the object follow the vtable in .rdata (160.0f at 0x001D1D40 is
shared with CPlayerSprite; 0.45f and 0.03f at 0x001D2018 and 0x001D201C).
*/

#include "PopupSprite.hpp"
#include "Files.hpp"

// Address: 0x00106390
// Status: matching
CPopupSprite::~CPopupSprite() {
}

// Address: 0x001063A0
// Status: matching
// Follows the owner's point. State 0 starts, 2 grows (the scale falls from 10 to 1 by steps that
// get bigger: 0.45 plus 0.03 per step), 3 plays the animation in a loop, 5 shrinks again and
// 6 deletes. The sprite stays only while the owner shows its window (IsSpriteOn).
void CPopupSprite::Exec0Default() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	switch (this->state) {
	case 0:
		this->player = owner->PlayerCursor();
		this->frame = 0.0f;
		this->counter = 0;
		this->state = 2;
	case 2:
		this->scale = this->scale - ((float)this->counter * 0.03f + 0.45f);
		this->counter++;
		this->alpha += this->alphaStep;
		if (this->scale <= 1.0f) {
			this->alpha = this->scale = 1.0f;
			this->counter = 0xF;
			this->state = 3;
		}
		break;
	case 3:
		this->frame += this->speed;
		if (this->frame >= (float)this->animation->frames - 1.0f) {
			this->frame = (float)this->animation->frames - this->frame;
		}
		break;
	case 5:
		this->scale += ((float)this->counter * 0.03f + 0.45f);
		this->counter--;
		this->alpha -= this->alphaStep;
		if (this->scale >= 10.0f) {
			this->scale = 10.0f;
			this->alpha = 0.0f;
			this->counter = 0;
			this->state = 6;
		}
		break;
	case 6:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
	if (!(this->flags & 0x80000000)) {
		if (owner->IsSpriteOn(this->m_ActID) == 1) {
			if (this->target != NULL) {
				this->position.x = this->target->x;
				this->position.y = this->target->y;
				this->position.z = this->target->z;
			}
		} else {
			this->state = 6;
		}
	}
}

// Address: 0x00106580
// Status: matching
// Ends the sprite.
void CPopupSprite::EndSprite() {
	this->state = 6;
}

// Address: 0x00106590
// Status: matching
// Picks the pace and the tint: fast plays the animation twice as fast, tinted red.
void CPopupSprite::SetPace(BOOL fast) {
	if (this->state != 6) {
		if (fast) {
			this->speed = 2.0f;
			this->colour = 0xFFFF1800;
		} else {
			this->speed = 1.0f;
			this->colour = 0xFFFFD600;
		}
	}
}

// Address: 0x001065C0
// Status: matching
// Where the sprite goes, from its place on the screen (screen) in the 640x480 frame: the offset to
// the middle of the player's own view with one to four cameras, scaled to the draw space (the same
// as CPlayerSprite::PlaceSprite).
void CPopupSprite::PlaceSprite(float * out) {
	switch (g_lpActMan->GetGlobal((eGLOBAL)12)) {
	default:
		out[0] = this->screen[0] * 0.1f;
		out[1] = this->screen[1] * -0.1f;
		break;
	case 4:
		switch (this->player) {
		case 0:
			out[0] = this->screen[0] * 0.2f;
			out[1] = this->screen[1] * -0.2f;
			break;
		case 1:
			out[0] = (this->screen[0] - 320.0f) * 0.2f;
			out[1] = this->screen[1] * -0.2f;
			break;
		case 2:
			out[0] = this->screen[0] * 0.2f;
			out[1] = (this->screen[1] - 240.0f) * -0.2f;
			break;
		case 3:
			out[0] = (this->screen[0] - 320.0f) * 0.2f;
			out[1] = (this->screen[1] - 240.0f) * -0.2f;
			break;
		}
		break;
	case 3:
		switch (this->player) {
		case 0:
			out[0] = this->screen[0] * 0.2f;
			out[1] = this->screen[1] * -0.2f;
			break;
		case 1:
			out[0] = (this->screen[0] - 320.0f) * 0.2f;
			out[1] = this->screen[1] * -0.2f;
			break;
		case 2:
			out[0] = (this->screen[0] - 160.0f) * 0.2f;
			out[1] = (this->screen[1] - 240.0f) * -0.2f;
			break;
		}
		break;
	case 2:
		switch (this->player) {
		case 0:
			out[0] = this->screen[0] * 0.2f;
			break;
		case 1:
			out[0] = (this->screen[0] - 320.0f) * 0.2f;
			break;
		}
		if (this->screen[1] < 240.0f) {
			out[1] = (this->screen[1] + this->screen[1] - 240.0f) * -0.1f;
		} else {
			out[1] = ((this->screen[1] - 240.0f) + (this->screen[1] - 240.0f) + 240.0f) * -0.1f;
		}
		break;
	}
	out[2] = 0.0f;
}

// Address: 0x001067A0
// Status: matching
// Makes the sprite for the owner ownerId at the position position; with bit 31 of flags clear
// the position is followed (position stays as the target), otherwise it is copied once.
CPopupSprite::CPopupSprite(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId, D3DVECTOR * position, DWORD flags) :
	CActBase(lpParent, ActID, ActFlag) {
	this->flags = flags;
	this->frame = 0.0f;
	this->speed = 1.0f;
	this->ownerId = ownerId;
	if (!(flags & 0x80000000)) {
		this->target = position;
	}
	this->position.x = position->x;
	this->position.y = position->y;
	this->position.z = position->z;
	this->state = 0;
	this->colour = 0xFFFFD600;
	this->alpha = 0.0f;
	this->offset.x = -32.0f;
	this->offset.y = 24.0f;
	this->offset.z = 1220.0f;
	this->scale = 10.0f;
	this->sprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x3A);
	if (this->sprite != NULL) {
		this->sprite->flags &= ~1;
		this->sprite->flags |= 1;
	}
	this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 5);
	this->alphaStep = 1.0f / 15.0f;
	g_pMGameGLInterface->SetMaterialPart(*(int *)(*(BYTE **)(*(BYTE **)((BYTE *)this->sprite + 0xC) + 0xC) + 0x30), 1, 0xFFFFD600);
}

// 0x001068C0 is the scalar deleting destructor (slot 0), generated here.

// Address: 0x001068C0
// Status: matching
// CPopupSprite::`scalar_deleting_destructor', generated with the vtable.
