/* JSRF Decompilation: JSRF/Hud/CPlayerSprite.cpp
Object 0x001005F0-0x00100F26: the action CPlayerSprite (vtable 0x001D1D00, 16
slots; the exception handler 0x00189848 serves its constructor and its
destructor).


The sprite (a 2D model and an animation of the game files, type SPRNORM) is
drawn at the screen position of the camera target of the owner's player
(projected by CMGameGL slot 0x90), moved by a placement that depends on the
number of cameras (PlaceSprite: whole screen, two halves, or quarters). Kind 0
and 1 show one animation, kind 2 three (a start, a loop and an end) and tells
the sound unit (SetMenuFlag) when it runs.
*/

#include "CPlayerSprite.hpp"
#include "../Event/PlayerCamera.hpp"
#include "../Player/CPlayer.hpp"
#include "../Files/Files.hpp"

// The state functions of the three kinds
// Address: 0x0021FF88
static PlayerSpriteState g_playerSpriteStates[3] = {
	&CPlayerSprite::State0,
	&CPlayerSprite::State1,
	&CPlayerSprite::State2,
};

// Address: 0x001005F0
// Status: matching
// Makes the sprite of the kind kind for the owner ownerId.
CPlayerSprite::CPlayerSprite(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId, int kind) :
	CActBase(lpParent, ActID, ActFlag) {
	this->ownerId = ownerId;
	this->kind = kind;
	this->sprite = NULL;
	this->animation = NULL;
	this->frame = 0.0f;
	this->lastPick_MAYBE = -1;
	this->shown = 0;
	this->state = 0;
	this->spare2_MAYBE = 0;
	this->spare3_MAYBE = 0;
	this->spare4_MAYBE = 0;
	this->offset.x = -32.0f;
	this->offset.y = 24.0f;
	this->offset.z = 1220.0f;
	this->spare1_MAYBE = 0;
	switch (this->kind) {
	case 2:
		this->sprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xFE);
		this->animation2 = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x2D);
		this->animation3 = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x2E);
		this->animation = this->animation2;
		break;
	case 1:
		this->sprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x7B);
		this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x13);
		break;
	case 0:
		this->sprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x39);
		this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0);
		break;
	}
}

// Address: 0x00100D60
// Status: matching
// CPlayerSprite::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00100D80
// Status: matching
// Quality: stand-in (the parent's point read at the raw offset 0xCF8)
// Passes 0, 3, 5 and 8 draw the sprite at the projected camera target when the
// target is in front of the camera and the owner's camera is not in mode 0xE;
// passes 2 and 7 sort the action in front.
void CPlayerSprite::DrawListDefault(unsigned phase) {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(owner->cameraId);
	if ((camera == NULL || camera->mode != 0xE) && (this->kind != 0 || (UINT)owner->GetPlayerWord(5) > 0)) {
		switch (phase) {
		case 0:
		case 3:
		case 5:
		case 8:
			if (this->shown != 0 && this->sprite != NULL) {
				CActBase * parent = camera->m_lpParent;
				BOOL front = FALSE;
				if (parent != NULL) {
					float position[3];
					PushIdentityMatrix();
					g_pMGameGLInterface->SetProjection(camera->finalFov, 1.0f, 4000.0f);
					LookAt(camera->cameraPosition, camera->cameraTarget, camera->cameraRoll);
					TransformVertex(position, (float *)((BYTE *)parent + 0xCF8));
					if (position[2] > 1.0f) {
						front = TRUE;
					}
					g_pMGameGLInterface->projectHomogeneous(this->screen, (D3DVECTOR *)position);
					g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
					PopMatrix();
					if (front) {
						g_pMGameGLInterface->SetDepthBias(-25.0f);
						PushIdentityMatrix();
						SetTranslateTransformedCoord(&this->offset.x);
						this->PlaceSprite(position);
						position[2] = 0.0f;
						SetTranslateTransformedCoord(position);
						this->sprite->Draw(this->animation, this->frame);
						PopMatrix();
						g_pMGameGLInterface->SetDepthBias(0.0f);
					}
				}
			}
			break;
		case 2:
		case 7:
			this->m_fZ = 0.9f;
			break;
		}
	}
}

// Address: 0x00100710
// Status: matching
CPlayerSprite::~CPlayerSprite() {
	if (this->kind == 2) {
		SetMenuFlag(1, FALSE);
	}
}

// Address: 0x00100770
// Status: matching
void CPlayerSprite::Exec0Default() {
	(this->*g_playerSpriteStates[this->kind])();
}

// Address: 0x00100780
// Status: matching
// Where the sprite goes, from the camera target on the screen (screen) in the
// 640x480 frame: the offset to the middle of the player's own view with one to
// four cameras, scaled to the draw space.
// out[2] is cleared once after the switch; VC7 copies that store into every
// return path. Writing it in each path (or gotos to shared tails) makes VC7
// keep the zero in edx and store and compare through it.
void CPlayerSprite::PlaceSprite(float * out) {
	switch (g_lpActMan->GetGlobal((eGLOBAL)12)) {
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
	default:
		out[0] = this->screen[0] * 0.1f;
		out[1] = this->screen[1] * -0.1f;
		break;
	}
	out[2] = 0.0f;
}

