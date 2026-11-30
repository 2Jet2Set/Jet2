/* JSRF Decompilation: JSRF/CCharacterIcon.cpp
Object 0x000FF8E0-0x000FFB8F: the action CCharacterIcon (vtable 0x001D1C70, 16
slots, 0x70 bytes; the exception handler 0x00189808 serves its constructor).

Evidence for the edges. The previous object (MissionOverlayObjects) ends with
SetKinds at 0x000FF8D8. 0x000FF8E0 is a constructor that stores the vtable
0x001D1C70 with its own exception handler (0x00189808); then the destructor
0x000FF9B0 (stores the vtable again and jumps to the base destructor),
Exec0Default (slot 1, 0x000FF9C0, with the jump table 0x000FFA5C), DrawListDefault
(slot 3, 0x000FFA80, with the movzx table 0x000FFB60 and the jump table
0x000FFB54) and the scalar deleting destructor 0x000FFB70 (slot 0). The next
object, the action with the vtable 0x001D1CB0, starts with its constructor at
0x000FFB90 (handler 0x00189828). Slots 4-15 are the inline copies of the
event passes (0x000AECC0, 0x000B3DE0) and the base bodies (0x00011C90,
0x00011C80).
*/

#include "CCharacterIcon.hpp"
#include "Files.hpp"
#include "../MUSASHI/CMGameGL.hpp"

// Address: 0x000FF8E0
// Status: matching
CCharacterIcon::CCharacterIcon(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int character) :
	CActBase(lpParent, ActID, ActFlag) {
	this->character = character;
	this->sprite = NULL;
	this->icon = NULL;
	this->position.x = g_defaultPosition_MAYBE.x;
	this->position.y = g_defaultPosition_MAYBE.y;
	this->position.z = g_defaultPosition_MAYBE.z;
	this->state = 0;
	this->exitCounter_MAYBE = 0;
	this->frame = 0.0f;
	this->sprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 2);
	this->icon = (Progress *)FileGet(eFILETYPE_CHARICON, this->character, 0, 0);
	this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x14);
	((IconOwner *)this->m_lpParent)->flags |= 0x40000000;
}

// Address: 0x000FF9B0
// Status: matching
CCharacterIcon::~CCharacterIcon() {
}

// Address: 0x000FF9C0
// Status: matching
// Runs the sprite's animation in a loop. State 0 and 1 go to 2, 2 waits until the
// window asks for the icon to go (bit 31 of its flags), 4 clears the bit that shows
// it and 5 deletes the action.
void CCharacterIcon::Exec0Default() {
	IconOwner * owner = (IconOwner *)this->m_lpParent;
	switch (this->state) {
	case 0:
		this->state = 0;
	case 1:
		this->state = 2;
		break;
	case 2:
		if (owner->flags & 0x80000000) {
			this->exitCounter_MAYBE = 0;
			this->state = 4;
		}
		break;
	case 4:
		owner->flags &= ~0x40000000;
		this->state = 5;
		break;
	case 5:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
	this->frame += 1.0f;
	if (this->frame >= (float)this->animation->frames - 1.0f) {
		this->frame = 0.0f;
	}
}

// Address: 0x000FFA80
// Status: matching
// Passes 0, 3, 5 and 8 draw the icon and the sprite; passes 7 sorts it in front.
void CCharacterIcon::DrawListDefault(unsigned phase) {
	switch (phase) {
	case 0:
	case 3:
	case 5:
	case 8: {
		BOOL blend = g_alphaBlendEnabled;
		if (g_alphaBlendEnabled != TRUE) {
			g_alphaBlendEnabled = TRUE;
			g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
		}
		g_pMGameGLInterface->SetDepthBias(-25.0f);
		PushMatrix();
		IdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		if (this->icon != NULL) {
			this->icon->Draw(NULL, 0.0f);
		}
		if (this->sprite != NULL) {
			this->sprite->Draw(this->animation, this->frame);
		}
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		if (g_alphaBlendEnabled != blend) {
			g_alphaBlendEnabled = blend;
			g_pMGameGLInterface->setAlphaBlendEnabled(blend);
		}
		break;
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x000FFB70
// Status: matching
// CCharacterIcon::`scalar_deleting_destructor', generated here with the vtable
// by the destructor 0x000FF9B0.
