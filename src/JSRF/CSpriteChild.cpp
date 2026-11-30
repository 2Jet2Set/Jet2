/* JSRF Decompilation: JSRF/CSpriteChild.cpp
Object 0x000F7AF0-0x000F80BD: the function that makes the screen bars
(CScreenBars, ScreenBars), two small helpers (a sound of the sound
manager 8 and the number of a stage from its id) and the sprite class
CSpriteChild (vtable 0x001D0770, 16 slots): a second compiled copy of the
sprite object CSprite of CharacterGridMenu / CCharacterGridTypes (same fields, same
constructor), whose Exec0Default has no versus menu test.

Evidence for the edges. The previous object, ScreenBars, ends with its
scalar deleting destructor 0x000F7AD0 (a COMDAT: the code of an object is
followed by its generated COMDATs), so the regular function 0x000F7AF0 starts
a new object. It makes the action 0x1164 with `new` and the out-of-line
constructor 0x000F7990 (exception handler 0x001894AB). Then come the sound
helper (0x000F7BC0), the stage mapper (0x000F7BE0, jump table 0x000F7C34), the
constructor of CSpriteChild (0x000F7C50, exception handler 0x001894C8; the
vtable 0x001D0770-0x001D07AF is far from the vtables of the previous objects,
at the end of the .rdata of the game files), its destructor (0x000F7E80, which
stores the vtable and jumps to the base destructor), Exec0Default (slot 1,
0x000F7E90), DrawListDefault (slot 3, 0x000F7F00, jump table 0x000F807C and
byte index 0x000F8088) and the scalar deleting destructor (slot 0,
0x000F80A0, a COMDAT), which ends at 0x000F80BD. 0x000F80C0 is the destructor
of the message box CTextBox (CTextBox, CTextBox). Slots 4 to 15
are the inline copies of the event passes (0x000AECC0, 0x000B3DE0) and the
base bodies (0x00011C90, 0x00011C80).
*/

#include "CSpriteChild.hpp"
#include "Files.hpp"
#include "LightStack.hpp"
#include "TrtSoundXbox.hpp"

#define BARS() ((CScreenBars *)g_lpActMan->GetAction((eACTID)0x1164))

// The graphics interface's vtable is read again at every call.

// Address: 0x000F7AF0
// Status: matching
// Makes the bars if there are none, and opens them to the place 1 in frames
// frames. The original looks the action up again for each store.
void __cdecl OpenBars(float frames) {
	if (BARS() == NULL) {
		new CScreenBars((CActBase *)g_lpActMan->GetAction((eACTID)0x1163), (eACTID)0x1164, (eACTFLAG)0x100, 0, 1.5f, 0);
	}
	CScreenBars * bars = BARS();
	if (bars != NULL) {
		bars->target = 1;
	}
	bars = BARS();
	if (bars != NULL) {
		bars->moveFrames = frames;
	}
}

// Address: 0x000F7BC0
// Status: matching
void __cdecl PlaySystemSound(UINT soundId) {
	playSound(eSFXFILE_SYS, soundId, NULL);
}

// Address: 0x000F7BE0
// Status: matching
// The first stage index of each file plus the index in the file. VC7 copies the sum into each case.
DWORD __cdecl StageIndex(DWORD dwStageId) {
	DWORD index = dwStageId & 0xFFFF;
	DWORD base;
	switch (dwStageId >> 16) {
	case 1:
		base = 0;
		break;
	case 2:
		base = 4;
		break;
	case 3:
		base = 9;
		break;
	case 4:
		if (index < 3) {
			base = 0xE;
			break;
		}
		return 0x10;
	case 5:
		base = 0x11;
		break;
	default:
		base = 0x16;
		break;
	}
	return base + index;
}