// Address: 0x001008E0
// Status: matching
// Quality: stand-in (the wait of state 1 written out again in state 0)
// State 0 has the wait of state 1 written out behind its own stores: the
// copy merges with state 5's end from the store of the state on, and its
// load of the target's id takes a scratch register ahead of state 2, which
// turns the registers there. The id is read where it is passed.
// Kind 0: the sprite waits (state 1) until the owner's flag word at 0x16B0 goes
// negative, plays its animation (2), stays on the last frame (3) and runs
// backwards (5) when the flag is clear again. The parent of the owner's target
// picks the animation by the value at 0xFC0 (5 counts as 2).
void CPlayerSprite::State0() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	switch (this->state) {
	case 0:
		this->player = owner->PlayerCursor();
		this->frame = 0.0f;
		this->state = 1;
		if (owner->playerSpriteFlags & 0x80000000) {
			CActBase * parent = g_lpActMan->GetAction(owner->cameraId)->m_lpParent;
			if (parent != NULL) {
				int pick = ((CPlayer *)parent)->lockOnTagValue_MAYBE;
				if (pick == 5) {
					pick = 2;
				}
				this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, pick);
			}
			this->shown = 1;
			this->state = 2;
		}
		break;
	case 2: {
		this->frame += 1.0f;
		float last = (float)this->animation->frames - 1.0f;
		if (this->frame > last) {
			this->frame = last;
			this->state = 3;
		}
		if (!(owner->playerSpriteFlags & 0x80000000)) {
			this->state = 5;
		}
		CActBase * parent = g_lpActMan->GetAction(owner->cameraId)->m_lpParent;
		if (parent != NULL) {
			int pick = ((CPlayer *)parent)->lockOnTagValue_MAYBE;
			if (pick == 5) {
				pick = 2;
			}
			this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, pick);
		}
		return;
	}
	case 3: {
		CActBase * parent = g_lpActMan->GetAction(owner->cameraId)->m_lpParent;
		if (parent != NULL) {
			int pick = ((CPlayer *)parent)->lockOnTagValue_MAYBE;
			if (pick == 5) {
				pick = 2;
			}
			this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, pick);
		}
		if (!(owner->playerSpriteFlags & 0x80000000)) {
			this->state = 5;
		}
		return;
	}
	case 5:
		this->frame -= 2.0f;
		if (this->frame <= 0.0f) {
			this->frame = 0.0f;
			this->shown = 0;
			this->state = 1;
		}
	case 1:
		if (owner->playerSpriteFlags & 0x80000000) {
			CActBase * parent = g_lpActMan->GetAction(owner->cameraId)->m_lpParent;
			if (parent != NULL) {
				int pick = ((CPlayer *)parent)->lockOnTagValue_MAYBE;
				if (pick == 5) {
					pick = 2;
				}
				this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, pick);
			}
			this->shown = 1;
			this->state = 2;
		}
		break;
	}
}

// Address: 0x00100AB0
// Status: matching
// Quality: stand-in (a goto from state 0 to a label inside state 1)
// Kind 1: the same machine, driven by bit 0x40000000 of the owner's word.
void CPlayerSprite::State1() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	switch (this->state) {
	case 0:
		this->player = owner->PlayerCursor();
		this->frame = 0.0f;
		this->state = 1;
		goto idle;
	case 2: {
		this->frame += 1.0f;
		float last = (float)this->animation->frames - 1.0f;
		if (this->frame > last) {
			this->frame = last;
			this->state = 3;
		}
		if (!(owner->playerSpriteFlags & 0x40000000)) {
			this->state = 5;
		}
		break;
	}
	case 3:
		if (!(owner->playerSpriteFlags & 0x40000000)) {
			this->state = 5;
		}
		break;
	case 5:
		this->frame -= 2.0f;
		if (this->frame <= 0.0f) {
			this->frame = 0.0f;
			this->shown = 0;
			this->state = 1;
		}
	case 1:
	idle:
		if (owner->playerSpriteFlags & 0x40000000) {
			this->shown = 1;
			this->state = 2;
		}
		break;
	}
}

// Address: 0x00100BB0
// Status: matching
// Kind 2: start (state 2) and loop (3) animations, then the end (5), driven by
// bit 0x20000000 of the owner's word; the sound unit is told while it runs.
// The idle test is written out in states 1 and 5 and VC7 merges the tails; a goto
// from state 1 into the copy in state 5 gives the same blocks with the owner in ebx.
void CPlayerSprite::State2() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	switch (this->state) {
	case 0:
		this->player = owner->PlayerCursor();
		this->animation = this->animation2;
		this->frame = 0.0f;
		this->state = 1;
	case 1:
		SetMenuFlag(1, FALSE);
		if (owner->playerSpriteFlags & 0x20000000) {
			this->shown = 1;
			this->state = 2;
		}
		break;
	case 2: {
		SetMenuFlag(1, TRUE);
		this->frame += 1.0f;
		float last = (float)this->animation->frames - 1.0f;
		if (this->frame > last) {
			this->frame = 0.0f;
			this->animation = this->animation3;
			this->state = 3;
		}
		if (!(owner->playerSpriteFlags & 0x20000000)) {
			this->state = 5;
		}
		return;
	}
	case 3: {
		SetMenuFlag(1, TRUE);
		this->frame += 1.0f;
		float last = (float)this->animation->frames - 1.0f;
		if (this->frame > last) {
			this->frame = 0.0f;
		}
		if (!(owner->playerSpriteFlags & 0x20000000)) {
			this->animation = this->animation2;
			this->frame = (float)this->animation->frames - 1.0f;
			this->state = 5;
		}
		return;
	}
	case 5:
		SetMenuFlag(1, FALSE);
		this->frame -= 2.0f;
		if (this->frame <= 0.0f) {
			this->frame = 0.0f;
			this->shown = 0;
			this->state = 1;
		}
		if (owner->playerSpriteFlags & 0x20000000) {
			this->shown = 1;
			this->state = 2;
		}
		break;
	}
}

// 0x00100D60 is the scalar deleting destructor (slot 0), generated here.


