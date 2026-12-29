/* A sprite at the screen position of a world point. It shrinks in from ten times its size, plays its animation, and
grows out again. */

#include "CTargetMarker.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x00106390
CTargetMarker::~CTargetMarker() {
}

// Address: 0x001063A0
// States: 0 start, 2 scale from 10 down to 1 in growing steps, 3 loop the animation, 5 scale back up, 6 delete. Stays
// only while the owner shows its window (IsSpriteOn).
void CTargetMarker::Exec0Default() {
	TICK_EVERY(this);
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	switch (this->state) {
	case 0:
		// start on a frame, since counter counts frames
		if (!g_frame) {
			break;
		}
		this->player = owner->GetViewportIndex();
		this->frame = 0.0f;
		this->counter = 0;
		this->state = 2;
	case 2:
		// counter counts frames, each tick moves its share of the step
		if (g_frame) {
			this->counter++;
		}
		this->scale = this->scale - ((float)(this->counter - 1) * 0.03f + 0.45f) * g_step;
		this->alpha += this->alphaStep * g_step;
		if (this->scale <= 1.0f) {
			this->alpha = this->scale = 1.0f;
			this->counter = 0xF;
			this->state = 3;
		}
		break;
	case 3:
		this->frame += this->speed * g_step;
		if (this->frame >= (float)this->animation->frames - 1.0f) {
			this->frame = (float)this->animation->frames - this->frame;
		}
		break;
	case 5:
		if (g_frame) {
			this->counter--;
		}
		this->scale += ((float)(this->counter + 1) * 0.03f + 0.45f) * g_step;
		this->alpha -= this->alphaStep * g_step;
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
		// check IsSpriteOn once a frame, follow the point every tick
		if (!g_frame || owner->IsSpriteOn(this->m_ActID) == 1) {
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
void CTargetMarker::EndSprite() {
	this->state = 6;
}

// Address: 0x00106590
// fast doubles the animation speed and tints the sprite red
void CTargetMarker::SetPace(BOOL fast) {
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
// Converts screen (640x480) to the draw space of the player's own view, for one to four cameras. Same as
// CPlayerBubble::PlaceSprite.
void CTargetMarker::PlaceSprite(float * out) {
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
// Follows *position unless bit 31 of flags is set, then it's copied once
CTargetMarker::CTargetMarker(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId, D3DVECTOR * position, DWORD flags) :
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
	this->sprite = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x3A);
	if (this->sprite != NULL) {
		this->sprite->flags &= ~1;
		this->sprite->flags |= 1;
	}
	this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 5);
	this->alphaStep = 1.0f / 15.0f;
	g_pMGameGLInterface->SetMaterialPart(this->sprite->wholeMesh->parts[1].texture, 1, 0xFFFFD600);
}