// Address: 0x000F7C50
// Status: matching
CSpriteChild::CSpriteChild(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int kind, UINT fileIndex, UINT spriteIndex,
	int animIndex, D3DVECTOR * offset, D3DVECTOR * rotation, D3DVECTOR * scale, SpriteSource * spriteSource,
	float depth, int flags) :
	CActBase(lpParent, ActID, ActFlag) {
	this->flags = flags;
	this->kind = kind;
	this->fileIndex = fileIndex;
	this->spriteIndex = spriteIndex;
	this->animIndex = animIndex;
	if (offset != NULL) {
		this->offset.x = offset->x;
		this->offset.y = offset->y;
		this->offset.z = offset->z;
	} else {
		this->offset.x = 0.0f;
		this->offset.y = 0.0f;
		this->offset.z = 0.0f;
	}
	if (rotation != NULL) {
		this->rotation.x = rotation->x;
		this->rotation.y = rotation->y;
		this->rotation.z = rotation->z;
	} else {
		this->rotation.x = 0.0f;
		this->rotation.y = 0.0f;
		this->rotation.z = 0.0f;
	}
	if (scale != NULL) {
		this->scale.x = scale->x;
		this->scale.y = scale->y;
		this->scale.z = scale->z;
	} else {
		this->scale.x = 1.0f;
		this->scale.y = 1.0f;
		this->scale.z = 1.0f;
	}
	if (spriteSource != NULL) {
		this->hasTextureTransform = TRUE;
		this->textureTransform = *spriteSource;
	} else {
		this->hasTextureTransform = FALSE;
	}
	this->depth = depth;
	this->sprite = NULL;
	this->animation = NULL;
	this->phase_MAYBE = 0;
	this->frame = 0;
	this->counter_MAYBE = 0;
	this->position.x = g_defaultPosition_MAYBE.x;
	this->position.y = g_defaultPosition_MAYBE.y;
	this->position.z = g_defaultPosition_MAYBE.z;
	this->state = 0;
	this->timer_MAYBE = 0;
	switch (kind) {
	case 1:
		this->sprite = (Progress *)FileGet(eFILETYPE_CHARICON, fileIndex, 0, spriteIndex);
		if (animIndex != -1) {
			this->animation = (Motion *)FileGet(eFILETYPE_CHARICON, this->fileIndex, 0, animIndex);
		}
		break;
	case 2:
		this->sprite = (Progress *)FileGet(eFILETYPE_MAP, fileIndex, 0, spriteIndex);
		if (animIndex != -1) {
			this->animation = (Motion *)FileGet(eFILETYPE_MAP, this->fileIndex, 0, animIndex);
		}
		break;
	case 3:
		this->sprite = (Progress *)FileGet(eFILETYPE_GARAGE, fileIndex, 2, spriteIndex);
		break;
	default:
		this->sprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, spriteIndex);
		if (animIndex != -1) {
			this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, animIndex);
		}
		break;
	}
	if (this->flags & 0x80000000) {
		this->sprite->flags &= ~1;
		this->sprite->flags |= 1;
	}
}

// Address: 0x000F7E80
// Status: matching
CSpriteChild::~CSpriteChild() {
}

// Address: 0x000F7E90
// Status: matching
// Steps the animation frame: frame counts frames of the animation resource
// animation and wraps after its last one.
void CSpriteChild::Exec0Default() {
	switch (this->state) {
	case 0:
		this->frame = 0.0f;
		this->state = 1;
	case 1:
		if (this->animation != NULL) {
			this->frame += 1.0f;
			if (this->frame > (float)this->animation->frames - 1.0f) {
				this->frame = 0.0f;
			}
		}
		break;
	}
}

// Address: 0x000F7F00
// Status: matching
void CSpriteChild::DrawListDefault(unsigned state) {
	switch (state) {
	case 0: case 3: case 5: case 8:
		g_pMGameGLInterface->SetDepthBias(this->depth - 25.0f);
		PushIdentityMatrix();
		if (this->flags & 0x80000000) {
			LightSettings light = *g_lightStack.ptrIntoArray1;
			light.lightDirection1.x = 0.0f;
			light.lightDirection1.y = 0.0f;
			light.lightDirection1.z = 1.0f;
			light.fogEnable = FALSE;
			light.lightColour = 0xFFFFFF;
			light.ambient = 0xFFFFFF;
			g_lightStack.PushPart();
			g_lightStack.SetPart(&light);
			g_lightStack.ApplyPartLights(FALSE);
		}
		SetTranslateTransformedCoord(&this->position.x);
		SetTranslateTransformedCoord(&this->offset.x);
		RotateCoord((int *)&this->rotation, 0);
		ScaleCoord(&this->scale.x);
		if (this->sprite != NULL) {
			if (this->hasTextureTransform != 0) {
				this->sprite->entryList->SetTextureTransformKind(0, 7);
				this->sprite->entryList->SetTextureTransform(0, this->textureTransform.values);
			}
			this->sprite->Draw(this->animation, this->frame);
			if (this->hasTextureTransform != 0) {
				this->sprite->entryList->ResetTextureTransform(0);
			}
		}
		if (this->flags & 0x80000000) {
			g_lightStack.PopPart();
		}
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		break;
	case 7:
		this->m_fZ = 0.9f;
		break;
	}
}

// 0x000F80A0 is the scalar deleting destructor (slot 0), a COMDAT that follows
// the code of the object.

// Address: 0x000F80A0
// Status: matching
// CSpriteChild::`scalar_deleting_destructor', generated with the vtable.
