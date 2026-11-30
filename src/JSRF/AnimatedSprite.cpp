/* JSRF Decompilation: JSRF/AnimatedSprite.cpp
Object 0x000F7280-0x000F74DD: the sprite action CAnimatedSprite (vtable
0x001CF2F8, 16 slots; the exception handler 0x00189468 serves its constructor
and its destructor).

Evidence for the edges. The previous object, HoverMember_MAYBE, ends with the
inline slot 52 of CHoverMember_MAYBE (0x000F7230, its last byte 0x000F727B; all its
tail is COMDAT code). 0x000F7280 is a constructor that stores the vtable
0x001CF2F8, followed by the destructor 0x000F7320 (it stores the vtable
again and jumps to the base destructor), Exec0Default (slot 1, 0x000F7390),
DrawListDefault (slot 3, 0x000F73D0) and the scalar deleting destructor (slot
0, 0x000F74C0). The next function, 0x000F74E0, is the destructor of the
vtable 0x001CF338 (ScreenBars). The vtable is 0x001CF2F8-0x001CF337; its
other slots point at the CActBase bodies (0x00011C90, 0x00011C80), so the class
overrides only slots 0, 1 and 3. No data of its own.
*/

#include "AnimatedSprite.hpp"
#include "Opening.hpp" // LanguageGetter
#include "CMissionOverlay.hpp"

// The object at 0x001EB938
#include "CCarriedBall.hpp"
#include "Files.hpp"
#include "LightStack.hpp"

// Address: 0x000F7280
// Status: matching
CAnimatedSprite::CAnimatedSprite(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	this->sprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x103);
	if (this->sprite != NULL) {
		this->sprite->flags &= ~1;
		this->sprite->flags |= 1;
	}
	this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x30);
	*(DWORD *)&this->frame = 0;
}

// Address: 0x000F7320
// Status: matching
// Lets go of the action 0x1163, which holds this one.
CAnimatedSprite::~CAnimatedSprite() {
	CMissionOverlay * holder = (CMissionOverlay *)g_lpActMan->GetAction((eACTID)0x1163);
	holder->children[3] = eACTID_ACTSEQUENCE;
}

// Address: 0x000F7390
// Status: matching
// Steps the frame and wraps it after the last frame of the animation.
void CAnimatedSprite::Exec0Default() {
	if (this->animation != NULL) {
		this->frame += 1.0f;
		if (this->frame >= (float)this->animation->frames - 1.0f) {
			*(DWORD *)&this->frame = 0;
		}
	}
}

// Address: 0x000F73D0
// Status: matching
// Draws the sprite at the point that g_CarriedBall gives (pass 0 only), lit
// from the front.
void CAnimatedSprite::DrawListDefault(unsigned phase) {
	if (((LanguageGetter *)&g_CarriedBall)->GetFirstDWORDMember() != 0 && phase == 0) {
		if (g_CarriedBall.GetPosition(&this->position) && this->sprite != NULL) {
			LightSettings light = *g_lightStack.ptrIntoArray1;
			light.lightDirection1.x = 0.0f;
			light.lightDirection1.y = 0.0f;
			light.lightDirection1.z = 1.0f;
			light.fogEnable = FALSE;
			light.lightColour = 0xFFFFFF;
			light.ambient = 0;
			g_lightStack.PushPart();
			g_lightStack.SetPart(&light);
			g_lightStack.ApplyPartLights(FALSE);
			PushMatrix();
			SetTranslateTransformedCoord(&this->position.x);
			IdentityRotate();
			this->sprite->Draw(this->animation, this->frame);
			PopMatrix();
			g_lightStack.PopPart();
		}
	}
}

// 0x000F74C0 is the scalar deleting destructor (slot 0), generated here.

// Address: 0x000F74C0
// Status: matching
// CAnimatedSprite::`scalar_deleting_destructor', generated with the vtable.
