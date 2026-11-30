/* JSRF Decompilation: JSRF/CClearSprites.cpp
Object 0x0010F870-0x0010FD2D: the action CClearSprites (vtable 0x001D2538, 16 slots; the
exception handler 0x00189CE8 serves its constructor).

Evidence for the edges. The previous object (vtable 0x001D24F0, MissionMenuLabel) ends with its scalar
deleting destructor 0x0010F850; 0x0010F870 is a constructor that stores the vtable 0x001D2538 (at
0x0010F8AD, handler 0x00189CE8), followed by the destructor 0x0010F950, Exec0Default (slot 1,
0x0010F960, jump table 0x0010FA48), DrawListDefault (slot 3, 0x0010FA60), two small methods
(0x0010FCE0, 0x0010FD00) and the scalar deleting destructor 0x0010FD10 (slot 0). 0x0010FD30 is a
constructor that stores another vtable (0x001D2580, CResultCounters). Slot 6 is the inline draw pass
of the events (0x000B3DE0), slot 4 the inline Exec0 pass (0x000AECC0); the others are the base bodies.
*/

#include "CClearSprites.hpp"
#include "Files.hpp"
#include "LightStack.hpp"

// Address: 0x0010F870
// Status: matching
// Makes the six sprites and sets their flag 1. hold == 0 holds the sprite `sprite` at once
// (state 3), otherwise the sprites step through first.
CClearSprites::CClearSprites(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT sprite, UINT hold) :
	CActBase(lpParent, ActID, ActFlag) {
	this->count = sprite;
	this->hold = hold;
	this->position.x = g_defaultPosition_MAYBE.x;
	this->position.y = g_defaultPosition_MAYBE.y;
	this->position.z = g_defaultPosition_MAYBE.z;
	this->state = 0;
	this->index = 0;
	this->fade = 0.0f;
	this->counter = 0;
	if (hold == 0) {
		this->index = sprite;
		this->state = 3;
	}
	for (int i = 0; i < 6; i++) {
		this->sprites[i] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, i + 0xF4);
		if (this->sprites[i] != NULL) {
			this->sprites[i]->flags &= ~1;
			this->sprites[i]->flags |= 1;
		}
	}
}

// Address: 0x0010F950
// Status: matching
CClearSprites::~CClearSprites() {
}

// Address: 0x0010F960
// Status: matching
// Steps the shown sprite every ten frames (1: through the six sprites four times; 2: up to the
// sprite of count), 3 fades it in at 1/30 per frame, 4 holds it, 5 deletes the action.
void CClearSprites::Exec0Default() {
	switch (this->state) {
	case 0:
		this->loops = 0;
		this->counter = 0;
		this->state = 1;
	case 1:
		this->counter++;
		if (this->counter >= 10) {
			this->counter = 0;
			this->index++;
			if (this->index >= 6) {
				this->index = 0;
				this->loops++;
				if (this->loops >= 4) {
					this->state = this->count != 0 ? 2 : 3;
					return;
				}
			}
		}
		break;
	case 2:
		this->counter++;
		if (this->counter >= 10) {
			this->counter = 0;
			this->index++;
			if (this->index == this->count) {
				this->state = 3;
				return;
			}
		}
		break;
	case 3:
		this->fade = this->fade + 0.033333335f;
		if (this->fade >= 1.0f) {
			this->fade = 1.0f;
			this->state = 4;
			return;
		}
		break;
	case 5:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x0010FA60
// Status: matching
// Passes 0 and 8 draw the six sprites flat-lit, the one that shows last: while it fades in (state
// 3) a second copy is drawn behind it, tinted with the alpha of the fade and scaled down from 3
// to 1, then the sprite itself in a dark cyan (0xFF00DCDC, back to 0xFF007F66). Pass 7 sorts the
// action in front.
void CClearSprites::DrawListDefault(unsigned phase) {
	LightSettings light;
	switch (phase) {
	case 0:
	case 8:
		g_pMGameGLInterface->SetDepthBias(-25.0f);
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		TranslateY(-3.0f);
		light = *g_lightStack.ptrIntoArray1;
		light.lightDirection1.x = 0.0f;
		light.lightDirection1.y = 0.0f;
		light.lightDirection1.z = 1.0f;
		light.fogEnable = FALSE;
		light.lightColour = 0xFFFFFF;
		light.ambient = 0;
		g_lightStack.PushPart();
		g_lightStack.SetPart(&light);
		g_lightStack.ApplyPartLights(FALSE);
		for (int i = 0; i < 6; i++) {
			if (i != this->index && this->sprites[i] != NULL) {
				this->sprites[i]->Draw(NULL, 0.0f);
			}
		}
		if (this->sprites[this->index] != NULL) {
			PushMatrix();
			if (0.0f < this->fade && this->fade < 1.0f) {
				float scale = 3.0f - (this->fade + this->fade);
				PushMatrix();
				TranslateZ(-0.5f);
				if (this->fade < 1.0f) {
					((Progress *)this->sprites[this->index])->SetPartColour(rint(this->fade * 127.5f) << 24 | 0xDCDC);
				}
				if (scale > 1.0f) {
					SetTranslateTransformedCoord(this->sprites[this->index]->meshes->nodeMatrix.m);
					SetTranslateTransformedCoord(&this->sprites[this->index]->meshes->sphere.x);
					Scale(scale, scale, 1.0f);
					TranslateTransformed(&this->sprites[this->index]->meshes->sphere.x);
					TranslateTransformed(this->sprites[this->index]->meshes->nodeMatrix.m);
				}
				this->sprites[this->index]->Draw(NULL, 0.0f);
				PopMatrix();
			}
			TranslateZ(-1.0f);
			((Progress *)this->sprites[this->index])->SetPartColour(0xFF00DCDC);
			this->sprites[this->index]->Draw(NULL, 0.0f);
			((Progress *)this->sprites[this->index])->SetPartColour(0xFF007F66);
			PopMatrix();
		}
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		break;
	case 7:
		this->m_fZ = 1.1f;
		break;
	}
}

// Address: 0x0010FCE0
// Status: matching
// Jumps to the fading of the sprite of count.
void CClearSprites::StartSpriteFade() {
	if (this->state < 3) {
		this->counter = 0;
		this->index = this->count;
		this->state = 3;
	}
}

// Address: 0x0010FD00
// Status: matching
// 1 once the sprite is held.
int CClearSprites::IsSpriteHeld() {
	return this->state == 4;
}

// 0x0010FD10 is the scalar deleting destructor (slot 0), generated with the destructor.

// Address: 0x0010FD10
// Status: matching
// CClearSprites::`scalar_deleting_destructor', generated with the vtable.
