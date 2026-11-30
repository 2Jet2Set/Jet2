/* JSRF Decompilation: JSRF/CAnimationSet.cpp
Object 0x000E34F0-0x000E371F: the action CAnimationSet (vtable 0x001CECD8, 16
slots, 0x60 bytes) and the function that makes it.

Evidence for the edges. The previous object, CFlockBird_MAYBE (CFlockBird_MAYBE),
ends with its scalar deleting destructor 0x000E34D0 (0x000E34ED). 0x000E34F0
is the constructor of CAnimationSet (exception handler 0x00188F38): it calls
the base constructor 0x00012100 and stores the vtable 0x001CECD8, whose slots
are the scalar deleting destructor 0x000E3700, 0x000E3600 (Exec0Default),
0x000E3640 (DrawListDefault) and 0x000B3DE0 (twice, the shared body of the
slots 12 and 15 of the base); the destructor 0x000E35A0 (same handler) stores
the vtable again. 0x000E3690 makes the action (exception handler 0x00188F5B)
and 0x000E3700 is the scalar deleting destructor, which ends at 0x000E371D.
The next object starts at 0x000E3720 with the sound callback that its factory
stores in its owner (CPathThrower_MAYBE). The only data of this object is the
point 0x002188D8 (the next data, 0x002188E8, is the mark of the next object).
*/

#include "CAnimationSet.hpp"
#include "Files.hpp"
#include "KeyframeAnimation.hpp"

// Where the sound is made (and where the models are drawn from)
// Address: 0x002188D8
static D3DVECTOR g_animationSetPoint = { 144.77585f, -658.3994f, 46.67175f };

// Address: 0x000E34F0
// Status: matching
CAnimationSet::CAnimationSet(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CActBase(lpParent, ActID, Flags) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, 0x14, 0, 0);
	this->models = file->models;
	this->animations = (Motion **)file->animation;
	for (int i = 0; i < 4; i++) {
		this->frames[i] = 0.0f;
	}
	CActBase * manager = g_lpActMan->GetAction((eACTID)0xE8);
	if (manager != NULL) {
		this->sound = ((CEffectManager *)manager)->CreateEffect(0x82, &g_animationSetPoint, NULL);
	}
}

// Address: 0x000E35A0
// Status: matching
CAnimationSet::~CAnimationSet() {
	EndEffect(this->sound);
}

// Address: 0x000E3600
// Status: matching
void CAnimationSet::Exec0Default() {
	for (UINT i = 0; i < 4; i++) {
		addModOrClamp(this->animations[i], &this->frames[i], 0.5f, FALSE);
	}
}

// Address: 0x000E3640
// Status: matching
void CAnimationSet::DrawListDefault(unsigned phase) {
	if (phase == 1) {
		SetTranslateTransformedCoord(&g_animationSetPoint.x);
		for (UINT i = 0; i < 4; i++) {
			this->models[i]->Draw(this->animations[i], this->frames[i]);
		}
	}
}

// Inline: folded into 0x000B3DE0
inline void CAnimationSet::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

// Inline: folded into 0x000B3DE0
inline void CAnimationSet::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000E3690
// Status: matching
void MakeAnimationSet(CActBase * lpParent) {
	new CAnimationSet(lpParent, (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x12B2, (eACTID)0x13B2), (eACTFLAG)8);
}

// Address: 0x000E3700
// Status: matching
// CAnimationSet::`scalar_deleting_destructor', generated with the vtable.


